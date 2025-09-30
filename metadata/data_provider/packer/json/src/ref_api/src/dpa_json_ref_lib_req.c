/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_lib_req.c
*  Author              : IB-REFugees team
*
*  Description         :
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vws_ref_error.h"

/* LPS includes */
#include "lpsapi_common.h"

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/************* Static function declarations **********************************/

static SYSTEM_STATUS GetParamsFromPath(DPA_JSON_REQUEST_PARAMS* request_params,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                UBYTE *error_msg);
static SYSTEM_STATUS ParseAndExecuteQuery(const UBYTE *query,USHORT query_length,
                                UBYTE* sql_stmt,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                VWS_JSON_Context_t * json_resp,UBYTE *error_msg);
static SYSTEM_STATUS BuildQueryFromRequestParams(const UBYTE *query,
                                USHORT query_length,
                                UBYTE* sql_stmt,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                UBYTE *error_msg);
static SYSTEM_STATUS CheckForValidScenriosAndUpdateBookingType(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                DPA_REF_LIB_BOOKING_TYPE temp_booking_type,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestFilterBookingType( const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_BOOKING_TYPE *booking_type,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestFilterRecordDownloadState(
                                const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestFilterContentState(
                                const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                UBYTE *error_msg);
#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetRequestFilterTranscodeState(
                                const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                UBYTE *error_msg);
#endif
static SYSTEM_STATUS GetRequestSortType(const UBYTE* param_value,
                                USHORT param_value_len,
                                REF_LIB_SORT_ORDER *sort_order,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestFilterEmbedLinks( const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_EMBED *ref_lib_embed_links,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestSeriesID( const UBYTE *param_value,
                                USHORT param_value_len,
                                USHORT *series_id_count,
                                USHORT *series_ids,
                                UBYTE *error_msg);
static SYSTEM_STATUS GetRequestQSearchString( const UBYTE *param_value,
                                USHORT param_value_len,
                                UBYTE *qsearch_str);
static SYSTEM_STATUS GetRequestCollapseFilterValue(const UBYTE *in_filter_val,
                                USHORT in_filter_val_len,
                                BOOLEAN *value);
#ifdef ENABLE_SYNC_AND_GO
static USHORT AddTranscodeStateToQuery(
                                DPA_REF_LIB_STATE ref_lib_state, UBYTE *sql_stmt);
#endif
static SYSTEM_STATUS ValidateViewedStatusFilter(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params);

static SYSTEM_STATUS FillViewedStatusFilterValue(const UBYTE *in_filter_val,
                                USHORT in_filter_val_len, REF_LIB_FILTER_VIEWED *value);

static SYSTEM_STATUS FillKeepFilterValue(const UBYTE *in_filter_val,
                                USHORT in_filter_val_len, REF_LIB_FILTER_KEEP *value);

static SYSTEM_STATUS GetRequestSeriesFilterType( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REF_LIB_SRS_FILTER *series_filter);

static SYSTEM_STATUS ValidateSeriesFilterAndCollapseFilters(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params);
/************************************************************************************/
/* Prototypes of static functions added for prepared query */
static SYSTEM_STATUS HandlePreparedQueryForPlannerAndSignUpItems(
                                VWS_JSON_Context_t *json_resp,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params);

static SYSTEM_STATUS PreOperationsBeforeBindingQueryItems(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params);

static SYSTEM_STATUS BindPreparedQueryBasedOnFilterItems(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *sql_prepared_stmt);

static SYSTEM_STATUS BindBookingFiltersToPreparedQuery(
                                sqlite3_stmt *prepared_stmt,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params);

static SYSTEM_STATUS BindReminderBookingEvent(
                                sqlite3_stmt *prepared_stmt,
                                DPA_REF_LIB_REMINDER_STATE *reminder_state);

static SYSTEM_STATUS BindBookingStatesToPreparedQuery(
                                sqlite3_stmt *prepared_stmt,
                                DPA_REF_LIB_STATE record_download_state,
                                UBYTE failed_bind_index,
                                UBYTE bind_index);

static SYSTEM_STATUS BindContentStatesToPreparedQuery(
                                sqlite3_stmt *prepared_stmt,
                                DPA_REF_LIB_CONTENT_STATE content_state,
                                UBYTE bind_index);

static SYSTEM_STATUS BindSeasonIdsToQueryForSeriesData(
                                sqlite3_stmt *sql_prepared_stmt,
                                USHORT series_id_count,
                                USHORT *series_ids);

static SYSTEM_STATUS BindSeasonIdsToQueryForEpisodesData(
                                sqlite3_stmt *sql_prepared_stmt,
                                USHORT series_id_count,
                                USHORT *series_ids);

static SYSTEM_STATUS BindSearchItemToQueryForPlannerAndSignUp(
                                sqlite3_stmt *sql_prepared_stmt,
                                UBYTE* search_string);

static SYSTEM_STATUS BindSortAndCountToPreparedQuery(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *sql_prepared_stmt);

static SYSTEM_STATUS GetRequestFilterReminderBookingType( const UBYTE *param_value,
                                USHORT param_value_len,
                                DPA_REF_LIB_REMINDER_STATE *reminder_filters);

static SYSTEM_STATUS CheckForValidScenriosForRemindersState(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params);

static void UpdateTempBookingTypeByRequestFilters(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                DPA_REF_LIB_BOOKING_TYPE *temp_booking_type);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS BindTranscodeFiltersToPreparedQuery(
                                REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                sqlite3_stmt *prepared_stmt);
#endif /* ENABLE_SYNC_AND_GO */

/************* Static function definitions **********************************/

/*****************************************************************************
* Function Name : GetParamsFromPath()
* Description   : Gets the Aggregation Planner parameters

* Returns       : status of aggregated Planner params query
*****************************************************************************/
static SYSTEM_STATUS GetParamsFromPath(DPA_JSON_REQUEST_PARAMS* request_params,
                                        REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                        UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE key_word[MAX_LENGTH] = {0};
    USHORT rc = 0;
    UBYTE *path = request_params->path;
    USHORT path_length = request_params->path_length;
    int safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("GetParamsFromPath"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    ref_lib_req_params->url_query_params = request_params;

    if(ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_LIB, DPA_JSON_REQUEST_PATH_REF_LIB_LEN, (const char *) path,
                           DPA_JSON_REQUEST_PATH_REF_LIB_LEN, &safec_ret_status)) &&
                          (safec_ret_status))
    {
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Path:[%s] Pathlen:[%d]",
                                                    path, path_length));
    rc = DPA_JSON_REQUEST_PATH_REF_LIB_LEN;

    while(rc < (path_length-1))
    {
        rc += DPA_JSON_UTIL_GetWordFromPath((path + rc), key_word, '/');

        DIAG_LOG_INFO(g_dp_diag_segment_id,("fetched keyword:[%s] pathlen[%d] rc[%d]\n",
                                             key_word,
                                             path_length,
                                             rc));

        if(ERR_IS_OK(strcmp_s(REF_LIB_PLANNER, REF_LIB_PLANNER_LEN, (const char*)key_word, &safec_ret_status))
                && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_type, DPA_REF_REQUEST_TYPE_PLANNER);
        }
        else
        {
            sprintf((char*)error_msg, "Invalid parameter %s", (const char*)key_word);
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : ParseAndExecuteQuery()
* Description   : Parses and executes the reference library api query

* Returns       : status of parsing and execution of the library api query
*****************************************************************************/
static SYSTEM_STATUS ParseAndExecuteQuery(const UBYTE *query,USHORT query_length,UBYTE* sql_stmt,
                                                 REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                                 VWS_JSON_Context_t * json_resp,UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    BOOLEAN is_total_items_query = ref_lib_req_params->query_locator_info.is_total_items_query;

    DIAG_DECLARE_FUNCTION(("ParseAndExecuteQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!(ref_lib_req_params->query_locator_info.limit))
    {
        ref_lib_req_params->query_locator_info.limit = DEFAULT_LIMIT_FOR_REF_QUERIES;
    }

    if(is_total_items_query == TRUE)
    {
        status = BuildQueryFromRequestParams(query, query_length, sql_stmt, ref_lib_req_params, error_msg);
        if(SYSTEM_STATUS_IS_OK(status))
        {
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
            if(ref_lib_req_params->enhanced_search == TRUE)
            {
                /* This function will be called only when queryparams has search string( ex agg/library/planner?q=mov),
                and search will be in Title cast and synopsis in planner */
                ref_lib_req_params->query_type = DPA_REF_PLANNER_QUERY_TYPE_COUNT;
                status = DPA_JSON_REF_HandlePreparedQueryForEnhancedSearchForPlanner(
                                json_resp, ref_lib_req_params);
            }
            else
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */
            {
                status = HandlePreparedQueryForPlannerAndSignUpItems(
                                json_resp, ref_lib_req_params);
            }
        }

        if(SYSTEM_STATUS_IS_OK(status)
            || (status == DP_API_STATUS_NO_DATA))
        {
            /* Avoid making second SQL query if the total = 0 => http 204 case */
            status = DPA_JSON_REF_ValidateLocatorLimitOffsetParams(
                                &ref_lib_req_params->query_locator_info);
        }
    }
    else
    {
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
        if(ref_lib_req_params->enhanced_search == TRUE)
        {
        /* This function will be called only when queryparams has search string( ex agg/library/planner?q=mov),
                and search will be in Title cast and synopsis in planner */
            ref_lib_req_params->query_type = DPA_REF_PLANNER_QUERY_TYPE_DATA;
            status = DPA_JSON_REF_HandlePreparedQueryForEnhancedSearchForPlanner(
                            json_resp, ref_lib_req_params);
        }
        else
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */
        {
            status = HandlePreparedQueryForPlannerAndSignUpItems(
                            json_resp, ref_lib_req_params);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : BuildQueryFromRequestParams()
* Description   : builds the REF LIB sql query from requested parameters

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS BuildQueryFromRequestParams(const UBYTE *query,
                                                 USHORT query_length,
                                                 UBYTE* sql_stmt,
                                                 REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                                 UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    short temp_locator = 0;
    int safec_ret_status = EOK;
    DPA_REF_LIB_BOOKING_TYPE temp_booking_type = DPA_REF_LIB_BOOKING_TYPE_UNDEF;
    BOOLEAN defaultSortFlag = false;

    /* Initialize with Default "limit" value */
    ref_lib_req_params->query_locator_info.limit = REF_MAX_LIMIT_DEFAULT_VALUE;
    /* Default: Start from the beginning w.r.t locator */
    ref_lib_req_params->query_locator_info.offset = 0;
    /* Default: Start of the list */
    ref_lib_req_params->query_locator_info.locator = 0;

    /* Default value for viewed_status */
    ref_lib_req_params->viewed_status = REF_LIB_FILTER_ALL;
    /* Default value for keep */
    ref_lib_req_params->keep = REF_LIB_FILTER_KEEP_ALL;
    /* Default value for series filter */
    ref_lib_req_params->series_filter = DPA_REF_LIB_SRS_FILTER_TYPE_LASTVALUE;

#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
    /* Default value for enhanced_search filter */
    ref_lib_req_params->query_type = DPA_REF_PLANNER_QUERY_TYPE_UNDEF;
    ref_lib_req_params->enhanced_search = false;
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */
    DIAG_DECLARE_FUNCTION(("BuildQueryFromRequestParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    if (query && query_length > 1)
    {
        query_offset = 0;

        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(query, query_length, &query_offset,
                                                  &param_name, &param_name_len,
                                                  &param_value, &param_value_len);

            DIAG_LOG_INFO(g_dp_diag_segment_id,("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, param_name_len, safec_ret_status))
                {
                    /* Filter BookingType will be supported for Planner query only */
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type, DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterBookingType(param_value, param_value_len,
                            &ref_lib_req_params->ref_lib_booking_type, error_msg)))
                        {
                            break;
                        }
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_REC_STATE, param_name_len, safec_ret_status))
                {
                    /* Filter RecordingState State will be supported for Planner query only */
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type , DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        /* As recordingState filter comes under MANUAL,EVENT,SERIES booking type,
                        Setting Temp Booking type, rather then ref_lib_booking_type as it would help
                        in checking for valid combinations in function CheckForValidScenriosAndUpdateBookingType */
                        if(!REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_EVENT)
                         && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_MANUAL)
                         && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_REMOTE))
                        {
                            SET_BIT_FOR_REF_DPA(temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
                            SET_BIT_FOR_REF_DPA(temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_MANUAL);
                            SET_BIT_FOR_REF_DPA(temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE);
                        }
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterRecordDownloadState(param_value, param_value_len,
                            &ref_lib_req_params->record_filters, error_msg)))
                        {
                            break;
                        }
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_REC_CNT_STATE, param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterContentState(param_value, param_value_len,
                            &ref_lib_req_params->record_filters, error_msg)))
                    {
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_STATE, param_name_len, safec_ret_status))
                {
                    /* Filter downloadState State will be supported for Planner query only */
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type , DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterRecordDownloadState(param_value, param_value_len,
                            &ref_lib_req_params->download_filters, error_msg)))
                        {
                            break;
                        }
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_CNT_STATE, param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterContentState(param_value, param_value_len,
                        &ref_lib_req_params->download_filters, error_msg)))
                    {
                        break;
                    }
                }
#ifdef ENABLE_SYNC_AND_GO
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_REF_TRANSCODE_TRANSCODE_STATE, param_name_len, safec_ret_status))
                {
                    /* Filter transcodeState State will be supported for Planner query only */
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type , DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterTranscodeState(param_value, param_value_len,
                            &ref_lib_req_params->transcode_filters, error_msg)))
                        {
                            break;
                        }
                    }
                }
#endif
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_OFFSET, param_name_len, safec_ret_status))
                {
                    if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,&(ref_lib_req_params->query_locator_info.offset)) ||
                        abs(ref_lib_req_params->query_locator_info.offset) > REF_MAX_PAGE_ITEMS_COUNT ) /* +ve & -ve value */
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported param_value_len=%d, param_value=\"%s\"",
                                                                param_value_len, param_value));
                        sprintf((char *)error_msg, "Unsupported param_value");
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LOCATOR, param_name_len, safec_ret_status))
                {
                    /* Locator is read as signed short and validated. The reason behind this -1 input was converted into
                       valid USHORT and was considered as valid input. So now it is read as int and validated */
                    temp_locator = 0;
                    if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,&(temp_locator)) ||
                        temp_locator < 0)
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported param_value_len=%d, param_value=\"%s\"",
                                                                param_value_len, param_value));
                        sprintf((char *)error_msg, "Unsupported param_value");
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    ref_lib_req_params->query_locator_info.locator = (USHORT)(abs(temp_locator));
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIMIT, param_name_len, safec_ret_status))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(ref_lib_req_params->query_locator_info.limit)) ||
                        ref_lib_req_params->query_locator_info.limit < REF_MAX_LIMIT_MINIMUM_VALUE  ||
                        ref_lib_req_params->query_locator_info.limit > REF_MAX_PAGE_ITEMS_COUNT)
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported param_value_len=%d, param_value=\"%s\"",
                                                                param_value_len, param_value));
                        sprintf((char *)error_msg, "Unsupported param_value");
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, "embed", param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterEmbedLinks(param_value, param_value_len,
                                                &ref_lib_req_params->embed_links,
                                                error_msg)))
                    {
                        break;
                    }

                }
                else if (REF_IS_PARAM_PRESENT(param_name, "sort", param_name_len, safec_ret_status))
                {
                    defaultSortFlag = true;
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestSortType(param_value,
                        param_value_len, (ref_lib_req_params->sort_order), error_msg)))
                    {
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_SEASON_ID, param_name_len, safec_ret_status))
                {
                    /* Filter with season IDs will be supported for Planner query only */
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type , DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestSeriesID(
                                param_value, param_value_len,
                                &ref_lib_req_params->series_id_count,
                                (USHORT *)&ref_lib_req_params->series_ids, error_msg)))
                           {
                               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                        ("Error while reading seasonId"));
                               break;
                           }
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, REF_LIB_FILTER_VIEWED_STATUS, param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = FillViewedStatusFilterValue(
                        param_value, param_value_len, &ref_lib_req_params->viewed_status)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,
                            ("Error from FillBoolFilter for isViewed"));
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_KEEP, param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = FillKeepFilterValue(
                        param_value, param_value_len, &ref_lib_req_params->keep)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,
                            ("Error from FillKeepFilterValue for keep"));
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, REF_LIB_FILTER_COLLAPSE, param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestCollapseFilterValue(
                        param_value, param_value_len, &ref_lib_req_params->collapse)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,
                            ("Error from FillBoolFilter for Collapse"));
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, "q", param_name_len, safec_ret_status))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestQSearchString(param_value,
                            param_value_len, ref_lib_req_params->qsearch_str)))
                    {
                        break;
                    }
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
                    ref_lib_req_params->enhanced_search = TRUE;
#endif /* FEATURE_ENHANCED_PLANNER_SEARCH */
                }
                else if (REF_IS_PARAM_PRESENT(param_name, REF_LIB_REQ_QRY_STR_SRS_FILTER,
                    param_name_len, safec_ret_status)) /* series filter query params */
                {
                    if(!SYSTEM_STATUS_IS_OK(status = GetRequestSeriesFilterType(param_value,
                                param_value_len, &ref_lib_req_params->series_filter)))
                        {
                            break;
                        }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIB_PLANNER_REM_STATE, param_name_len, safec_ret_status))
                {
                    if(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type, DPA_REF_REQUEST_TYPE_PLANNER))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = GetRequestFilterReminderBookingType(param_value,
                                param_value_len, &ref_lib_req_params->reminder_state)))
                        {
                            break;
                        }
                    }
                }
                else
                {
                     DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter len=%d, name=\"%s\"",
                                                            param_name_len, param_name));
                     sprintf((char *)error_msg, "Invalid paramater name");
                     status = DP_API_STATUS_INVALID_PARAMETER;
                     break;
                }
            }
            else
            {
                 DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameters name "));
                 sprintf((char *)error_msg, "Invalid paramater name");
                 status = DP_API_STATUS_INVALID_PARAMETER;
                 break;
            }
        }while (query_offset + 1 < query_length);

    }
    else
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                                        query_length ));
    }

    if (SYSTEM_STATUS_IS_OK(status) && !defaultSortFlag)
    {
        if(!SYSTEM_STATUS_IS_OK(status = GetRequestSortType((const UBYTE *)REF_LIB_REQ_SORT_MINUS_DATE,
            REF_LIB_REQ_SORT_DATE_LEN, (ref_lib_req_params->sort_order), error_msg)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Default sort Failed "));
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        UpdateTempBookingTypeByRequestFilters(ref_lib_req_params, &temp_booking_type);

        /* Check for valid filter combinations w.r.t
            reminderState,Booking Type, Record/Download/Transcode and Content State */
        if ( ref_lib_req_params->reminder_state > DPA_REF_LIB_REMINDER_STATE_UNDEF
            && !SYSTEM_STATUS_IS_OK(status = CheckForValidScenriosForRemindersState
            (ref_lib_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("CheckForValidScenriosForRemindersState - Failed status[%x] ",status));
        }
        /* Check for valid filter combinations w.r.t
            Booking Type, Record/Download and Content State */
        else if (!SYSTEM_STATUS_IS_OK(status = CheckForValidScenriosAndUpdateBookingType
            (ref_lib_req_params, temp_booking_type, error_msg)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("CheckForValidScenriosAndUpdateBookingType - Failed status[%x] ",status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = ValidateViewedStatusFilter(
                                        ref_lib_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ValidateViewedStatus - Failed status[%x] ",status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = ValidateSeriesFilterAndCollapseFilters(
                                        ref_lib_req_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ValidateSeriesFilterAndCollapseFilters - Failed status[%x] ",status));
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("BuildQueryFromRequestParams - Exit status[%x] ",status));
    return status;
}

static SYSTEM_STATUS ValidateSeriesFilterAndCollapseFilters(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;

    /*
        TODO:: this function should handle with all combinations of collapse and
        seriesfilter validation
        event:      stand alone events which are not part of series
        episodes:   series events booked as stand alone events

    SNO collapse    seriesFilter    event   series      episode
    1.  TRUE        NOT PASSED      yes     yes         yes as season
    2.  TRUE        onlyseries      no      yes         no
    3.  TRUE        noseries        bad request
    4.  TRUE        all             yes     yes         yes as season
    5.  FALSE       onlyseries      bad request
    6.  FALSE       noseries        yes     no          no
    7.  FALSE       all             yes     no          yes as contentinstance
    8.  NOT PASSED
        (DEFAULT
         TRUE)      onlyseries      no      yes         no
    9.  NOT PASSED  noseries        yes     no          no
    10. NOT PASSED  all             yes     no          yes
    */
    if (ref_lib_req_params->series_filter == DPA_REF_LIB_SRS_FILTER_TYPE_INVALID)
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if ((ref_lib_req_params->collapse) &&
             (ref_lib_req_params->series_filter == DPA_REF_LIB_SRS_FILTER_TYPE_NOSERIES))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if ((!ref_lib_req_params->collapse) &&
             (ref_lib_req_params->series_filter == DPA_REF_LIB_SRS_FILTER_TYPE_ONLYSERIES))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    return status;
}

static SYSTEM_STATUS ValidateViewedStatusFilter(
    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    if ((ref_lib_req_params->viewed_status != REF_LIB_FILTER_ALL) &&
        (ref_lib_req_params->ref_lib_booking_type ==
        REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_SEASON)))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

static SYSTEM_STATUS FillViewedStatusFilterValue(const UBYTE *in_filter_val,
                USHORT in_filter_val_len, REF_LIB_FILTER_VIEWED *value)
{
    UBYTE filter_value[DPA_TEMP_STRING_LENGTH_64B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG saf_ret_val = 0;

    if (ERR_IS_NOTOK(strncpy_s((char*)filter_value, DPA_TEMP_STRING_LENGTH_64B,
                (const char*)in_filter_val, in_filter_val_len)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (ERR_IS_OK(strcmp_s(REF_LIB_FILTER_STR_NOT_VIEWED, DPA_TEMP_STRING_LENGTH_64B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = REF_LIB_FILTER_NOT_VIEWED;
    }
    else if (ERR_IS_OK(strcmp_s(REF_LIB_FILTER_STR_PARTIALLY_VIEWED, DPA_TEMP_STRING_LENGTH_64B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = REF_LIB_FILTER_PARTIALLY_VIEWED;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    return status;
}

static SYSTEM_STATUS FillKeepFilterValue(const UBYTE *in_filter_val,
                USHORT in_filter_val_len, REF_LIB_FILTER_KEEP *value)
{
    UBYTE filter_value[DPA_TEMP_STRING_LENGTH_64B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG saf_ret_val = 0;

    if (ERR_IS_NOTOK(strncpy_s((char*)filter_value, DPA_TEMP_STRING_LENGTH_64B,
                (const char*)in_filter_val, in_filter_val_len)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (ERR_IS_OK(strcmp_s(REF_LIB_FILTER_STR_TRUE, DPA_TEMP_STRING_LENGTH_64B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = REF_LIB_FILTER_KEEP_TRUE;
    }
    else if (ERR_IS_OK(strcmp_s(REF_LIB_FILTER_STR_FALSE, DPA_TEMP_STRING_LENGTH_64B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = REF_LIB_FILTER_KEEP_FALSE;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    return status;
}

/*****************************************************************************
* Function Name : UpdateTempBookingTypeByRequestFilters
* Description   : Based on the filters we are Setting up the
                  Temp booking type and the validation part is going
                  to happen in CheckForValidScenriosForRemindersState and
                  CheckForValidScenriosAndUpdateBookingType functions
* Returns       : void
*****************************************************************************/
static void UpdateTempBookingTypeByRequestFilters(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    DPA_REF_LIB_BOOKING_TYPE *temp_booking_type)
{
    DIAG_DECLARE_FUNCTION(("UpdateTempBookingTypeByRequestFilters"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(ref_lib_req_params->record_filters.book_state > DPA_REF_LIB_STATE_UNDEF
            || ref_lib_req_params->record_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
    {
        /* As recordingContentState filter comes under MANUAL,EVENT,SERIES booking type,
        Setting Temp Booking type, rather then ref_lib_booking_type as it would help
        in checking for valid combinations in function CheckForValidScenriosAndUpdateBookingType */
        if(!REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_EVENT)
         && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_MANUAL)
         && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_REMOTE))
        {
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_MANUAL);
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE);
        }
    }
    if(ref_lib_req_params->download_filters.book_state > DPA_REF_LIB_STATE_UNDEF
        || ref_lib_req_params->download_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
    {
        /* As downloadState filter comes under VOD booking type, Setting Temp
        Booking type, rather then ref_lib_booking_type as it would help in checking
        for valid combinations in function CheckForValidScenriosAndUpdateBookingType */
        if(!REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_VOD))
        {
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_VOD);
        }
    }
    if(ref_lib_req_params->transcode_filters.book_state > DPA_REF_LIB_STATE_UNDEF
        || ref_lib_req_params->transcode_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
    {
        /* As transcodeState filter comes under VOD,EVENT, booking type,
        Setting Temp Booking type, rather than ref_lib_booking_type as it would help
        in checking for valid combinations in function CheckForValidScenriosAndUpdateBookingType */
        if(!REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_EVENT)
            && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_MANUAL)
            && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_VOD)
            && !REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_REMOTE)
         )
        {
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_VOD);
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_MANUAL);
            SET_BIT_FOR_REF_DPA(*temp_booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE);
        }
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : CheckForValidScenriosForRemindersState()
* Description   : Check for valid combinations with ReminderState filters

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS CheckForValidScenriosForRemindersState(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("CheckForValidScenriosForRemindersState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Reminder and Recording States are invalid */
    if(ref_lib_req_params->record_filters.book_state > DPA_REF_LIB_STATE_UNDEF
        || ref_lib_req_params->record_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Invalid filter combination of Reminder and RS/RCS "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    /* Reminder and Booking Type VOD is invalid */
    else if(ref_lib_req_params->ref_lib_booking_type
        == REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_VOD))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Invalid filter combination of Reminder and VOD "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    /* Reminder and Transcode States are invalid */
    else if(ref_lib_req_params->transcode_filters.book_state > DPA_REF_LIB_STATE_UNDEF
        || ref_lib_req_params->transcode_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
    {
        if(!(ref_lib_req_params->download_filters.book_state > DPA_REF_LIB_STATE_UNDEF
        || ref_lib_req_params->download_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Invalid filter combination of Reminder and TS/TCS "));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        /* Do Nothing */
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : CheckForValidScenriosAndUpdateBookingType
* Description   : Check for valid combinations of filters

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS CheckForValidScenriosAndUpdateBookingType(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    DPA_REF_LIB_BOOKING_TYPE temp_booking_type,
                                    UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("CheckForValidScenriosAndUpdateBookingType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(ref_lib_req_params->ref_lib_booking_type > DPA_REF_LIB_BOOKING_TYPE_UNDEF)
    {
        /* Invalid : Booking Type[VOD] with Record and Content State */
        if((ref_lib_req_params->ref_lib_booking_type == REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_VOD))
            && ((ref_lib_req_params->record_filters.book_state > DPA_REF_LIB_STATE_UNDEF)
            || (ref_lib_req_params->record_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Invalid filter combination of VOD "));
            sprintf((char *)error_msg, "Invalid filter combination of type and state");
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        /* Invalid : Booking Type[EVENT/MANUAL/SERIES] with Download and Content State */
        else if(!(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,DPA_REF_LIB_BOOKING_TYPE_VOD))
            && ((ref_lib_req_params->download_filters.book_state > DPA_REF_LIB_STATE_UNDEF)
                || (ref_lib_req_params->download_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Invalid filter combination "));
            sprintf((char *)error_msg, "Invalid combination of type and state");
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        /* Invalid : Booking Type Season with collapse as TRUE */
        else if((ref_lib_req_params->ref_lib_booking_type == REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_SEASON))
            && ref_lib_req_params->collapse)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Season instance cant be collapsed "));
            sprintf((char *)error_msg, "Season instance cant be collapsed");
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        /* Invalid : Booking Type VOD with season ids */
        else if((ref_lib_req_params->ref_lib_booking_type == REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_VOD))
            && ref_lib_req_params->series_id_count)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Season Id doesnt come under VOD "));
            sprintf((char *)error_msg, "Season Id doesnt come under VOD");
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            /* Do Nothing */
        }
    }
    else
    {
        /* As validation of filter combinations is done,
            update ref booking type with temp booking type */
        ref_lib_req_params->ref_lib_booking_type |= temp_booking_type;
        DIAG_LOG_INFO(g_dp_diag_segment_id,(" Booking Type from Request params[0x%x] ",
            ref_lib_req_params->ref_lib_booking_type));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetRequestFilterReminderBookingType( const UBYTE *param_value,
                                                USHORT param_value_len,
                                                DPA_REF_LIB_REMINDER_STATE *reminder_filters)
{
    /* added an new enum (DPA_REF_LIB_REMINDER_STATE) into the bookingtype filters structure */
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    char* p2str = NULL;
    rsize_t rem_token_len = DPA_TEMP_STRING_LENGTH_64B;

    DIAG_DECLARE_FUNCTION(("GetRequestFilterReminderBookingType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, (rsize_t *)&rem_token_len, (const char*)COMMA,&p2str);

    while (param_token_value != NULL && rem_token_len)
    {
        param_token_length = strnlen_s((const char *)param_token_value, DPA_TEMP_STRING_LENGTH_64B);

        if(param_token_length == strnlen_s(DPA_REF_LIB_REMINDER_STATE_BOOKED_VALUE, DPA_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) DPA_REF_LIB_REMINDER_STATE_BOOKED_VALUE,
                DPA_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*reminder_filters, DPA_REF_LIB_REMINDER_STATE_BOOKED);
        }
        else if(param_token_length == strnlen_s(DPA_REF_LIB_REMINDER_STATE_REMINDED_VALUE, DPA_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) DPA_REF_LIB_REMINDER_STATE_REMINDED_VALUE,
                DPA_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*reminder_filters, DPA_REF_LIB_REMINDER_STATE_REMINDED);
        }
        else if(param_token_length == strnlen_s(DPA_REF_LIB_REMINDER_STATE_ACCEPTED_VALUE, DPA_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) DPA_REF_LIB_REMINDER_STATE_ACCEPTED_VALUE,
                DPA_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*reminder_filters, DPA_REF_LIB_REMINDER_STATE_ACCEPTED);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Params: reminderState"));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&rem_token_len, (const char*)COMMA,&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

/*****************************************************************************
* Function Name : GetRequestSeriesFilterType
* Description   : get the series request filter type.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestSeriesFilterType( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REF_LIB_SRS_FILTER *series_filter)
{
    UBYTE filter_value[DPA_TEMP_STRING_LENGTH_64B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG saf_ret_val = 0;

    DIAG_DECLARE_FUNCTION(("GetRequestSeriesFilterType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!ERR_IS_OK(strncpy_s((char*)filter_value, DPA_TEMP_STRING_LENGTH_64B,
                            (const char*)param_value, param_value_len)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("failed to copy string..param_value[%s]", param_value));
    }
    else if (ERR_IS_OK(strcmp_s((const char *) filter_value,
                            DPA_TEMP_STRING_LENGTH_64B,
                            (const char *) REF_LIB_REQ_QRY_STR_SRS_FILTER_ONLYSERIES,
                            &saf_ret_val)) && (!saf_ret_val))
    {
        *series_filter = DPA_REF_LIB_SRS_FILTER_TYPE_ONLYSERIES;
    }
    else if (ERR_IS_OK(strcmp_s((const char *) filter_value,
                            DPA_TEMP_STRING_LENGTH_64B,
                            (const char *) REF_LIB_REQ_QRY_STR_SRS_FILTER_NOSERIES,
                            &saf_ret_val)) && (!saf_ret_val))
    {
        *series_filter = DPA_REF_LIB_SRS_FILTER_TYPE_NOSERIES;
    }
    else if (ERR_IS_OK(strcmp_s((const char *) filter_value,
                            DPA_TEMP_STRING_LENGTH_64B,
                            (const char *) REF_LIB_REQ_QRY_STR_SRS_FILTER_ALL,
                            &saf_ret_val)) && (!saf_ret_val))
    {
        *series_filter = DPA_REF_LIB_SRS_FILTER_TYPE_ALL;
    }
    else
    {
        *series_filter = DPA_REF_LIB_SRS_FILTER_TYPE_INVALID;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("GetRequestSeriesFilterType series filter value[%d]\n", *series_filter));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRequestFilterBookingType
* Description   : Set bit if bookingType filter is present in the query.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestFilterBookingType( const UBYTE *param_value,
                                                USHORT param_value_len,
                                                DPA_REF_LIB_BOOKING_TYPE *booking_type,
                                                UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    char* p2str = NULL;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_64B;

    DIAG_DECLARE_FUNCTION(("GetRequestFilterBookingType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, &slen, (const char*)",",&p2str);

    while (param_token_value != NULL && slen)
    {
        param_token_length = strlen((const char *)param_token_value);

        if(param_token_length == strlen(DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE,
                            strlen(DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_BOOKING_TYPE_MANUAL_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_MANUAL_VALUE,
                            strlen(DPA_REF_LIB_BOOKING_TYPE_MANUAL_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_MANUAL);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE,
                            strlen(DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_VOD);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE,
                            strlen(DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_SEASON);
        }
        else if(param_token_length == strnlen_s(DPA_REF_LIB_BOOKING_TYPE_REMOTE_VALUE, DPA_TEMP_STRING_LENGTH_64B) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_REMOTE_VALUE,
                            strnlen_s(DPA_REF_LIB_BOOKING_TYPE_REMOTE_VALUE, DPA_TEMP_STRING_LENGTH_64B), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE);
        }
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
        else if(param_token_length == strnlen_s(DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR_VALUE, DPA_TEMP_STRING_LENGTH_64B) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR_VALUE,
                            strnlen_s(DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR_VALUE, DPA_TEMP_STRING_LENGTH_64B), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR);
        }
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */
        else /* Add support for other booking types as required. */
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Params: bookingType");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRequestFilterRecordDownloadState
* Description   : Set bit if record/download State filter is present in the query.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestFilterRecordDownloadState( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                        UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_64B;
    char* p2str = NULL;

    DIAG_DECLARE_FUNCTION(("GetRequestFilterRecordDownloadState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, (rsize_t *)&slen, (const char*)",",&p2str);

    while (param_token_value != NULL && slen)
    {
        param_token_length = strlen((const char *)param_token_value);
        if(param_token_length == strlen(DPA_REF_LIB_STATE_NOT_STARTED_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_STATE_NOT_STARTED_VALUE,
                            strlen(DPA_REF_LIB_STATE_NOT_STARTED_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_NOT_STARTED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_STATE_IN_PROGRESS_VALUE) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_STATE_IN_PROGRESS_VALUE,
                            strlen(DPA_REF_LIB_STATE_IN_PROGRESS_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_IN_PROGRESS);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_STATE_ENDED_VALUE) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_STATE_ENDED_VALUE,
                            strlen(DPA_REF_LIB_STATE_ENDED_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_ENDED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_STATE_SUSPENDED_VALUE) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_STATE_SUSPENDED_VALUE,
                            strlen(DPA_REF_LIB_STATE_SUSPENDED_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_SUSPENDED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_STATE_FAILED_VALUE) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_STATE_FAILED_VALUE,
                            strlen(DPA_REF_LIB_STATE_FAILED_VALUE), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_FAILED);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Params: recordingState/downloadState");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
* Function Name : GetRequestFilterTranscodeState()
* Description   : Set bit if transocde State filter is present in the query.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestFilterTranscodeState( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                        UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_64B;
    char* p2str = NULL;

    DIAG_DECLARE_FUNCTION(("GetRequestFilterTranscodeState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE *)strtok_s((char*) param_elem, (rsize_t *)&slen, (const char*)",",&p2str);

    while (param_token_value != NULL && slen)
    {
        param_token_length = strlen((const char *)param_token_value);
        if(param_token_length == strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_BOOKED) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_BOOKED,
                            strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_BOOKED), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_NOT_STARTED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_TRANSCODING) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_TRANSCODING,
                            strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_TRANSCODING), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_IN_PROGRESS);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_COMPLETED) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_COMPLETED,
                            strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_COMPLETED), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_ENDED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_SUSPENDED) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_SUSPENDED,
                            strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_SUSPENDED), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_SUSPENDED);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_FAILED) &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                            (const char*) DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_FAILED,
                            strlen(DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_FAILED), &safec_ret_status)) &&
                            (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->book_state, DPA_REF_LIB_STATE_FAILED);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Params: transcodeState");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }
        param_token_value = (UBYTE *)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

/*****************************************************************************
* Function Name : GetRequestFilterContentState
* Description   : Set bit if ContentState filter is present in the query.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestFilterContentState( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REF_LIB_BOOKING_FILTERS *booking_filters,
                                        UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_64B;
    char* p2str = NULL;

    DIAG_DECLARE_FUNCTION(("GetRequestFilterContentState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, (rsize_t *)&slen, (const char*)",",&p2str);

    while (param_token_value != NULL && slen)
    {
        param_token_length = strlen((const char *)param_token_value);
        if(param_token_length == strlen(DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                     (const char*) DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE,
                     strlen(DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE), &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->content_state, DPA_REF_LIB_CONTENT_STATE_EMPTY);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_CONTENT_STATE_PARTIAL_VALUE) &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                     (const char*) DPA_REF_LIB_CONTENT_STATE_PARTIAL_VALUE,
                     strlen(DPA_REF_LIB_CONTENT_STATE_PARTIAL_VALUE), &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->content_state, DPA_REF_LIB_CONTENT_STATE_PARTIAL);
        }
        else if(param_token_length == strlen(DPA_REF_LIB_CONTENT_STATE_COMPLETE_VALUE) &&
            ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                      (const char*) DPA_REF_LIB_CONTENT_STATE_COMPLETE_VALUE,
                      strlen(DPA_REF_LIB_CONTENT_STATE_COMPLETE_VALUE), &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(booking_filters->content_state, DPA_REF_LIB_CONTENT_STATE_COMPLETE);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Params : ContentState");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRequestSortType()
* Description   : Set sort order if Sort param is present in the query.

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestSortType(const UBYTE* param_value,
                                   USHORT param_value_len,
                                   REF_LIB_SORT_ORDER *sort_order,
                                   UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT offset=0;
    UBYTE temp_sort_keyword[REF_LIB_FIELD_LENGTH] = {0};
    UBYTE *temp_sort = NULL;
    USHORT temp_sort_keyword_len = 0;
    USHORT sort_index=0;
    int safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("GetRequestSortType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL == (temp_sort = DPA_JSON_Malloc(param_value_len + 1)))
    {
        sprintf((char *)error_msg, "Internal server error for sort");
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for Ref Lib Temp Sort"));
    }
    else
    {
        strncpy_s((char*)temp_sort, param_value_len+1, (const char*)param_value, param_value_len);
        temp_sort[param_value_len] = '\0';
        DIAG_LOG_INFO(g_dp_diag_segment_id,(" param_value[%s] param_value_len[%d]",param_value,param_value_len));

        while(temp_sort[offset] && (sort_index < REF_MAX_SORT_TYPE))
        {
            memset_s((void*)temp_sort_keyword,REF_LIB_FIELD_LENGTH,0, REF_LIB_FIELD_LENGTH);
            offset += DPA_JSON_UTIL_GetWordFromPath(temp_sort+offset, temp_sort_keyword, ',');
            temp_sort_keyword_len = strlen((const char *)temp_sort_keyword);
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" temp_sort_keyword[%s] ",temp_sort_keyword));

            if(((temp_sort_keyword_len == REF_LIB_REQ_TITLE_LEN) || (temp_sort_keyword_len == REF_LIB_REQ_SORT_TITLE_LEN))
                 && ((ERR_IS_OK(strcmp_s(REF_LIB_REQ_TITLE, REF_LIB_REQ_TITLE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))
                     || (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_PLUS_TITLE, REF_LIB_REQ_SORT_TITLE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_TITLE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_ASC;
            }
            else if((temp_sort_keyword_len == REF_LIB_REQ_SORT_TITLE_LEN)
                 && (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_MINUS_TITLE, REF_LIB_REQ_SORT_TITLE_LEN,
                            (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status)))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_TITLE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_DESC;
            }
            else if(((temp_sort_keyword_len == REF_LIB_REQ_DATE_LEN ) || (temp_sort_keyword_len == REF_LIB_REQ_SORT_DATE_LEN ))
                 && ((ERR_IS_OK(strcmp_s(REF_LIB_REQ_DATE, REF_LIB_REQ_DATE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))
                  || (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_PLUS_DATE, REF_LIB_REQ_SORT_DATE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_DATE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_ASC;
            }
            else if((temp_sort_keyword_len == REF_LIB_REQ_SORT_DATE_LEN)
                 && (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_MINUS_DATE, REF_LIB_REQ_SORT_DATE_LEN,
                              (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status)))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_DATE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_DESC;
            }
            else if(((temp_sort_keyword_len == REF_LIB_REQ_TYPE_LEN) || (temp_sort_keyword_len == REF_LIB_REQ_SORT_TYPE_LEN))
                 && ((ERR_IS_OK(strcmp_s(REF_LIB_REQ_TYPE, REF_LIB_REQ_TYPE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))
                  || (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_PLUS_TYPE, REF_LIB_REQ_SORT_TYPE_LEN,
                               (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status))))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_TYPE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_ASC;
            }
            else if((temp_sort_keyword_len == REF_LIB_REQ_SORT_TYPE_LEN)
                 && (ERR_IS_OK(strcmp_s(REF_LIB_REQ_SORT_MINUS_TYPE, REF_LIB_REQ_SORT_TYPE_LEN,
                              (const char *) temp_sort_keyword, &safec_ret_status)) && (!safec_ret_status)))
            {
                sort_order[sort_index].sort_item = REF_LIB_SORT_BY_TYPE;
                sort_order[sort_index].sort_dir = REF_LIB_SORT_DIR_DESC;
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_FATAL(g_dp_diag_segment_id,("Invalid SORT param-%s ", temp_sort_keyword));
                sprintf((char *)error_msg, " Invalid SORT Param - %s ", temp_sort_keyword);
                break;
            }
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" -  sort_index [%d] sort_item[%d] sort_dir[%d]",sort_index,sort_order[sort_index].sort_item,sort_order[sort_index].sort_dir));
            sort_index++;
        }
    }

    if (NULL != temp_sort)
    {
        DPA_JSON_Free(temp_sort);
        temp_sort = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRequestCollapseFilterValue()
* Description   : Check the param value of collapse
* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestCollapseFilterValue(const UBYTE *in_filter_val,
                USHORT in_filter_val_len, BOOLEAN *value)
{
    UBYTE filter_value[DPA_TEMP_STRING_LENGTH_8B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG saf_ret_val = 0;

    DIAG_DECLARE_FUNCTION(("GetRequestCollapseFilterValue"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (ERR_IS_NOTOK(strncpy_s((char*)filter_value, DPA_TEMP_STRING_LENGTH_8B,
                (const char*)in_filter_val, in_filter_val_len)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (ERR_IS_OK(strcmp_s("true", DPA_TEMP_STRING_LENGTH_8B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = TRUE;
    }
    else if (ERR_IS_OK(strcmp_s("false", DPA_TEMP_STRING_LENGTH_8B,
                            (const char *)filter_value, (int *)&saf_ret_val)) && (!saf_ret_val))
    {
        *value = FALSE;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRequestFilterEmbedLinks()
* Description   : Check the query & set appropraite bits for embedding links.
* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestFilterEmbedLinks( const UBYTE *param_value,
                                            USHORT param_value_len,
                                            DPA_REF_LIB_EMBED *ref_lib_embed_links,
                                            UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int safec_ret_status = EOK;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_256B;
    int param_token_len = 0;
    UBYTE temp_embed[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE* param_token_value = NULL;
    char* subStr_ptr2 = NULL;
    int event_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_EVENT_BOOKING, DPA_TEMP_STRING_LENGTH_64B);
    int season_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING, DPA_TEMP_STRING_LENGTH_64B);
    int show_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_SHOW_BOOKING, DPA_TEMP_STRING_LENGTH_64B);
    int transcode_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_TRANSCODE_BOOKING, DPA_TEMP_STRING_LENGTH_64B);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    int transcode_season_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_TRANSCODE_SEASON_BOOKING, DPA_TEMP_STRING_LENGTH_64B);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    int reminder_booking_len = strnlen_s(JSON_REF_LIB_EMBED_LINK_REMINDER_BOOKING,DPA_TEMP_STRING_LENGTH_64B);

    DIAG_DECLARE_FUNCTION(("GetRequestFilterEmbedLinks"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    *ref_lib_embed_links = DPA_REF_LIB_EMBED_UNDEF;
    strncpy_s((char*)temp_embed, DPA_TEMP_STRING_LENGTH_256B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) temp_embed, (rsize_t *)&slen, (const char*)",",&subStr_ptr2);

    while (param_token_value != NULL && slen)
    {
        param_token_len = strnlen_s((const char *)param_token_value, DPA_TEMP_STRING_LENGTH_64B);
        if(param_token_len == event_booking_len &&
           ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len, (const char*) JSON_REF_LIB_EMBED_LINK_EVENT_BOOKING,
                                event_booking_len, &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_EVENT_BOOKING);
        }
        else if(param_token_len == season_booking_len &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len, (const char*) JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING,
                                season_booking_len, &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_SEASON_BOOKING);
        }
        else if(param_token_len == show_booking_len &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len, (const char*) JSON_REF_LIB_EMBED_LINK_SHOW_BOOKING,
                                show_booking_len, &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_SHOW_BOOKING);
        }
        else if(param_token_len == transcode_booking_len &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len, (const char*) JSON_REF_LIB_EMBED_LINK_TRANSCODE_BOOKING,
                                transcode_booking_len, &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_TRANSCODE_BOOKING);
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if(param_token_len == transcode_season_booking_len &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len, (const char*) JSON_REF_LIB_EMBED_LINK_TRANSCODE_SEASON_BOOKING,
                                transcode_season_booking_len, &safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_TRANSCODE_SEASON_BOOKING);
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        else if(param_token_len == reminder_booking_len &&
                ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_len,
                    (const char*) JSON_REF_LIB_EMBED_LINK_REMINDER_BOOKING,
                    reminder_booking_len, &safec_ret_status)) &&
                (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*ref_lib_embed_links, DPA_REF_LIB_EMBED_REMINDER_BOOKING);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Embed Params for REF LIB Query ");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&subStr_ptr2);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name    : GetRequestSeriesID
* Description      : This API will parse the param and fills the seriesID in the array
* Returns          : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestSeriesID( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        USHORT *series_id_count,
                                        USHORT *series_ids,
                                        UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_64B;
    char* p2str = NULL;
    UBYTE *error_code = NULL;
    int base = 0;
    USHORT season_id = 0;

    DIAG_DECLARE_FUNCTION(("GetRequestSeriesID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_64B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, (rsize_t *)&slen, (const char*)",",&p2str);

    *series_id_count = 0;

    while ((param_token_value != NULL) && (*series_id_count < REF_LIB_MAX_NUM_OF_SERIES_IDS))
    {
        param_token_length = strnlen_s((const char *)param_token_value, DPA_TEMP_STRING_LENGTH_64B);
        if(param_token_length)
        {
            season_id = (USHORT)strtol((const char *)param_token_value, (char**)&error_code, base);
            if(*error_code != '\0')
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                sprintf((char *)error_msg, "Invalid Params : SeriesID is not an Integer");
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
                break;
            }
            series_ids[*series_id_count] = season_id;
            (*series_id_count)++;
            status = DP_API_STATUS_OK; /* Atleast one valid season id should be there */
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf((char *)error_msg, "Invalid Params : SeriesID");
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s", error_msg));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
* Function Name    : GetRequestQSearchString
* Description      : This API will parse the param and fills the qsearch in the array
* Returns          : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetRequestQSearchString( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        UBYTE *qsearch_str)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    UBYTE unescape_query[DPA_TEMP_STRING_LENGTH_256B]={0};
    UBYTE *escape_query = NULL;

    DIAG_DECLARE_FUNCTION(("GetRequestQSearchString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (param_value && param_value_len && (param_value_len < DPA_TEMP_STRING_LENGTH_256B))
    {
        if (EOK != strncpy_s((char*)unescape_query, DPA_TEMP_STRING_LENGTH_256B,
                    (const char*)param_value, param_value_len))
        {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("UnescapeString copy error"));
        }
        else
        {
            if((escape_query = (UBYTE *)VWSS_UTIL_UnescapeString(unescape_query, &param_value_len)) == NULL)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("UnescapeString Failed"));
            }
            else
            {
                if (EOK != strncpy_s((char*)qsearch_str, DPA_TEMP_STRING_LENGTH_256B,
                    (const char*)escape_query, param_value_len))
                {
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("String copy error"));
                }
                else
                {
                    status = DP_API_STATUS_OK;
                }
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Params : q"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
* Function Name : AddTranscodeStateToQuery()
* Description   : If transcode state filter was present in the query,
*                     add it to the SQL statement.
* Returns       : Length of the query.
*****************************************************************************/
static USHORT AddTranscodeStateToQuery(DPA_REF_LIB_STATE ref_lib_state, UBYTE *sql_stmt)
{
    USHORT query_cnt = 0;
    USHORT transcode_state = 0;
    BOOLEAN first_entry = false;

    DIAG_DECLARE_FUNCTION(("AddTranscodeStateToQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " ( ");

    for (transcode_state=0; transcode_state < DPA_REF_LIB_STATE_LASTVALUE; ++transcode_state)
    {
        if (REF_DPA_CHECK_BIT(ref_lib_state, transcode_state))
        {
            if(first_entry)
            {
                query_cnt += sprintf((char *)(sql_stmt+query_cnt), " OR ");
            }
            else
            {
                first_entry = true;
            }

            switch(transcode_state)
            {
                case DPA_REF_LIB_STATE_NOT_STARTED:
                {
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt),"( %s = %d )",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_BOOKED);
                }
                break;

                case DPA_REF_LIB_STATE_IN_PROGRESS:
                {
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), "( %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_STARTING);
                   query_cnt += sprintf((char *)(sql_stmt+query_cnt), " OR ");

                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_IN_PROGRESS);
                   query_cnt += sprintf((char *)(sql_stmt+query_cnt), " OR ");

                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " %s = %d )",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_ENDING);
                }
                break;

                case DPA_REF_LIB_STATE_ENDED:
                {
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), "( %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_ENDED);
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " AND ");
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " %s = 0 )",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
                }
                break;

                case DPA_REF_LIB_STATE_SUSPENDED:
                {
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), "( %s = %d ) ",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), DBP_BOOKING_STATUS_SUSPENDED);
                }
                break;

                case DPA_REF_LIB_STATE_FAILED:
                {
                    query_cnt += sprintf((char *)(sql_stmt+query_cnt), "( %s != 0 ) ",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid transcode state for REF LIB Query "));
                }
                break;
            }
        }
    }

    query_cnt += sprintf((char *)(sql_stmt+query_cnt), " )");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_cnt;
}

static SYSTEM_STATUS BindTranscodeFiltersToPreparedQuery(
    REF_LIB_JSON_RESPONSE_CB *resp_cbk, sqlite3_stmt *prepared_stmt)
{
    DPA_REF_LIB_BOOKING_FILTERS *trans_filters = NULL;
    SQLITE3_STATUS sql_status = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("BindTranscodeFiltersToPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    trans_filters = &resp_cbk->ref_lib_req_params->transcode_filters;

    /* Transcode State */
    if(trans_filters->book_state && (!SYSTEM_STATUS_IS_OK(status =
        BindBookingStatesToPreparedQuery(prepared_stmt, trans_filters->book_state,
            DPA_REF_TRANSCODE_QUERY_INDEX_TS_FAILED,
            DPA_REF_TRANSCODE_QUERY_INDEX_TS_1))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Bind Error in Transcode BindBookingStatesToPreparedQuery [%x] ",status));
    }
    /* Transcode Content State */
    else if(trans_filters->content_state && (!SYSTEM_STATUS_IS_OK(status =
        BindContentStatesToPreparedQuery(prepared_stmt, trans_filters->content_state,
            DPA_REF_TRANSCODE_QUERY_INDEX_CS_1))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Bind Error in Transcode BindContentStatesToPreparedQuery [%x] ",status));
    }

    /* Bind Source Program Id */
    else if(resp_cbk->prgId && (SQLITE_OK != (sql_status = sqlite3_bind_int(
        prepared_stmt, DPA_REF_TRANSCODE_QUERY_INDEX_SRC_PRGID, resp_cbk->prgId))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_TRANSCODE_QUERY_INDEX_SRC_PRGID : %x ",sql_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

/************* Global function definitions **********************************/

SYSTEM_STATUS DPA_JSON_GetRefPlannerList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE *sql_stmt = NULL;
    REF_LIB_REQUEST_PARAMS ref_lib_req_params = {{0}};
    UBYTE error_msg[DPA_TEMP_STRING_LENGTH_256B] = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetRefPlannerList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!DPA_JSON_REF_IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_IsValidRequest failed"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if(!SYSTEM_STATUS_IS_OK((status =
                DPA_JSON_REF_InitJSONResponse(&json_resp, request_params))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_InitJSONResp failed with with 0x%08X",
                        status));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(status = GetParamsFromPath(request_params,
                                                        &ref_lib_req_params,
                                                        error_msg)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id, ("GetParamsFromPath failed !!"));
        }
        else if((sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)) == NULL)
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("DPA_JSON_Malloc failed !! size[%d]", MAX_QUERY_SIZE));
            sprintf((char*)error_msg, "Internal server error");
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            memset_s((void *)sql_stmt, MAX_QUERY_SIZE, 0, MAX_QUERY_SIZE);
            /* Get and execute the total items query */
            ref_lib_req_params.query_locator_info.is_total_items_query = TRUE;
            status = ParseAndExecuteQuery(request_params->query,
                                            request_params->query_length,
                                            sql_stmt,
                                            &ref_lib_req_params,
                                            &json_resp,
                                            error_msg);
            ref_lib_req_params.query_locator_info.is_total_items_query = FALSE;
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_FATAL(g_dp_diag_segment_id, ("Get total items query failed !!"));
            }
            else
            {
                /* Get the execute the actual query */
                memset_s((void *)sql_stmt, MAX_QUERY_SIZE, 0, MAX_QUERY_SIZE);
                status = ParseAndExecuteQuery(request_params->query,
                                                request_params->query_length,
                                                sql_stmt,
                                                &ref_lib_req_params,
                                                &json_resp,
                                                error_msg);
            }
        }

    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp,status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("REF LIB JSON RESPONSE:\n %s",
                json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_TermJSONResponse(&json_resp, sql_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_TermJSONResponse failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
* Function Name : DPA_JSON_AddFilterTranscodeStateToQuery()
* Description   : If transcode_filters was present in the query,
*                     add it to the SQL statement.
* Returns       : Length of the query.
*****************************************************************************/
USHORT DPA_JSON_AddFilterTranscodeStateToQuery(DPA_REF_LIB_BOOKING_FILTERS *transcode_filters,
                                        UBYTE *sql_stmt)
{
    USHORT query_cnt = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_AddFilterTranscodeStateToQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Add transcode state to query */
    if((transcode_filters != NULL)
            && (sql_stmt != NULL)
            && (transcode_filters->book_state > DPA_REF_LIB_STATE_UNDEF))
    {
        query_cnt += AddTranscodeStateToQuery(transcode_filters->book_state, (sql_stmt+query_cnt));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_cnt;
}

SYSTEM_STATUS DPA_JSON_REF_GetTranscodePreparedQuerySelectFields
                        (UBYTE **transcode_select_buff)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_GetTranscodePreparedQuerySelectFields");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(transcode_select_buff)
    {
        if (NULL == (*transcode_select_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during Transcode Prepare Static Query "));
        }
        else
        {
             /* WARNING : This select field index should be in sync
             with JSON_REF_TRANSCODE_FIELD_INDEX enum */

            /* TrnsId to form transcodeId */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                "%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID));
            /* Transcode error*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
            /* TrStat to form transcodeState */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE));
            /* TrProf to form transcodeProfile */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_PROFILE));
            /* CPSt to form partialContent */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PARTIAL_CONTENT));
            /* QuePos to form queuePosition */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_QUEUE_POSITION));
            /* PrSzKB to form sizeOnDisk */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SIZE_ON_DISK));
            /* Trpntg to form transformPercentage */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSFORM_PERCENTAGE));
            /* DlUri to form downloadUri */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_DOWNLOAD_URI));
            /* RelDur to form duration */
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_MSP_DURATION_REAL));
            /*AudLan to form Audiolanguage*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_AUDIO_LANGUAGE));
            /*SubLan to form Subtitlelanguage*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SUBTITLE_LANGUAGE));
            /*TrSgId to form TranscodeSignupId*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID));
            /*TrSrId to form TranscodeSeriesId*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SERIES_ID));
            /*IsLink to form IsSeriesTranscodeLinked*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE));
            /*PrgId to form SourceProgramId*/
            query_count += sprintf((char *)(*transcode_select_buff + query_count),
                ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PROGRAMID));

            status = DP_API_STATUS_OK;
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Transcode prepared query \
                select fields [%s] query_count[%d]", *transcode_select_buff, query_count));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_ProcessTranscodeReqWithPreparedQuery(
                                        REF_LIB_JSON_RESPONSE_CB *resp_cbk)
{
    sqlite3_stmt *prepared_stmt = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ProcessTranscodeReqWithPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!resp_cbk || !resp_cbk->ref_lib_req_params || !resp_cbk->json_response)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_ProcessTranscodeReqWithPreparedQuery Input Params"));
        return status;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for Transcode DATA \n"));
    prepared_stmt =
        resp_cbk->ref_lib_req_params->ref_prep_stmt_handle[resp_cbk->ref_lib_req_params->ref_db_handle_index].
            ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_TRANSCODE_ITEMS_DATA];

    if(!SYSTEM_STATUS_IS_OK(status =
        BindTranscodeFiltersToPreparedQuery(resp_cbk, prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind failed for transcode prepared query"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_ExecuteTranscodePreparedQuery(resp_cbk, prepared_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for transcode prepared query"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
SYSTEM_STATUS DPA_JSON_REF_GetTranscodeSignupPreparedQuerySelectFields
                        (UBYTE **transcode_signup_select_buff)
{
    USHORT query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_GetTranscodeSignupPreparedQuerySelectFields");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(transcode_signup_select_buff)
    {
        if (NULL == (*transcode_signup_select_buff = DPA_JSON_Malloc(REF_MAX_PREP_QUERY_LEN)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during Transcode Prepare Static Query "));
        }
        else
        {
            /* TrnSId to form transcodeId */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                "%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_TRANS_ID));
            /* AutoID to form id */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SRC_ID));
            /* TSrsId to form transcodeSeriesId */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SERIES_ID));
            /* ShNme to form title */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_SIGNUP,
                PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_SHORT_NAME));
            /* TrProf to form transcodeProfile */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES));
            /* AudLan to form audioLanguage */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE));
            /* SubLan to form SubtitleLanguage */
            query_count += sprintf((char *)(*transcode_signup_select_buff + query_count),
                ",%s.%s", TABLE_TRANS_SIGNUP,
                PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE));

            status = DP_API_STATUS_OK;
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Transcode SignUp prepared query \
                select fields [%s] query_count[%d]", *transcode_signup_select_buff, query_count));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

#endif

SYSTEM_STATUS DPA_JSON_REF_Get_PlannerPreparedQuerySelectFields(UBYTE *planner_select_fields)
{
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_GetPVRPreparedQuerySelectFields");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!planner_select_fields)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Invalid params/null params"));
        return DP_API_STATUS_NOT_OK;
    }

    /* WARNING : This select field index should be in sync
    with DPA_REF_PLANNER_SELECT_FIELD_INDEX enum */

    /* OBJECT Type to distinguish between INSTANCE and CONTENT */
    query_count += sprintf((char*)(planner_select_fields + query_count), "\"%d\" as OBJECT_TYPE ",
        JSON_REF_INSTANCE_OBJ_FROM_PLANNER);
    /* PrgId to form uri */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));
    /* Title to form title */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s as sort_by_title ",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
    /* ESTime to form Event start time */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s as sort_by_date",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
    /* BType for booking type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s as sort_by_type ",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));
    /* CntId to form scheduleInstance */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENTID));
    /* strategy remind flag to form type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
    /* PDL download event to form type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));
    /* strategy record flag to form type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));
    /* LPPos to form last played position */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_POSITION));
    /* Dur to form duration */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));
     /* Recorded duration */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_DURATION));
    /* SgnHdl to identify season */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SIGNUP_HDL_ID));
    /* IsLinked to form isLinked */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_FLAGS_IS_LINKED));
    /* ExpTme to form assetExpiration */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s.%s",
        (const char *)PLANNER_TABLE_NAME,
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
    /* YoR to form production year */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_YEAROFRELEASE));
    /* StrRat for star rating */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STAR_RATING));
    /* AudLng for audio languages */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_AUDIO_LANGUAGE));
    /* AudTyp for audio type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_AUDIO_TYPE));
    /* EvRsTp for video format */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE));
    /* SubLng for subtitle language */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SUBTITLE_LANGUAGE));
    /* Credit for credits (actor/director etc) */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CREDIT));
    /* Synps for short synopsis */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SYNOPSIS));
    /* ExtInf for long synopsis */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXTENDED_INFO));
    /* ParRat for parental rating */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PARENTAL_RATING));
    /* SsnNum for season number */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SEASON_NUMBER));
    /* EpiNum for episode number */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EPISODE_NUMBER));
    /* SGenre for  sub genres */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SUBGENRE));
    /* Genre for genres */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_GENRE));
    /* Cathup for catchup availability */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CATCHUP_AVAILABILITY));
    /* IsOPPV for OPPV availability */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV));
    /* IsIPPV for IPPV availability */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV));
    /* IsStrm for streamability */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_STREAMABLE));
    /* IsSidld for sideloadability */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SIDELOADABLE));
    /* CntFlg for content flag */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_FLAG));
    /* ManRec for manual recording */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s.%s",
        (const char *)PLANNER_TABLE_NAME,
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_MANUAL_RECORD));
    /* EvtRef for content identifier */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF));
    /* InsId to form scheduleInstance, */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID));

    /* EvtMed to form scheduleInstance, */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_MEDIA));

    /*TODO: Currently EMD_PLANNER_PROP_DEFAULT_TITLE_NAME property is not read, if required can be added */

    /* Fields for the channel schema addition */
    /* ChName for channel name */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CHANNEL_NAME));
    /* ChNum for LCN */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CHANNEL_NUMBER));
    /* SrvTy for channel type */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERVICE_TYPE));

    /* 'Viewed' for checking whether event is viewed or not */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_VIEWED));
    /* 'IsKeep' for checking whether event is locked or not */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_KEEP_FLAG));
    /* SrsId for Season ID */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

    /* RcBoSt for record booking status */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));
    /* DdBoSt for download booking status */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS));
    /* CPSt for content status */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));
    /* Failed to form BookingState as FAILED */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
    /* RecRsn for record failure reason */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_REASON));
    /* BSTime for booking start time */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));
    /*get EMD_PLANNER_PROP_IS_REMINDER_SHOWN  for reminderState */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_REMINDER_SHOWN));
    /*for linear episode number*/
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LINEAR_EPISODE_NUMBER));
    /* For Long Synopsis */
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LONG_SYNOPSIS));
    /*for actor name*/
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_ACTORS));
    /*for director name*/
    query_count += sprintf((char*)(planner_select_fields + query_count), ",%s",
         (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DIRECTORS));

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Planner prepared query \
    select fields [%s] query_count[%d]", planner_select_fields, query_count));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;

}

SYSTEM_STATUS DPA_JSON_REF_GetPVRPreparedQuerySelectFields
                        (UBYTE *planner_select_fields, UBYTE *signup_select_fields)
{
    USHORT query_count = 0;
    USHORT query_index = 0;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_GetPVRPreparedQuerySelectFields");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!planner_select_fields) || (!signup_select_fields))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Invalid params/null params"));
        return DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Get_PlannerPreparedQuerySelectFields(planner_select_fields)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" Failed DPA_JSON_REF_Get_PlannerPreparedQuerySelectFields"));
        return DP_API_STATUS_NOT_OK;
    }

    /* WARNING : This select field index should be in sync
    with DPA_REF_SIGNUP_SELECT_FIELD_INDEX enum */
#ifdef PPVR_SERIES_SUPPORTED

    /* OBJECT Type to distinguish between INSTANCE and CONTENT */
    query_count += sprintf((char*)(signup_select_fields + query_count), "\"%d\" as OBJECT_TYPE ",
       JSON_REF_CONTENT_OBJ_FROM_SIGNUP);
    /* AutoID to form sign up id */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s",
        ( const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_AUTO_ID));
    /* ShNme to form title */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s as sort_by_title ",
        (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_SHORT_NAME));
    /* EPSTme to form episode start time */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s as sort_by_date",
        (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_EPISODE_START_TIME));
    /* Type to form content type */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s as sort_by_type ",
        ( const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_TYPE));
    /* CRID to form sign up id */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s",
        ( const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_CRID));
    /* BookTm to form booking time */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s",
        (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_BOOKING_TIME));
    /* ExpTme to form expiry time */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s.%s",
        (const char *)SIGNUP_TABLE_NAME,
        (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_EXPIRE_TIME));
    /* Media to form media object */
    query_count += sprintf((char*)(signup_select_fields + query_count), ",%s",
        (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_MEDIA));

    /* NOTE : Add new signup select fields above this line */

    /* No of select fields in planner and signup should be equal, so adding NULL to maintain sync
    between DPA_REF_SIGNUP_SELECT_FIELD_INDEX_LAST & DPA_REF_PLANNER_SELECT_FIELD_INDEX_LAST*/
    for(query_index = DPA_REF_SIGNUP_SELECT_FIELD_INDEX_NULL;
        query_index < DPA_REF_SIGNUP_SELECT_FIELD_INDEX_LAST; query_index++)
    {
        query_count += sprintf((char*)(signup_select_fields + query_count), "%s", ",NULL");
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("SignUp prepared query select fields \
        [%s] query_count[%d]", signup_select_fields, query_count));
#endif /* #ifdef PPVR_SERIES_SUPPORTED */

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_HandleSearchStringSpecialCharacters(UBYTE* input_string,
                                        UBYTE* output_string, USHORT output_string_max_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT        in_search_index = 0,out_search_index=0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_HandleSearchStringSpecialCharacters"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*please note that DIAG_LOG is not printing '%' charecter in the output log*/
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("input [%s] max out length [%d]",input_string,output_string_max_len));
    do
    {
        /*input and output pointers should not be same.*/
        if(input_string == output_string)
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid parameter"));
            break;
        }

        for(in_search_index = 0,out_search_index = 0; input_string[in_search_index] != '\0' && out_search_index < output_string_max_len;
                                                      in_search_index++,out_search_index++)
        {
            if((input_string[in_search_index] == '_') || (input_string[in_search_index] == '%'))
            {
                output_string[out_search_index++] = '\\';

                /*check output string boundry*/
                if(out_search_index >= output_string_max_len-1)
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    output_string[0] = '\0';
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("insufficient out buffer size. out_search_index [%d]",out_search_index));
                    break;
                }
            }
            output_string[out_search_index] = input_string[in_search_index];
        }
        if(out_search_index < output_string_max_len)
        {
            output_string[out_search_index] = '\0';
            /*please note that DIAG_LOG is not printing '%' charecter in the output log*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("output_string [%s]",output_string));
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            output_string[0] = '\0';
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("boundry error : out_search_index [%d]",out_search_index));
        }
    }while(FALSE);

    return status;
}

/******************************************************************************/
/* Definitions of static functions added for prepared query */

static SYSTEM_STATUS HandlePreparedQueryForPlannerAndSignUpItems(
                                    VWS_JSON_Context_t *json_resp,
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    sqlite3_stmt *prepared_stmt = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("HandlePreparedQueryForPlannerAndSignUpItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

	/* set invalid index */
	ref_lib_req_params->ref_db_handle_index = REF_INVALID_HANDLE;

    if(ref_lib_req_params->query_locator_info.is_total_items_query)
    {
        /* Setting default values for Planner Query */
        ref_lib_req_params->prepare_pvr_signup_info.is_planner_query = FALSE;
        ref_lib_req_params->prepare_pvr_signup_info.is_signup_query = FALSE;

        status = PreOperationsBeforeBindingQueryItems(ref_lib_req_params);
    }

    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_lib_req_params->ref_prep_stmt_handle,
                                    &ref_lib_req_params->ref_db_handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            ref_lib_req_params->ref_db_handle_index));
    }
    else if (REF_IS_HANDLE_NOT_VALID(ref_lib_req_params->ref_db_handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        if(ref_lib_req_params->query_locator_info.is_total_items_query)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for total count \n"));
            prepared_stmt =
                ref_lib_req_params->ref_prep_stmt_handle[ref_lib_req_params->ref_db_handle_index].
                    ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_SIGNUP_ITEMS_COUNT];
        }
        else
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for DATA \n"));
            prepared_stmt =
                ref_lib_req_params->ref_prep_stmt_handle[ref_lib_req_params->ref_db_handle_index].
                    ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_SIGNUP_ITEMS_DATA];
        }
        status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK(status =
            BindPreparedQueryBasedOnFilterItems(ref_lib_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Opearation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery(ref_lib_req_params, prepared_stmt, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
    }

    if (!REF_IS_HANDLE_NOT_VALID(ref_lib_req_params->ref_db_handle_index) && 
		(DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(REF_PVR_SIGNUP_DB_HANDLE, ref_lib_req_params->ref_db_handle_index)))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS PreOperationsBeforeBindingQueryItems(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("PreOperationsBeforeBindingQueryItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Verify if its only Signup Query */
    if(ref_lib_req_params->ref_lib_booking_type ==
                REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_BOOKING_TYPE_SEASON))
    {
        ref_lib_req_params->prepare_pvr_signup_info.is_signup_query = TRUE;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("As booking type is SEASON, only seasons are expected "));
    }

    /* Verify if its only Planner Query */
    if((!ref_lib_req_params->collapse) &&
        (!(REF_DPA_CHECK_BIT( ref_lib_req_params->ref_lib_booking_type,
                DPA_REF_LIB_BOOKING_TYPE_SEASON))))
    {
        ref_lib_req_params->prepare_pvr_signup_info.is_planner_query = TRUE;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("No collapse and Noseason, only planner events are expected "));
    }

    if ((ref_lib_req_params->ref_lib_booking_type == DPA_REF_LIB_BOOKING_TYPE_UNDEF)
            && (ref_lib_req_params->series_id_count))
    {
        ref_lib_req_params->ref_lib_booking_type = DPA_REF_LIB_BOOKING_TYPE_EVENT;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Episodes of series ids are expected.. count[%d]",
                    ref_lib_req_params->series_id_count));
    }
    else if (ref_lib_req_params->collapse &&
             (ref_lib_req_params->series_filter == DPA_REF_LIB_SRS_FILTER_TYPE_ONLYSERIES))
    {
        ref_lib_req_params->prepare_pvr_signup_info.is_planner_query = TRUE;
        SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("series objects are expected from planner db"));
    }
    else if (ref_lib_req_params->ref_lib_booking_type == DPA_REF_LIB_BOOKING_TYPE_UNDEF && ref_lib_req_params->reminder_state == DPA_REF_LIB_REMINDER_STATE_UNDEF)
    {
        SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT);
        SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_MANUAL);
        SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_VOD);
        SET_BIT_FOR_REF_DPA(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_REMOTE);
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Bydefault: EVENT, MANUAL & VOD planner data is expected "));
    }
    else
    {
        /* nothing to do*/
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindPreparedQueryBasedOnFilterItems(
                                            REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                            sqlite3_stmt *sql_prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_OK;

    DIAG_DECLARE_FUNCTION(("BindPreparedQueryBasedOnFilterItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if (!sql_prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Only SignUp Data */
        if (ref_lib_req_params->prepare_pvr_signup_info.is_signup_query)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("As signup data is expected, Nullify Planner query "));
            if (SQLITE_OK != (sql_status = sqlite3_bind_int
                (sql_prepared_stmt, DPA_REF_PLANNER_QUERY_INDEX_PRGID, 0)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_PRGID: %x ",status));
                break;
            }
        }

        /* Only Planner Data */
        if (ref_lib_req_params->prepare_pvr_signup_info.is_planner_query)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("As planner data is expected, Nullify Signup query "));
            if (SQLITE_OK != (sql_status = sqlite3_bind_int
                (sql_prepared_stmt, DPA_REF_SIGNUP_QUERY_INDEX_AUTOID, 0)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_SIGNUP_QUERY_INDEX_AUTOID : %x ",status));
                break;
            }
        }

        /* Booking Type along with recording state and content state */
        if(ref_lib_req_params->ref_lib_booking_type)
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                BindBookingFiltersToPreparedQuery(sql_prepared_stmt, ref_lib_req_params)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Bind Error in BindBookingFiltersToPreparedQuery : %x ",status));
                break;
            }
        }
        /* Binding ReminderState */
        if (ref_lib_req_params->reminder_state > DPA_REF_LIB_REMINDER_STATE_UNDEF)
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                BindReminderBookingEvent(sql_prepared_stmt, &ref_lib_req_params->reminder_state)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Bind Error in BindReminderBookingEvent : %x ",status));
                break;
            }
        }

#ifdef ENABLE_SYNC_AND_GO
        /* Check if transcode query has to be binded */
        if ((ref_lib_req_params->transcode_filters.book_state
            || ref_lib_req_params->transcode_filters.content_state)
            && (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_IS_TRANSCODE, 1))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_QUERY_INDEX_IS_TRANSCODE : %x ",status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Transcode State */
        if(ref_lib_req_params->transcode_filters.book_state
            && (!SYSTEM_STATUS_IS_OK(status = BindBookingStatesToPreparedQuery(
                sql_prepared_stmt, ref_lib_req_params->transcode_filters.book_state,
                DPA_REF_PLANNER_QUERY_INDEX_TRANS_FAILED,
                DPA_REF_PLANNER_QUERY_INDEX_TRANS_TS_1))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Bind Error in BindBookingStatesToPreparedQuery \
                    for Transcode : %x ",status));
            break;
        }

        /* Transcode Content State */
        if(ref_lib_req_params->transcode_filters.content_state
            && (!SYSTEM_STATUS_IS_OK(status = BindContentStatesToPreparedQuery(
                sql_prepared_stmt, ref_lib_req_params->transcode_filters.content_state,
                DPA_REF_PLANNER_QUERY_INDEX_TRANS_CS_1))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Bind Error in BindContentStatesToPreparedQuery \
                    for Transcode : %x ",status));
            break;
        }
#endif /* ENABLE_SYNC_AND_GO */

        /* SEASON ID */
        if (ref_lib_req_params->series_id_count)
        {
            /* for signup */
            if (REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,
                DPA_REF_LIB_BOOKING_TYPE_SEASON) || (ref_lib_req_params->collapse))
        {
            status = BindSeasonIdsToQueryForSeriesData(sql_prepared_stmt,
                ref_lib_req_params->series_id_count, (USHORT *)ref_lib_req_params->series_ids);
        }

            /* for planner */
            if (REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type,
                DPA_REF_LIB_BOOKING_TYPE_EVENT))
            {
                status = BindSeasonIdsToQueryForEpisodesData(sql_prepared_stmt,
                    ref_lib_req_params->series_id_count, (USHORT *)ref_lib_req_params->series_ids);
            }
        }

        /* IsViewed */
        if(ref_lib_req_params->viewed_status != REF_LIB_FILTER_ALL)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_VIEWED, ref_lib_req_params->viewed_status)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_PLANNER_QUERY_INDEX_VIEWED : %x ",status));
                break;
            }
        }

        /* Search item */
        if(strnlen_s((const char *)ref_lib_req_params->qsearch_str,
            DPA_TEMP_STRING_LENGTH_256B))
        {
            status = BindSearchItemToQueryForPlannerAndSignUp(sql_prepared_stmt,
                ref_lib_req_params->qsearch_str);
        }

        /* Collapse and series filter */
        if (ref_lib_req_params->collapse &&
            (ref_lib_req_params->series_filter == DPA_REF_LIB_SRS_FILTER_TYPE_ONLYSERIES))
        {
            /* this is to get only series objects */
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_COLLAPSE, 2)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_PLANNER_QUERY_INDEX_COLLAPSE for Collapse : %x ",status));
                break;
            }
        }
        else if(ref_lib_req_params->collapse)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_COLLAPSE, 1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_PLANNER_QUERY_INDEX_COLLAPSE for Collapse : %x ",status));
                break;
            }
        }

        /* Is_Keep */
        if(ref_lib_req_params->keep != REF_LIB_FILTER_KEEP_ALL)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_KEEP, ref_lib_req_params->keep)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_PLANNER_QUERY_INDEX_KEEP for Keep : %x ",status));
                break;
            }
        }

        if(!ref_lib_req_params->query_locator_info.is_total_items_query)
        {
            status = BindSortAndCountToPreparedQuery(
                        ref_lib_req_params, sql_prepared_stmt);
        }

    }while(FALSE);

    if(sql_status != SQLITE_OK)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("As all sql errors comes under \
            Internal Server Error : sql_status[%d] dp_status[%x] ",sql_status, status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSortAndCountToPreparedQuery(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    sqlite3_stmt *sql_prepared_stmt)
{
    UBYTE sort_bind_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    USHORT bind_value =0;
    USHORT sort_index=0;
    DIAG_DECLARE_FUNCTION(("BindSortAndCountToPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET,
        ref_lib_req_params->query_locator_info.effective_offset)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sql_status));
    }
    else if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_LIMIT,
        ref_lib_req_params->query_locator_info.effective_limit)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_LIMIT : %x ",sql_status));
    }
    else
    {
        for(sort_index=0; sort_index < REF_MAX_SORT_TYPE; sort_index++)
        {
            if(ref_lib_req_params->sort_order[sort_index].sort_dir)
            {
                if (ref_lib_req_params->sort_order[sort_index].sort_dir == REF_LIB_SORT_DIR_ASC)
                {
                    sort_bind_index = (DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_SORT_ASC + bind_value);
                }
                else if (ref_lib_req_params->sort_order[sort_index].sort_dir == REF_LIB_SORT_DIR_DESC)
                {
                    sort_bind_index = (DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_SORT_DESC + bind_value);
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("Bind sort : sort_bind_index[%d] sort_bind_value[%d] ",
                     sort_bind_index, ref_lib_req_params->sort_order[sort_index].sort_item));

                if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                    sort_bind_index, ref_lib_req_params->sort_order[sort_index].sort_item)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in Bind sort : status[%x] bind_index[%d] sort_bind_value[%d] ",
                        sql_status, sort_bind_index, ref_lib_req_params->sort_order[sort_index].sort_item));
                }
                /* incrementing the bind index value for binding second sort either
                DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_SORT_ASC_1 or DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_SORT_DESC_1*/
                bind_value = bind_value + 2;
            }
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSearchItemToQueryForPlannerAndSignUp(
                                            sqlite3_stmt *sql_prepared_stmt,
                                            UBYTE* search_string)
{
    UBYTE bind_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    UBYTE dvb_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE spl_chars_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    DIAG_DECLARE_FUNCTION(("BindSearchItemToQueryForPlannerAndSignUp"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    if(DP_API_STATUS_OK != (status = DPA_JSON_REF_HandleSearchStringSpecialCharacters(search_string,
                                        spl_chars_search_string, DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid parameter"));
    }
    /* Get box language */
    else if(OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("unable to get system settings"));
    }
    else if(!nvram_data.box_language.lang[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("box language not set"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(&nvram_data.box_language,
                                                                           spl_chars_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B,
                                                                           dvb_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_UTIL_ConvertStringEncoding failed [0x%x] \n",status));
    }
    else if((sprintf((char *)bind_search_string, "%%%s%%", dvb_search_string)) < 0)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the search string"));
    }

    else if(SQLITE_OK != (sql_status = sqlite3_bind_text(sql_prepared_stmt,
        DPA_REF_PLANNER_QUERY_INDEX_TITLE, (const char *)bind_search_string,
        strnlen_s((const char *)bind_search_string, DPA_TEMP_STRING_LENGTH_256B), SQLITE_TRANSIENT)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_TITLE[%x] ",sql_status));
    }
    else if(SQLITE_OK != (sql_status = sqlite3_bind_text(sql_prepared_stmt,
        DPA_REF_SIGNUP_QUERY_INDEX_TITLE, (const char *)bind_search_string,
        strnlen_s((const char *)bind_search_string, DPA_TEMP_STRING_LENGTH_256B), SQLITE_TRANSIENT)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_SIGNUP_QUERY_INDEX_TITLE[%x] ",sql_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSeasonIdsToQueryForSeriesData(
                                                sqlite3_stmt *sql_prepared_stmt,
                                                USHORT series_id_count,
                                                USHORT *series_ids)
{
    UBYTE signup_crid[DPA_TEMP_STRING_LENGTH_256B] = {0};
    USHORT id_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("BindSeasonIdsToQueryForSeriesData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("As Series data is expected from SignUp, bind series type in query "));

    if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_SIGNUP_QUERY_INDEX_TYPE_1, (DBP_BOOKING_TYPE_RECURRING|DBP_BOOKING_TYPE_SERIES))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_SIGNUP_QUERY_INDEX_TYPE_1 : %x ",sql_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (series_id_count)
    {
        for(id_index=0; id_index < series_id_count; id_index++)
        {
            memset_s((void *)signup_crid, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);

            if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_CreateCridFromGroupId(signup_crid,
                (ULONG)series_ids[id_index], XTV_COLLECTION_TYPE_SERIES)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_JSON_REF_CreateCridFromGroupId : %x ",status));
                break;
            }
            else if(SQLITE_OK != (sql_status = sqlite3_bind_text(sql_prepared_stmt,
                DPA_REF_SIGNUP_QUERY_INDEX_CRID_1 + id_index, (const char *)signup_crid,
                 strnlen_s((const char *)signup_crid, DPA_TEMP_STRING_LENGTH_256B), SQLITE_TRANSIENT)))
             {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_SIGNUP_QUERY_INDEX_CRID_1[%x] index[%d]",
                    sql_status, id_index));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                status = DP_API_STATUS_OK;
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("Bind in DPA_JSON_REF_CreateCridFromGroupId : crid[%s] success",signup_crid));
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSeasonIdsToQueryForEpisodesData(
                                                sqlite3_stmt *sql_prepared_stmt,
                                                USHORT series_id_count,
                                                USHORT *series_ids)
{
    USHORT id_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("BindSeasonIdsToQueryForEpisodesData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("As series data from planner is expected, bind episodes type in query "));

    if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_PLANNER_QUERY_INDEX_EVENT, 1)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",sql_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(series_id_count)
    {
        for(id_index=0; id_index < series_id_count ; id_index++)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                DPA_REF_PLANNER_QUERY_INDEX_EVENT_SID_1 + id_index, series_ids[id_index])))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT_SID_1 : %x index[%d]",
                    sql_status, id_index));
                break;
            }
            else
            {
                status = DP_API_STATUS_OK;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindBookingFiltersToPreparedQuery
                                        (sqlite3_stmt *prepared_stmt,
                                        REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    DPA_REF_LIB_BOOKING_TYPE temp_booking_type = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("BindBookingFiltersToPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for (temp_booking_type = 0; temp_booking_type < DPA_REF_LIB_BOOKING_TYPE_LASTVALUE; ++temp_booking_type)
    {
        if (REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type, temp_booking_type))
        {
            switch (temp_booking_type)
            {
                case DPA_REF_LIB_BOOKING_TYPE_EVENT :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind DPA_REF_PLANNER_QUERY_INDEX_EVENT for BT=event"));
                    /* validating the reminderState - case 1: BT=event-get data along with reminders also.
                        case 2: BT = event, reminderstate - only reminders data*/
                    if (ref_lib_req_params->reminder_state == DPA_REF_LIB_REMINDER_STATE_UNDEF)
                    {
                        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                            DPA_REF_PLANNER_QUERY_INDEX_EVENT, 1)))
                        {
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                            break;
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.book_state)
                        {
                            status = BindBookingStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.book_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_FAILED,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_RS_1);
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.content_state)
                        {
                            status =  BindContentStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.content_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_CS_1);
                        }
                    }
                    if(SYSTEM_STATUS_IS_OK(status)
                        && !ref_lib_req_params->record_filters.book_state
                        && !ref_lib_req_params->record_filters.content_state)
                    {
                        status = BindReminderBookingEvent(prepared_stmt, &ref_lib_req_params->reminder_state);
                    }
                    break;
                case DPA_REF_LIB_BOOKING_TYPE_MANUAL :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind DPA_REF_PLANNER_QUERY_INDEX_EVENT for BT=manual"));
                    if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                        DPA_REF_PLANNER_QUERY_INDEX_MANUAL, 1)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("Error in DPA_REF_PLANNER_QUERY_INDEX_MANUAL : %x ",status));
                        break;
                    }
                    if(ref_lib_req_params->record_filters.book_state)
                    {
                        status = BindBookingStatesToPreparedQuery(prepared_stmt,
                            ref_lib_req_params->record_filters.book_state,
                            DPA_REF_PLANNER_QUERY_INDEX_MAN_FAILED,
                            DPA_REF_PLANNER_QUERY_INDEX_MAN_RS_1);
                    }
                    if(ref_lib_req_params->record_filters.content_state)
                    {
                        status = BindContentStatesToPreparedQuery(prepared_stmt,
                            ref_lib_req_params->record_filters.content_state,
                            DPA_REF_PLANNER_QUERY_INDEX_MAN_CS_1);
                    }
                    break;
                case DPA_REF_LIB_BOOKING_TYPE_VOD :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind DPA_REF_PLANNER_QUERY_INDEX_EVENT for BT=vod"));
                    if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                        DPA_REF_PLANNER_QUERY_INDEX_VOD, 1)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("Error in DPA_REF_LIB_BOOKING_TYPE_VOD : %x ",status));
                        break;
                    }
                    if(ref_lib_req_params->download_filters.book_state)
                    {
                        status = BindBookingStatesToPreparedQuery(prepared_stmt,
                            ref_lib_req_params->download_filters.book_state,
                            DPA_REF_PLANNER_QUERY_INDEX_VOD_FAILED,
                            DPA_REF_PLANNER_QUERY_INDEX_VOD_DS_1);
                    }
                    if(ref_lib_req_params->download_filters.content_state)
                    {
                        status = BindContentStatesToPreparedQuery(prepared_stmt,
                            ref_lib_req_params->download_filters.content_state,
                            DPA_REF_PLANNER_QUERY_INDEX_VOD_CS_1);
                    }
                    break;
                case DPA_REF_LIB_BOOKING_TYPE_REMOTE :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind DPA_REF_PLANNER_QUERY_INDEX_EVENT for BT=remote"));
                    /* validating the reminderState - case 1: BT=remote-and data along with booking states also.
                        case 2: BT != event ( if event bit is set then by default we will get remote bookings also) */
                    if (ref_lib_req_params->reminder_state == DPA_REF_LIB_REMINDER_STATE_UNDEF  &&
                        !(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT)))
                    {
                        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                            DPA_REF_PLANNER_QUERY_INDEX_EVENT, 1)))
                        {
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                            break;
                        }
                        else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                            DPA_REF_PLANNER_QUERY_INDEX_EVENT_BT_1, DBP_BOOKING_TYPE_REMBOOK)))
                        {
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT_BT_1 : %x ",status));
                            break;
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.book_state)
                        {
                            status = BindBookingStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.book_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_FAILED,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_RS_1);
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.content_state)
                        {
                            status =  BindContentStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.content_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_CS_1);
                        }
                    }
                    break;
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
                case DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind DPA_REF_PLANNER_QUERY_INDEX_EVENT for BT=remote"));
                    /* validating the reminderState - case 1: BT=remote-and data along with booking states also.
                        case 2: BT != event ( if event bit is set then by default we will get remote bookings also) */
                    if (ref_lib_req_params->reminder_state == DPA_REF_LIB_REMINDER_STATE_UNDEF  &&
                        !(REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT)))
                    {
                        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                            DPA_REF_PLANNER_QUERY_INDEX_EVENT, 1)))
                        {
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                            break;
                        }
                        else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                            DPA_REF_PLANNER_QUERY_INDEX_REMOTE_OPERATOR, 1))) /* binding 1 to get btype >= 0x8000 */
                        {
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in DPA_REF_PLANNER_QUERY_INDEX_REMOTE_OPERATOR : %x ",status));
                            break;
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.book_state)
                        {
                            status = BindBookingStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.book_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_FAILED,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_RS_1);
                        }
                        if(SYSTEM_STATUS_IS_OK(status) &&
                            ref_lib_req_params->record_filters.content_state)
                        {
                            status =  BindContentStatesToPreparedQuery(prepared_stmt,
                                ref_lib_req_params->record_filters.content_state,
                                DPA_REF_PLANNER_QUERY_INDEX_EVENT_CS_1);
                        }
                    }
                    break;
#endif  /* ENABLE_REMOTE_OPERATOR_BOOKING */
                default:
                    /* Ignore : to avoid warnings */
                    break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindReminderBookingEvent(
                                    sqlite3_stmt *prepared_stmt,
                                    DPA_REF_LIB_REMINDER_STATE *reminder_state)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("BindReminderBookingEvent"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("Bind DPA_REF_PLANNER_QUERY_INDEX_REMIND for BT=event \
        As reminder comes under EVENT booking "));
    if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        DPA_REF_PLANNER_QUERY_INDEX_REMIND, 1)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_REMIND : %x ",status));
    }

    if(sql_status == SQLITE_OK)
    {
        if (*reminder_state == DPA_REF_LIB_REMINDER_STATE_BOOKED)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE, 0)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE_BOOKED_FAILED : %x ",status));
            }
        }
        else if (*reminder_state == DPA_REF_LIB_REMINDER_STATE_REMINDED)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE, 1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE_REMINDED_FAILED : %x ",status));
            }
        }
        else if (*reminder_state == DPA_REF_LIB_REMINDER_STATE_ACCEPTED)
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE, 2)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_QUERY_INDEX_REMIND_STATE_ACCEPTED_FAILED : %x ",status));
            }
        }
        else
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Bind all states(BOOKED,REMINDED) BindReminderBookingEvent"));
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Bind Success BindReminderBookingEvent : %x ",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindBookingStatesToPreparedQuery(
                                            sqlite3_stmt *prepared_stmt,
                                            DPA_REF_LIB_STATE record_state,
                                            UBYTE failed_bind_index,
                                            UBYTE bind_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    DPA_REF_LIB_STATE temp_state = 0;

    DIAG_DECLARE_FUNCTION(("BindBookingStatesToPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(REF_DPA_CHECK_BIT(record_state, DPA_REF_LIB_STATE_FAILED))
    {
        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            failed_bind_index++, 1)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
        }
    }
    else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            failed_bind_index++, -1)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
    }

    if((sql_status == SQLITE_OK)
        && (record_state == REF_GET_VALUE_FROM_BIT_POS(DPA_REF_LIB_STATE_FAILED)))
    {
        /* As only FAILED state is expected, no need to bind other items */
    }
    else if ((sql_status == SQLITE_OK)
        && SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        failed_bind_index, 0)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT_RS_FAILED : sql_status:%d ",sql_status));
    }
    else if(sql_status == SQLITE_OK)
    {
        for (temp_state = 0; temp_state < DPA_REF_LIB_STATE_LASTVALUE; ++temp_state)
        {
            if (!REF_DPA_CHECK_BIT(record_state, temp_state))
            {
                continue;
            }

            switch(temp_state)
            {
                case DPA_REF_LIB_STATE_NOT_STARTED:
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_BOOKED)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_STARTING)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                break;

                case DPA_REF_LIB_STATE_IN_PROGRESS:
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_IN_PROGRESS)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_ENDING)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                break;

                case DPA_REF_LIB_STATE_ENDED:
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_ENDED)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                break;

                case DPA_REF_LIB_STATE_SUSPENDED:
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_BOOKING_STATUS_SUSPENDED)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : sql_status:%d ",sql_status));
                }
                break;

                default:
                    break;
            }
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Bind Success BindBookingStatesToPreparedQuery : %x ",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindContentStatesToPreparedQuery(
                                            sqlite3_stmt *prepared_stmt,
                                            DPA_REF_LIB_CONTENT_STATE content_state,
                                            UBYTE bind_index)
{
    DPA_REF_LIB_CONTENT_STATE temp_content_state = 0;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("BindBookingFiltersToPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for (temp_content_state = 0; temp_content_state < DPA_REF_LIB_CONTENT_STATE_LASTVALUE; ++temp_content_state)
    {
        if (REF_DPA_CHECK_BIT(content_state, temp_content_state))
        {
            if (DPA_REF_LIB_CONTENT_STATE_EMPTY == temp_content_state)
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_CONTENT_STATUS_NO_CONTENT)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                }
            }
            else if (DPA_REF_LIB_CONTENT_STATE_PARTIAL== temp_content_state)
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_CONTENT_STATUS_PARTIAL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                }
            }
            else if (DPA_REF_LIB_CONTENT_STATE_COMPLETE == temp_content_state)
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    bind_index++, DBP_CONTENT_STATUS_ALL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_QUERY_INDEX_EVENT : %x ",status));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Content state for REF LIB Query "));
            }
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("Bind Success BindContentStatesToPreparedQuery : %x ",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
