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
*  File Name           : dpa_json_ref_content_instances_req.c
*  Author              : IB-REF Users team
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

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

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
#include "dpa_json_ref_content_instances.h"
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_ref_content.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

static SYSTEM_STATUS ParseContentRequestQueryParams(DPA_JSON_REQUEST_PARAMS *request_params,
                                                            REF_CONTENT_REQUEST_PARAMS *content_req_params);

static SYSTEM_STATUS GetRequestQueryString(const UBYTE *param_value, USHORT param_value_len,
                                                    UBYTE *query_str, USHORT max_param_value_len);

static SYSTEM_STATUS ExecContentReqSearchQuery(REF_CONTENT_REQUEST_PARAMS *content_req_params,
                                                                        VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS BindSearchStringAndExecQuery(REF_CONTENT_REQUEST_PARAMS *content_req_params,
                                                    VWS_JSON_Context_t *json_resp);

SYSTEM_STATUS DPA_JSON_REF_GetContent(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status                            = DP_API_STATUS_OK;
    REF_CONTENT_REQUEST_PARAMS content_req_params   = {{0}};
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params   = {0};
    VWS_JSON_Context_t json_resp                    = {0};
    int safec_ret_status                            = EOK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetContent"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!DPA_JSON_REF_IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_IsValidRequest failed"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_InitJSONResponse(&json_resp, request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResponse failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseContentRequestQueryParams(request_params,
                                                        &content_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Parsing query params failed status[0x%x]", status));
    }
    else if (ERR_IS_OK(strcmp_s((const char *)content_req_params.source, DPA_CONTENT_SOURCE_STRING_LENGTH,
                            REF_JSON_VALUE_SOURCE, &safec_ret_status)) && (!safec_ret_status))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Prepare Title Search Query for LTV content"));

        ci_req_params.path = request_params->path;
        ci_req_params.path_length = request_params->path_length;
        ci_req_params.json_resp = &json_resp;

        content_req_params.content_instance_req_info = DP_Malloc(sizeof(REF_CONTENT_INSTANCE_REQ_INFO));
        if (!content_req_params.content_instance_req_info)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Memory Allocation failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }

        memset_s((void *)content_req_params.content_instance_req_info, sizeof(REF_CONTENT_INSTANCE_REQ_INFO),
                0 ,sizeof(REF_CONTENT_INSTANCE_REQ_INFO));
        content_req_params.content_instance_req_info->params = &ci_req_params;
        content_req_params.url_query_params = request_params;
        content_req_params.query_locator_info.is_total_items_query = TRUE;
        status = ExecContentReqSearchQuery(&content_req_params, &json_resp);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("source is not equal to ltv"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

Exit:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp,status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("REF CONTENT JSON RESPONSE:\n %s",
                json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_TermJSONResponse(&json_resp, NULL)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_TermJSONResponse failed.."));
    }

    if (content_req_params.content_instance_req_info)
        DP_FREE(content_req_params.content_instance_req_info);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*********************************** Static function definitions ***********************************/

static SYSTEM_STATUS ParseContentRequestQueryParams(
                                DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CONTENT_REQUEST_PARAMS *content_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0, param_value_len = 0, query_offset = 0;
    int safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("ParseContentRequestQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialize with Default "limit" value */
    content_req_params->query_locator_info.limit = REF_MAX_LIMIT_DEFAULT_VALUE;
    /* Default: Start from the beginning w.r.t locator */
    content_req_params->query_locator_info.offset = 0;
    /* Default: Start of the list */
    content_req_params->query_locator_info.locator = 0;

    if (!request_params->query || !request_params->query_length)
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                    request_params->query_length ));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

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

        if ( !param_value || !param_value_len || !param_name || !param_name_len )
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameters name "));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_SOURCE, param_name_len, safec_ret_status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetRequestQueryString(param_value,
                    param_value_len, content_req_params->source, DPA_CONTENT_SOURCE_STRING_LENGTH)))
            {
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_SEARCH, param_name_len, safec_ret_status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetRequestQueryString(param_value,
                    param_value_len, content_req_params->qsearch_str, DPA_TEMP_STRING_LENGTH_256B)))
            {
                break;
            }
        }
        else
        {
             DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter "
                    "len=%d, name=\"%s\"", param_name_len, param_name));
             status = DP_API_STATUS_INVALID_PARAMETER;
             break;
        }
    }while (query_offset + 1 < request_params->query_length);


Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetRequestQueryString( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        UBYTE *query_str, USHORT max_param_value_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    UBYTE *unescape_query = NULL;
    UBYTE *escape_query = NULL;

    DIAG_DECLARE_FUNCTION(("GetRequestQueryString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!param_value || !param_value_len || (param_value_len >= max_param_value_len))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Param value"));
        goto Exit;
    }

    unescape_query = (UBYTE *)DP_Malloc(max_param_value_len);
    if (!unescape_query)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("UnescapeString Memory Allocation failed"));
        return status;
    }

    memset_s((void *)unescape_query, max_param_value_len, 0, max_param_value_len);
    if (EOK != strncpy_s((char*)unescape_query, max_param_value_len,
                (const char*)param_value, param_value_len))
    {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("UnescapeString copy error"));
            goto Exit;
    }

    if ((escape_query = (UBYTE *)VWSS_UTIL_UnescapeString(unescape_query, &param_value_len)) == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("UnescapeString Failed"));
    }
    else
    {
        if (EOK != strncpy_s((char*)query_str, max_param_value_len,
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

Exit:
    if (unescape_query)
        DP_FREE(unescape_query);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExecContentReqSearchQuery(
                                REF_CONTENT_REQUEST_PARAMS *content_req_params,
                                VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("ExecContentReqSearchQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(REF_IBSI_HDL_STR, &(content_req_params->string_stmt_handles))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in getting free string db handle [%d]",status));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(REF_IBSI_HDL_NUM, &(content_req_params->stmt_handles))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in getting free event & service seq db handle [%d]",status));
        status = DP_API_STATUS_SUCCESS_NO_DATA;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = BindSearchStringAndExecQuery(content_req_params, json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind Query of qsearch string failed\n"));
        goto Exit;
    }

Exit:
    if (content_req_params->stmt_handles)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Release numeric db handle [%d]",status));
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(content_req_params->stmt_handles);
    }

    if (content_req_params->string_stmt_handles)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Release string db handle [%d]",status));
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(content_req_params->string_stmt_handles);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSearchStringAndExecQuery(
                                            REF_CONTENT_REQUEST_PARAMS *content_req_params,
                                            VWS_JSON_Context_t *json_resp)
{
    UBYTE bind_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE dvb_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE spl_chars_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    DIAG_DECLARE_FUNCTION(("BindSearchStringAndExecQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_HandleSearchStringSpecialCharacters(content_req_params->qsearch_str,
                                        spl_chars_search_string, DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid parameter"));
    }
    /* Get box language */
    else if (OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("unable to get system settings"));
    }
    else if (!nvram_data.box_language.lang[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("box language not set"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(&nvram_data.box_language,
                                                                           spl_chars_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B,
                                                                           dvb_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_UTIL_ConvertStringEncoding failed [0x%x] \n",status));
    }
    else if ((snprintf((char *)bind_search_string, DPA_TEMP_STRING_LENGTH_256B, "%%%s%%", dvb_search_string)) < 0)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the search string"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_ExecContentReqQuery(content_req_params,
                                                                (const char *)bind_search_string,
                                                                json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in getting the search result"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
