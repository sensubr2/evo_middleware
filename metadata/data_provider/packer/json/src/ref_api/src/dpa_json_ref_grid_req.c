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
*  File Name           : dpa_json_ref_grid_req.c
*  Author              :
*
*  Description         : This file provides the interfaces required
*                        to the grid request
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
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_channels.h"
#include "dpa_json_ref_grid.h"
#include "dpa_json_ref_common.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#endif

/******************************************** Static function declarations *************************************************/

static SYSTEM_STATUS ParseGridRequestQueryParams(
                                DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                REF_CHANNELS_REQUEST_PARAMS *channel_req_params);

static SYSTEM_STATUS BindANDExcecuteGridRequest(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                VWS_JSON_Context_t *json_resp);

/**************************************** Global function definitions *******************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetGRIDContent(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status                                    = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp                            = {0};
    NVRAM_ACTIVE_USER active_user                           = {0};
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params           = {0};
    REF_CHANNELS_REQUEST_PARAMS channels_req_params         = {{0}};
    REF_CONTENT_INSTANCE_REQ_INFO content_instance_req_info = {{0}};


     DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetGRIDContent"));
     DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

     if (!DPA_JSON_REF_IsValidRequest(request_params))
     {
         DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_IsValidRequest failed"));
         status =  DP_API_STATUS_INVALID_PARAMETER;
         goto Exit;
     }

    ci_req_params.path = request_params->path;
    ci_req_params.path_length = request_params->path_length;
    ci_req_params.json_resp = &json_resp;

    content_instance_req_info.params = &ci_req_params;
    content_instance_req_info.req_type = REF_CONTENT_INSTANCE_REQ_TYPE_GRID;

    if(!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_InitJSONResponse(&json_resp, request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResponse failed status[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        ParseGridRequestQueryParams(request_params, &content_instance_req_info, &channels_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseGridRequestQueryParams failed status[0x%x]", status));
    }
    else
    {
        if (channels_req_params.req_type == REF_CHANNEL_REQUEST_TYPE_SINGLE)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_REF_GetGRIDContent:REF_CHANNEL_REQUEST_TYPE_SINGLE"));
            channels_req_params.url_query_params = request_params;
        }
        else
        {
            /* below filling params changes once the code for parsing the path for particular channel id is requested*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_REF_GetGRIDContent:REF_CHANNEL_REQUEST_TYPE_ALL"));
            channels_req_params.req_type = REF_CHANNEL_REQUEST_TYPE_ALL;
            channels_req_params.active_user_id = ILLEGAL_USER_ID;
            channels_req_params.query_locator_info.is_total_items_query = TRUE;
            channels_req_params.url_query_params = request_params;
            if (CLIENT_IsUserProfileEnabled() == TRUE)
            {
                if (STORAGE_API_GetActiveUser(&active_user) == OK)
                {
                    channels_req_params.active_user_id = active_user.user_id;
                }
            }

            status = DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery(&channels_req_params, &json_resp);

            if(SYSTEM_STATUS_IS_OK(status))
            {
                /* Avoid making second SQL query if the total = 0 => http 204 case */
                status = DPA_JSON_REF_ValidateLocatorLimitOffsetParams(
                             &channels_req_params.query_locator_info);
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery failed for CHANNELS "
                               "COUNT status[0x%x]", status));
            }
        }
    }

     if(SYSTEM_STATUS_IS_OK(status))
    {
        channels_req_params.query_locator_info.is_total_items_query = FALSE;
        if(SYSTEM_STATUS_IS_OK(status =
            BindANDExcecuteGridRequest(&channels_req_params, &content_instance_req_info,  &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("HandleChannelsRequestWithPreparedQuery failed for CHANNELS "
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

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS BindANDExcecuteGridRequest(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                VWS_JSON_Context_t *json_resp)
{
    REF_SERVICE_PREP_STMT_HANDLES *ref_service_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt                                 = NULL;
    SYSTEM_STATUS status                                        = DP_API_STATUS_NOT_OK;
    SHORT handle_index                                          = REF_INVALID_HANDLE;

    DIAG_DECLARE_FUNCTION(("BindANDExcecuteGridRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_SERVICE_DB_HANDLE,
                                    (void **)&ref_service_prep_stmt_handle,
                                    &handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        /* Get data of the service*/
        prepared_stmt =
            ref_service_prep_stmt_handle[handle_index].
                ref_serv_prep_stmt_list[REF_PREP_STMT_IDX_GET_SERVICE_INFO];
        status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_BindChannelsRequestItems(channels_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Opearation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_GetChannelScheduleInfo(channels_req_params, content_instance_req_info, prepared_stmt, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_SERVICE_DB_HANDLE, handle_index))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS ParseGridRequestQueryParams(
                                DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                REF_CHANNELS_REQUEST_PARAMS *channel_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    int safec_ret_status = EOK;
    USHORT unesc_channel_id_len = 0U;
    UBYTE *unesc_channel_id = NULL;

    DIAG_DECLARE_FUNCTION(("ParseGridRequestQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialize with Default "limit" value */
    channel_req_params->query_locator_info.limit = REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE;
    /* Default: Start from the beginning w.r.t locator */
    channel_req_params->query_locator_info.offset = 0;
    /* Default: Start of the list */
    channel_req_params->query_locator_info.locator = 0;
    /* Default: genre value 65535 for getting all the services */
    sprintf(channel_req_params->genre_id,"%d",REF_DEFAULT_GENRE_VALUE);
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

        if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_OFFSET, param_name_len, safec_ret_status))
        {
            if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,
                &(channel_req_params->query_locator_info.offset)) ||
                abs(channel_req_params->query_locator_info.offset)
                > REF_MAX_PAGE_ITEMS_COUNT )
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("Unsupported param_value_len=%d, param_value=\"%s\"",
                            param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_LOCATOR, param_name_len, safec_ret_status))
        {
            if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,&(channel_req_params->query_locator_info.locator)) ||
                channel_req_params->query_locator_info.locator < 0)
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_GENREID, param_name_len, safec_ret_status))
        {
            memset_s((void*)channel_req_params->genre_id,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
            if (ERR_IS_NOTOK(strncpy_s((char*)channel_req_params->genre_id, DPA_TEMP_STRING_LENGTH_256B,
                                                            (const char*)param_value, param_value_len)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT
            (param_name, JSON_FIELD_REF_CHANNELTYPE, param_name_len, safec_ret_status))
        {
            if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_GetRequestFilterChannelType(param_value, param_value_len,
                &channel_req_params->ref_channel_type)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_GetRequestFilterChannelType failed [0x%x] ",status));
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIMIT, param_name_len, safec_ret_status))
        {
            if(!GET_SHORT_INT_PARAMVALUE(param_value,
                &(channel_req_params->query_locator_info.limit)) ||
                channel_req_params->query_locator_info.limit
                    < REF_MAX_LIMIT_MINIMUM_VALUE  ||
                channel_req_params->query_locator_info.limit
                    > REF_MAX_PAGE_ITEMS_COUNT)
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_START_DATE_TIME, param_name_len, safec_ret_status))
        {
            content_instance_req_info->params->start_date_time = VWSS_UTIL_GetStringUTCDateTimeInEpochTime((char *)param_value);
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_DURATION, param_name_len, safec_ret_status))
        {
            if(!GET_LONG_INT_PARAMVALUE(param_value,
                &(content_instance_req_info->params->duration)) ||
                (0 > (LONG) content_instance_req_info->params->duration))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unable to read "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_EVENTS_LIMIT, param_name_len, safec_ret_status))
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
        else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_CHANNELID, param_name_len, safec_ret_status))
        {
            memset_s((void*)channel_req_params->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if (!(unesc_channel_id_len = strnlen_s((const char *)param_value, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_INFO(g_dp_diag_segment_id,("channel id is empty."));
                break;
            }
            if (ERR_IS_NOTOK(strncpy_s((char*)channel_req_params->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                       (const char*)param_value, param_value_len)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else
            {
                if (!(unesc_channel_id = (UBYTE *)UnescapeString(
                (UBYTE *)channel_req_params->channel_id, &unesc_channel_id_len)))
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("UnescapeString failed."));
                    break;
                }
                channel_req_params->req_type = REF_CHANNEL_REQUEST_TYPE_SINGLE;
            }
        }
    }while ((query_offset + 1) < (request_params->query_length));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

