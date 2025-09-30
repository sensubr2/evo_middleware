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
*  Task/Module Name    : middleware-channels
*  File Name           : dpa_json_mw_channels.c
*  Author              : vnagamai
*  Originated          : 22-Feb-2021
*
*  Description         : getting channels info from db_service.db
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"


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

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"
#include "service_db_cfg.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_channels.h"
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_mw_channels.h"

/************* Static function declarations **********************************/

static SYSTEM_STATUS ParseQueryParams(
                            DPA_JSON_REQUEST_PARAMS *request_params,
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params);

static SYSTEM_STATUS GetChannelsCount(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChannelOffset(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChannelItems(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS BindChannelsRequestItems(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS BindServiceTypeValuesToQuery(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS ExecuteChannelsRequest(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp,
                            SYSTEM_STATUS (*sql_response_for_prepared_query)
                                (MW_REQ_CHANNELS_REQUEST_PARAMS *, sqlite3_stmt *, VWS_JSON_Context_t *));

static SYSTEM_STATUS GetChannelsCountCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChannelOffsetCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChannelItemsCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp);

/************* Global function definitions **********************************/

SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetChannelsList(
                            DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_NOT_OK;
    MW_REQ_CHANNELS_REQUEST_PARAMS  channels_req_params = {{0}};
    VWS_JSON_Context_t              json_resp = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetChannelsList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!DPA_JSON_REF_IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_IsValidRequest failed"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_InitJSONResponse(&json_resp, request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResponse failed status[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        ParseQueryParams(request_params, &channels_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseChannelsRequestQueryParams failed status[0x%x]", status));
    }
    else
    {
        channels_req_params.url_query_params = request_params;

        status = GetChannelsCount(&channels_req_params, &json_resp);
        if(SYSTEM_STATUS_IS_OK(status) || (status == DP_API_STATUS_NO_DATA))
        {
            if(channels_req_params.query_locator_info.total_items == 0)
            {
                status = DP_API_STATUS_SUCCESS_NO_DATA;
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("GetChannelsCount failed for CHANNELS "
                           "COUNT status[0x%x]", status));
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
         if(!SYSTEM_STATUS_IS_OK(status = GetChannelOffset(&channels_req_params, &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetChannelOffset failed for CHANNELS "
              "OFFSET status[0x%x]", status));
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
         if(!SYSTEM_STATUS_IS_OK(status = GetChannelItems(&channels_req_params, &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetChannelItems failed for CHANNELS "
              "DATA status[0x%x]", status));
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp, status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("REF CHANNELS JSON RESPONSE:\n %s",
                json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/************* Static function definitions **********************************/

static SYSTEM_STATUS ParseQueryParams(
                            DPA_JSON_REQUEST_PARAMS *request_params,
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    const UBYTE     *param_name = NULL;
    const UBYTE     *param_value = NULL;
    USHORT          param_name_len = 0;
    USHORT          param_value_len = 0;
    USHORT          query_offset = 0;
    int             safec_ret_status = EOK;
    USHORT          encoded_param_length = 0U;
    USHORT          max_channel_digit = 0;
    UBYTE           digit_count = 0;

    DIAG_DECLARE_FUNCTION(("ParseQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    channels_req_params->query_locator_info.surrounding_count = CHANNELS_DEFAULT_SURROUNDING_COUNT;
    channels_req_params->query_locator_info.offset_from_lcn = CHANNELS_DEFAULT_OFFSET_FROM_LCN;
    channels_req_params->query_locator_info.query_flags.is_carousel = CHANNELS_DEFAULT_IS_CAROUSEL;
    channels_req_params->query_locator_info.query_flags.close_match = CHANNELS_DEFAULT_CLOSE_MATCH;
    channels_req_params->query_locator_info.query_flags.service_in_active_profile = CHANNELS_DEFAULT_SERVICE_IN_ACTIVE_PROFILE;
    channels_req_params->lcn = CHANNELS_DEFAULT_LCN;
    sprintf((char *)channels_req_params->service_type,"%d",REF_DEFAULT_CHANNELTYPE_VALUE);
    sprintf((char *)channels_req_params->query_locator_info.direction,"%s",CHANNELS_DEFAULT_DIRECTION);

    max_channel_digit = Client_MaxDigitInChannelNumber();
    channels_req_params->filter_lcn_range = 1; /* This is to calculate the max number of channel number can be displayed
                                           by using the number of digits as specified by max_channel_digit */

    for(digit_count = 0; digit_count < max_channel_digit; digit_count++)
    {
        channels_req_params->filter_lcn_range = channels_req_params->filter_lcn_range * 10;
    }

    if (request_params->query && request_params->query_length > 1)
    {
        query_offset = 0;
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                              request_params->query_length,
                                              &query_offset,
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
                if (REF_IS_PARAM_PRESENT
                    (param_name, JSON_STRING_LCN, param_name_len, safec_ret_status))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(channels_req_params->lcn)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                            "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT
                        (param_name, JSON_STRING_SURROUNDING_COUNT, param_name_len, safec_ret_status))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(channels_req_params->query_locator_info.surrounding_count)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                            "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT
                        (param_name, JSON_STRING_OFFSET_FROM_LCN, param_name_len, safec_ret_status))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(channels_req_params->query_locator_info.offset_from_lcn)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                            "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT
                        (param_name, JSON_STRING_DIRECTION, param_name_len, safec_ret_status))
                {
                    memset_s((void*)channels_req_params->query_locator_info.direction,DPA_TEMP_STRING_LENGTH_8B, 0, DPA_TEMP_STRING_LENGTH_8B);
                    if (ERR_IS_NOTOK(strncpy_s((char*)channels_req_params->query_locator_info.direction, DPA_TEMP_STRING_LENGTH_8B,
                                                                    (const char*)param_value, param_value_len)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                            "len=%d, param_value=\"%s\"", param_value_len, param_value));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_SERVICE_TYPE, param_name_len, safec_ret_status))
                {
                    memset_s((void*)channels_req_params->service_type,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
                    if (ERR_IS_NOTOK(strncpy_s((char*)channels_req_params->service_type, DPA_TEMP_STRING_LENGTH_256B,
                                                                    (const char*)param_value, param_value_len)))
                    {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                            "len=%d, param_value=\"%s\"", param_value_len, param_value));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    encoded_param_length = strnlen_s((const char *)channels_req_params->service_type,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    VWSS_UTIL_UnescapeString((UBYTE *)channels_req_params->service_type, &encoded_param_length);
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_CAROUSEL, param_name_len, safec_ret_status))
                {
                    if (ERR_IS_OK(strncmp_s((const char *)CHANNELS_FILTER_STR_TRUE,
                                (rsize_t)CHANNELS_FILTER_STR_TRUE_LENGTH, (const char*)param_value,
                                (rsize_t)param_value_len, &safec_ret_status)) &&
                                (!safec_ret_status))
                    {
                        channels_req_params->query_locator_info.query_flags.is_carousel = true;
                    }
                    else
                    {
                        channels_req_params->query_locator_info.query_flags.is_carousel = false;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_CLOSE_MATCH, param_name_len, safec_ret_status))
                {
                    if (ERR_IS_OK(strncmp_s((const char *)CHANNELS_FILTER_STR_TRUE,
                                (rsize_t)CHANNELS_FILTER_STR_TRUE_LENGTH, (const char*)param_value,
                                (rsize_t)param_value_len, &safec_ret_status)) &&
                                (!safec_ret_status))
                    {
                        channels_req_params->query_locator_info.query_flags.close_match = true;
                    }
                    else
                    {
                        channels_req_params->query_locator_info.query_flags.close_match = false;
                    }
                }
                else if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_SERVICE_IN_ACTIVE_PROFILE, param_name_len, safec_ret_status))
                {
                    if (ERR_IS_OK(strncmp_s((const char *)CHANNELS_FILTER_STR_TRUE,
                                (rsize_t)CHANNELS_FILTER_STR_TRUE_LENGTH, (const char*)param_value,
                                (rsize_t)param_value_len, &safec_ret_status)) &&
                                (!safec_ret_status))
                    {
                        channels_req_params->query_locator_info.query_flags.service_in_active_profile = true;
                    }
                    else
                    {
                        channels_req_params->query_locator_info.query_flags.service_in_active_profile = false;
                    }
                    DIAG_LOG_INFO(g_dp_diag_segment_id,(" service_in_active_profile:%d safec_ret_status:%d",channels_req_params->query_locator_info.query_flags.service_in_active_profile, safec_ret_status ));
                }
                else
                {
                     DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter "
                            "len=%d, name=\"%s\"", param_name_len, param_name));
                     status = DP_API_STATUS_INVALID_PARAMETER;
                     break;
                }
            }
            else
            {
                 DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameters name "));
                 status = DP_API_STATUS_INVALID_PARAMETER;
                 break;
            }
        }while (query_offset + 1 < request_params->query_length);
    }
    else
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                    request_params->query_length ));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetChannelsCount(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp)
{
    REF_IBSI_PREP_STMTS_HANDLE  *ser_event_db_handles = NULL;
    sqlite3_stmt                **prep_stmt_arr = NULL;
    sqlite3_stmt                *prepared_stmt = NULL;
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetChannelsCount"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !json_resp)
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
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_COUNT);
        prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);

        if (prepared_stmt)
            status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        channels_req_params->query_locator_info.query_flags.is_count_query = true;
        channels_req_params->query_locator_info.query_flags.is_lcn_index_query = false;
        if(!SYSTEM_STATUS_IS_OK(status =
            BindChannelsRequestItems(channels_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp, GetChannelsCountCB)))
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


static SYSTEM_STATUS GetChannelOffset(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp)
{
    REF_IBSI_PREP_STMTS_HANDLE  *ser_event_db_handles = NULL;
    sqlite3_stmt                **prep_stmt_arr = NULL;
    sqlite3_stmt                *prepared_stmt = NULL;
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetChannelOffset"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !json_resp)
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
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_OFFSET);
        prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);

        if (prepared_stmt)
            status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        channels_req_params->query_locator_info.query_flags.is_count_query = true;
        channels_req_params->query_locator_info.query_flags.is_lcn_index_query = true;
        if(!SYSTEM_STATUS_IS_OK(status =
            BindChannelsRequestItems(channels_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp, GetChannelOffsetCB)))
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

static SYSTEM_STATUS GetChannelItems(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            VWS_JSON_Context_t *json_resp)
{
    REF_IBSI_PREP_STMTS_HANDLE  *ser_event_db_handles = NULL;
    sqlite3_stmt                **prep_stmt_arr = NULL;
    sqlite3_stmt                *prepared_stmt = NULL;
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    USHORT                      lcn_index = 0;
    short                       tmp_offset = 0;
    BOOLEAN                     is_near_start = FALSE;
    BOOLEAN                     is_near_end = FALSE;
    USHORT                      boundary_limit = 0;
    USHORT                      boundary_offset = 0;
    USHORT                      limit = 0;
    USHORT offset = 0;

    DIAG_DECLARE_FUNCTION(("GetChannelItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !json_resp)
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
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_MW_CHANNELS_INFO);
        prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);

        if (prepared_stmt)
            status = DP_API_STATUS_OK;
    }

    lcn_index = channels_req_params->query_locator_info.lcn_index;
    tmp_offset = lcn_index - channels_req_params->query_locator_info.surrounding_count - 1;
    if (tmp_offset < 0)
    {
        is_near_start = true;
        boundary_offset = channels_req_params->query_locator_info.total_items - (USHORT)abs(tmp_offset);
        boundary_limit = (USHORT)abs(tmp_offset);
        offset = 0;
        limit = 1 + (2*channels_req_params->query_locator_info.surrounding_count) - (USHORT)abs(tmp_offset);
    }
    else if ((lcn_index + channels_req_params->query_locator_info.surrounding_count) > channels_req_params->query_locator_info.total_items)
    {
        is_near_end = true;
        boundary_offset = 0;
        boundary_limit = lcn_index + channels_req_params->query_locator_info.surrounding_count - channels_req_params->query_locator_info.total_items;
        offset = (USHORT)tmp_offset;
        limit = channels_req_params->query_locator_info.total_items - (USHORT)tmp_offset;
    }
    else
    {
        offset = (USHORT)tmp_offset;
        limit = 1 + (2*channels_req_params->query_locator_info.surrounding_count);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("lcn_index [%u] offset [%u] limit [%u] boundary_offset [%u] boundary_limit [%u]\
 is_near_start [%u] is_near_end [%u]", (unsigned int)lcn_index,
            offset,
            limit,
            boundary_offset,
            boundary_limit,
            is_near_start,
            is_near_end));

    if(SYSTEM_STATUS_IS_OK(status))
    {
        channels_req_params->query_locator_info.query_flags.is_count_query = false;
        channels_req_params->query_locator_info.query_flags.is_lcn_index_query = false;

        VWS_JSON_StartObject(json_resp);
        VWS_JSON_AddItem(json_resp, JSON_FLD_ITEMS);
        VWS_JSON_StartArray(json_resp);

        if (is_near_start == TRUE)
        {
            channels_req_params->query_locator_info.limit = boundary_limit;
            channels_req_params->query_locator_info.offset = boundary_offset;
            if(!SYSTEM_STATUS_IS_OK(status =
                BindChannelsRequestItems(channels_req_params, prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =
                ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp, GetChannelItemsCB)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
            }
        }

        channels_req_params->query_locator_info.limit = limit;
        channels_req_params->query_locator_info.offset = offset;

        if(!SYSTEM_STATUS_IS_OK(status =
            BindChannelsRequestItems(channels_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp, GetChannelItemsCB)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }

        if (is_near_end == TRUE)
        {
            channels_req_params->query_locator_info.limit = boundary_limit;
            channels_req_params->query_locator_info.offset = boundary_offset;
            if(!SYSTEM_STATUS_IS_OK(status =
                BindChannelsRequestItems(channels_req_params, prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Operation failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status =
                ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp, GetChannelItemsCB)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
            }
        }
        VWS_JSON_EndArray(json_resp);
        VWS_JSON_EndObject(json_resp);
    }

    if (ser_event_db_handles)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindChannelsRequestItems(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    SQLITE3_STATUS  sql_status = SQLITE_OK;
    ULONG service_in_active_profile = REF_DEFAULT_SERVICE_IN_ACTIVE_PROFILE_VALUE;

    DIAG_DECLARE_FUNCTION(("BindChannelsRequestItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
    }
    else
    {
        do
        {
            /* Check if channelType filters has to be binded */
            if(channels_req_params->service_type)
            {
                if(!SYSTEM_STATUS_IS_OK(status =
                    BindServiceTypeValuesToQuery(channels_req_params, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("BindChannelTypeValuesToQuery failed status[0x%x]", status));
                    break;
                }
            }

            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                      MW_CHANNELS_QUERY_BIND_IDX_FILTER_LCN_RANGE , channels_req_params->filter_lcn_range)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in MW_CHANNELS_QUERY_BIND_IDX_FILTER_LCN_RANGE : 0x%x ",sql_status));
            }

            if(channels_req_params->lcn != CHANNELS_DEFAULT_LCN &&
                channels_req_params->query_locator_info.query_flags.is_lcn_index_query)
            {
                 if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                      SQLITE_BIND_IDX_LCN , channels_req_params->lcn)))
                  {
                      DIAG_LOG_ERROR(g_dp_diag_segment_id,
                          ("Error in SERVICE_QUERY_BIND_IDX_LCN : 0x%x ",sql_status));
                  }
            }

            if (channels_req_params->query_locator_info.query_flags.service_in_active_profile == true)
            {
                service_in_active_profile = BIT_SERVICE_IN_ACTIVE_PROFILE;
            }

            DIAG_LOG_INFO(g_dp_diag_segment_id,(" service_in_active_profile:%d", service_in_active_profile));

            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE , service_in_active_profile)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in BIND_IDX_SERVICE_IN_ACTIVE_PROFILE : 0x%x ", sql_status));
            }

            /* Bind other filter items above this */

            /* limit and offset bind is only need for data query */
            if(sql_status == SQLITE_OK
                && !(channels_req_params->query_locator_info.query_flags.is_count_query))
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    MW_CHANNELS_QUERY_BIND_IDX_OFFSET, channels_req_params->query_locator_info.offset)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in binding SERVICE_QUERY_BIND_IDX_OFFSET : 0x%x ",sql_status));
                }
                else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    MW_CHANNELS_QUERY_BIND_IDX_LIMIT, channels_req_params->query_locator_info.limit)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in binding SERVICE_QUERY_BIND_IDX_LIMIT : 0x%x",sql_status));
                }
            }
        }while(FALSE);
    }

    if(sql_status != SQLITE_OK)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindServiceTypeValuesToQuery(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt)
{

    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS  sql_status = SQLITE_ERROR;
    USHORT          service_type = 0;
    ULONG           service_type_buffer_len = 0;
    UBYTE           temp_service_type_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    rsize_t         service_type_str_maxlen = DPA_TEMP_STRING_LENGTH_256B;
    char*           p2str = NULL;
    UBYTE*          service_type_val = NULL;
    USHORT          index = 0;

    DIAG_DECLARE_FUNCTION(("BindServiceTypeValuesToQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        return status;
    }

    service_type_buffer_len = strnlen_s((const char*)channels_req_params->service_type,DPA_TEMP_STRING_LENGTH_256B);
    strncpy_s((char*)temp_service_type_str, DPA_TEMP_STRING_LENGTH_256B, (const char*)channels_req_params->service_type, service_type_buffer_len);
    service_type_val = (UBYTE *)strtok_s((char*)temp_service_type_str, (rsize_t *)&service_type_str_maxlen, (const char*)COMMA, &p2str);
    service_type = (USHORT)atoi((const char*)service_type_val);

    if(service_type == REF_DEFAULT_CHANNELTYPE_VALUE)
    {   /* binding default service_type values */
         if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
              MW_CHANNELS_QUERY_BIND_IDX_NON_CHANNELTYPE , REF_DEFAULT_CHANNELTYPE_VALUE)))
          {
              DIAG_LOG_ERROR(g_dp_diag_segment_id,
                  ("Error in binding SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE : 0x%x ",sql_status));
          }
    }
    else
    {
        while(service_type_val != NULL)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("service_type values = %s",service_type_val));
            service_type = (USHORT)atoi((const char*)service_type_val);
           /* binding multiple service_type values in loop */
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
             (MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_1 + index), service_type)))
             {
                 DIAG_LOG_ERROR(g_dp_diag_segment_id,
                     ("Error in binding SERVICE_QUERY_BIND_IDX_CHANNELTYPE_1+%d : 0x%x ",index,sql_status));
             }
            index++;
            service_type_val = (UBYTE *)strtok_s(NULL, (rsize_t *)&service_type_str_maxlen, (const char*)COMMA, &p2str);
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExecuteChannelsRequest(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp,
                            SYSTEM_STATUS (*sql_response_for_prepared_query)
                                (MW_REQ_CHANNELS_REQUEST_PARAMS *, sqlite3_stmt *, VWS_JSON_Context_t *))
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS  sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("ExecuteChannelsRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt || !json_resp)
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
            if (!SYSTEM_STATUS_IS_OK(status = sql_response_for_prepared_query(
               channels_req_params, prepared_stmt, json_resp)))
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

static SYSTEM_STATUS GetChannelsCountCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("GetChannelsCountCB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    channels_req_params->query_locator_info.total_items = sqlite3_column_int(prepared_stmt, 0);
    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("total_items [%u]", (unsigned int)channels_req_params->query_locator_info.total_items));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


static SYSTEM_STATUS GetChannelOffsetCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("GetChannelOffsetCB"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    channels_req_params->query_locator_info.lcn_index = sqlite3_column_int(prepared_stmt, 0);
    DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("lcn_index [%u]", (unsigned int)channels_req_params->query_locator_info.lcn_index));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS GetChannelItemsCB(
                            MW_REQ_CHANNELS_REQUEST_PARAMS *channels_req_params,
                            sqlite3_stmt *prepared_stmt,
                            VWS_JSON_Context_t *json_resp)
{
    UBYTE                   service_id[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE                   temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    unsigned long long      triplet = 0;
    UBYTE                   *buff = NULL;
    USHORT                  service_type = 0;
    SHORT                   column_value = 0;
    rsize_t                 app_info_max_len = DPA_TEMP_STRING_LENGTH_256B;
    char                    *p2str = NULL;
    char                    *tkn_str = NULL;
    SYSTEMUTIL_CTX_Context  sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item    json_root = NULL;
    SYSTEM_STATUS           status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("GetChannelItemsCB");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        return DP_API_STATUS_NOT_OK;
    }
    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);

    /* Service LCN */
    column_value = sqlite3_column_int(prepared_stmt, MW_CHANNELS_COL_IDX_S_LCN);
    sprintf((char*)temp_str,"%d",column_value);
    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FLD_CHANNEL_NUMBER, (const char*)temp_str);

    /* Service Name */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_NAME)))
    {
        VWS_Handle_Conversions(json_resp, JSON_FLD_CHANNEL_NAME,
            (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
    }

    /* Service Locator */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_SERVICETRIPLET)))
    {
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)buff);
        sprintf((char*)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(triplet));
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FLD_ID, (const char *)temp_str);
        strcpy_s((char*)service_id, DPA_TEMP_STRING_LENGTH_256B, (char*)temp_str);
    }

    /* Service Type */
    service_type = sqlite3_column_int(prepared_stmt, MW_CHANNELS_COL_IDX_S_TYPE);
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
    if (SYSTEM_STATUS_IS_OK(DPA_DB_GetChannelTypeValues(service_type, (char *)temp_str)))
    {
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FLD_CHANNEL_TYPE, (const char *)temp_str);
    }

    /* App Info */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_APPINFO)))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetChannelItemsCB MW_CHANNELS_COL_IDX_S_APPINFO buff:%s",buff));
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
                    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                        (const char *)JSON_FLD_APP_ID, (const char *)tkn_str)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON Failed "));
                    }
                }
            } while(0);
        }
        /* isApp - s_appInfo will be set only for app services. So setting isApp as true */
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                                    (const char *)JSON_FLD_IS_APP, true)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON Failed "));
        }
    }

    /* Channel Logo */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, MW_CHANNELS_COL_IDX_S_MEDIA)))
    {
        VWS_JSON_AddItem(json_resp, JSON_FLD_CHANNEL_LOGO);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_JSON_Property_To_JSON(json_resp, JSON_FLD_ITEMS,
            (const char *)buff);
        VWS_JSON_EndObject(json_resp);
    }
    VWS_JSON_EndObject(json_resp);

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

