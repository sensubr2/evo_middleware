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
*  File Name           : dpa_json_ref_content_resp.c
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
#include "apicagen.h"
#include "locator.h"
#include "content_util.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"

#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dp_db_util.h"
#include "event_db.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "db_client_api.h"
#include "dpa_json_util.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_content_instances.h"
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_ref_content.h"
#include "db_dir_cache.h"

#define DPA_JSON_REF_COLUMN_INDEX_0  (0)

static SYSTEM_STATUS GetStringHandleAndExecQuery(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            sqlite3_stmt *prepared_stmt, USHORT string_index,
            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetRowIdAndExecQuery(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            sqlite3_int64 string_handle,
            USHORT string_index, VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetIBSIContentInfo(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            ULONG row_id, USHORT seg_idx,
            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChannelId(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            ULONG row_id);

static SYSTEM_STATUS GetEventStartDateTime(sqlite3_stmt *event_stmt, DB_SEG_INFO *db_seg_info);

SYSTEM_STATUS DPA_JSON_REF_ExecContentReqQuery(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            const char *search_string,
            VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    sqlite3_stmt **str_stmnt_arr = NULL;
    USHORT string_index = 0U;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ExecContentReqQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!search_string)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("qSearch string is NULL"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if ((!content_req_params) && (!json_resp) && (!(content_req_params->string_stmt_handles)) && (!(content_req_params->stmt_handles)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Content req params OR statement handles OR json_resp is NULL"));
        goto Exit;
    }

    str_stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(content_req_params->string_stmt_handles,
                                         REF_IBSI_HDL_STR_DB_EVE,
                                         REF_IBSI_HDL_STR_DB_EVE_QRY_HDL_STR);
    if (!str_stmnt_arr)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("String DB not yet available"));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    VWS_JSON_StartObject(json_resp);
    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_CONTENT);
    VWS_JSON_StartArray(json_resp);

    for (string_index = 0; string_index < REF_IBSI_GET_DB_SEG_COUNT(content_req_params->string_stmt_handles,REF_IBSI_HDL_STR_DB_EVE); string_index++)
    {
        sqlite3_stmt *prepared_stmt = str_stmnt_arr[string_index];
        if (!prepared_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("String DB not available yet at index [%d]",string_index));
            continue;
        }

        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt, CONTENT_SEARCH_QUERY_BIND_IDX_1, REF_CONTENT_SEARCH_TYPE_TITLE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Binding Search Type is failed for string db index[%d] %d",string_index, sql_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (SQLITE_OK != (sql_status = sqlite3_bind_text(prepared_stmt,
            CONTENT_SEARCH_QUERY_BIND_IDX_2, (const char *)search_string,
            strnlen_s((const char *)search_string, DPA_TEMP_STRING_LENGTH_256B), SQLITE_TRANSIENT)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Binding QSearch String is failed for string db index[%d] %d",string_index, sql_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetStringHandleAndExecQuery(content_req_params,
                                                    prepared_stmt, string_index, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Getting String Handle failed"));
        }
        DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);
    }

    VWS_JSON_EndArray(json_resp);
    if (content_req_params->no_of_items_in_result == 0)
    {
        status = DP_API_STATUS_SUCCESS_NO_DATA;
    }

    /* Append count & total at the end of response */
    VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, content_req_params->no_of_items_in_result);
    VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL, content_req_params->total_no_of_items);
    VWS_JSON_EndObject(json_resp);

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*********************************** Static function definitions ***********************************/

static SYSTEM_STATUS GetStringHandleAndExecQuery(REF_CONTENT_REQUEST_PARAMS *content_req_params,
            sqlite3_stmt *prepared_stmt,
            USHORT string_index, VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_int64 string_handle = 0U;
    USHORT sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("GetStringHandleAndExecQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* 1. Get e_string_handle from String table of all segments
    for given qsearch string */
    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("SQLITE_DONE"));
            status = DP_API_STATUS_OK; /*Need to loop on the next DBs*/
            break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Found e_string_handle, get e_row_id"));
            string_handle = sqlite3_column_int64(prepared_stmt, DPA_JSON_REF_COLUMN_INDEX_0);
            status = GetRowIdAndExecQuery(content_req_params,
                        string_handle, string_index, json_resp);
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Step Failed %s", sqlite_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetRowIdAndExecQuery(REF_CONTENT_REQUEST_PARAMS *content_req_params,
             sqlite3_int64 string_handle,
            USHORT string_index, VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt **str_idx_stmnt_arr =NULL;
    ULONG row_id = 0;
    USHORT seg_idx = 0;

    DIAG_DECLARE_FUNCTION(("GetRowIdAndExecQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    str_idx_stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(content_req_params->string_stmt_handles,
                                 REF_IBSI_HDL_STR_DB_EVE,
                                 REF_IBSI_HDL_STR_DB_EVE_QRY_RID_HDL);
    if (!str_idx_stmnt_arr)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("String DB not yet available"));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    /* Start searching for e_row_id from the segment number e_string_handle is found in String Table */
    for (seg_idx = string_index; seg_idx < REF_IBSI_GET_DB_SEG_COUNT(content_req_params->string_stmt_handles,REF_IBSI_HDL_STR_DB_EVE); seg_idx++)
    {
        sqlite3_stmt *prepared_stmt = str_idx_stmnt_arr[seg_idx];
        if (!prepared_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("String DB not available yet at index [%d]",seg_idx));
            continue;
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(prepared_stmt,
                        CONTENT_SEARCH_QUERY_BIND_IDX_1, string_handle)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Binding e_string_handle Failed for index[%d] %d", seg_idx, sqlite_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            /* 2. Find e_row_id from String_Index table of all string db segments
            starting from which segment qsearch string is found */
            sqlite_status = sqlite3_step(prepared_stmt);
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("e_string_handle not available in String_Index[%d] Table", seg_idx));
                status = DP_API_STATUS_OK; /*Need to loop on the next DBs*/
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                row_id = sqlite3_column_int(prepared_stmt, DPA_JSON_REF_COLUMN_INDEX_0);
                if (DP_API_STATUS_OK != (status = GetIBSIContentInfo(content_req_params,
                                            row_id, seg_idx, json_resp)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Getting Content Info Failed"));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Step Failed %s",sqlite_status));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);
        }
    }

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIContentInfo(
            REF_CONTENT_REQUEST_PARAMS *content_req_params,
            ULONG row_id, USHORT seg_idx,
            VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT sqlite_status = SQLITE_ERROR;
    DB_SEG_INFO db_seg_info = {0};
    sqlite3_stmt **event_stmnt_arr = NULL;
    uint32_t old_saved_offset = 0U;
    bool old_firstItem = false;
    uint32_t old_depth = 0U;
    USHORT event_id = 0U;

    DIAG_DECLARE_FUNCTION(("GetIBSIContentInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    event_stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(content_req_params->stmt_handles,
                                 REF_IBSI_HDL_NUM_DB_EVE,
                                 REF_IBSI_HDL_NUM_DB_EVE_QRY_CONTENT);
    if ((!event_stmnt_arr) && (!event_stmnt_arr[seg_idx]))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Binding e_row_id failed for index[%d] %d", seg_idx, sqlite_status));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    sqlite3_stmt *event_stmt = event_stmnt_arr[seg_idx];
    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(event_stmt, CONTENT_SEARCH_QUERY_BIND_IDX_1, row_id)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Binding e_row_id failed for index[%d] %d", seg_idx, sqlite_status));
        goto Exit;
    }

    /* 3. Get content fields from Event table for the e_row_id  found in String_Index table */
    sqlite_status = sqlite3_step(event_stmt);
    if (sqlite_status == SQLITE_DONE)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("e_row_id[%lu] not found in Event[%d] Table", row_id, seg_idx));
        status = DP_API_STATUS_OK;
    }
    else if (sqlite_status == SQLITE_ROW)
    {
        content_req_params->total_no_of_items ++;

        if (!SYSTEM_STATUS_IS_OK(status = GetChannelId(content_req_params, row_id)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Getting channel_id failed"));
            goto Exit;
        }

        if (!SYSTEM_STATUS_IS_OK(status = GetEventStartDateTime(event_stmt, &db_seg_info)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Getting Event Start Date Time Failed"));
            goto Exit;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Got channel_id successfully"));
        event_id = sqlite3_column_int(event_stmt, EVENT_COL_IDX_E_EVENT_ID);
        memset_s(content_req_params->content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        snprintf((char *)content_req_params->content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            "%s;%hx",content_req_params->content_instance_req_info->channel_id,event_id);
        content_req_params->content_instance_req_info->params->start_date_time = db_seg_info.seg_start_time;
        content_req_params->content_instance_req_info->params->event_seg_num = seg_idx;

        /* saving the current offset in json context, as it will
        help to clear the data till this offset to avoid
        json formation error. */
        old_saved_offset = content_req_params->content_instance_req_info->params->json_resp->offset;
        old_firstItem = content_req_params->content_instance_req_info->params->json_resp->firstItem;
        old_depth = content_req_params->content_instance_req_info->params->json_resp->depth;

        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_FillContentInstanceJSONData(
                                                content_req_params->content_instance_req_info,
                                                event_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Getting ContentInstance Details Failed"));
            if (!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                    (content_req_params->content_instance_req_info->params->json_resp, old_saved_offset, old_firstItem,old_depth)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("VWS_JSON_ClearJsonBufferFromOffset for ExcecuteGridScheduleRequest failed"));
               status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            goto Exit;
        }
        VWS_JSON_EndObject(json_resp);
        content_req_params->no_of_items_in_result++;
    }
    else
    {
        /* Aborted due to other SQLite errors. */
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Step Failed for event_stmt query: sqlite_status %d", sqlite_status));
    }

Exit:
    DPA_JSON_REF_UTIL_ClearBindings(event_stmt);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetChannelId(REF_CONTENT_REQUEST_PARAMS *content_req_params,
                                            ULONG row_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SERVICE_REF service_triplet = {0};
    ULONG service_handle = 0;
    sqlite3_stmt **service_seq_stmt = NULL;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *service_stmt = NULL;

    DIAG_DECLARE_FUNCTION(("GetChannelId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    service_seq_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(content_req_params->stmt_handles,
                                 REF_IBSI_HDL_NUM_DB_SSQ,
                                 REF_IBSI_HDL_NUM_DB_SSQ_QRY_TRIPLET);

    if ((!service_seq_stmt) && (!service_seq_stmt[0]))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Service sequence DB is not available"));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    service_stmt = service_seq_stmt[0];
    service_handle = (row_id >> 19);
    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(service_stmt, CONTENT_SEARCH_QUERY_BIND_IDX_1, service_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Binding s_handle[%lu] failed for index status %d", service_handle, sqlite_status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    /* 4. Get service triplet for the given e_row_id */
    sqlite_status = sqlite3_step(service_stmt);

    if (sqlite_status == SQLITE_DONE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("s_handle[%lu] not found in Service Table", service_handle));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
    }
    else if (sqlite_status == SQLITE_ROW)
    {
        service_triplet.original_network_id = sqlite3_column_int(service_stmt, SVC_SEQ_QUERY_BIND_IDX_ON_ID);
        service_triplet.transport_stream_id = sqlite3_column_int(service_stmt, SVC_SEQ_QUERY_BIND_IDX_TS_ID);
        service_triplet.service_id = sqlite3_column_int(service_stmt, SVC_SEQ_QUERY_BIND_IDX_SVC_ID);
        memset_s(content_req_params->content_instance_req_info->channel_id,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        snprintf((char *)content_req_params->content_instance_req_info->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            "dvb://%hx.%hx.%hx", service_triplet.original_network_id,
            service_triplet.transport_stream_id, service_triplet.service_id);
        status = DP_API_STATUS_OK;
    }

Exit:
    DPA_JSON_REF_UTIL_ClearBindings(service_stmt);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetEventStartDateTime(sqlite3_stmt *event_stmt, DB_SEG_INFO *db_seg_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_DIR_SEARCH_PARAMS params = {0};
    sqlite3_int64 key_handle = 0;
    DIAG_DECLARE_FUNCTION(("GetEventStartDateTime"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    key_handle = sqlite3_column_int64(event_stmt, EVENT_COL_IDX_E_KEYHANDLE); /* e_key_handle*/

    params.criteria = DB_DIR_SEARCH_BY_KEYHANDLE;
    params.search_input = (uint32_t)key_handle;
    params.db_type = DIRECTORY_DB_USAGE_TYPE_EVENT_DB;
    params.db_seg_num = DB_DIR_SEARCH_ALL_SEGMENTS;

    /* Fill db_seg_info with the start date time for the given e_key_handle */
    if (!SYSTEM_STATUS_IS_OK(status = DB_DIR_FindSegment(&params, db_seg_info)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("DB_DIR_FindSegment failed. status [0x%x], keyhandle [%llu]", status, key_handle));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
