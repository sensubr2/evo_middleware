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
*  File Name           : dpa_json_ref_lib_resp.c
*  Author              : IB-REFugees team
*
*  Description         :
*
******************************************************************************/
/* CMCF Includes */
#include "diag_log.h"
#include <stdarg.h>
#include <string.h>
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "system_common.h"
#include "stdbool.h"
#include "systemconfig_common.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "apicagen.h"
#include "xsignup.h"
#include "xpush_types.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "locator.h"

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
#include "vwss_transcoder.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"

/* XTV includes */
#include "x37_ctlg.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Inter module includes */
#include "sqlite3.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "dp_db_util.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "content_util.h"
#include "db_client_api.h"
#include "cdbconfig.h"
#include "apicdb.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"

/* Content advisory values*/
#define CONTENT_ADVISORY_BIT_1 1
#define CONTENT_ADVISORY_BIT_2 2
#define CONTENT_ADVISORY_BIT_3 4
#define CONTENT_ADVISORY_BIT_4 8

/***************************** GLOBAL STRINGS FOR EPISODE LINK FILTERS ***************************/
const char *rec_downld_state[] =   {"",
                                DPA_REF_LIB_STATE_NOT_STARTED_VALUE,
                                DPA_REF_LIB_STATE_IN_PROGRESS_VALUE,
                                DPA_REF_LIB_STATE_ENDED_VALUE,
                                DPA_REF_LIB_STATE_SUSPENDED_VALUE,
                                DPA_REF_LIB_STATE_FAILED_VALUE
                            };
const char *rec_content_state[] =   {"",
                                        DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE,
                                        DPA_REF_LIB_CONTENT_STATE_PARTIAL_VALUE,
                                        DPA_REF_LIB_CONTENT_STATE_COMPLETE_VALUE
                                    };
const char *viewed_filter[] =   {
                                    REF_LIB_FILTER_STR_NOT_VIEWED,
                                    REF_LIB_FILTER_STR_PARTIALLY_VIEWED
                                };

/***************************** STATIC FUNCTION DECLARATIONS ***************************/
static void AddBookingLinks(VWS_JSON_Context_t *json_resp,
                                char * content_id, char * instance_id);
static void AddReminderLinks(VWS_JSON_Context_t *json_resp,
                                char * content_id, char * instance_id);

static void AddContentAdvisoryToJSON(uint16_t content_adisory, VWS_JSON_Context_t *json_resp, BOOLEAN add_delimiter);

static void FillContentAdvisory(uint16_t content_adisory, VWS_JSON_Context_t *json_resp);


#ifdef ENABLE_SYNC_AND_GO
static int FillTranscodeBookingData(int argc,
                                char** argv,char** azColName,
                                REF_LIB_JSON_RESPONSE_CB *resp_cbk);

static int FillTranscodeBookingLinks(
                                REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                UBYTE *content_identifier,
                                BOOLEAN is_content_instanse_query);

static int GetRefPlannerTranscodeBookingDataClbk(
                                void* pArg, int argc,
                                char** argv, char** azColName);

static void PrepareTranscodeItemsSelectQuery(
                                UBYTE * sql_stmt, REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                EMD_TRANSCODE_PROP query_key_id);

static int GetRefPlannerIndividualTranscodeBookingDataClbk(
                                void* pArg, int argc, char** argv, char** azColName);

static SYSTEM_STATUS HandleTranscodeRequest(
                                 VWS_JSON_Context_t* json_resp,
                                 REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                 sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS FillTranscodeJsonObjectForPreparedQuery(
                                REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                sqlite3_stmt *prepared_stmt);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS PrepareSeriesTranscodeQuery(
                                UBYTE * sql_stmt,
                                EMD_TRANS_SIGNUP_PROP query_key_id,
                                ULONG query_key_value);

static int GetRefSeriesTranscodeBookingDataClbk(
                                void* pArg, int argc,
                                char** argv, char** azColName);

static int FillSeriesTranscodeBookingLinks(VWS_JSON_Context_t *json_resp,
                                unsigned long season_id,
                                unsigned long signup_hdl,
                                unsigned long series_transId);

static SYSTEM_STATUS HandleSeriesTranscodeBookingForContentObject(REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                                    VWS_JSON_Context_t* json_resp,
                                                    ULONG signup_id);

static SYSTEM_STATUS FillTranscodeBookingJsonObjectToContentObject(VWS_JSON_Context_t* json_resp,
                                                                    sqlite3_stmt *prepared_stmt);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#endif

/************************************************************************************/
/* Prototypes of static functions added for prepared query */

static SYSTEM_STATUS GetPlannerInfoFromPreparedDataQuery(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *prepared_stmt,
                                VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetTotalItemsFromPreparedCountQuery(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *prepared_stmt,
                                VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FillInstanceObjectFromPlannerDB(
                                VWS_JSON_Context_t* json_resp,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *prepared_stmt,
                                BOOLEAN is_object_name_required,
                                const char *object_name);

static SYSTEM_STATUS FillInstanceChannelObjectForPreparedQuery(
                                VWS_JSON_Context_t *json_resp,
                                unsigned long long event_ref,
                                sqlite3_stmt *prepared_stmt,
                                BOOLEAN is_object_name_required);

static SYSTEM_STATUS EmbedEventBookingObjectForPreparedQuery(
                                VWS_JSON_Context_t* json_resp,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                UBYTE *content_identifier,
                                sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS EmbedReminderObjectForPreparedQuery(
                                VWS_JSON_Context_t *json_resp,
                                char * content_identifier, USHORT book_type,
                                unsigned long long event_ref,
                                sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS FillContentObjectFromSignupDB(
                                VWS_JSON_Context_t* json_resp,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *prepared_stmt,
                                BOOLEAN is_object_name_required,
                                const char *object_name);

static void EmbedSeasonBookingObjectForPreparedQuery(
                                VWS_JSON_Context_t* json_resp,
                                sqlite3_stmt *prepared_stmt,
                                UBYTE *content_identifier,
                                USHORT booking_type,
                                UBYTE object_type);

static SYSTEM_STATUS FillInstanceContentObjectForPreparedQuery(
                                VWS_JSON_Context_t* json_resp,
                                sqlite3_stmt *prepared_stmt,
                                BOOLEAN is_object_name_required);

static SYSTEM_STATUS AddQueryParamsToEpisodeLink(REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                int series_id, UBYTE *episode_link_str);

static SYSTEM_STATUS AddStringToJson( VWS_JSON_Context_t *json,
                              const char *prop_name,
                              const char *prop_val);

static SYSTEM_STATUS GetEpisodeCount(ULONG series_id,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                USHORT *episode_count);

/***************************** STATIC FUNCTION DEFINITIONS ***************************/

static SYSTEM_STATUS AddQueryParamsToEpisodeLink(REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                int series_id, UBYTE *episode_link_str)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int str_count = 0;
    USHORT sort_index=0;
    DPA_REF_LIB_STATE temp_state = 0;
    DPA_REF_LIB_CONTENT_STATE temp_content_state = 0;
    BOOLEAN is_first_item = TRUE;
    BOOLEAN is_ascending = FALSE;

    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_booking_type, DPA_REF_LIB_BOOKING_TYPE_EVENT)
        || ref_lib_req_params->collapse)
    {
        /*appending the filters serieId = Id, bookingtype=Event to episode link*/
        str_count += sprintf(((char *)episode_link_str + str_count), "%s=%d&%s=%s", (const char*)JSON_FIELD_REF_LIB_PLANNER_SEASON_ID,
            series_id, (const char*)JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
            (const char*) DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);

        if (ref_lib_req_params->record_filters.book_state > DPA_REF_LIB_STATE_UNDEF)
        {
            /*appending the filter recordingState = {notStarted, inProgress, ended, suspended, failed} to episode link*/
            is_first_item = TRUE;
            str_count += sprintf(((char *)episode_link_str + str_count), "&%s=", (const char*)JSON_FIELD_REF_LIB_PLANNER_REC_STATE);

            for (temp_state = 0; temp_state < DPA_REF_LIB_STATE_LASTVALUE; ++temp_state)
            {
                if(REF_DPA_CHECK_BIT(ref_lib_req_params->record_filters.book_state, temp_state))
                {
                    if(is_first_item)
                    {
                        is_first_item = FALSE;
                        str_count += sprintf(((char *)episode_link_str + str_count), "%s", (const char*) rec_downld_state[temp_state]);
                    }
                    else
                    {
                        str_count += sprintf(((char *)episode_link_str + str_count), ",%s", (const char*) rec_downld_state[temp_state]);
                    }
                }
            }
        }

        if (ref_lib_req_params->record_filters.content_state > DPA_REF_LIB_CONTENT_STATE_UNDEF)
        {
            /*appending the filter recordingContentState = {empty, partial, complete} to episode link*/
            is_first_item = TRUE;
            str_count += sprintf(((char *)episode_link_str + str_count), "&%s=", (const char*) JSON_FIELD_REF_LIB_PLANNER_REC_CNT_STATE);

            for (temp_content_state = 0; temp_content_state < DPA_REF_LIB_CONTENT_STATE_LASTVALUE; ++temp_content_state)
            {
                if(REF_DPA_CHECK_BIT(ref_lib_req_params->record_filters.content_state, temp_content_state))
                {
                    if(is_first_item)
                    {
                        is_first_item = FALSE;
                        str_count += sprintf(((char *)episode_link_str + str_count), "%s", (const char*) rec_content_state[temp_content_state]);
                    }
                    else
                    {
                        str_count += sprintf(((char *)episode_link_str + str_count), ",%s", (const char*) rec_content_state[temp_content_state]);
                    }
                }
            }
        }

        /*appending filter viewedStatus = {notViewed, partiallyViewed} to episode link*/
        if (ref_lib_req_params->viewed_status == REF_LIB_FILTER_NOT_VIEWED)
        {
            str_count += sprintf(((char *)episode_link_str + str_count), "&%s=%s", (const char*)REF_LIB_FILTER_VIEWED_STATUS, viewed_filter[REF_LIB_FILTER_NOT_VIEWED]);
        }
        else if (ref_lib_req_params->viewed_status == REF_LIB_FILTER_PARTIALLY_VIEWED)
        {
            str_count += sprintf(((char *)episode_link_str + str_count), "&%s=%s", (const char*)REF_LIB_FILTER_VIEWED_STATUS, viewed_filter[REF_LIB_FILTER_PARTIALLY_VIEWED]);
        }

        is_first_item = TRUE;
        for (sort_index = 0; sort_index < REF_MAX_SORT_TYPE; sort_index++)
        {
            /*appending the filter sort = (+/-){title, date, type} to episode link*/
            if (ref_lib_req_params->sort_order[sort_index].sort_dir && ref_lib_req_params->sort_order[sort_index].sort_item)
            {
                is_ascending = REF_DPA_CHECK_BIT(ref_lib_req_params->sort_order[sort_index].sort_dir, REF_LIB_SORT_DIR_ASC);
                if(is_first_item)
                {
                    str_count += sprintf(((char *)episode_link_str + str_count), "&sort=");
                    is_first_item = FALSE;
                }
                else
                {
                    str_count += sprintf(((char *)episode_link_str + str_count), ",");
                }

                if (REF_DPA_CHECK_BIT(ref_lib_req_params->sort_order[sort_index].sort_item, REF_LIB_SORT_BY_TITLE))
                {
                    str_count += sprintf(((char *)episode_link_str + str_count), "%s",
                        (const char*) (is_ascending ? REF_LIB_REQ_SORT_PLUS_TITLE : REF_LIB_REQ_SORT_MINUS_TITLE));
                }
                else if (REF_DPA_CHECK_BIT(ref_lib_req_params->sort_order[sort_index].sort_item, REF_LIB_SORT_BY_DATE))
                {
                    str_count += sprintf(((char *)episode_link_str + str_count), "%s",
                        (const char*) (is_ascending? REF_LIB_REQ_SORT_PLUS_DATE : REF_LIB_REQ_SORT_MINUS_DATE));
                }
                else if (REF_DPA_CHECK_BIT(ref_lib_req_params->sort_order[sort_index].sort_item, REF_LIB_SORT_BY_TYPE))
                {
                    str_count += sprintf(((char *)episode_link_str + str_count), "%s",
                        (const char*) (is_ascending ? REF_LIB_REQ_SORT_PLUS_TYPE : REF_LIB_REQ_SORT_MINUS_TYPE));
                }
            }
        }
        /*appending the filter (qsearch) q = {"search string"} to episode link*/
        if (strnlen_s((const char *)ref_lib_req_params->qsearch_str, DPA_TEMP_STRING_LENGTH_256B))
        {
            str_count += sprintf(((char *)episode_link_str + str_count), "&q=%s",(const char*) ref_lib_req_params->qsearch_str);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return status;
}

/*****************************************************************************
* Function Name : AddBookingLinks()
* Description   : Fills booking related href links
* Returns       : void
*****************************************************************************/
static void AddBookingLinks(VWS_JSON_Context_t *json_resp, char * content_id, char * instance_id)
{
    char temp_str[VWS_MAX_URI_LEN] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("FillInstanceData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);
    /* encode */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_id,
       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }
    FORM_CONTENT_INSTANCE_ID_URL(temp_str, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PLANNER_EVT, (const char*) temp_str, (const char *)HTTP_REQ_GET, false);

    /* encode */
    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)instance_id,
       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }
    FORM_BOOKING_ID_URL(temp_str, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_EVT_BOOKING, (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : AddReminderLinks()
* Description   : Fills booking related href links
* Returns       : void
*****************************************************************************/
static void AddReminderLinks(VWS_JSON_Context_t *json_resp, char * content_id, char * instance_id)
{
    char temp_str[VWS_MAX_URI_LEN] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE                   href [VWS_MAX_URI_LEN] = {0};

    DIAG_DECLARE_FUNCTION(("AddReminderLinks"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);

    /*Update the self link ----------- */

    /* encode */
    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_id,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }
    FORM_CONTENT_INSTANCE_ID_URL (href, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_EVT_REMINDER, (const char*) href, (const char *)HTTP_REQ_GET, false);

    /* encode */
    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)instance_id,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }
    FORM_REMINDER_ID_URL(temp_str, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF, (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

#ifdef ENABLE_SYNC_AND_GO
/******************************************************************************
 *  Function Name : ExecuteRefLibPlannerTranscodeBookingData
 *  Description:    Executes the REF LIB Query response
 *
 *  Param[IN]       REF_LIB_JSON_RESPONSE_CB *resp_cbk
 *
 *  Param[OUT]      JSON response with transcode booking objects
 *
 *  Return          DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteRefLibTranscodeBookingDataSQLQuery(
                                                REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                                EMD_TRANSCODE_PROP query_key_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3_callback sqlite_clbk = NULL;
    UBYTE *sql_stmt = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_ExecuteRefLibTranscodeBookingDataSQLQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,  ("Failed to do malloc"));
    }
    else
    {
        PrepareTranscodeItemsSelectQuery(sql_stmt, resp_cbk, query_key_id);
        if (query_key_id == EMD_TRANSCODE_PROP_PROGRAMID)
        {
            sqlite_clbk = GetRefPlannerTranscodeBookingDataClbk;
        }
        else if (query_key_id == EMD_TRANSCODE_PROP_TRANSCODEID)
        {
            sqlite_clbk = GetRefPlannerIndividualTranscodeBookingDataClbk;
        }

        if(SQLITE_OK != sqlite3_exec(resp_cbk->sql_handle->db_read_handle,
                                        (const char*)sql_stmt,
                                        sqlite_clbk,
                                        (void *)resp_cbk,
                                        NULL))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                        ("sqlite3_exec() Failed the database : reason [%s]",
                        sqlite3_errmsg(resp_cbk->sql_handle->db_read_handle)));
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
        DPA_JSON_Free(sql_stmt);
        sql_stmt = NULL;
    }
    if (query_key_id == EMD_TRANSCODE_PROP_PROGRAMID)
    {
        if(resp_cbk->transcode_booking_available)
        {
            VWS_JSON_EndArray(resp_cbk->json_response);
        }
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

SYSTEM_STATUS DPA_JSON_ExecuteRefLibSeriesTranscodeDataQuery(
                                                REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                                EMD_TRANS_SIGNUP_PROP query_key_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *sql_stmt = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_ExecuteRefLibSeriesTranscodeDataQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(resp_cbk == NULL)
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid i/p params "));
            break;
        }

        if (NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,  ("Failed to do malloc"));
        }
        else
        {
            if(DP_API_STATUS_OK != (status = PrepareSeriesTranscodeQuery
                (sql_stmt, query_key_id, resp_cbk->prgId)))
            {
                DIAG_LOG_FATAL(g_dp_diag_segment_id,
                            ("PrepareSeriesTranscodeQuery Failed status[%x]",status));
            }
            else if(SQLITE_OK != sqlite3_exec(resp_cbk->sql_handle->db_read_handle,
                                            (const char*)sql_stmt,
                                            GetRefSeriesTranscodeBookingDataClbk,
                                            (void *)resp_cbk,
                                            NULL))
            {
                DIAG_LOG_FATAL(g_dp_diag_segment_id,
                            ("sqlite3_exec() Failed the database : reason [%s]",
                            sqlite3_errmsg(resp_cbk->sql_handle->db_read_handle)));
                status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                            ("Execute Series transcode success : status[%x]",status));
                status = DP_API_STATUS_OK;
            }
            DPA_JSON_Free(sql_stmt);
            sql_stmt = NULL;
        }
    }while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : PrepareSeriesTranscodeQuery()
* Description   : Prepare the SELECT SQL query for series transcode booking items
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS PrepareSeriesTranscodeQuery(UBYTE *sql_stmt,
                                     EMD_TRANS_SIGNUP_PROP query_key_id,
                                     ULONG query_key_value)
{
    static UBYTE sql_stmt_fields[MAX_SELECT_FIELD_QUERY_SIZE] = {"\0"};
    static USHORT query_count_common = 0;
    USHORT temp_query_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("PrepareSeriesTranscodeQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ( !sql_stmt_fields[0] )
    {
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common), "SELECT ");

        /* TrnsId to form transcodeId */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            "%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_TRANS_ID));
        /* TrProf to form transcodeProfile */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SRC_ID));
        /* TrProf to form transcodeProfile */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SERIES_ID));
        /* event title */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_SHORT_NAME));
        /* Transcode profile */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_TRANSCODE_PROFILES));
        /* TrStat to form transcodeState */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_AUDIO_LANGUAGE));
        /* QuePos to form queuePosition */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SUBTITLE_LANGUAGE));

        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            " FROM %s INNER JOIN %s", SIGNUP_TABLE_NAME, TABLE_TRANS_SIGNUP);

        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            " ON %s.%s = %s.%s ", SIGNUP_TABLE_NAME,
            PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_AUTO_ID),
            TABLE_TRANS_SIGNUP,
            PVRDB_TRANS_SIGNUP_PROPERTY_NAME(EMD_TRANS_SIGNUP_PROP_SRC_ID));
    }

    if(ERR_IS_OK(strncpy_s((char *)(sql_stmt ), MAX_QUERY_SIZE,
        (const char*)sql_stmt_fields, query_count_common)))
    {
        temp_query_count += sprintf((char *)(sql_stmt + query_count_common),
            " WHERE %s = %ld", PVRDB_TRANS_SIGNUP_PROPERTY_NAME(query_key_id),
                query_key_value);

        DIAG_LOG_INFO(g_dp_diag_segment_id,
            (" PrepareSeriesTranscodeQuery : SQL Query[%s] ",sql_stmt));
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : GetRefSeriesTranscodeBookingDataClbk()
* Description   : Agg series transcode booking data JSON call back
* Returns       : success/failure
*****************************************************************************/
static int GetRefSeriesTranscodeBookingDataClbk(void* pArg, int argc, char** argv, char** azColName)
{
    UBYTE                   season_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    CU_GROUP_CONTENT_REF    group_content_ref = {0};
    REF_LIB_JSON_RESPONSE_CB *resp_cbk = (REF_LIB_JSON_RESPONSE_CB *)pArg;
    ULONG                   column_value = 0;
    unsigned long           season_id = 0;
    unsigned long           signup_hdl = 0;
    unsigned long           series_transId = 0;
    USHORT                  column_index = 0;
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetRefSeriesTranscodeBookingDataClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*Add item for transcode booking */
    VWS_JSON_StartObject(resp_cbk->json_response);

    /*Add Booking type*/
    DPA_JSON_REF_AddEventBookingTypeToJSON(DBP_BOOKING_TYPE_SERIES,resp_cbk->json_response);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            /*********************** WARNING ****************************
            Below switch case index order should not change, few columns dependents
            on others.
            */

            switch(column_index)
            {
            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TRANSCODE_ID:
                series_transId = (unsigned long)strtoul(argv[column_index], NULL, 10);
                group_content_ref.signup_id = &series_transId;
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SRC_ID:
                signup_hdl = (unsigned long)strtoul(argv[column_index], NULL, 10);
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SERIES_ID:
                memset_s((void*)season_content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                    0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                season_id = (unsigned long)strtoul(argv[column_index], NULL, 10);
                group_content_ref.series_id = &season_id;
                if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_GROUP, &group_content_ref,
                                 season_content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,
                        JSON_REF_TRANSCODE_TRANSCODE_ID, (const char*)season_content_identifier);
                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
                    return SQLITE_ABORT;
                }
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TITLE:
                AddStringToJson(resp_cbk->json_response, JSON_FIELD_REF_LIB_PLANNER_TITLE,
                    (const char*)argv[column_index]);
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TRANSCODE_PROFILES:
                column_value = atoi(argv[column_index]);
                if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetTranscodeProfileName(column_value, profile_name )))
                {
                    status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,
                        JSON_REF_TRANSCODE_TRANSCODE_PROFILE,(const char*) profile_name);
                }
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_AUDIO_LANGUAGE:
                VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_AUDIO_LANGUAGES);
                VWS_JSON_StartArray(resp_cbk->json_response);
                sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,NULL, (const char*)temp_str);
                VWS_JSON_EndArray(resp_cbk->json_response);
                break;

            case JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SUBTITLE_LANGUAGE:
                VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_SUBTITLE_LANGUAGES);
                VWS_JSON_StartArray(resp_cbk->json_response);
                sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,NULL, (const char*)temp_str);
                VWS_JSON_EndArray(resp_cbk->json_response);
                break;

            default:
                DIAG_LOG_INFO(g_dp_diag_segment_id,("Invalid Case COLUMN[%s]\n", azColName[column_index]));
                break;
            }
        }
    }

    /*Add links in series transcode booking object*/
    status = FillSeriesTranscodeBookingLinks(resp_cbk->json_response,
            season_id, signup_hdl, series_transId);

    /*Complete Transcode booking object*/
    VWS_JSON_EndObject(resp_cbk->json_response);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("DP status for SQL callback[%x]", status));
    status = (SYSTEM_STATUS_IS_OK(status)) ? SQLITE_OK : SQLITE_ERROR;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static int FillSeriesTranscodeBookingLinks(VWS_JSON_Context_t *json_resp,
                                                unsigned long season_id,
                                                unsigned long signup_hdl,
                                                unsigned long series_transId)
{
    CU_GROUP_CONTENT_REF group_content_ref = {0};
    UBYTE href [VWS_MAX_URI_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("FillSeriesTranscodeBookingLinks"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*Add link object*/
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
    VWS_JSON_StartObject(json_resp);

    /*Update the self link ----------- */
    memset_s((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

    group_content_ref.series_id = &season_id;
    group_content_ref.signup_id = &series_transId;

    if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                  CU_CONTENT_TYPE_GROUP, &group_content_ref,
                  content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        /* encode */
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
        }

        FORM_CONTENT_ID_URL(href, encoded_str);
        status = VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
            (const char*) href, (const char *)HTTP_REQ_GET, false);

        memset_s ((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
        FORM_TRANSCODE_BOOKING_ID_URL (href, encoded_str);
        status = VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SEASON_TRANSCODE,
            (const char*) href, (const char *)HTTP_REQ_GET, false);
    }

    /*Update parent link ---------*/
    memset_s ((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
    memset_s((void*)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    group_content_ref.series_id = &season_id;
    group_content_ref.signup_id = &signup_hdl;

    if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                  CU_CONTENT_TYPE_GROUP, &group_content_ref,
                  content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        /* encode */
        memset_s((void*)encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
        }
        FORM_BOOKING_ID_URL (href, encoded_str);
        status = VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PARENT,
            (const char*) href, (const char *)HTTP_REQ_GET, false);
    }

    /*Complete the Link object*/
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS HandleSeriesTranscodeBookingForContentObject(REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                                VWS_JSON_Context_t* json_resp,
                                                ULONG signup_id)
{
    sqlite3_stmt *prepared_stmt = NULL;
    SQLITE3_STATUS sql_status = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN transcode_item_found = FALSE;

    DIAG_DECLARE_FUNCTION(("HandleSeriesTranscodeBookingForContentObject"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!ref_lib_req_params || !json_resp && (signup_id != 0))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in HandleSeriesTranscodeBookingForContentObject Input Params"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for Transcode DATA \n"));
    prepared_stmt =
        ref_lib_req_params->ref_prep_stmt_handle[ref_lib_req_params->ref_db_handle_index].
            ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_TRANS_SIGNUP_ITEMS_DATA];

    if ((status == DP_API_STATUS_OK) && (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        DPA_REF_TRANS_SIGNUP_QUERY_INDEX_SIGNUP_ID, signup_id))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in HandleSeriesTranscodeBookingForContentObject Binding signup_id (AutoId) failed: sql_status:%d ",sql_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if ((status == DP_API_STATUS_OK) && (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        DPA_REF_TRANS_SIGNUP_QUERY_INDEX_DELETE_FLAG, (DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL | DBP_SERIES_TRANSCODE_FLAGS_PRO_DELETE)))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in HandleSeriesTranscodeBookingForContentObject Binding DBP_SERIES_TRANSCODE_FLAGS_TEMP_DEL failed: sql_status:%d ",sql_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if(status == DP_API_STATUS_OK)
    {
        sql_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sql_status == SQLITE_DONE)
            {
               DIAG_LOG_INFO(g_dp_diag_segment_id,
                   ("For SignUp Transcode SQL : No data Available is SUCCESS "));
               status = DP_API_STATUS_OK;
               break;
            }
            else if (sql_status == SQLITE_ROW)
            {
                if(transcode_item_found == FALSE)
                {
                    VWS_JSON_AddItem(json_resp, JSON_REF_TRANSCODE_BOOKINGS);
                    VWS_JSON_StartArray(json_resp);
                    transcode_item_found = TRUE;
                }

                VWS_JSON_AddItem(json_resp, NULL);

                if (DP_API_STATUS_OK != (status =
                    FillTranscodeBookingJsonObjectToContentObject(
                                        json_resp, prepared_stmt)))
                {
                   DIAG_LOG_ERROR(g_dp_diag_segment_id,
                       ("Error from SQL Transcode Step callback STATUS[0x%x]", status));
                   break;
                }
            }
            else
            {
               /* Aborted due to other SQLite errors. */
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Step callback : Step Failed sql_status[%d] ",sql_status));
               status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
               break;
            }
            sql_status = sqlite3_step(prepared_stmt);
        } while (sql_status != SQLITE_DONE);
    }

    if( (status == DP_API_STATUS_OK) && (transcode_item_found == TRUE))
    {
        VWS_JSON_EndArray(json_resp);
    }

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/*****************************************************************************
* Function Name : GetRefPlannerTranscodeBookingDataClbk()
* Description   : Agg transcode booking data JSON call back
* Returns       : success/failure
*****************************************************************************/
static int GetRefPlannerTranscodeBookingDataClbk(void* pArg, int argc, char** argv, char** azColName)
{
    REF_LIB_JSON_RESPONSE_CB *resp_cbk = (REF_LIB_JSON_RESPONSE_CB *)pArg;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetRefPlannerTranscodeBookingDataClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    resp_cbk->ref_lib_req_params->ref_link_type = DPA_LINK_TYPE_INVALID;

    if(FALSE == resp_cbk->transcode_booking_available)
    {
        /*Add Transcode bookings array*/
        VWS_JSON_AddItem(resp_cbk->json_response, JSON_REF_TRANSCODE_BOOKINGS);
        VWS_JSON_StartArray(resp_cbk->json_response);
        resp_cbk->transcode_booking_available = TRUE;
    }

    VWS_JSON_AddItem(resp_cbk->json_response, NULL);
    status = FillTranscodeBookingData(argc,argv,azColName,resp_cbk);

    if (status != DP_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ERROR IN FillTranscodeBookingData"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : GetRefPlannerIndividualTranscodeBookingDataClbk()
* Description   : Agg transcode booking data JSON call back
* Returns       : success/failure
*****************************************************************************/
static int GetRefPlannerIndividualTranscodeBookingDataClbk(void* pArg, int argc, char** argv, char** azColName)
{
    REF_LIB_JSON_RESPONSE_CB *resp_cbk = (REF_LIB_JSON_RESPONSE_CB *)pArg;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetRefPlannerSingleTranscodeBookingDataClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(((argv[JSON_REF_TRANSCODE_FIELD_INDEX_BOOKING_TYPE]!=NULL) && (argv[JSON_REF_TRANSCODE_FIELD_INDEX_TITLE]!=NULL)))
    {
        memset_s ((void*)resp_cbk->evt_title, DPA_TEMP_STRING_LENGTH_64B, 0, (size_t)DPA_TEMP_STRING_LENGTH_64B);
        strncpy_s((char *)resp_cbk->evt_title, DPA_TEMP_STRING_LENGTH_64B, argv[JSON_REF_TRANSCODE_FIELD_INDEX_TITLE],
                                    strnlen_s(argv[JSON_REF_TRANSCODE_FIELD_INDEX_TITLE], DPA_TEMP_STRING_LENGTH_64B));
        resp_cbk->booking_type = atoi(argv[JSON_REF_TRANSCODE_FIELD_INDEX_BOOKING_TYPE]);

        status = FillTranscodeBookingData(argc,argv,azColName,resp_cbk);
    }

    status = (SYSTEM_STATUS_IS_OK(status)) ? SQLITE_OK : SQLITE_ERROR;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : FillTranscodeBookingData()
* Description   : Fills the data as per trasncode booking schema
* Returns       : SQLITE_OK
*****************************************************************************/
static int FillTranscodeBookingData(int argc,char** argv,char** azColName,REF_LIB_JSON_RESPONSE_CB *resp_cbk)
{
    USHORT  column_index = 0;
    ULONG   column_value = 0;
    unsigned long long  column_value_64 = 0;
    UBYTE   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE   trans_err = TRANSCODE_ERR_OK;
    USHORT  trans_booking_status_index = 0;
    USHORT  trans_content_state_index = 0;
    UBYTE   profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    UBYTE   temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};

    DIAG_DECLARE_FUNCTION(("FillTranscodeBookingData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialising ref_link_type to INVALID for each time the function is called */
    resp_cbk->ref_lib_req_params->ref_link_type = DPA_LINK_TYPE_INVALID;

    /* Initialising is_series_transcode to FALSE for each time the function is called */
    resp_cbk->is_series_transcode = FALSE;

    /*Add item for transcode booking */
    VWS_JSON_StartObject(resp_cbk->json_response);

    /*Add Booking type*/
    DPA_JSON_REF_AddEventBookingTypeToJSON(resp_cbk->booking_type,resp_cbk->json_response);

    /*Add Event Title*/
    status = AddStringToJson(resp_cbk->json_response, JSON_FIELD_REF_LIB_PLANNER_TITLE,
        (const char*)resp_cbk->evt_title);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            /*********************** WARNING ****************************
            Below switch case index order should not change, few columns dependents
            on others.
            */

            switch(column_index)
            {
            case JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_ID:
                memset_s((void*)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                content_ref.program_id = (unsigned char *)strtoul(argv[column_index], NULL, 10);
                status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_PVR, &content_ref,
                            content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if(status == OK)
                {
                    status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_TRANSCODE_ID, (const char*)content_identifier);
                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
                    return SQLITE_ABORT;
                }
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_TRANS_ERR:
                /* Checking TransErr field */
                trans_err = atoi(argv[column_index]);
                if (trans_err)
                {
                    DPA_JSON_REF_AddTranscodeErrorReasonToJSON(trans_err,resp_cbk->json_response);
                }
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_STATE:
                trans_booking_status_index = atoi(argv[column_index]);
                trans_err = atoi(argv[JSON_REF_TRANSCODE_FIELD_INDEX_TRANS_ERR]);
                if(trans_err)
                {
                    DPA_JSON_REF_AddTranscodeBookingStatusToJSON(E_XTRANSCODE_BOOKING_STATUS_ILLEGAL,resp_cbk->json_response);
                }
                else
                {
                    DPA_JSON_REF_AddTranscodeBookingStatusToJSON(trans_booking_status_index,resp_cbk->json_response);
                    if(E_XTRANSCODE_BOOKING_STATUS_ENDED == trans_booking_status_index)
                    {
                        SET_BIT_FOR_REF_DPA(resp_cbk->ref_lib_req_params->ref_link_type, DPA_LINK_TYPE_DOWNLOAD);
                    }
                }
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_PROFILE:
                column_value = atoi(argv[column_index]);
                if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetTranscodeProfileName(column_value, profile_name )))
                {
                    status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_TRANSCODE_PROFILE,(const char*) profile_name);
                }
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_PARTIAL_CONTENT:
                trans_content_state_index = atoi(argv[column_index]);
                DPA_JSON_REF_AddTranscodingContentStateToJSON(trans_content_state_index,resp_cbk->json_response);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_SIZE_ON_DISK:
                /*Event size on disk converting to bytes from KBs*/
                column_value = atoi(argv[column_index]) * NO_OF_BYTES_IN_KILO_BYTES;
                status = VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_SIZE_ON_DISK, column_value);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_TRANSFORM_PERCENTAGE:
                status = VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_TRANSFORM_PERCENTAGE, atoi(argv[column_index]));
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_DURATION:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                /* Convert value (stored in msecs) to seconds */
                status = VWS_Format_64Bits_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_DURATION, (column_value_64/1000));
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_QUEUE_POSITION:
                status = VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_QUEUE_POSITION, atoi(argv[column_index]));
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_AUDIO_LANGUAGE:
                VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_AUDIO_LANGUAGES);
                VWS_JSON_StartArray(resp_cbk->json_response);
                sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,NULL, (const char*)temp_str);
                VWS_JSON_EndArray(resp_cbk->json_response);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_PROGRAM_ID:
                resp_cbk->prgId = atoll(argv[column_index]);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_SUBTITLE_LANGUAGE:
                VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_SUBTITLE_LANGUAGES);
                VWS_JSON_StartArray(resp_cbk->json_response);
                sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                status = VWS_Format_String_Property_To_JSON(resp_cbk->json_response,NULL, (const char*)temp_str);
                VWS_JSON_EndArray(resp_cbk->json_response);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_SIGNUP_ID:
                resp_cbk->tran_signup_id = atoi(argv[column_index]);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_SERIES_ID:
                resp_cbk->tran_series_id = atoi(argv[column_index]);
                break;

            case JSON_REF_TRANSCODE_FIELD_INDEX_IS_SERIES_LINKED:
                if (atoi(argv[column_index]))
                {
                    resp_cbk->is_series_transcode = TRUE;
                }
                break;

            default:
                DIAG_LOG_INFO(g_dp_diag_segment_id,("Invalid Case COLUMN[%s]\n", azColName[column_index]));
                break;
            }
        }
    }

    /*Add links in transcode booking object*/
    status = FillTranscodeBookingLinks(resp_cbk,content_identifier, TRUE);

    /*Complete Transcode booking object*/
    VWS_JSON_EndObject(resp_cbk->json_response);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : FillTranscodeBookingLinks()
* Description   : Fills the links data as per trasncode booking schema
* Returns       : None
*****************************************************************************/
static int FillTranscodeBookingLinks(REF_LIB_JSON_RESPONSE_CB *resp_cbk,UBYTE *content_identifier, BOOLEAN is_content_instanse_query)
{
    CU_PVR_CONTENT_REF content_ref = {0};
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    CU_GROUP_CONTENT_REF group_content_ref = {0};
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    UBYTE   href [VWS_MAX_URI_LEN] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";

    DIAG_DECLARE_FUNCTION(("FillTranscodeBookingLinks"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*Add link object*/
    VWS_JSON_AddItem(resp_cbk->json_response, (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
    VWS_JSON_StartObject(resp_cbk->json_response);

    /*Update the self link ----------- */
    memset_s((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

    /* encode */
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }

    FORM_TRANSCODE_BOOKING_ID_URL (href, encoded_str);
    status = VWS_Format_Link_To_JSON (resp_cbk->json_response, (const char *)JSON_FIELD_LINK_SELF, (const char*) href, (const char *)HTTP_REQ_GET, false);

    if (NULL != resp_cbk->ref_lib_req_params)
    {
        if (REF_DPA_CHECK_BIT(resp_cbk->ref_lib_req_params->ref_link_type, DPA_LINK_TYPE_DOWNLOAD))
        {
            memset_s((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
            status = VWSS_UTIL_GetPlaySessionURL(href, (UBYTE *)"instanceId",encoded_str);
            VWS_Format_Link_To_JSON (resp_cbk->json_response, (const char *)JSON_FIELD_LINK_DOWNLOAD_URL, (const char*) href, HTTP_REQ_POST, false);
        }
    }

    /*Update parent link ---------*/
    memset_s ((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
    memset_s((void*)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    content_ref.program_id = (UBYTE*)(resp_cbk->prgId);
    status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_PVR, &content_ref,content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    /* encode */
    memset_s((void*)encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
    }
    FORM_BOOKING_ID_URL (href, encoded_str);
    status = VWS_Format_Link_To_JSON (resp_cbk->json_response, (const char *)JSON_FIELD_LINK_PARENT, (const char*) href, (const char *)HTTP_REQ_GET, false);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    if (NULL != resp_cbk->ref_lib_req_params)
    {
        if ( ((is_content_instanse_query == TRUE) ||
            (REF_DPA_CHECK_BIT(resp_cbk->ref_lib_req_params->embed_links, DPA_REF_LIB_EMBED_TRANSCODE_SEASON_BOOKING))) &&
            /*non-series item shouldn't have seasonTranscodeBooking link for embed=seasonTranscodeBooking request*/
            (resp_cbk->tran_series_id != 0)
                && (resp_cbk->tran_signup_id != 0)
                    && (resp_cbk->is_series_transcode != 0))
        {
            memset_s((void*)content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            group_content_ref.series_id = &resp_cbk->tran_series_id;
            group_content_ref.signup_id = &resp_cbk->tran_signup_id;
            if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                          CU_CONTENT_TYPE_GROUP, &group_content_ref,
                          content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
            {
                memset_s((void*)encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                /* encode */
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
                }
                else
                {
                    memset_s ((void*)href, (size_t)VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
                    FORM_TRANSCODE_BOOKING_ID_URL (href, encoded_str);
                    status = VWS_Format_Link_To_JSON (resp_cbk->json_response, (const char *)JSON_FIELD_LINK_SEASON_TRANSCODE,
                        (const char*) href, (const char *)HTTP_REQ_GET, false);
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CU_CreateContentIdentifier failed for CU_CONTENT_TYPE_GROUP"));
            }
        }
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

    /*Complete the Link object*/
    VWS_JSON_EndObject(resp_cbk->json_response);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : PrepareTranscodeItemsSelectQuery()
* Description   : Prepare the SELECT SQL query for transcode booking items
* Returns       : Returns length of the query.
*****************************************************************************/
static void PrepareTranscodeItemsSelectQuery(UBYTE * sql_stmt,
                                            REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                            EMD_TRANSCODE_PROP query_key_id)
{
    static USHORT query_count_common = 0;
    static USHORT query_count_program_id = 0;
    static USHORT query_count_transcode_id = 0;
    static UBYTE sql_stmt_fields[MAX_SELECT_FIELD_QUERY_SIZE] = {"\0"};

    if ( !sql_stmt_fields[0] )
    {
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common), "SELECT ");
        /* TrnsId to form transcodeId */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            "%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID));
        /* Transcode error*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
        /* TrStat to form transcodeState */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE));
        /* TrProf to form transcodeProfile */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_PROFILE));
        /* CPSt to form partialContent */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TRANS_TABLE_NAME,
            PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PARTIAL_CONTENT));
        /* QuePos to form queuePosition */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_QUEUE_POSITION));
        /* PrSzKB to form sizeOnDisk */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s.%s", TRANS_TABLE_NAME,
            PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SIZE_ON_DISK));
        /* Trpntg to form transformPercentage */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSFORM_PERCENTAGE));
        /* DlUri to form downloadUri */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_DOWNLOAD_URI));
        /* RelDur to form duration */
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_MSP_DURATION_REAL));
        /*AudLan to form Audiolanguage*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_AUDIO_LANGUAGE));
        /*SubLan to form Subtitlelanguage*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SUBTITLE_LANGUAGE));
        /*TrSgId to form TranscodeSignupId*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID));
        /*TrSrId to form TranscodeSeriesId*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SERIES_ID));
        /*IsLink to form IsSeriesTranscodeLinked*/
        query_count_common += sprintf((char *)(sql_stmt_fields + query_count_common),
            ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_IS_LINKED_TO_SERIES_TRANSCODE));
    }

    if (query_key_id == EMD_TRANSCODE_PROP_PROGRAMID)
    {
        query_count_program_id = query_count_common;
        strncpy_s((char *)(sql_stmt ), MAX_QUERY_SIZE,
                (const char*)sql_stmt_fields, query_count_program_id);
        query_count_program_id += sprintf((char *)(sql_stmt + query_count_program_id),
            " FROM %s", TRANS_TABLE_NAME);
        query_count_program_id += sprintf((char *)(sql_stmt+query_count_program_id),
            " WHERE %s = %lu ",
            PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PROGRAMID), resp_cbk->prgId);

        /* Add transcode filters to query*/
        if(resp_cbk->ref_lib_req_params->transcode_filters.book_state
            > DPA_REF_LIB_STATE_UNDEF)
        {
            query_count_program_id += sprintf(
                (char *)(sql_stmt + query_count_program_id), " AND ");
            DPA_JSON_AddFilterTranscodeStateToQuery(
                &(resp_cbk->ref_lib_req_params->transcode_filters),
                (sql_stmt+query_count_program_id));
        }
    }
    else if (query_key_id == EMD_TRANSCODE_PROP_TRANSCODEID)
    {
        query_count_transcode_id = query_count_common;
        strncpy_s((char *)(sql_stmt ), MAX_QUERY_SIZE,
            (const char*)sql_stmt_fields, query_count_transcode_id);
        /* src_prg_Id to form prg_id */
        query_count_transcode_id += sprintf((char *)(sql_stmt + query_count_transcode_id),
            ",%s.%s", TRANS_TABLE_NAME,
            PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PROGRAMID));
        query_count_transcode_id += sprintf((char *)(sql_stmt + query_count_transcode_id),
            ",%s.%s", PLANNER_TABLE_NAME,
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));
        query_count_transcode_id += sprintf((char *)(sql_stmt + query_count_transcode_id),
            ",%s.%s", PLANNER_TABLE_NAME,
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
        query_count_transcode_id += sprintf((char *)(sql_stmt + query_count_transcode_id),
            " FROM %s,%s", TRANS_TABLE_NAME, PLANNER_TABLE_NAME);

        query_count_transcode_id += sprintf((char *)(sql_stmt+query_count_transcode_id),
            " WHERE %s = %ld ",
            PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID), resp_cbk->prgId);
        sprintf((char *)(sql_stmt+query_count_transcode_id), " AND %s.%s = %s.%s ",
            TRANS_TABLE_NAME, PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PROGRAMID),
            PLANNER_TABLE_NAME, PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));
    }
}

#endif

/******************************************************************************/
/* Definitions of global functions added for prepared query */
SYSTEM_STATUS DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery(
                                            REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                            sqlite3_stmt *prepared_stmt,
                                            VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS (*sql_response_for_prepared_query)
        (REF_LIB_REQUEST_PARAMS *, sqlite3_stmt *, VWS_JSON_Context_t *) = NULL;
    USHORT no_of_items_in_result = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!ref_lib_req_params || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if(ref_lib_req_params->query_locator_info.is_total_items_query)
    {
        sql_response_for_prepared_query = GetTotalItemsFromPreparedCountQuery;
    }
    else
    {
        sql_response_for_prepared_query = GetPlannerInfoFromPreparedDataQuery;
    }

    if(!ref_lib_req_params->query_locator_info.is_total_items_query)
    {
        VWS_JSON_StartObject(json_resp);
        VWS_JSON_AddItem(json_resp, CONTENT_BODY_IDENTIFIER);
        VWS_JSON_StartArray(json_resp);
    }

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Planner SQL Done : No data Available"));
           status = DP_API_STATUS_NO_DATA;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            if(!ref_lib_req_params->query_locator_info.is_total_items_query)
            {
                VWS_JSON_AddItem(json_resp, NULL);
            }
            no_of_items_in_result++;

            if (!SYSTEM_STATUS_IS_OK(status = sql_response_for_prepared_query(
               ref_lib_req_params, prepared_stmt, json_resp)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Step callback STATUS[0x%x]", status));
               break;
            }
        }
        else
        {
           /* Aborted due to other SQLite errors. */
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Error from SQL Step callback : Step Failed sql_status[%d] ",sqlite_status));
           status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
           break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    if(SYSTEM_STATUS_IS_OK(status) &&
        !ref_lib_req_params->query_locator_info.is_total_items_query)
    {
        VWS_JSON_EndArray(json_resp);

        if (REF_DPA_CHECK_BIT(ref_lib_req_params->ref_lib_type, DPA_REF_REQUEST_TYPE_PLANNER))
        {
            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL,
                ref_lib_req_params->query_locator_info.total_items);

            /* Add locator details */
            if(ref_lib_req_params->query_locator_info.total_items > 0)
            {
                DPA_JSON_REF_AddLocatorDetails(json_resp,
                    &ref_lib_req_params->query_locator_info, no_of_items_in_result);
                DPA_JSON_REF_AddLinkDetails(json_resp,
                    &ref_lib_req_params->query_locator_info,
                    ref_lib_req_params->url_query_params,
                    no_of_items_in_result);
            }
        }

        VWS_JSON_EndObject(json_resp);
    }

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/* Definitions of static functions added for prepared query */

static SYSTEM_STATUS GetTotalItemsFromPreparedCountQuery(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp)
{
    ULONG items = 0;

    DIAG_DECLARE_FUNCTION(("GetTotalItemsFromPreparedCountQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    items = sqlite3_column_int(prepared_stmt, 0);
    ref_lib_req_params->query_locator_info.total_items += items;

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("No of items in this callback [%u] total_items [%u]", (unsigned int)items,
            (unsigned int)ref_lib_req_params->query_locator_info.total_items));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS FillContentObjectFromPlannerDB(
                                     VWS_JSON_Context_t* json_resp,
                                     REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                     sqlite3_stmt *prepared_stmt,
                                     BOOLEAN is_object_name_required,
                                     const char *object_name)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE href [VWS_MAX_URI_LEN] = {0};
    UBYTE episode_link_str[VWS_MAX_URI_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_GROUP_CONTENT_REF content_ref = {0};
    unsigned long long  column_value_64 = 0;
    int parental_rating = 0;
    XSIGNUP_ID signup_id = ILLEGAL_XSIGNUP_ID;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE *text_ptr = NULL;
    USHORT episode_count = 0;
    ULONG series_id = 0;

    DIAG_DECLARE_FUNCTION(("FillContentObjectFromPlannerDB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* TODO: either this has to be removed or startObject has to be added here*/
    if(is_object_name_required)
    {
        VWS_JSON_AddItem(json_resp, object_name);
    }

    do
    {
        /* signup id */
        signup_id = (XSIGNUP_ID)sqlite3_column_int(prepared_stmt,
                            DPA_REF_PLANNER_SELECT_FIELD_INDEX_SIGNUP_HDL_ID);
        series_id = (XSIGNUP_ID)sqlite3_column_int(prepared_stmt,
                                DPA_REF_PLANNER_SELECT_FIELD_INDEX_SERIES_ID);
        if (signup_id)
        {
            content_ref.signup_id = &signup_id;
        }

        content_ref.series_id = &series_id;
        if (OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                CU_CONTENT_TYPE_GROUP, &content_ref,
                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("Not able to form content indentifier.."));
            break;
        }

        VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_REF_LIB_ID, (const char*)content_identifier);

        /* resource as "content" */
        VWS_Format_String_Property_To_JSON(json_resp,
                                    JSON_FIELD_REF_LIB_PLANNER_RESOURCE,
                                    JSON_FIELD_REF_LIB_PLANNER_CONTENT);

        /* Content Type : SEASON */
        VWS_Format_String_Property_To_JSON(json_resp,
                                    JSON_FIELD_REF_LIB_PLANNER_CONTENT_TYPE,
                                    DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE);

        /* title */
        if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(
            prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_TITLE)))
        {
            if (TRUE == g_dp_configurations.remove_control_chars)
            {
                if (DP_API_STATUS_OK !=  DPA_JSON_REF_UTIL_RemoveControlcharacters(
                            text_ptr, temp_str, DPA_TEMP_STRING_LENGTH_64B))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("DPA_JSON_REF_UTIL_RemoveControlcharacters failed.."));
                    return DP_API_STATUS_NOT_OK;
                }
                AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)temp_str);
            }
            else
            {
                AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)text_ptr);
            }
        }

        /* Expire time */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_EXP_DATE_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_EXP_DATE_TIME, (char *)temp_str);


        /* Parental Rating */
        parental_rating = sqlite3_column_int(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_PARENTAL_RATING);

        if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_UTIL_AddParentalRatingToJSON((uint32_t)parental_rating,json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_UTIL_AddParentalRatingToJSON : Failed/No info found "));
        }

        /* Event Media */
        if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_MEDIA)))
        {
            VWS_Format_JSON_Property_To_JSON(json_resp, JSON_REF_FLD_MEDIA,
                (const char *)text_ptr);
        }

        if (DP_API_STATUS_OK == GetEpisodeCount( series_id,
                                                 ref_lib_req_params,
                                                 &episode_count))
        {
            VWS_Format_Int32_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_COLLAPSED_ITEM_COUNT, episode_count);
        }

        /* Embed Season booking object */
        if(REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
            DPA_REF_LIB_EMBED_SEASON_BOOKING))
        {
            EmbedSeasonBookingObjectForPreparedQuery(json_resp, prepared_stmt,
                (UBYTE *)content_identifier, DBP_BOOKING_TYPE_SERIES,
                JSON_REF_CONTENT_OBJ_FROM_PLANNER);
        }

        VWS_JSON_AddItem(json_resp,
                        (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
        VWS_JSON_StartObject(json_resp);

        /*Update the self link ----------- */
        if(!SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"
                " so ignored Self & Season link in response"));
            break;
        }
        else
        {
            FORM_CONTENT_ID_URL(href, encoded_str);
            VWS_Format_Link_To_JSON (json_resp,
                (const char *)JSON_FIELD_LINK_SELF, (const char*) href,
                (const char *)HTTP_REQ_GET, false);

            /*Check filter param EMBED and add links accordingly*/
            if(REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
                DPA_REF_LIB_EMBED_SEASON_BOOKING))
            {
                /*Clear the previous href details before update*/
                memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

                FORM_BOOKING_ID_URL (href, encoded_str);
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING,
                    (const char*) href, HTTP_REQ_GET, false);
            }
        }

        /* Episodes Link */
        /*Clear the previous href details before update*/
        memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
        if (DP_API_STATUS_OK == AddQueryParamsToEpisodeLink(ref_lib_req_params, (int)series_id, episode_link_str))
        {
            FORM_PLANNER_FILTER_URL(href, episode_link_str);
            VWS_Format_Link_To_JSON (json_resp,
                (const char *)JSON_REF_LIB_EMBED_LINK_EPISODES,
                (const char*) href, (const char *)HTTP_REQ_GET, false);
        }
        VWS_JSON_EndObject(json_resp);
        status = DP_API_STATUS_OK;
    }while (FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS GetPlannerInfoFromPreparedDataQuery(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp)
{
    unsigned long season_id = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int object = 0;

    DIAG_DECLARE_FUNCTION(("GetPlannerInfoFromPreparedDataQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_StartObject(json_resp);

    object = sqlite3_column_int(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_OBJECT_TYPE);
    switch(object)
    {
        case JSON_REF_INSTANCE_OBJ_FROM_PLANNER:
            /* Season id for series events */
            season_id = sqlite3_column_int(prepared_stmt,
                     DPA_REF_PLANNER_SELECT_FIELD_INDEX_SERIES_ID);
            if (ref_lib_req_params->collapse && season_id)
            {
                status = FillContentObjectFromPlannerDB(json_resp,
                            ref_lib_req_params, prepared_stmt, FALSE, NULL);
            }
            else
            {
            status = FillInstanceObjectFromPlannerDB(
                json_resp, ref_lib_req_params, prepared_stmt, FALSE, NULL);
#ifdef ENABLE_SYNC_AND_GO
            if(SYSTEM_STATUS_IS_OK(status) &&
                (REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
                DPA_REF_LIB_EMBED_TRANSCODE_BOOKING)))
            {
                status = HandleTranscodeRequest(json_resp, ref_lib_req_params,
                    prepared_stmt);
            }
#endif /* ENABLE_SYNC_AND_GO */
            }
            break;
        case JSON_REF_CONTENT_OBJ_FROM_SIGNUP:
            status = FillContentObjectFromSignupDB(
                json_resp, ref_lib_req_params, prepared_stmt, FALSE, NULL);
            break;
        default :
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("JSON Response is not supported for [%d] object type",object));
            break;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_EndObject(json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : FillInstanceObjectFromPlannerDB()
* Description   : Fills the data as per instance schema
* Returns       : SQLITE_OK
*****************************************************************************/
static SYSTEM_STATUS FillInstanceObjectFromPlannerDB(
                                     VWS_JSON_Context_t* json_resp,
                                     REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                     sqlite3_stmt *prepared_stmt,
                                     BOOLEAN is_object_name_required,
                                     const char *object_name)
{
    DPA_JSON_REF_SIGNUP_INFO signup_info  = {};
    SYSTEM_STATUS           signup_validation_status = DP_API_STATUS_NOT_OK;
    CU_GROUP_CONTENT_REF    group_content_ref = {0};
    CU_PVR_CONTENT_REF      content_ref = {0};
    /* content identifier of source item */
    UBYTE                   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    /* for encoding the content identifier */
    UBYTE                   encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   episode_link_str[VWS_MAX_URI_LEN] = {0};
    /* content identifier of season item */
    UBYTE                   season_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   href [VWS_MAX_URI_LEN] = {0};
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    unsigned long long      column_value_64 = 0;
    unsigned long long      event_ref = 0;
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    unsigned long           seasonid = 0;
    unsigned long           signuphdl = 0;
    unsigned long           column_value = 0;
    USHORT                  book_type = 0;
    BOOLEAN                 is_downloaded = FALSE;
    BOOLEAN                 strategy_remind = FALSE;
    BOOLEAN                 strategy_record = FALSE;
    BOOLEAN                 is_viewed = FALSE;
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
#endif

    DIAG_DECLARE_FUNCTION(("FillInstanceObjectFromPlannerDB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(is_object_name_required)
    {
        VWS_JSON_AddItem(json_resp, object_name);
    }

    do
    {
        /* Creating id from PrgID... Append resource field too */
        memset_s((void*)content_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                   0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
        /* content identifier of source item */
        device_content_ref.program_id = (unsigned char *)sqlite3_column_int(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_PRGID);
        device_content_ref.device_id = "me";

        if(OK == (status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE, CU_CONTENT_TYPE_PVR,
            (void *)&device_content_ref, content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))

#else
        content_ref.program_id = (unsigned char *)sqlite3_column_int(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_PRGID);

        if(OK == (status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_PVR,
                    (void *)&content_ref, content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
#endif
        {
            VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID,
                                    (const char*)content_identifier);
            /* Hardcoding resource to contentInstance */
            VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_RESOURCE,
                                   (const char*)"contentInstance");
            status = DP_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("CU_CreateContentIdentifier failed for instance [%x]",status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* Creating source - VOD */
        is_downloaded = (BOOLEAN)sqlite3_column_int(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_DOWNLOAD);
        if ( is_downloaded == (ULONG)TRUE )
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                   JSON_FIELD_REF_LIB_PLANNER_SOURCE, (const char*)"vod");
        }

        /* Only if strategy is remind, then the entry belongs to a remind booking */
        strategy_remind = (BOOLEAN)sqlite3_column_int(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_REMIND);

        /* Creating source - PVR*/
        strategy_record = (BOOLEAN)sqlite3_column_int(prepared_stmt,
               DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_RECORD);
        /* As RECORD is also set for PDL content, so checking is_download as FALSE */
        if (is_downloaded == (ULONG)FALSE &&
            (strategy_record == (ULONG)TRUE || strategy_remind == (ULONG)TRUE))
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                   JSON_FIELD_REF_LIB_PLANNER_SOURCE, (const char*)"pvr");
        }

        /* Creating startDateTime */
        /* converting time from epoch to readable format and sending in resp */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                                   DPA_REF_PLANNER_SELECT_FIELD_INDEX_START_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
                                   JSON_FIELD_REF_LIB_PLANNER_START_DATE_TIME,
                                   (const char*)temp_str);

        /* Creating expDateTime */
        /* converting time from epoch to readable format and sending in resp */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                                   DPA_REF_PLANNER_SELECT_FIELD_INDEX_EXP_DATE_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_EXP_DATE_TIME, (const char*)temp_str);

        /* Creating last play position */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                            DPA_REF_PLANNER_SELECT_FIELD_INDEX_LAST_PLAY_POS);
        /* Convert value (stored in msecs) to seconds */
        VWS_Format_64Bits_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_LAST_PLAY_POS, (column_value_64/1000));
        /* Storing Recorded duration */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                            DPA_REF_PLANNER_SELECT_FIELD_INDEX_REC_DURATION);
        /* Convert value (stored in msecs) to seconds */
        VWS_Format_64Bits_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_DURATION, (column_value_64/1000));

        /* Store booking type and use it in the next case */
        book_type = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_TYPE);

        /* Store the event reference */
        event_ref = sqlite3_column_int64(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_REF);

        /* Viewed json item */
        is_viewed = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_ISVIEWED);
        VWS_Format_Bool_Property_To_JSON(json_resp,
                                DPA_REF_LIB_PLANNER_EVENT_FLAG_ISVIEWED, is_viewed);

        /* Season id for series events */
        seasonid = sqlite3_column_int(prepared_stmt,
                     DPA_REF_PLANNER_SELECT_FIELD_INDEX_SERIES_ID);

        /* Signup handle for series events */
        signuphdl = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_SIGNUP_HDL_ID);

        if(signuphdl)
        {
            signup_info.signup_handle = signuphdl;
            signup_validation_status = DPA_JSON_REF_Signup_GetInfoForValidation(&signup_info);
        }

        /* Season Number */
        if (0 != (column_value = sqlite3_column_int(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SEASON_NUM)))
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_SEASON_NUM, column_value);
        }

        /* Episode Number */
        if (0 != (column_value = sqlite3_column_int(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_LINEAR_EPISODE_NUMBER)))
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_EPISODE_NUM, column_value);
        }

        /* Create the _links field per instance*/
        if (NULL != ref_lib_req_params)
        {
            VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
            VWS_JSON_StartObject(json_resp);

            /*Update the self link ----------- */

            /* encode */
            memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                            0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
            {
                FORM_CONTENT_INSTANCE_ID_URL (href, encoded_str);

                VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
                                              (const char*) href,
                                              (const char *)HTTP_REQ_GET, false);
            }

            /*Check filter param EMBED and add links accordingly*/
            if (REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
                    DPA_REF_LIB_EMBED_EVENT_BOOKING))
            {
                /*Clear the previous href details before update*/
                memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

                /* encode */
                memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                         0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
                {
                    FORM_BOOKING_ID_URL (href, encoded_str);
                    VWS_Format_Link_To_JSON (json_resp,
                                       (const char *)JSON_REF_LIB_EMBED_LINK_EVENT_BOOKING,
                                       (const char*) href, HTTP_REQ_GET, false);
                }
            }

            /* Season Booking */
          if (((book_type & DBP_BOOKING_TYPE_SERIES) &&
                REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
                    DPA_REF_LIB_EMBED_SEASON_BOOKING)) ||
                   ((SYSTEM_STATUS_IS_OK(signup_validation_status)) && signup_info.content_available))
            {
                group_content_ref.series_id = &seasonid;
                group_content_ref.signup_id = &signuphdl;
                if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_GROUP, &group_content_ref,
                                 season_content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    /*Clear the previous href details before update*/
                    memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
                    /* encode */
                    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                   0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)season_content_identifier,
                                                 MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                 (char*)encoded_str)))
                    {
                       FORM_BOOKING_ID_URL(href, encoded_str);
                       VWS_Format_Link_To_JSON (json_resp,
                            (const char *)JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING,
                            (const char*) href, HTTP_REQ_GET, false);
                    }
                }
            }

            memset_s ((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

            /* encode */
            memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                   0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
            {
                VWSS_UTIL_GetPlaySessionURL(href, (UBYTE*)"instanceId",(UBYTE*)encoded_str);
                VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PLAY_SESSION_URL,
                                       (const char*) href, HTTP_REQ_POST, false);
            }

            /* For episodes link */
            memset_s ((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
            if(book_type & DBP_BOOKING_TYPE_SERIES)
            {
                if (DP_API_STATUS_OK == AddQueryParamsToEpisodeLink(ref_lib_req_params, (int)seasonid, episode_link_str))
                {
                    FORM_PLANNER_FILTER_URL(href, episode_link_str);
                    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_REF_LIB_EMBED_LINK_EPISODES,
                                       (const char*) href, HTTP_REQ_GET, false);
                }
            }

            /*Complete the Link object*/
            VWS_JSON_EndObject(json_resp);
        }

        /* Embed Reminder Object */
        if (REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links, DPA_REF_LIB_EMBED_REMINDER_BOOKING)
             && strategy_remind && (DP_API_STATUS_OK != EmbedReminderObjectForPreparedQuery(
                json_resp, (char *)content_identifier, book_type, event_ref, prepared_stmt)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,(
                           "Error in embed reminder json object formation"));
        }

        /* Channel schema addition */
        if (!is_downloaded &&
            (DP_API_STATUS_OK != FillInstanceChannelObjectForPreparedQuery(
                json_resp, event_ref, prepared_stmt, TRUE)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,(
                           "Error in Instance channel json object formation"));
        }

        /* Content schema addition */
        if (DP_API_STATUS_OK != FillInstanceContentObjectForPreparedQuery(json_resp,
                             prepared_stmt, TRUE))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,(
                           "Error in Instance Content json object formation"));
        }

        /* Embed Booking Object */
        if (REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links, DPA_REF_LIB_EMBED_EVENT_BOOKING)
            && (DP_API_STATUS_OK != EmbedEventBookingObjectForPreparedQuery(
               json_resp, ref_lib_req_params, content_identifier, prepared_stmt)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,(
                           "Error in embed booking json object formation"));
        }
    }while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
* Function Name : AddContentAdvisoryToJSON()
* Description   : Fills the Content advisory data
* Returns       : Void
*****************************************************************************/
static void AddContentAdvisoryToJSON(uint16_t content_adisory, VWS_JSON_Context_t *json_resp, BOOLEAN add_delimiter)
{
    unsigned char temp_adv_display[DPA_TEMP_STRING_LENGTH_8B] = {0};
    char temp_adv_flag[DPA_TEMP_STRING_LENGTH_8B] = {0};

    if(add_delimiter == TRUE)
    {
        VWS_JSON_AddItem(json_resp, NULL);
    }

    VWS_JSON_StartObject(json_resp);
    DPA_DB_GetContentAdvisory(content_adisory, (char *)temp_adv_display);

    VWS_Format_String_Property_To_JSON(json_resp,
        DPA_REF_PLANNER_CONTENT_ADVISORY_DISPLAY, (const char*)temp_adv_display);

    snprintf(temp_adv_flag, DPA_TEMP_STRING_LENGTH_8B, "%d",content_adisory);
    VWS_Format_String_Property_To_JSON(json_resp,
        DPA_REF_PLANNER_CONTENT_ADVISORY_FLAG, (const char*)temp_adv_flag);

    VWS_JSON_EndObject(json_resp);
}

/*****************************************************************************
* Function Name : FillContentAdvisory()
* Description   : Fills the Content advisory data by checking which flag is set
* Returns       : Void
*****************************************************************************/
static void FillContentAdvisory(uint16_t content_adisory, VWS_JSON_Context_t *json_resp)
{
    BOOLEAN add_delimiter = FALSE;

    VWS_JSON_AddItem(json_resp, DPA_REF_PLANNER_CONTENT_ADVISORIES);

    VWS_JSON_StartArray(json_resp);

    if((content_adisory & CONTENT_ADVISORY_BIT_1) == CONTENT_ADVISORY_BIT_1)
    {
        AddContentAdvisoryToJSON(CONTENT_ADVISORY_BIT_1,json_resp, add_delimiter);
        add_delimiter = TRUE;
    }

    if((content_adisory & CONTENT_ADVISORY_BIT_2) == CONTENT_ADVISORY_BIT_2)
    {
        AddContentAdvisoryToJSON(CONTENT_ADVISORY_BIT_2,json_resp, add_delimiter);
        add_delimiter = TRUE;
    }

    if((content_adisory & CONTENT_ADVISORY_BIT_3) == CONTENT_ADVISORY_BIT_3)
    {
        AddContentAdvisoryToJSON(CONTENT_ADVISORY_BIT_3,json_resp, add_delimiter);
        add_delimiter = TRUE;
    }

    if((content_adisory & CONTENT_ADVISORY_BIT_4) == CONTENT_ADVISORY_BIT_4)
    {
        AddContentAdvisoryToJSON(CONTENT_ADVISORY_BIT_4,json_resp, add_delimiter);
    }

    VWS_JSON_EndArray(json_resp);

}

/*****************************************************************************
* Function Name : FillInstanceContentObjectForPreparedQuery()
* Description   : Fills the data as per content ref schema
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS FillInstanceContentObjectForPreparedQuery(
                                    VWS_JSON_Context_t* json_resp,
                                    sqlite3_stmt *prepared_stmt,
                                    BOOLEAN is_object_name_required)
{
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE                   sub_genre_string[MAX_STR_LEN] = {0};
    REF_PLANNER_CONTENT_FLAGS   planner_cont_flags = {0};
    unsigned long long           column_value_64 = 0;
    ULONG                        column_value = 0;
    ULONG                        sub_genre = 0;
    ULONG                        signuphdl = 0;
    UBYTE                       *text_ptr = NULL;
    BOOLEAN                      is_linked = FALSE;
    BOOLEAN                      is_downloaded = FALSE;
    UBYTE                       *format_string = NULL;
    USHORT                       length_to_copy=0;
    uint16_t                     content_adisory = 0;

    DIAG_DECLARE_FUNCTION(("FillInstanceContentObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(is_object_name_required)
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_CONTENT);
    }

    VWS_JSON_StartObject(json_resp);

    /* Resource as 'content' */
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_RESOURCE,
        (const char*)JSON_FIELD_REF_LIB_PLANNER_CONTENT);

    /* Content Id */
    is_downloaded = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_DOWNLOAD);
    if(is_downloaded && (NULL !=
        sqlite3_column_text(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_INSTANCE_ID)))
    {
        sprintf((char*) temp_str, "%s",
            (const char*) sqlite3_column_text(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_INSTANCE_ID));
    }
    else
    {
        column_value_64 = sqlite3_column_int64(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_REF);

        /* TODO: This info has to be fetched from insid field once PPM populates in HEX(issue has tobe fixed)*/
        sprintf((char *)temp_str, REF_DVB_HEX_FORMAT_SPECIFIER,
                    REF_EXTRACT_EVENT_URI(column_value_64));
    }
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID, (const char*)temp_str);

    /* Content Title */
    if(NULL != (text_ptr =
        (UBYTE *)sqlite3_column_text(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_TITLE)))
    {
        if (TRUE == g_dp_configurations.remove_control_chars)
        {
            memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
            if (DP_API_STATUS_OK !=  DPA_JSON_REF_UTIL_RemoveControlcharacters(
                text_ptr, temp_str, DPA_TEMP_STRING_LENGTH_64B))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_UTIL_RemoveControlcharacters failed.."));
                return DP_API_STATUS_NOT_OK;
            }
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)temp_str);
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_EPISODE_TITLE, (const char*)temp_str);
        }
        else
        {
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)text_ptr);
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_EPISODE_TITLE, (const char*)text_ptr);
        }
    }

    signuphdl = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_SIGNUP_HDL_ID);
    is_linked = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_LINKED);

    /* Content Type */
    if(is_linked || signuphdl)
    {
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_CONTENT_TYPE, (const char*)"episode");
    }
    else
    {
       VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_CONTENT_TYPE, (const char*)"standalone");
    }

    /* production Year */
    column_value = 0;
    column_value = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_YEAR_OF_RELEASE);
    if (column_value != 0)
    {
        memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
        sprintf((char*) temp_str, "%d", column_value);
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_PRODUCTION_YEAR, (const char*)temp_str);
    }

    column_value = 0;
    column_value = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_PARENTAL_RATING);
    DPA_DB_GetParentalRatingValues((uint32_t)column_value, (char *)temp_str);
    VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_PARENTAL_RATING);
    VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp, "name", (const char*)temp_str);
        VWS_Format_Uint32_Property_To_JSON(json_resp, "value", (uint32_t)column_value);
    VWS_JSON_EndObject(json_resp);

    /* Star Rating */
    VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_FIELD_REF_LIB_PLANNER_STAR_RATING,
        (uint32_t)sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_STAR_RATING));

    /* Video format */
    column_value = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_RES_TYPE);
    /* Stored as integer in DB. Convert to appropriate string */
    DPA_DB_GetVideoFormatValues((uint32_t)column_value, (char *)temp_str);
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_VIDEO_FORMAT, (const char*)temp_str);

    /* subtitle language */
    if(NULL != (text_ptr =
        (UBYTE *)sqlite3_column_text(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_SUB_LANG)))
    {
        DPA_JSON_UTIL_ConvertSubtitleLanguagesPropertyToJSONFormat(json_resp,(UBYTE *)text_ptr);
    }

    /* Audio format */
    column_value = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_AUDIO_TYPE);
    /* Stored as integer in DB. Convert to appropriate string */
    DPA_DB_GetAudioFormatValues((uint32_t)column_value, (char *)temp_str);
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_AUD_FORMAT, (const char*)temp_str);

    /* audio language */
    if(NULL != (text_ptr =
        (UBYTE *)sqlite3_column_text(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_AUDIO_LANG)))
    {
        DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat(json_resp,(UBYTE *)text_ptr);
    }
    if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
              DPA_REF_PLANNER_SELECT_FIELD_INDEX_ACTORS)))
    {
        if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_ACTORS,
                 (const char*)text_ptr)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for Actors "));
        }
    }
    if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
              DPA_REF_PLANNER_SELECT_FIELD_INDEX_DIRECTORS)))
    {
        if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_DIRECTORS,
                 (const char*)text_ptr)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for Directors "));
        }
    }

    /* Synopsis */
    VWS_JSON_AddItem(json_resp,JSON_FIELD_REF_LIB_PLANNER_SYNOPSIS);
    VWS_JSON_StartObject(json_resp);
    if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SYNOPSIS)))
    {
        if(FALSE == g_dp_configurations.handle_control_chars)
        {
            if(NULL == (format_string = (UBYTE *)DPA_JSON_Malloc(CDB_MAX_EVENT_SYNOPSIS_LENGTH << 1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("memory allocation for format_string buffer failed"));
                goto Exit_Synopsis;
            }
            length_to_copy = strnlen_s(text_ptr,CDB_MAX_EVENT_SYNOPSIS_LENGTH-2);
            if(length_to_copy >=CDB_MAX_EVENT_SYNOPSIS_LENGTH-2)
            {
                length_to_copy = CDB_MAX_EVENT_SYNOPSIS_LENGTH-2;
            }
            /* convert  the control characters in short synopsis before adding it to json response*/
            DB_UTIL_HandleSpecialCharacters((UBYTE *)text_ptr,
                                                                 (UBYTE *)format_string,
                                                                 &length_to_copy);
            if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_SYNOPSIS_SHORT,
                (const char*)format_string)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for short synopsis "));
                goto Exit_Synopsis;
            }
            if(format_string != NULL)
            {
                DPA_JSON_Free(format_string);
                format_string = NULL;
            }
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_SYNOPSIS_SHORT,
                 (const char*)text_ptr)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for short synopsis "));
                goto Exit_Synopsis;
            }
        }
    }

    if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_LONG_SYNOPSIS)))
    {
        if(FALSE == g_dp_configurations.handle_control_chars)
        {
            if (NULL == (format_string = (UBYTE *)DPA_JSON_Malloc(CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH << 1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("memory allocation for format_string buffer failed"));
                goto Exit_Synopsis;
            }
            length_to_copy = strnlen_s(text_ptr,CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH);
            if(length_to_copy>CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)
            {
                length_to_copy=( CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH-2);
            }
            /* convert  the control characters in extended synopsis before adding it to json response*/
            DB_UTIL_HandleSpecialCharacters((UBYTE *)text_ptr,
                                                                 (UBYTE *)format_string,
                                                                 &length_to_copy);
            if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_SYNOPSIS_LONG,
                (const char*)format_string)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for long synopsis "));
                goto Exit_Synopsis;
            }
            if(format_string != NULL)
            {
                DPA_JSON_Free(format_string);
                format_string = NULL;
            }
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_SYNOPSIS_LONG,
                (const char*)text_ptr)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("AddStringToJson failed for long synopsis "));
                goto Exit_Synopsis;
            }
        }
    }

Exit_Synopsis:
    VWS_JSON_EndObject(json_resp);

    /* Season Number */
    if (0 != (column_value = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_SEASON_NUM)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_SEASON_NUM, column_value);
    }

    /* Episode Number */
    if (0 != (column_value = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_LINEAR_EPISODE_NUMBER)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_EPISODE_NUM, column_value);
    }

    /* Genre */
    sub_genre = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SUB_GENRE);
    column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_GENRE);

    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B,
        0, DPA_TEMP_STRING_LENGTH_64B);
    memset_s((void*)sub_genre_string, DPA_TEMP_STRING_LENGTH_64B,
        0, DPA_TEMP_STRING_LENGTH_64B);

    DPA_DB_GetGenreValues((uint32_t)column_value, (uint32_t)sub_genre,
        (char *)temp_str, (char *)sub_genre_string);
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_GENRES);
    VWS_JSON_StartArray(json_resp);
      VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_GENRE_NAME, (const char*)temp_str);
      VWS_JSON_EndObject(json_resp);
    VWS_JSON_AddItem(json_resp, NULL);
      VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_GENRE_NAME, (const char*)sub_genre_string);
      VWS_JSON_EndObject(json_resp);
    VWS_JSON_EndArray(json_resp);

    /* Creating duration */
    column_value_64 = sqlite3_column_int64(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_DURATION);
    /* Convert value (stored in msecs) to seconds */
    VWS_Format_64Bits_Property_To_JSON(json_resp,
        JSON_FIELD_REF_LIB_PLANNER_DURATION, (column_value_64/1000));

    /* Content Flags */
    column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_CATCHUP);
    if (column_value == (ULONG)TRUE)
    {
        planner_cont_flags.is_catchup = TRUE;
    }

    column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_OPPV);
    if (column_value == (ULONG)TRUE)
    {
        planner_cont_flags.is_oppv = TRUE;
    }

    column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_IPPV);
    if (column_value == (ULONG)TRUE)
    {
        planner_cont_flags.is_ippv = TRUE;
    }

   column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_STREAMABLE);
   if (column_value == (ULONG)TRUE)
   {
       planner_cont_flags.is_streamable = TRUE;
   }

   column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SIDELOADABLE);
   if (column_value == (ULONG)TRUE)
   {
       planner_cont_flags.is_sideloadable = TRUE;
   }

    /* Creating contentFlags */
    /* [EL]: How to use this column_value... Stored as integer */
    column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_CONTENT_FLAG);

    /* Masking the bit to get the Content advisory value*/
    content_adisory = column_value & 0x0F;

    if(content_adisory != 0)
    {
        FillContentAdvisory(content_adisory, json_resp);
    }

    /* Fill the content flags here */
    DPA_JSON_REF_AddPlannerContFlagsToJSON(&planner_cont_flags, json_resp);

    /* Add Season Id in json response only if its NOT ZERO */
    if (0 != (column_value = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SERIES_ID)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_SEASON_ID, column_value);
    }

    /* Event Media */
    if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_MEDIA)))
    {
        VWS_Format_JSON_Property_To_JSON(json_resp, JSON_REF_FLD_MEDIA,
            (const char *)text_ptr);
    }

    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : FillInstanceChannelObjectForPreparedQuery()
* Description   : Fills the channels schema
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS FillInstanceChannelObjectForPreparedQuery(
                                        VWS_JSON_Context_t *json_resp,
                                        unsigned long long event_ref,
                                        sqlite3_stmt *prepared_stmt,
                                        BOOLEAN is_object_name_required)
{
    UBYTE  temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE  *channel_name = NULL;
    ULONG  col_value_32 = 0;
    UBYTE  channel_no[DPA_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE  sub_genre_string[MAX_STR_LEN] = {0};
    UBYTE  genre = 0;
    UBYTE  sub_genre = 0;
    UBYTE  encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE  href [VWS_MAX_URI_LEN] = {0};
    BOOLEAN is_favorite = FALSE;
    BOOLEAN is_locked = FALSE;

    DIAG_DECLARE_FUNCTION(("FillInstanceChannelObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(is_object_name_required)
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_CHANNEL);
    }

    VWS_JSON_StartObject(json_resp);

    /* Channel Id */
    sprintf((char *)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(event_ref));
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID,
                              (const char *)temp_str);

    /* Channel name */
    if(NULL != (channel_name = (UBYTE *)sqlite3_column_text(prepared_stmt,
                           DPA_REF_PLANNER_SELECT_FIELD_INDEX_CHANNEL_NAME)))
    {
        AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_CHANNEL_NAME,
                (const char*)channel_name);
    }

    /* Add video format */
    col_value_32 = sqlite3_column_int(prepared_stmt,
                               DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_RES_TYPE);
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
    DPA_DB_GetVideoFormatValues((uint32_t)col_value_32, (char *)temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_VIDEO_FORMAT, (const char*)temp_str);

    /* Logical channel number */
    col_value_32 = sqlite3_column_int(prepared_stmt,
                               DPA_REF_PLANNER_SELECT_FIELD_INDEX_CHANNEL_NUMBER);
    APPBASE_Itoa(col_value_32, (UBYTE *)&(channel_no), DECIMAL_BASE);
    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_CHANNEL_NUMBER, (const char *)channel_no);

#ifdef ENABLE_IBSI_SUPPORT
     /* Add Favorite status */
    is_favorite = DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_IS_FAVORITE, col_value_32);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_FAVORITE, is_favorite);

    /* Add Blocked status */
    is_locked = DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_IS_LOCKED, col_value_32);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_BLOCKED, is_locked);

#else
    /* Add Favorite status */
    is_favorite = DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_IS_FAVORITE, col_value_32);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_FAVORITE, is_favorite);

    /* Add Blocked status */
    is_locked = DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_IS_LOCKED, col_value_32);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_BLOCKED, is_locked);
#endif
    /* Add genre information */
    /* Main Genre */
    genre = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_GENRE);
    /* Sub Genre */
    sub_genre = sqlite3_column_int(prepared_stmt,
        DPA_REF_PLANNER_SELECT_FIELD_INDEX_SUB_GENRE);

    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B,
            0, DPA_TEMP_STRING_LENGTH_64B);
    memset_s((void*)sub_genre_string, DPA_TEMP_STRING_LENGTH_64B,
            0, DPA_TEMP_STRING_LENGTH_64B);
    DPA_DB_GetGenreValues((uint32_t)genre, (uint32_t)sub_genre,
                                   (char *)temp_str, (char *)sub_genre_string);
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_GENRES);
    VWS_JSON_StartArray(json_resp);
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_GENRE_NAME,
                                  (const char*)temp_str);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_GENRE_NAME,
                               (const char*)sub_genre_string);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_EndArray(json_resp);

    /* Channel type */
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
    col_value_32 = sqlite3_column_int(prepared_stmt,
                               DPA_REF_PLANNER_SELECT_FIELD_INDEX_SERVICE_TYPE);
    DPA_DB_GetChannelTypeValues(col_value_32, (char *) temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_CHANNEL_TYPE,
                               (const char *) temp_str);

    /* Add Links : Start of channel links */
    {
        VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
        VWS_JSON_StartObject(json_resp); /* start channel -> _links */

        memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
        sprintf((char *)temp_str, "dvb://%x.%x.%x",
                    REF_EXTRACT_CHANNEL_URI(event_ref));
        memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0,
                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)temp_str,
                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                    (char*)encoded_str)))
        {
            FORM_CHANNEL_ID_URL (href, encoded_str);
            VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
                                      (const char*) href, (const char *)HTTP_REQ_GET, false);

            /* favorite and locked links formation */
            DPA_JSON_REF_UTIL_FormFavBlckLinks(json_resp, encoded_str,
            is_favorite, is_locked);

            memset_s ((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
            VWSS_UTIL_GetPlaySessionURL(href, (UBYTE*)"channelId",(UBYTE*)encoded_str);
            VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PLAY_SESSION_URL,
                                       (const char*) href, HTTP_REQ_POST, false);
        }
        VWS_JSON_EndObject(json_resp);
    } /* End of channel links */

    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : EmbedReminderObjectForPreparedQuery()
* Description   : Fills the Embeded object for reminder
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS EmbedReminderObjectForPreparedQuery(
                               VWS_JSON_Context_t *json_resp,
                               char * content_identifier,USHORT book_type,
                               unsigned long long event_ref,
                               sqlite3_stmt *prepared_stmt)
{
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    USHORT                  is_reminder_shown = 0;
    UBYTE                   creation_time[DPA_TEMP_STRING_LENGTH_64B] = {0};
    unsigned long long      column_value_64 = 0;
    UBYTE                   content_instance_id[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE                   device_id[CA_STB_MAX_DATA_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("EmbedReminderObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!content_identifier[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("JSON_REF_PLANNER_FIELD_INDEX_PRGID not found"));
        return DP_API_STATUS_NOT_OK;
    }

    /*start the reminder embedding*/
    /* Forms 'reminder: "id":<value> ' here */
    VWS_JSON_AddItem(json_resp, JSON_REF_LIB_EMBED_LINK_REMINDER);
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID,
                       (const char*)content_identifier);

    VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                       DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);

    sprintf((char *)temp_str, "dvb://%x.%x.%x;%x",
                 REF_EXTRACT_EVENT_URI(event_ref));
    if(EOK != strcpy_s((char*)content_instance_id,
                       DPA_TEMP_STRING_LENGTH_64B, (const char*) temp_str))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("String copy failed!!! for content instance id"));
    }
    /* Fills the content instance id */
    VWS_Format_String_Property_To_JSON(json_resp,
                        JSON_FIELD_REF_LIB_PLANNER_CNT_INST_ID,
                        (const char*)content_instance_id);

    column_value_64 = sqlite3_column_int64(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_START_TIME);
    DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, creation_time);
    is_reminder_shown = sqlite3_column_int(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_REMINDER_SHOWN);

    /* Adds reminderState */
    DPA_JSON_REF_AddReminderStateToJSON(is_reminder_shown, json_resp);

    /* Target devices  */
    if(VWSS_UTIL_GetDeviceId(device_id))
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_TARGET_DEVICES);
        VWS_JSON_StartArray(json_resp);
        VWS_JSON_AddString(json_resp, (const char*)device_id);
        VWS_JSON_EndArray(json_resp);
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("VWSS_UTIL_GetDeviceId failed"));
    }

    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_CREATED,
            (char *)creation_time);
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_LAST_MODIFIED,
            (char *)creation_time);

    AddReminderLinks(json_resp, (char *)content_instance_id, (char *)content_identifier);

    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS EmbedEventBookingObjectForPreparedQuery(
                                 VWS_JSON_Context_t* json_resp,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                UBYTE *content_identifier,
                                sqlite3_stmt *prepared_stmt)
{
    UBYTE                 temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE                 device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    unsigned long long    column_value_64 = 0;
    ULONG                 column_value = 0;
    ULONG                 record_reason = 0;
    UBYTE                 *title = NULL;
    UBYTE                 *instance_id = NULL;
    USHORT                book_type = 0;
    BOOLEAN               is_downloaded = FALSE;
    BOOLEAN               is_recorded = FALSE;
    BOOLEAN               is_failed = FALSE;
    BOOLEAN               is_keep = FALSE;

    DIAG_DECLARE_FUNCTION(("EmbedEventBookingObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!content_identifier[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("JSON_REF_PLANNER_FIELD_INDEX_PRGID not found"));
        return DP_API_STATUS_NOT_OK;
    }

    /* forming booking schema */
    VWS_JSON_AddItem(json_resp, JSON_REF_LIB_EMBED_LINK_BOOKING);
    VWS_JSON_StartObject(json_resp);

    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID,
                            (const char*)content_identifier);

    is_downloaded = (BOOLEAN)sqlite3_column_int(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_DOWNLOAD);

    is_recorded = (BOOLEAN)sqlite3_column_int(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_STRATEGY_RECORD);

    is_failed = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_FAILED);

    book_type = sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_TYPE);

    if(book_type)
    {
        if (is_downloaded)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                      JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                      DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE);
        }
        else
        {
             /* Embed should go as event wise not as series,*/
             /* Reset the bit if series is booked here  */
             book_type &= ~DBP_BOOKING_TYPE_SERIES;
             DPA_JSON_REF_AddEventBookingTypeToJSON(book_type, json_resp);
        }
    }

    is_keep = (BOOLEAN)sqlite3_column_int(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_ISLOCKED);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_KEEP, is_keep);

    if (is_recorded && !is_downloaded)
    {
        column_value = sqlite3_column_int(prepared_stmt,
                                DPA_REF_PLANNER_SELECT_FIELD_INDEX_RECORD_BOOKING_STATUS);
        if (is_failed)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_REF_LIB_PLANNER_REC_STATE, DPA_REF_LIB_STATE_FAILED_VALUE);
        }
        else if (column_value)
        {
            DPA_JSON_REF_AddRecordDownloadStateToJSON(column_value,
                JSON_FIELD_REF_LIB_PLANNER_REC_STATE, json_resp);
        }

        column_value = sqlite3_column_int(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_CONTENT_STATUS);
        if (column_value)
        {
            DPA_JSON_REF_AddContentStateToJSON(column_value,
                JSON_FIELD_REF_LIB_PLANNER_REC_CNT_STATE, json_resp);
        }
    }
    else if (is_downloaded)
    {
        column_value = sqlite3_column_int(prepared_stmt,
            DPA_REF_PLANNER_SELECT_FIELD_INDEX_DOWNLOAD_BOOKING_STATUS);

        if (is_failed)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_STATE, DPA_REF_LIB_STATE_FAILED_VALUE);
        }
        else if (column_value)
        {
            DPA_JSON_REF_AddRecordDownloadStateToJSON(column_value,
                JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_STATE, json_resp);
        }

        column_value = sqlite3_column_int(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_CONTENT_STATUS);
        if (column_value)
        {
            DPA_JSON_REF_AddContentStateToJSON(column_value,
                JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_CNT_STATE, json_resp);
        }
    }

    if(VWSS_UTIL_GetDeviceId(device_id))
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_TARGET_DEVICES);
        VWS_JSON_StartArray(json_resp);
        VWS_JSON_AddString(json_resp, (const char*)device_id);
        VWS_JSON_EndArray(json_resp);
    }

    column_value_64 = sqlite3_column_int64(prepared_stmt,
                      DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_START_TIME);
    if (column_value_64)
    {
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_CREATED, (char *)temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_LAST_MODIFIED, (char *)temp_str);
    }

    if(NULL != (title = (UBYTE *)sqlite3_column_text(prepared_stmt,
                        DPA_REF_PLANNER_SELECT_FIELD_INDEX_TITLE)))
    {
        AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE,
            (const char*)title);
    }

    record_reason = sqlite3_column_int(prepared_stmt,
                     DPA_REF_PLANNER_SELECT_FIELD_INDEX_RECORD_REASON);
    if (is_failed)
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_REC_STOP_REASON);
        VWS_JSON_StartObject(json_resp);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERROR_ID);
        DPA_JSON_REF_AddRecordStopReasonCode(json_resp,
                record_reason);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERRORS);
        VWS_JSON_StartArray(json_resp);
        DPA_JSON_REF_AddRecordStopReasonCode(json_resp,
                record_reason);
        VWS_JSON_EndArray(json_resp);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERROR_DISPLAY_MESSAGE);
        DPA_JSON_REF_AddRecordStopReasonMessage(json_resp,
                record_reason);
        VWS_JSON_EndObject(json_resp);
    }

    if((is_downloaded) && (NULL != (instance_id =
        (UBYTE *)sqlite3_column_text(prepared_stmt,
           DPA_REF_PLANNER_SELECT_FIELD_INDEX_INSTANCE_ID))))
    {
        sprintf((char*) temp_str, "%s", (const char*) instance_id);
    }
    else
    {
        column_value_64 = sqlite3_column_int64(prepared_stmt, DPA_REF_PLANNER_SELECT_FIELD_INDEX_EVENT_REF);
                sprintf((char *)temp_str, "dvb://%x.%x.%x;%x",
                        REF_EXTRACT_EVENT_URI(column_value_64));
    }

    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_REF_LIB_PLANNER_CNT_INST_ID, (const char*)temp_str);

    AddBookingLinks(json_resp, (char *)temp_str, (char *)content_identifier);

    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS FillContentObjectFromSignupDB(
                                        VWS_JSON_Context_t* json_resp,
                                        REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                        sqlite3_stmt *prepared_stmt,
                                        BOOLEAN is_object_name_required,
                                        const char *object_name)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE href [VWS_MAX_URI_LEN] = {0};
    UBYTE episode_link_str[VWS_MAX_URI_LEN] = {0};
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_GROUP_CONTENT_REF content_ref = {0};
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_NONE;
    unsigned long long  column_value_64 = 0;
    XSIGNUP_ID signup_id = ILLEGAL_XSIGNUP_ID;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *title = NULL;
    UBYTE *signup_crid = NULL;
    ULONG series_id = 0;
    USHORT booking_type = 0;
    UBYTE  *text_ptr = NULL;

    DIAG_DECLARE_FUNCTION(("FillContentObjectFromSignupDB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(is_object_name_required)
    {
        VWS_JSON_AddItem(json_resp, object_name);
    }

    do
    {
        /* signup id */
        signup_id = (XSIGNUP_ID)sqlite3_column_int(prepared_stmt,
                                DPA_REF_SIGNUP_SELECT_FIELD_INDEX_AUTOID);
        if(NULL != (signup_crid = (UBYTE *)sqlite3_column_text
            (prepared_stmt, DPA_REF_SIGNUP_SELECT_FIELD_INDEX_CRID)))
        {
            if (SYSTEM_STATUS_IS_OK(status =
                DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid( signup_crid,
                &series_id, &collection_type)))
            {
                content_ref.series_id = &series_id;
                content_ref.signup_id = &signup_id;
                CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                        CU_CONTENT_TYPE_GROUP, &content_ref, content_identifier,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_FIELD_REF_LIB_ID, (const char*)content_identifier);
            }
            else
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,(
                    "DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid failed for SignUp"));
                break;
            }
        }

        /* resource as "content" */
        VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_RESOURCE,
                               JSON_FIELD_REF_LIB_PLANNER_CONTENT);

        /* Content Type : SEASON */
        if ((booking_type = sqlite3_column_int(prepared_stmt,
            DPA_REF_SIGNUP_SELECT_FIELD_INDEX_TYPE)) & DBP_BOOKING_TYPE_SERIES)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                                    JSON_FIELD_REF_LIB_PLANNER_CONTENT_TYPE,
                                    DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE);
        }

        /* title */
        if(NULL != (title = (UBYTE *)sqlite3_column_text(
            prepared_stmt, DPA_REF_SIGNUP_SELECT_FIELD_INDEX_TITLE)))
        {
            if (TRUE == g_dp_configurations.remove_control_chars)
            {
                if (DP_API_STATUS_OK !=  DPA_JSON_REF_UTIL_RemoveControlcharacters(
                            title, temp_str, DPA_TEMP_STRING_LENGTH_64B))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("DPA_JSON_REF_UTIL_RemoveControlcharacters failed.."));
                    return DP_API_STATUS_NOT_OK;
                }
                AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)temp_str);
            }
            else
            {
                AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)title);
            }
        }

        /* Expire time */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                        DPA_REF_SIGNUP_SELECT_FIELD_INDEX_EXPIRE_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REF_LIB_PLANNER_EXP_DATE_TIME, (char *)temp_str);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        if(REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
            DPA_REF_LIB_EMBED_TRANSCODE_SEASON_BOOKING))
        {
            HandleSeriesTranscodeBookingForContentObject(ref_lib_req_params, json_resp, signup_id);
        }
#endif

        /* Event Media */
        if(NULL != (text_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
            DPA_REF_SIGNUP_SELECT_FIELD_INDEX_MEDIA)) && text_ptr[0] != '\0')
        {
            VWS_Format_JSON_Property_To_JSON(json_resp, JSON_REF_FLD_MEDIA, (const char *)text_ptr);
        }

        /* Embed Season booking object */
        if(REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
            DPA_REF_LIB_EMBED_SEASON_BOOKING))
        {
            EmbedSeasonBookingObjectForPreparedQuery(json_resp, prepared_stmt,
                                (UBYTE *)content_identifier, booking_type,
                                JSON_REF_CONTENT_OBJ_FROM_SIGNUP);
        }

        VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_REF_LIB_PLANNER_LINKS);
        VWS_JSON_StartObject(json_resp);

        /*Update the self link ----------- */
        if(!SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"
                " so ignored Self & Season link in response"));
            break;
        }
        else
        {
            FORM_CONTENT_ID_URL(href, encoded_str);
            VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
                (const char*) href, (const char *)HTTP_REQ_GET, false);

            /*Check filter param EMBED and add links accordingly*/
            if(REF_DPA_CHECK_BIT(ref_lib_req_params->embed_links,
                DPA_REF_LIB_EMBED_SEASON_BOOKING))
            {
                /*Clear the previous href details before update*/
                memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);

                FORM_BOOKING_ID_URL (href, encoded_str);
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING,
                    (const char*) href, HTTP_REQ_GET, false);
            }
        }

        /* Episodes Link */
        /*Clear the previous href details before update*/
        memset_s((void*)href, VWS_MAX_URI_LEN, 0, (size_t)VWS_MAX_URI_LEN);
        if (DP_API_STATUS_OK == AddQueryParamsToEpisodeLink(ref_lib_req_params, (int)series_id, episode_link_str))
        {
            FORM_PLANNER_FILTER_URL(href, episode_link_str);
                    VWS_Format_Link_To_JSON (json_resp,
                (const char *)JSON_REF_LIB_EMBED_LINK_EPISODES,
                (const char*) href, (const char *)HTTP_REQ_GET, false);
        }
        VWS_JSON_EndObject(json_resp);
    }while (FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void EmbedSeasonBookingObjectForPreparedQuery(
                                    VWS_JSON_Context_t* json_resp,
                                    sqlite3_stmt *prepared_stmt,
                                    UBYTE *content_identifier,
                                    USHORT booking_type,
                                    UBYTE object_type)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    unsigned long long  column_value_64 = 0;
    UBYTE *title = NULL;

    DIAG_DECLARE_FUNCTION(("EmbedSeasonBookingObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, (const char*)JSON_REF_LIB_EMBED_LINK_BOOKING);
    VWS_JSON_StartObject(json_resp);

    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID,
                                    (const char*)content_identifier);

    if (booking_type & DBP_BOOKING_TYPE_SERIES)
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                                JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                                DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE);
    }

    if(VWSS_UTIL_GetDeviceId(device_id))
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_TARGET_DEVICES);
        VWS_JSON_StartArray(json_resp);
        VWS_JSON_AddString(json_resp, (const char*)device_id);
        VWS_JSON_EndArray(json_resp);
    }

    if (object_type == JSON_REF_CONTENT_OBJ_FROM_PLANNER)
    {
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_START_TIME);
        title = (UBYTE *)sqlite3_column_text(prepared_stmt,
                             DPA_REF_PLANNER_SELECT_FIELD_INDEX_TITLE);
    }
    else
    {
        column_value_64 = sqlite3_column_int64(prepared_stmt,
                            DPA_REF_SIGNUP_SELECT_FIELD_INDEX_BOOKING_TIME);
        title = (UBYTE *)sqlite3_column_text(prepared_stmt,
                            DPA_REF_SIGNUP_SELECT_FIELD_INDEX_TITLE);
    }

    if (column_value_64)
    {
    DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_REF_LIB_PLANNER_CREATED, (char *)temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_REF_LIB_PLANNER_LAST_MODIFIED, (char *)temp_str);
    }

    if(title)
    {
        if (TRUE == g_dp_configurations.remove_control_chars)
        {
            if (DP_API_STATUS_OK !=  DPA_JSON_REF_UTIL_RemoveControlcharacters(
                        title, temp_str, DPA_TEMP_STRING_LENGTH_64B))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_UTIL_RemoveControlcharacters failed.."));
                return DP_API_STATUS_NOT_OK;
            }
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)temp_str);
        }
        else
        {
            AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)title);
        }
    }

    /* Start of Links Objcet */
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);

    /* clear the string and encode */
    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    if(!SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
       MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"
            " so ignored Embed Season link in response"));
    }
    else
    {
        FORM_BOOKING_ID_URL(temp_str, encoded_str);
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_REF_LIB_EMBED_LINK_SEASON_BOOKING,
            (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
    }
    VWS_JSON_EndObject(json_resp);
    /* End of Links Objcet */

    VWS_JSON_EndObject(json_resp);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return ;
}

static SYSTEM_STATUS AddStringToJson(VWS_JSON_Context_t *json, const char *prop_name, const char *prop_val)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
    {
        status = VWS_Handle_Conversions(json, prop_name,
                    (const char*)prop_val, CONVERSION_TYPE_STRING_TO_JSON);
    }
    else
    {
        status = VWS_Handle_Conversions(json, prop_name,
                    (const char*)prop_val, CONVERSION_TYPE_DVB_STRING_TO_JSON);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = DP_API_STATUS_OK;
    }
    else
    {
        status = DP_API_STATUS_NOT_OK;
    }

    return status;
}

#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS DPA_JSON_REF_ExecuteTranscodePreparedQuery(
                                        REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                        sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status = SQLITE_ERROR;
    BOOLEAN transcode_item_found = FALSE;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ExecuteTranscodePreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!resp_cbk || !resp_cbk->ref_lib_req_params ||
        !resp_cbk->json_response || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_ExecuteTranscodePreparedQuery Input Params"));
        return status;
    }

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_INFO(g_dp_diag_segment_id,
               ("For Transcode SQL : No data Available is SUCCESS "));
           status = DP_API_STATUS_OK;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            if(transcode_item_found == FALSE)
            {
                VWS_JSON_AddItem(resp_cbk->json_response, JSON_REF_TRANSCODE_BOOKINGS);
                VWS_JSON_StartArray(resp_cbk->json_response);
                transcode_item_found = TRUE;
            }

            VWS_JSON_AddItem(resp_cbk->json_response, NULL);

            if (DP_API_STATUS_OK != (status =
                FillTranscodeJsonObjectForPreparedQuery(
                    resp_cbk, prepared_stmt)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Transcode Step callback STATUS[0x%x]", status));
               break;
            }
        }
        else
        {
           /* Aborted due to other SQLite errors. */
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Error from SQL Step callback : Step Failed sql_status[%d] ",sqlite_status));
           status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
           break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    if( (status == DP_API_STATUS_OK) && (transcode_item_found == TRUE))
    {
        VWS_JSON_EndArray(resp_cbk->json_response);
    }

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : HandleTranscodeRequest()
* Description   : Handling Transcode Ref request from Planner Callback
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS HandleTranscodeRequest(
                                     VWS_JSON_Context_t* json_resp,
                                     REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                     sqlite3_stmt *prepared_stmt)
{
    REF_LIB_JSON_RESPONSE_CB resp_cbk = {0};
    UBYTE *title_ptr = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("HandleTranscodeRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*Populate program Id, title and booking type from planner query response*/
    resp_cbk.prgId = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_PRGID);

    resp_cbk.booking_type = sqlite3_column_int(prepared_stmt,
                    DPA_REF_PLANNER_SELECT_FIELD_INDEX_BOOKING_TYPE);

    memset_s ((void*)resp_cbk.evt_title, DPA_TEMP_STRING_LENGTH_64B, 0,
        (size_t)DPA_TEMP_STRING_LENGTH_64B);
    if(NULL != (title_ptr = (UBYTE *)sqlite3_column_text(prepared_stmt,
                DPA_REF_PLANNER_SELECT_FIELD_INDEX_TITLE)))
    {
        strncpy_s((char *)resp_cbk.evt_title, sizeof(resp_cbk.evt_title),
            (const char *)title_ptr, strlen((const char *)title_ptr));

        resp_cbk.json_response = json_resp;
        resp_cbk.ref_lib_req_params = ref_lib_req_params;
        status = DPA_JSON_REF_ProcessTranscodeReqWithPreparedQuery(&resp_cbk);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("JSON Response error while transcode processing status[%x] ",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : FillTranscodeJsonObjectForPreparedQuery()
* Description   : Fills the data as per transcode schema
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS FillTranscodeJsonObjectForPreparedQuery(
                                            REF_LIB_JSON_RESPONSE_CB *resp_cbk,
                                            sqlite3_stmt *prepared_stmt)
{
    UBYTE   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE   profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    unsigned long long  column_value_64 = 0;
    UBYTE   *temp_str = NULL;
    ULONG   column_value = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE   trans_err = TRANSCODE_ERR_OK;

    DIAG_DECLARE_FUNCTION(("FillTranscodeJsonObjectForPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialising ref_link_type to INVALID for each time the function is called */
    resp_cbk->ref_lib_req_params->ref_link_type = DPA_LINK_TYPE_INVALID;

    /* Initialising is_series_transcode to FALSE for each time the function is called */
    resp_cbk->is_series_transcode = FALSE;

    /*Add item for transcode booking */
    VWS_JSON_StartObject(resp_cbk->json_response);

    do
    {
        /* Add Transcode Program Id */
        /*  Changed from sqlite3_column_int() to sqlite3_column_int64() for 64bit platform */
        content_ref.program_id = (unsigned char *)sqlite3_column_int64(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_ID);
        if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
            CU_CONTENT_TYPE_PVR, &content_ref,
            content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            VWS_Format_String_Property_To_JSON(resp_cbk->json_response,
                JSON_REF_TRANSCODE_TRANSCODE_ID, (const char*)content_identifier);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("CU_CreateContentIdentifier for transcode failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /*Add Booking type*/
        DPA_JSON_REF_AddEventBookingTypeToJSON(resp_cbk->booking_type,resp_cbk->json_response);

        /*Add Event Title*/
        if(!SYSTEM_STATUS_IS_OK(AddStringToJson(resp_cbk->json_response,
            JSON_FIELD_REF_LIB_PLANNER_TITLE, (const char*)resp_cbk->evt_title)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("AddStringToJson failed for transcode title "));
            break;
        }

        /* Checking TransErr field */
        if(0 != (trans_err = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_TRANS_ERR)))
        {
            DPA_JSON_REF_AddTranscodeBookingStatusToJSON(
                DBP_BOOKING_STATUS_ILLEGAL, resp_cbk->json_response);
            DPA_JSON_REF_AddTranscodeErrorReasonToJSON(trans_err,resp_cbk->json_response);
        }

        /* Add Transcode State */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_STATE);
        if(trans_err == 0)
        {
            DPA_JSON_REF_AddTranscodeBookingStatusToJSON(column_value,resp_cbk->json_response);
            if(E_XTRANSCODE_BOOKING_STATUS_ENDED == column_value)
            {
                SET_BIT_FOR_REF_DPA(resp_cbk->ref_lib_req_params->ref_link_type, DPA_LINK_TYPE_DOWNLOAD);
            }
        }

        /* Add Transcode Content State */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_PARTIAL_CONTENT);
        DPA_JSON_REF_AddTranscodingContentStateToJSON(column_value,resp_cbk->json_response);

        /* Add Transcode Profile */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_TRANSCODE_PROFILE);
        if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetTranscodeProfileName(column_value, profile_name )))
        {
            VWS_Format_String_Property_To_JSON(resp_cbk->json_response,
                JSON_REF_TRANSCODE_TRANSCODE_PROFILE,(const char*) profile_name);
        }

        /* Add Transcode Content Size on disk */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_SIZE_ON_DISK);
        /*Event size on disk converting to bytes from KBs*/
        VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response,
            JSON_REF_TRANSCODE_SIZE_ON_DISK, column_value * NO_OF_BYTES_IN_KILO_BYTES);

        /* Add Transcode Percentage */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_TRANSFORM_PERCENTAGE);
        VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response,
            JSON_REF_TRANSCODE_TRANSFORM_PERCENTAGE, column_value);

        /* Add Transcode Duration */
        column_value_64 = sqlite3_column_int64(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_DURATION);
        /* Convert value (stored in msecs) to seconds */
        VWS_Format_64Bits_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_DURATION, (column_value_64/1000));

        /* Add Transcode Queue Position */
        column_value = sqlite3_column_int(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_QUEUE_POSITION);
        VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_REF_TRANSCODE_QUEUE_POSITION, column_value);

        /* Add Transcode Audio Language */
        if(NULL != (temp_str = (UBYTE *)sqlite3_column_text(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_AUDIO_LANGUAGE)))
        {
            VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_AUDIO_LANGUAGES);
            VWS_JSON_StartArray(resp_cbk->json_response);
            VWS_Format_String_Property_To_JSON(resp_cbk->json_response, NULL, (const char*)temp_str);
            VWS_JSON_EndArray(resp_cbk->json_response);
        }

        /* Add Transcode Subtitle Language */
        if(NULL != (temp_str = (UBYTE *)sqlite3_column_text(prepared_stmt,
            JSON_REF_TRANSCODE_FIELD_INDEX_SUBTITLE_LANGUAGE)))
        {
            VWS_JSON_AddItem(resp_cbk->json_response,JSON_REF_TRANSCODE_SUBTITLE_LANGUAGES);
            VWS_JSON_StartArray(resp_cbk->json_response);
            VWS_Format_String_Property_To_JSON(resp_cbk->json_response, NULL, (const char*)temp_str);
            VWS_JSON_EndArray(resp_cbk->json_response);
        }

        /* Source Program Id */
        resp_cbk->prgId = sqlite3_column_int(prepared_stmt, JSON_REF_TRANSCODE_FIELD_INDEX_PROGRAM_ID);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        /* Transcode SignUp ID */
        resp_cbk->tran_signup_id = sqlite3_column_int(prepared_stmt, JSON_REF_TRANSCODE_FIELD_INDEX_SIGNUP_ID);

        /* Transcode Series ID */
        resp_cbk->tran_series_id = sqlite3_column_int(prepared_stmt, JSON_REF_TRANSCODE_FIELD_INDEX_SERIES_ID);

        /* Is Linked to Transcode Series */
        if(sqlite3_column_int(prepared_stmt, JSON_REF_TRANSCODE_FIELD_INDEX_IS_SERIES_LINKED))
        {
            resp_cbk->is_series_transcode = TRUE;
        }
#endif
    }while(0);

    /*Add links in transcode booking object*/
    if((status == DP_API_STATUS_OK))
    {
        status = FillTranscodeBookingLinks(resp_cbk,content_identifier, FALSE);
    }

    /*Complete Transcode booking object*/
    VWS_JSON_EndObject(resp_cbk->json_response);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS FillTranscodeBookingJsonObjectToContentObject(VWS_JSON_Context_t* json_resp,
                                                                    sqlite3_stmt *prepared_stmt)
{
    UBYTE season_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    CU_GROUP_CONTENT_REF group_content_ref = {0};
    ULONG signup_hdl = 0;
    ULONG series_trans_id =0;
    ULONG season_id =0;
    ULONG transcode_profile = 0;
    UBYTE *temp_str = NULL;

    DIAG_DECLARE_FUNCTION(("FillTranscodeBookingJsonObjectToContentObject"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        series_trans_id = sqlite3_column_int(prepared_stmt,
                                            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TRANSCODE_ID);
        signup_hdl = sqlite3_column_int(prepared_stmt,
                                       JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SRC_ID);
        season_id = sqlite3_column_int(prepared_stmt,
                                            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SERIES_ID);
        group_content_ref.signup_id = (unsigned long *)&series_trans_id;
        group_content_ref.series_id = (unsigned long *)&season_id;
        if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                          CU_CONTENT_TYPE_GROUP, &group_content_ref,
                         season_content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            VWS_JSON_StartObject(json_resp);

            /*Add Booking type*/
            DPA_JSON_REF_AddEventBookingTypeToJSON(DBP_BOOKING_TYPE_SERIES, json_resp);

            status = VWS_Format_String_Property_To_JSON(json_resp,
                                JSON_REF_TRANSCODE_TRANSCODE_ID, (const char*)season_content_identifier);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
            /*"transcodeBooking" Object without id is of no use. break here or return."*/
            return status;
        }

        if(NULL != (temp_str = (UBYTE *)sqlite3_column_text(prepared_stmt,
            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TITLE)))
        {
            status = AddStringToJson(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE,
                (const char*)temp_str);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failure in reading title. Ignore title from transcodeBooking Object."));
        }

        transcode_profile = sqlite3_column_int(prepared_stmt,
                                            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_TRANSCODE_PROFILES);
        if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetTranscodeProfileName(transcode_profile, profile_name )))
        {
            status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_PROFILE,(const char*) profile_name);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failure in reading transcode profile name. Ignore profile name from transcodeBooking Object."));
        }

        if(NULL != (temp_str = (UBYTE *)sqlite3_column_text(prepared_stmt,
            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_AUDIO_LANGUAGE)))
        {
            VWS_JSON_AddItem(json_resp, JSON_REF_TRANSCODE_AUDIO_LANGUAGES);
            VWS_JSON_StartArray(json_resp);
            status = VWS_Format_String_Property_To_JSON(json_resp ,NULL, (const char*)temp_str);
            VWS_JSON_EndArray(json_resp);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failure in reading audio language. Ignore audio language from transcodeBooking Object."));
        }

        if(NULL != (temp_str = (UBYTE *)sqlite3_column_text(prepared_stmt,
            JSON_REF_TRANS_SIGNUP_FIELD_INDEX_SUBTITLE_LANGUAGE)))
        {
            VWS_JSON_AddItem(json_resp, JSON_REF_TRANSCODE_SUBTITLE_LANGUAGES);
            VWS_JSON_StartArray(json_resp);
            status = VWS_Format_String_Property_To_JSON(json_resp, NULL, (const char*)temp_str);
            VWS_JSON_EndArray(json_resp);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failure in reading subtitle language. Ignore subtitle language from transcodeBooking Object."));
        }
    }while(FALSE);

    /*Add links in series transcode booking object*/
    status = FillSeriesTranscodeBookingLinks(json_resp,
            season_id, signup_hdl, series_trans_id);

    /*Complete transcode booking object*/
    VWS_JSON_EndObject(json_resp);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

#endif /* ENABLE_SYNC_AND_GO */


static SYSTEM_STATUS GetEpisodeCount(ULONG series_id,
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                USHORT *episode_count)
{
    DPA_JSON_REF_GET_COUNT_FILTER_PARAMS filter_params = {0};
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT filter_counter = 0;
    USHORT idx = 0;

    DIAG_DECLARE_FUNCTION(("GetEpisodeCount"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    filter_params.srs_id = series_id;
    filter_params.is_failed = 0;
    for (idx = 0; idx < DPA_REF_LIB_STATE_LASTVALUE; idx++)
    {
        if (!REF_DPA_CHECK_BIT(ref_lib_req_params->record_filters.book_state, idx))
        {
            continue;
        }

        switch(idx)
        {
            case DPA_REF_LIB_STATE_NOT_STARTED:
                /* Event recording which are not physically started should not be included in in progress filter.
                Hence, moved DBP_BOOKING_STATUS_STARTING here from DPA_REF_LIB_STATE_IN_PROGRESS case. */
                filter_params.record_status[filter_counter++] = DPA_REF_LIB_STATE_NOT_STARTED;
                filter_params.record_status[filter_counter++] = DBP_BOOKING_STATUS_STARTING;
                break;
            case DPA_REF_LIB_STATE_IN_PROGRESS:
                filter_params.record_status[filter_counter++] = DBP_BOOKING_STATUS_IN_PROGRESS;
                filter_params.record_status[filter_counter++] = DBP_BOOKING_STATUS_ENDING;
            break;

            case DPA_REF_LIB_STATE_ENDED:
                filter_params.record_status[filter_counter++] = DBP_BOOKING_STATUS_ENDED;
                break;

            case DPA_REF_LIB_STATE_SUSPENDED:
                filter_params.record_status[filter_counter++] = DBP_BOOKING_STATUS_SUSPENDED;
                break;
            case DPA_REF_LIB_STATE_FAILED:
                filter_params.is_failed = 1;
            default:
                break;
        }
    }

    if (DP_API_STATUS_OK == DPA_JSON_REF_Planner_GetEventCount(&filter_params,
                                episode_count) && (episode_count != 0))
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
