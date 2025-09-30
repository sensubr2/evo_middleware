/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : middleware-events
*  File Name           : dpa_json_mw_events.c
*  Author              : vnagamai
*  Originated          : 20-Mar-2021
*
*  Description         : getting event's IBSI and PVR info
*
******************************************************************************/
#include <stdlib.h>

    /* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

    /* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apirtc.h"

#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

    /* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

    /* LPS includes */
#include "lpsapi_common.h"

    /* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

    /* VWS includes */
#include "vwss_sp_util.h"

    /* Data Provider includes*/
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

    /* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_channels.h"
#include "dpa_json_ref_content_instances.h"
#include "dpa_json_ref_grid.h"
#include "dpa_json_ref_common.h"
#include "db_dir_cache.h"
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_mw_channels.h"
#include "dpa_json_mw_booking_info.h"
#include "db_dir_cache.h"
#include "db_static_strings_cache.h"

typedef struct _IBSI_STRING_LOCATOR_
{
    USHORT       string_seg_num; /* search upto this segment*/
    sqlite3_stmt **string_seg_list; /*event-string-seg or rich-metadata-string-seg*/
    USHORT       usage_type;       /*event or rich metadata*/
    sqlite_int64 handle;           /*String handle*/
}IBSI_STRING_LOCATOR;

typedef enum _PLANNER_PROP_FIELD_IDX_
{
    PLANNER_PROP_IDX_PROGRAMID,               /* EMD_PLANNER_PROP_PROGRAMID */
    PLANNER_PROP_IDX_STRATEGY_REMIND,         /* EMD_PLANNER_PROP_STRATEGY_REMIND */
    PLANNER_PROP_IDX_STRATEGY_RECORD,         /* EMD_PLANNER_PROP_STRATEGY_RECORD */
    PLANNER_PROP_IDX_BOOKING_TYPE,            /* EMD_PLANNER_PROP_BOOKING_TYPE */
    PLANNER_PROP_IDX_IS_FAILED,               /* EMD_PLANNER_PROP_IS_FAILED */
    PLANNER_PROP_IDX_RECORD_BOOKING_STATUS,   /* EMD_PLANNER_PROP_RECORD_BOOKING_STATUS */
    PLANNER_PROP_IDX_CONTENT_STATUS,          /* EMD_PLANNER_PROP_CONTENT_STATUS */
    PLANNER_PROP_IDX_SERIES_ID,               /* EMD_PLANNER_PROP_SERIES_ID */
    PLANNER_PROP_IDX_SIGNUP_HANDLE            /* EMD_PLANNER_PROP_SIGNUP_HDL_ID */
} PLANNER_PROP_FIELD_IDX;

#define MAX_SQL_STMT_LENGTH (1024)

static SYSTEM_STATUS ParseQueryParams(
                            DPA_JSON_REQUEST_PARAMS *request_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channel_req_params);

static SYSTEM_STATUS GetChannelInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);

static SYSTEM_STATUS BindChannelInfoParams(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS ExecuteChannelInfoRequest(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS GetChannelInfoCB(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS GetEventInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetIBSIEventAndPVRInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            VWS_JSON_Context_t *json_resp,
                            DB_SEG_INFO *db_seg_info_list);

static SYSTEM_STATUS BindIBSIEventParams(
                            ULONG svc_handle,
                            DB_SEG_INFO *temp_list,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS ExecuteIBSIEventAndPVRRequest(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp,
                            USHORT event_index, ULONG seg_start_time);

static SYSTEM_STATUS AddIBSIEventInfoToJSON(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS AddIBSIStringData(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            ULONG event_row_id,
                            ULONG content_id);

static SYSTEM_STATUS GetIBSITitleHandle(
                            REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                            ULONG event_row_id,
                            sqlite_int64 *name_handle,
                            USHORT index);

static SYSTEM_STATUS FillIBSITitleString(
                            REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                            sqlite_int64 name_handle,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);

static SYSTEM_STATUS GetIBSIString(
                            IBSI_STRING_LOCATOR *string_locator,
                            UBYTE *str_value,
                            USHORT max_str_len);

static void ClearBindings(
                            sqlite3_stmt *prep_stmt);

static SYSTEM_STATUS AddPVRInfoToJSON(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);

static SYSTEM_STATUS FormPVRSQLQuery(
                            MHC_REQ_PARAMS *req_params);

int FormPVRJSONResponse(
                            void* pArg,
                            int argc,
                            char** argv,
                            char** azColName);

static SYSTEM_STATUS GetCurrentUTCTimeInSecs(
                            ULONG *time_in_secs);


/**************************************** Global function definitions *******************************************************/
SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetEvents(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status                                    = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp                            = {0};
    NVRAM_ACTIVE_USER active_user                           = {0};
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params           = {0};
    MW_REQ_CHANNELS_REQUEST_PARAMS channels_req_params      = {{0}};
    MW_CONTENT_INSTANCE_REQ_INFO content_instance_req_info  = {{0}};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_MiddlewareApi_GetEvents"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!DPA_JSON_REF_IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_IsValidRequest failed"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    ci_req_params.path = request_params->path;
    ci_req_params.path_length = request_params->path_length;
    ci_req_params.json_resp = &json_resp;

    content_instance_req_info.params = &ci_req_params;

    if(!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_InitJSONResponse(&json_resp, request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResponse failed status[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        ParseQueryParams(request_params, &content_instance_req_info, &channels_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseQueryParams failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetChannelInfo(
                 &channels_req_params, &content_instance_req_info)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetChannelInfo failed status[0x%x]", status));
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK(status =
            GetEventInfo(&channels_req_params, &content_instance_req_info,  &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetEventInfo failed status[0x%x]", status));
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp, status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("MW EVENTINFO JSON RESPONSE:\n %s",
                json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ParseQueryParams(
                            DPA_JSON_REQUEST_PARAMS *request_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channel_req_params)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    const UBYTE     *param_name = NULL;
    const UBYTE     *param_value = NULL;
    USHORT          param_name_len = 0;
    USHORT          param_value_len = 0;
    USHORT          query_offset = 0;
    int             safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("ParseQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialize with Default "events_limit" value */
    channel_req_params->query_locator_info.events_limit = 0;

    if (!request_params->query || request_params->query_length < 1)
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                    request_params->query_length ));
        return status;
    }

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                          request_params->query_length,
                                          &query_offset,
                                          &param_name, &param_name_len,
                                          &param_value, &param_value_len);

        if( !param_value || !param_value_len || !param_name || !param_name_len )
        {
             DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter "
                    "len=%d, name=\"%s\"", param_name_len, param_name));
             status = DP_API_STATUS_INVALID_PARAMETER;
             break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id,("Process parameter len=%u, name=\"%s\","
                                            "value_len=%u, value=\"%s\"",
                                            param_name_len,
                                            param_name,
                                            param_value_len,
                                            param_value));

        if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_EVENTS_LIMIT, param_name_len, safec_ret_status))
        {
            if(!GET_SHORT_INT_PARAMVALUE(param_value,
                &(channel_req_params->query_locator_info.events_limit)) ||
                channel_req_params->query_locator_info.events_limit
                    < REF_MAX_LIMIT_MINIMUM_VALUE  ||
                channel_req_params->query_locator_info.events_limit
                    > REF_MAX_PAGE_ITEMS_COUNT)
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_LCN, param_name_len, safec_ret_status))
        {
            if(!GET_SHORT_INT_PARAMVALUE(param_value,&(channel_req_params->lcn)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_START_TIME,
            param_name_len, safec_ret_status))
        {
            /* start time */
            if (!sscanf((char *)param_value, "%llu",
                    &(content_instance_req_info->params->start_date_time)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else if (content_instance_req_info->params->start_date_time != 0)
            {
                content_instance_req_info->params->start_date_time /= 1000;/* from milli seconds to seconds */
            }
        }
        else
        {
             DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter "
                    "len=%d, name=\"%s\"", param_name_len, param_name));
             status = DP_API_STATUS_INVALID_PARAMETER;
             break;
        }
    }while ((query_offset + 1) < (request_params->query_length));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetChannelInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    REF_IBSI_PREP_STMTS_HANDLE  *ser_event_db_handles = NULL;
    sqlite3_stmt                **prep_stmt_arr = NULL;
    sqlite3_stmt                *prepared_stmt = NULL;
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetChannelInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !content_instance_req_info)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
    }
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
    REF_IBSI_HDL_NUM_SER_ONLY, &ser_event_db_handles)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle status[0x%x]",
        status));
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for Channels total count \n"));
        prep_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_INFO_WITH_LCN);
        prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);

        if (prepared_stmt)
            status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*
        * SQL Query: "SELECT S_SERVICETRIPLET, S_TYPE FROM SERVICE WHERE S_LCN = IFNULL(:1,0)"
        */
        if(!SYSTEM_STATUS_IS_OK(status =
            BindChannelInfoParams(channels_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExecuteChannelInfoRequest(content_instance_req_info, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
    }

    if (ser_event_db_handles)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindChannelInfoParams(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    SQLITE3_STATUS  sql_status = SQLITE_OK;

    DIAG_DECLARE_FUNCTION(("BindChannelInfoParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
    }
    else
    {
        if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
            SQLITE_BIND_IDX_FLD_1 , channels_req_params->lcn)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in SERVICE_QUERY_BIND_IDX_LCN : 0x%x ",sql_status));
        }
    }

    if(sql_status != SQLITE_OK)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExecuteChannelInfoRequest(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS  sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("ExecuteChannelInfoRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!content_instance_req_info || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("SQL Done : No data Available"));
           status = DP_API_STATUS_NO_DATA;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            if (DP_API_STATUS_OK != (status = GetChannelInfoCB(
               content_instance_req_info, prepared_stmt)))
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

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetChannelInfoCB(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt)
{

    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    rsize_t                 app_info_max_len = DPA_TEMP_STRING_LENGTH_256B;
    char                    *p2str = NULL;
    unsigned long long      triplet = 0;
    UBYTE                   *buff = NULL;
    USHORT                  service_type = 0;
    SYSTEMUTIL_CTX_Context  sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item    json_root = NULL;
    char                    *tkn_str = NULL;

    DIAG_DECLARE_FUNCTION(("GetChannelInfoCB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_SERVICETRIPLET)))
    {
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)buff);

        content_instance_req_info->event_ref.original_network_id = (triplet&0xFFFF);
        content_instance_req_info->event_ref.transport_stream_id = ((triplet>>16)&0xFFFF);
        content_instance_req_info->event_ref.service_id = ((triplet>>32)&0xFFFF);

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetChannelInfoCB ONID[%hu] TSID[%hu] SID[%hu] ",
                            content_instance_req_info->event_ref.original_network_id,
                            content_instance_req_info->event_ref.transport_stream_id,
                            content_instance_req_info->event_ref.service_id));

        service_type = sqlite3_column_int(prepared_stmt, MW_CHANNELS_COL_IDX_S_TYPE);
        content_instance_req_info->is_hd = (service_type == SRVC_TYPE_AVC_HD_DIGITAL_TV) || (service_type == SRVC_TYPE_MPEG2_HD_DIGITAL_TV);
        content_instance_req_info->is_4K = service_type == SRVC_TYPE_HEVC_DIGITAL_TV;
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("is_hd[%d] is_4K[%d]", content_instance_req_info->is_hd, content_instance_req_info->is_4K));
    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(content_instance_req_info->params->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(content_instance_req_info->params->json_resp, JSON_FLD_ITEMS)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem for JSON_FLD_ITEMS Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(content_instance_req_info->params->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartArray Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(content_instance_req_info->params->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
    }

    /* App Info */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_APPINFO)))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetChannelInfoCB MW_CHANNELS_COL_IDX_S_APPINFO buff:%s",buff));
        /*
         * Example: For netflix app, S_APPINFO has the value {"uri":"appId:Netflix"}
         */
        json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                (char*)buff);
        if (!json_root)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("json root is empty"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                json_root, JSON_STRING_APP_URI,
                (void *)temp_str)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("PARAM \"uri\" is not found "));
        }
        else
        {
            /* extracting appId */
            tkn_str = (UBYTE *)strtok_s((char*)temp_str, (rsize_t *)&app_info_max_len, (const char*)COLON, &p2str);
            do {
                tkn_str = (UBYTE *)strtok_s(NULL, (rsize_t *)&app_info_max_len, (const char*)COLON, &p2str);
                if (tkn_str != NULL)
                {
                    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                        (const char *)JSON_FLD_APP_ID, (const char *)tkn_str)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON Failed "));
                    }
                }
            } while(0);
        }
        /* isApp */
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                    (const char *)JSON_FLD_IS_APP, true)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
        }
        /* app_title */
        if(NULL != (buff =
            (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_NAME)))
        {
            ;
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Handle_Conversions(content_instance_req_info->params->json_resp, JSON_FLD_CHANNEL_NAME,
                                                    (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Handle_Conversions Failed "));
            }
        }
    }
    /* end object and end array will be called in GetEventInfo() after event info is added to the response JSON */

    if (json_root)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            sysutil_ctx = NULL;
        }
        json_root = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetEventInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status            = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status    = SQLITE_ERROR;
    NDS_TIME nds_time               = {0};
    DB_SEG_INFO *db_seg_info_list   = NULL;

    DIAG_DECLARE_FUNCTION(("GetEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!channels_req_params || !content_instance_req_info || !json_resp)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
            status =  DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (content_instance_req_info->params->start_date_time == 0)
        {
            if (OK == APIGetUtcNdsCurrentTime(&nds_time))
            {
                content_instance_req_info->params->start_date_time = MJD_TO_EPOCH(nds_time.mjd) + nds_time.mutc;
            }
            else
            {
                break;
            }
        }

        if (content_instance_req_info->params->duration== 0)
        {
            content_instance_req_info->params->duration = REF_GRID_TIME_MAX_LIMIT_DEFAULT_VALUE;
        }

        /* status check is avoided, there could be case even before directory db acquisition grid query is fired.
                Instead of sending error, atleast channel response is sent*/
        DB_DIR_GetSegmentInfo(content_instance_req_info->params->start_date_time,
                             (content_instance_req_info->params->start_date_time + content_instance_req_info->params->duration),
                             &db_seg_info_list);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                        JSON_STRING_LCN, channels_req_params->lcn)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON for JSON_STRING_LCN Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_FLD_ITEMS)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem for JSON_FLD_ITEMS Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartArray Failed "));
        }

        /* Not checking the status of schedule output . Even if schedule information is missing channel information is sent*/
        if ((db_seg_info_list) && (db_seg_info_list->total_segs != 0))
        {
            GetIBSIEventAndPVRInfo(channels_req_params, content_instance_req_info, json_resp, db_seg_info_list);
            status = DP_API_STATUS_OK;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndArray Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndArray Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
        }

        if (db_seg_info_list)
        {
            DB_DIR_DelSegList((void **)&db_seg_info_list);
        }
    }while(0);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIEventAndPVRInfo(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            VWS_JSON_Context_t *json_resp,
                            DB_SEG_INFO *db_seg_info_list)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    ULONG                       svc_handle = 0U;
    REF_IBSI_PREP_STMTS_HANDLE  *ser_event_db_handles = NULL;
    sqlite3_stmt                **stmnt_arr = NULL;
    sqlite3_stmt                **event_stmnt_arr = NULL;
    SERVICE_REF                 serv_ref = {0};
    DB_SEG_INFO                 *temp_list = NULL;

    DIAG_DECLARE_FUNCTION(("GetIBSIEventAndPVRInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    do
    {
        status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(REF_IBSI_HDL_NUM,&ser_event_db_handles);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("error getting free service,event db handle"));
            break;
        }
        stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,\
                                                     REF_IBSI_HDL_NUM_DB_SSQ,\
                                                     REF_IBSI_HDL_NUM_DB_SSQ_QRY_HDL);

        event_stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,\
                                         REF_IBSI_HDL_NUM_DB_EVE,\
                                         REF_IBSI_HDL_NUM_DB_EVE_QRY_CURRENT_EVENT);

        if(!stmnt_arr || !event_stmnt_arr)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("service,event db statements not yet prepared. stmnt_arr[0x%x], event_stmnt_arr[0x%x]",
                stmnt_arr,event_stmnt_arr));
            status = DP_API_STATUS_NO_DATA;
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }

        serv_ref.original_network_id = content_instance_req_info->event_ref.original_network_id;
        serv_ref.transport_stream_id = content_instance_req_info->event_ref.transport_stream_id;
        serv_ref.service_id = content_instance_req_info->event_ref.service_id;
        /*
        * SQL Query: "SELECT s_handle FROM %s%sService WHERE s_network_id=(:1) AND s_ts_id=(:2) AND s_service_id=(:3)"
        */
        status = DPA_JSON_REF_UTIL_GetServiceHandle(stmnt_arr[0], serv_ref, &svc_handle);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting service handle [%d]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }
        content_instance_req_info->params->stmt_handle = (void *)ser_event_db_handles;

        temp_list = db_seg_info_list;

        /*check for temp_list in initial stage */
        while (temp_list != NULL)
        {
            sqlite3_stmt *grid_stmt = event_stmnt_arr[temp_list->seg_num];

            if(!grid_stmt)
            {
                /* Need to prepare the statement again once the infra for preparing statements depending on segments is available */
                DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at event index [%d]",temp_list->seg_num));
                status = DP_API_STATUS_NO_DATA;
                temp_list = temp_list->next;
                continue;
            }

            /*Last segment day offset is given maximum offset in order not to miss out day cross over of the segment.
                    For initial segmetns before last segment , day_offset is given segment duration offset in order to avoid duplicates*/

            if (!temp_list->next)
            {
                temp_list->day_offset = 0x7FFFF;
            }
            /*
            * SQL Query: "SELECT "CONTENT_FIELDS" FROM %s%sEvent where
            * (e_row_id > :1) AND (e_row_id <= :2) AND ((e_row_id - event.e_duration) < :3)"
            */
            if(!SYSTEM_STATUS_IS_OK(status =
                BindIBSIEventParams(svc_handle , temp_list, grid_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Opearation failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =
                ExecuteIBSIEventAndPVRRequest(content_instance_req_info, grid_stmt, json_resp, temp_list->seg_num, temp_list->seg_start_time)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
            }
            temp_list = temp_list->next;
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting event row [%d]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }

        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }while(0);


    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindIBSIEventParams(
                            ULONG svc_handle,
                            DB_SEG_INFO *temp_list,
                            sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS  sql_status = SQLITE_OK;
    ULONG           start_rowid = 0;
    ULONG           max_rowid = 0;

    DIAG_DECLARE_FUNCTION(("BindIBSIEventParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    start_rowid = (svc_handle << 19)| temp_list->st_time_offset;
    max_rowid = (svc_handle << 19)| temp_list->day_offset;

    if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        CONTENT_QUERY_BIND_IDX_START_ROWID, start_rowid)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in binding CONTENT_QUERY_BIND_IDX_START_ROWID : %x ",sql_status));
    }
    else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        CONTENT_QUERY_BIND_IDX_MAX_ROWID, max_rowid)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in binding CONTENT_QUERY_BIND_IDX_MAX_ROWID : %x ",sql_status));
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExecuteIBSIEventAndPVRRequest(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp,
                            USHORT event_index, ULONG seg_start_time)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    USHORT          sqlite_status = SQLITE_ERROR;
    uint32_t        old_saved_offset = 0U;
    bool            old_firstItem = false;
    uint32_t        old_depth = 0U;
    USHORT          event_id = 0U;

    DIAG_DECLARE_FUNCTION(("ExecuteIBSIEventAndPVRRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Grid SQL Done : No data Available"));
           status = DP_API_STATUS_NO_DATA;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            content_instance_req_info->params->start_date_time = seg_start_time;
            content_instance_req_info->params->event_seg_num = event_index;

            /* saving the current offset in json context, as it will
                        help to clear the data till this offset to avoid
                        json formation error.
                        Schedule info is optional.*/
            old_saved_offset = content_instance_req_info->params->json_resp->offset;
            old_firstItem = content_instance_req_info->params->json_resp->firstItem;
            old_depth = content_instance_req_info->params->json_resp->depth;

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject Failed "));
            }
            else if (DP_API_STATUS_OK != (status = AddIBSIEventInfoToJSON(
                                              content_instance_req_info, prepared_stmt)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("AddIBSIEventInfoToJSON failed STATUS[0x%x].\
                        clearing buffer, going back to saved offset.", status));
               if(!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                    (content_instance_req_info->params->json_resp, old_saved_offset, old_firstItem,old_depth)))
               {
                   DIAG_LOG_ERROR(g_dp_diag_segment_id,
                       ("VWS_JSON_ClearJsonBufferFromOffset for ExecuteIBSIEventAndPVRRequest failed"));
                   status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
               }
               break;
            }
            else if (DP_API_STATUS_OK != (status = AddPVRInfoToJSON(
                                              content_instance_req_info)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("AddPVRInfoToJSON failed STATUS[0x%x]", status));
               break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject Failed "));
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
    } while (FALSE);

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS AddIBSIEventInfoToJSON(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            sqlite3_stmt *prepared_stmt)
{
    unsigned long long  row_id = 0;
    ULONG               event_id = 0;
    unsigned long long  int_value_64 = 0;
    ULONG               col_value_32 = 0;
    ULONG               duration = 0;
    ULONG               start_day_offset = 0;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    ULONG               content_id = 0U;
    unsigned long long  int_content_start_time_64 = 0;
    unsigned long long  int_content_end_time_64   = 0;
    NDS_TIME            nds_start_time = {0};

    DIAG_DECLARE_FUNCTION(("AddIBSIEventInfoToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!content_instance_req_info || !prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        duration = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_DURATION); /* E_DURATION */
        row_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_MY_ROW_ID); /* MY_ROWID or e_row_id*/
        start_day_offset = content_instance_req_info->params->start_date_time - duration;
        int_value_64 = (row_id & 524287) + start_day_offset;
        int_content_start_time_64 = int_value_64;
        int_content_end_time_64   = int_value_64+duration;

        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("AddIBSIEventInfoToJSON : Content_start_time, end [%lld][%lld]",
                                            int_content_start_time_64, int_content_end_time_64));
        content_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_CONTENT_ID);
        col_value_32 = 0U;

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("AddIBSIEventInfoToJSON : content_id [0x%x]",content_id));

        /* Need to form content id based on event id and service handle
           if content id does not exist from the event segment database */
        if(content_id == 0)
        {
            event_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_EVENT_ID);

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("AddIBSIEventInfoToJSON : row_id [0x%x] event_id [0x%x]",row_id, event_id));

            /* its basically s_handle |  event_id. we take the s_handle from row_id.
             * If e_content_id is not present then need to form via above logic
             */
            content_id = ((((row_id & 0xFFFFFFFF) >> 19) << 19)| (event_id & 0xFFFF) ) ;

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("AddIBSIEventInfoToJSON : content id from eventid and service handle [0x%x]",content_id));
        }
        if(!SYSTEM_STATUS_IS_OK(status = AddIBSIStringData(
                                content_instance_req_info,
                                (ULONG)row_id,
                                content_id)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("AddIBSIStringData Failed status[0x%x]",status));
        }

        if (OK != APIAnsiTimeTypeToNdsTime((const ULONG *)&int_value_64, &nds_start_time))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("APIAnsiTimeTypeToNdsTime failed.."));
        }
        else
        {
            VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                (const char *)JSON_FLD_START_TIME, ConvertNdsTimeToTimeStamp(&nds_start_time));
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                (const char *)JSON_FLD_DURATION, duration)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_PARENTALRATING);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                (const char *)JSON_FLD_PARENTAL_RATING, col_value_32)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
        }

        content_instance_req_info->series_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_GROUP_ID);

        if (content_instance_req_info->is_hd == true)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                    (const char *)JSON_FLD_IS_HD, true)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
            }
        }
        if (content_instance_req_info->is_4K == true)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
                                                    (const char *)JSON_FLD_IS_4K, true)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
            }
        }
        status = DP_API_STATUS_OK;
    } while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS AddIBSIStringData(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            ULONG event_row_id,
                            ULONG content_id)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    sqlite_int64                name_handle = 0U;
    REF_IBSI_PREP_STMTS_HANDLE  *string_db_handles = NULL;

    DIAG_DECLARE_FUNCTION(("AddIBSIStringData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL_STR,
                            &string_db_handles);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string db handle [0x%x]",status));
            break;
        }
        status = GetIBSITitleHandle(string_db_handles,event_row_id, &name_handle,
                                         content_instance_req_info->params->event_seg_num);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string handles[0x%x]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(string_db_handles);
            break;
        }
         status = FillIBSITitleString(string_db_handles, name_handle, content_instance_req_info);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string rows[0x%x]",status));
        }
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(string_db_handles);
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSITitleHandle(
                            REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                            ULONG event_row_id,
                            sqlite_int64 *name_handle,
                            USHORT index)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NO_DATA;
    USHORT          sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *seg_prep_stmt = NULL;

    DIAG_DECLARE_FUNCTION(("GetIBSITitleHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if (index >= REF_IBSI_GET_DB_SEG_COUNT(string_db_handles,REF_IBSI_HDL_STR_DB_EVE))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("String segment unavailable at index [%d]",index));
            break;
        }

        seg_prep_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,REF_IBSI_HDL_STR_DB_EVE,REF_IBSI_HDL_STR_DB_EVE_QRY_HDL_RID)[index];
        if (!seg_prep_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at index [%d]",index));
            break;
        }
        /*
        * SQL Query: "SELECT e_row_id,e_string_handle_for_name,e_string_handle_for_synopsis from %s%sString_Index where e_row_id=(:1)"
        */
        if (SQLITE_OK != sqlite3_bind_int(seg_prep_stmt, 1, event_row_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed. event_row_id[%lu]",event_row_id));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        sqlite_status = sqlite3_step(seg_prep_stmt);
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("string handles not found for event row id [%lu]",event_row_id));
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            status = DP_API_STATUS_OK;
            *name_handle = sqlite3_column_int64(seg_prep_stmt, 1);
            DIAG_LOG_INFO(g_dp_diag_segment_id,("found string handle for title[%llu] for event row id[%lu]",
               *name_handle,event_row_id));
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        ClearBindings(seg_prep_stmt);
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FillIBSITitleString(
                            REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                            sqlite_int64 name_handle,
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    UBYTE               str_val[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE               temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    IBSI_STRING_LOCATOR string_locator = {0};

    DIAG_DECLARE_FUNCTION(("FillIBSITitleString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("namehandle [%llu]",name_handle));

    do
    {
        string_locator.handle = name_handle;
        string_locator.usage_type = DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB;
        string_locator.string_seg_list = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,REF_IBSI_HDL_STR_DB_EVE,REF_IBSI_HDL_STR_DB_EVE_QRY_STR_HDL);
        string_locator.string_seg_num =REF_IBSI_GET_DB_SEG_COUNT(string_db_handles,REF_IBSI_HDL_STR_DB_EVE);

        if(SYSTEM_STATUS_IS_OK(status = GetIBSIString(&string_locator, str_val, DPA_TEMP_STRING_LENGTH_256B)))
        {
            if (TRUE == g_dp_configurations.remove_control_chars)
            {
                if (DP_API_STATUS_OK !=  DPA_JSON_REF_UTIL_RemoveControlcharacters(
                            str_val, temp_str, DPA_TEMP_STRING_LENGTH_256B))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("DPA_JSON_REF_UTIL_RemoveControlcharacters failed.."));
                    return DP_API_STATUS_NOT_OK;
                }
            }
            else
            {
                strncpy_s((char *)temp_str, DPA_TEMP_STRING_LENGTH_256B, str_val,
                                strnlen_s(str_val, DPA_TEMP_STRING_LENGTH_256B));
            }

            if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
            {
                VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                   (const char *)JSON_FLD_TITLE, (const char *)temp_str, CONVERSION_TYPE_STRING_TO_JSON);
            }
            else
            {
                VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                   (const char *)JSON_FLD_TITLE, (const char *)temp_str, CONVERSION_TYPE_DVB_STRING_TO_JSON);
            }
        }
        else if(DP_API_STATUS_NO_DATA != status)
        {
            break;
        }
    }while(0);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIString(
                            IBSI_STRING_LOCATOR *string_locator,
                            UBYTE *str_value,
                            USHORT max_str_len)
{
    SYSTEM_STATUS       status = DP_API_STATUS_NO_DATA;
    USHORT              sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *string_stmt = NULL;
    UBYTE               *tmp_str = NULL;
    DB_DIR_SEARCH_PARAMS params = {0};
    DB_SEG_INFO         string_seg_info = {0};
    char                db_name[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    char                db_ext[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    int                 log_index = 0;

    DIAG_DECLARE_FUNCTION(("GetIBSIString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("string handle [%llu]",string_locator->handle));
    params.criteria = DB_DIR_SEARCH_BY_KEYHANDLE;
    params.search_input = (uint32_t)string_locator->handle;
    params.db_type = (uint32_t)string_locator->usage_type;
    params.db_seg_num = string_locator->string_seg_num;
    if (!SYSTEM_STATUS_IS_OK(DB_DIR_FindSegment(&params,&string_seg_info)))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("string handle[%llu] not available in any segment for DB type[%u].",
            string_locator->handle,string_locator->usage_type));
    }
    else if(!string_seg_info.downloaded)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("segment containing string handle[%llu] is not yet downloaded.",
            string_locator->handle,string_locator->usage_type));
    }
    else
    {
        /*To get logical Index */

        if (2 == sscanf((const char *)string_seg_info.file_name,"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
        {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
            sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&log_index);

            if(!(string_stmt = string_locator->string_seg_list[log_index]))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Statement is not prepared, DB \
                                is probably not attached yet at index [%d]",log_index));
            }
            else if (SQLITE_OK != sqlite3_bind_int64(string_stmt, 1, string_locator->handle))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
                  status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                /*
                * SQL Query: "SELECT e_string FROM %s%sString WHERE e_string_handle = (:1)"
                */
                sqlite_status = sqlite3_step(string_stmt);
                if (sqlite_status == SQLITE_DONE)
                {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,("string value not available in segment[%d].\
                          Directory DB is not in sync.",string_seg_info.seg_num));
                }
                else if (sqlite_status == SQLITE_ROW)
                {
                    tmp_str = (UBYTE*)sqlite3_column_text(string_stmt,0);
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("handle[%llu], string[%s]",string_locator->handle,tmp_str));
                    status = (ERR_IS_OK(strncpy_s((char *)str_value,max_str_len,(const char *)tmp_str,
                                    strnlen_s((const char*)tmp_str,max_str_len-1)))?
                                DP_API_STATUS_OK:
                                DP_API_STATUS_INTERNAL_SERVER_ERROR);
                }
                else
                {
                    /* Aborted due to other SQLite errors. */
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unrecognised DB name [%s]. Valid DB name pattern is : [A-Za-z(_-)0-9].\%[db]",
                string_seg_info.file_name));
        }
    }

    ClearBindings(string_stmt);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void ClearBindings(
                            sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}

static SYSTEM_STATUS AddPVRInfoToJSON(
                            MW_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    MHC_REQ_PARAMS  req_resp_params = {0};

    DIAG_DECLARE_FUNCTION(("AddPVRInfoToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!content_instance_req_info)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (NULL == (req_resp_params.sql_stmt = DPA_JSON_Malloc(MAX_SQL_STMT_LENGTH)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Malloc failed for sql_stmt "));
            break;
        }
        req_resp_params.data_available = FALSE;
        req_resp_params.start_time = 0;
        req_resp_params.json_resp = content_instance_req_info->params->json_resp;
        req_resp_params.event_ref.original_network_id = content_instance_req_info->event_ref.original_network_id;
        req_resp_params.event_ref.transport_stream_id = content_instance_req_info->event_ref.transport_stream_id;
        req_resp_params.event_ref.service_id = content_instance_req_info->event_ref.service_id;
        if (!SYSTEM_STATUS_IS_OK((status = FormPVRSQLQuery(&req_resp_params))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("FormPVRSQLQuery failed status[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_Planner_ExecuteQuery(req_resp_params.sql_stmt,
                (sqlite3_callback)FormPVRJSONResponse, (void *)&req_resp_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_Planner_ExecuteQuery failed status[0x%x]", status));
        }
        else if(req_resp_params.series_id == INVALID_SERIES_ID && DPA_JSON_IsSeriesExists(content_instance_req_info->series_id))
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(req_resp_params.json_resp,
                                                    JSON_STRING_IS_SERIES_BOOKING, TRUE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Bool_Property_To_JSON Failed "));
            }
        }
        if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(req_resp_params.sql_stmt)))
        {
            req_resp_params.sql_stmt = NULL;
        }
        status = DP_API_STATUS_OK;
    } while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FormPVRSQLQuery(
                            MHC_REQ_PARAMS *req_params)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    USHORT              query_count = 0;
    UBYTE               *stmt = req_params->sql_stmt;
    unsigned long long  triplet = 0;
    ULONG               time_in_secs = 0;

    DIAG_DECLARE_FUNCTION(("FormPVRSQLQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += sprintf((char*)stmt, "SELECT ");

    /* This select field index should be in sync with Clbk function switch case */
    query_count += sprintf((char*)(stmt + query_count), "%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SIGNUP_HDL_ID));

    query_count += sprintf((char*)(stmt + query_count), " FROM %s",
        (const char*)PLANNER_TABLE_NAME);

    query_count += sprintf((char*)(stmt + query_count), " WHERE (%s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(stmt + query_count), " OR %s=1)",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
    query_count += sprintf((char*)(stmt + query_count), " AND %s=0",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DELETED));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=0",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TEMP_BOOKED));

    /* triplet */
    triplet = ((unsigned long long)req_params->event_ref.original_network_id) |
              ((unsigned long long)req_params->event_ref.transport_stream_id << 16) |
              ((unsigned long long)req_params->event_ref.service_id << 32);

    query_count += sprintf((char*)(stmt + query_count),
        " AND ((%s)&0xFFFFFFFFFFFF) = %llu",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF),
        triplet);

    /*  getting current time if starttime is 0. as application expects
        current event booking info for specified service */
    if (req_params->start_time == 0)
    {
        if (DP_API_STATUS_OK == (status = GetCurrentUTCTimeInSecs(&time_in_secs)))
        {
            query_count += sprintf((char*)(stmt + query_count),
                " AND (%s <= %lu) AND ((%s + (%s/1000)) >= %lu) ",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
            time_in_secs,
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION), /* converting to SECS from MS */
            time_in_secs);
        }
    }
    else
    {
        query_count += sprintf((char*)(stmt + query_count), " AND %s = %lld",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
        req_params->start_time);
    }

    /* when event is booked as standalone and as well as series, planner db contains two entry with
    booking type explicit and series. so explicit has higher priority and user initiated
    the options(series booking options) should align with eplicit event. so adding below condition */
    query_count += sprintf((char*)(stmt + query_count), " ORDER BY %s ASC LIMIT 1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    DIAG_LOG_INFO(g_dp_diag_segment_id,("SQL query to get booking info from start time and service ref: \n[%s]", stmt));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

int FormPVRJSONResponse(
                            void* pArg,
                            int argc,
                            char** argv,
                            char** azColName)
{
    MHC_REQ_PARAMS  *params = (MHC_REQ_PARAMS *)pArg;
    BOOLEAN         rec_failed = FALSE;
    USHORT          rec_state = DBP_BOOKING_STATUS_ILLEGAL;
    USHORT          rec_cont_state = DBP_CONTENT_STATUS_ILLEGAL;
    USHORT          b_type = DBP_BOOKING_TYPE_UNDEF;
    USHORT          sgn_hdl = 0;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("FormPVRJSONResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    params->data_available = TRUE;
    rec_failed = atoi(argv[PLANNER_PROP_IDX_IS_FAILED]);

    if (argv[PLANNER_PROP_IDX_CONTENT_STATUS])
    {
        rec_cont_state = atoi(argv[PLANNER_PROP_IDX_CONTENT_STATUS]);
    }

    if (argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS])
    {
        rec_state = atoi(argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS]);
    }

    if (argv[PLANNER_PROP_IDX_BOOKING_TYPE])
    {
        b_type = atoi(argv[PLANNER_PROP_IDX_BOOKING_TYPE]);
    }

    if (argv[PLANNER_PROP_IDX_SIGNUP_HANDLE])
    {
        sgn_hdl = atoi(argv[PLANNER_PROP_IDX_SIGNUP_HANDLE]);
    }

    if (argv[PLANNER_PROP_IDX_SERIES_ID])
    {
        params->series_id = atoi(argv[PLANNER_PROP_IDX_SERIES_ID]);
    }

    DPA_JSON_AddEventBookingTypeToJSON(b_type, sgn_hdl, params);

    if (rec_failed)
    {
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(params->json_resp,
                                                JSON_STRING_REC_STATE, JSON_STRING_FAILED)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON Failed "));
        }
    }
    else
    {
        DPA_JSON_FillRecordingState(rec_state, params->json_resp);
    }

    DPA_JSON_REF_AddContentStateToJSON(rec_cont_state,
                                    JSON_STRING_REC_CONT_STATE,
                                    params->json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetCurrentUTCTimeInSecs(
                            ULONG *time_in_secs)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time = {};

    DIAG_DECLARE_FUNCTION(("GetCurrentUTCTimeInSecs"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (OK != APIGetUtcNdsCurrentTime(&nds_time))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("getting time from APIGetUtcNdsCurrentTimeInMs failed.."));
    }
    else if (OK != APINdsTimeToAnsiTimeType(&nds_time, time_in_secs))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("failed while converting nds time to ansi time.."));
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Current time in SECS[%lu]", *time_in_secs));
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

