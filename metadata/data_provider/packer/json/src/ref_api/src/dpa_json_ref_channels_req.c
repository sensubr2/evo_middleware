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
*  File Name           : dpa_json_ref_channels_req.c
*  Author              :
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

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_channels.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#endif



#define REF_CHANNELTYPE_NAME_SD            "sd"
#define REF_CHANNELTYPE_NAME_HD            "hd"
#define REF_CHANNELTYPE_NAME_3D            "3d"
#define REF_CHANNELTYPE_NAME_UHD           "uhd"

#define SET_BIT_FOR_REF_DPA(var,pos)        ((var) |= (1 << (pos - 1)))
#define REF_DPA_CHECK_BIT(var,pos)          ((var) & (1 << (pos - 1)))


/************* Static function declarations **********************************/

static SYSTEM_STATUS ParseChannelsRequestQueryParams(
                                DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params);

static SYSTEM_STATUS ParseChannelsRequestPath(DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params);

static SYSTEM_STATUS BindGenreValuesToQuery(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS BindChannelTypeValuesToQuery(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt,UBYTE bind_index);


/************* Global function definitions **********************************/
SYSTEM_STATUS DPA_JSON_REF_GetChannelsList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    REF_CHANNELS_REQUEST_PARAMS channels_req_params = {{0}};
    VWS_JSON_Context_t json_resp = {0};
    NVRAM_ACTIVE_USER active_user = {0};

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
    else if (!SYSTEM_STATUS_IS_OK(status = ParseChannelsRequestPath(request_params, &channels_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseChannelsRequestQueryParams failed status[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        ParseChannelsRequestQueryParams(request_params, &channels_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseChannelsRequestQueryParams failed status[0x%x]", status));
    }
    else
    {
        if (channels_req_params.req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            channels_req_params.active_user_id = ILLEGAL_USER_ID;
            channels_req_params.url_query_params = request_params;
            channels_req_params.query_locator_info.is_total_items_query = TRUE;

            if (CLIENT_IsUserProfileEnabled() == TRUE)
            {
                if (STORAGE_API_GetActiveUser(&active_user) == OK)
                {
                    channels_req_params.active_user_id = active_user.user_id;
                }
            }

            status = DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery(&channels_req_params, &json_resp);
            if(SYSTEM_STATUS_IS_OK(status) || (status == DP_API_STATUS_NO_DATA))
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
        if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery(&channels_req_params, &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery failed for CHANNELS "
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

static SYSTEM_STATUS ParseChannelsRequestPath(DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG ret_value = 0;
    UBYTE *unesc_cont_id = NULL;
    USHORT unesc_cont_id_len = 0U;

    DIAG_DECLARE_FUNCTION(("ParseChannelsRequestPath"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("!!! request_params->path %s",request_params->path));

    if (1 != sscanf((char *)request_params->path,
        CHANNEL_INSTANCE_PATH, channels_req_params->channel_id))
    {
        if (DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN == strnlen_s((char *)request_params->path,
            HTTP_REQUEST_PATH_LENGTH))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("channel type All. "));
            channels_req_params->req_type = REF_CHANNEL_REQUEST_TYPE_ALL;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Wrong path !!! Resource not found."));
            status = DP_API_STATUS_NO_DATA;
        }
    }
    else if (!(unesc_cont_id_len = strnlen_s(
                                (const char *)channels_req_params->channel_id,
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("channel id is empty."));
    }
    else if (!(unesc_cont_id = (UBYTE *)UnescapeString(
        (UBYTE *)channels_req_params->channel_id, &unesc_cont_id_len)))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("UnescapeString failed."));
    }
    else if (ERR_IS_OK(strncmp_s((char *)channels_req_params->channel_id,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)REF_DVB_PREFIX,
        REF_DVB_PREFIX_LEN, (int *)&ret_value)) && (!ret_value))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Channel id found. Request type Single"));
        channels_req_params->req_type = REF_CHANNEL_REQUEST_TYPE_SINGLE;
    }
     else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Resource not found."));
        /*DP_API_STATUS_NO_DATA is mapped to HTTP_STATUS_CODE_404(Resource Not Found)*/
        status = DP_API_STATUS_NO_DATA;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("exit channels_req_params->req_type %d", channels_req_params->req_type));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ParseChannelsRequestQueryParams(
                                DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    short temp_locator = 0;
    int safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("ParseChannelsRequestQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_SINGLE)
    {
        if (request_params->query && request_params->query_length)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("Unsupported params for requesting single item query "
                    "param_value_len=%d, param_value=\"%s\"",
                    param_value_len, param_value));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        /* Initialize default: genre value 65535 for getting all the services */
        sprintf(channels_req_params->genre_id,"%d", REF_DEFAULT_GENRE_VALUE);
    }
    else
    {
        /* Initialize with Default "limit" value */
        channels_req_params->query_locator_info.limit = REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE;
        /* Default: Start from the beginning w.r.t locator */
        channels_req_params->query_locator_info.offset = 0;
        /* Default: Start of the list */
        channels_req_params->query_locator_info.locator = 0;
        /* Initialize default: genre value 65535 for getting all the services */
        sprintf(channels_req_params->genre_id,"%d",REF_DEFAULT_GENRE_VALUE);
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
                        (param_name, JSON_FIELD_REF_OFFSET, param_name_len, safec_ret_status))
                    {
                        if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,
                            &(channels_req_params->query_locator_info.offset)) ||
                            abs(channels_req_params->query_locator_info.offset)
                            > REF_MAX_PAGE_ITEMS_COUNT ) /* +ve & -ve value */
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
                        /* Locator is read as signed short and validated.
                        The reason behind this -1 input was converted into valid USHORT and
                        was considered as valid input. So now it is read as int and validated */
                        temp_locator = 0;
                        if(!GET_SIGNED_SHORT_INT_PARAMVALUE(param_value,&(temp_locator)) ||
                            temp_locator < 0)
                        {
                            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                                "param_value_len=%d, param_value=\"%s\"", param_value_len, param_value));
                            status = DP_API_STATUS_INVALID_PARAMETER;
                            break;
                        }
                        channels_req_params->query_locator_info.locator = (USHORT)(abs(temp_locator));
                    }
                    else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_LIMIT, param_name_len, safec_ret_status))
                    {
                        if(!GET_SHORT_INT_PARAMVALUE(param_value,
                            &(channels_req_params->query_locator_info.limit)) ||
                            channels_req_params->query_locator_info.limit
                                < REF_MAX_LIMIT_MINIMUM_VALUE  ||
                            channels_req_params->query_locator_info.limit
                                > REF_MAX_PAGE_ITEMS_COUNT)
                        {
                            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                                "len=%d, param_value=\"%s\"", param_value_len, param_value));
                            status = DP_API_STATUS_INVALID_PARAMETER;
                            break;
                        }
                    }
                    else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_GENREID, param_name_len, safec_ret_status))
                    {
                        memset_s((void*)channels_req_params->genre_id,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
                        if (ERR_IS_NOTOK(strncpy_s((char*)channels_req_params->genre_id, DPA_TEMP_STRING_LENGTH_256B,
                                                                        (const char*)param_value, param_value_len)))
                        {
                            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported "
                                "len=%d, param_value=\"%s\"", param_value_len, param_value));
                            status = DP_API_STATUS_INVALID_PARAMETER;
                            break;
                        }
                    }
                    else if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_CHANNELTYPE, param_name_len, safec_ret_status))
                    {
                        if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_GetRequestFilterChannelType(param_value, param_value_len,
                            &channels_req_params->ref_channel_type)))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_GetRequestFilterChannelType failed [0x%x] ",status));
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
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_GetRequestFilterChannelType( const UBYTE *param_value,
                                                USHORT param_value_len,
                                                DPA_JSON_REF_CHANNEL_TYPE *channel_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE param_elem[DPA_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    char* p2str = NULL;
    rsize_t slen = DPA_TEMP_STRING_LENGTH_128B;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetRequestFilterChannelType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    strncpy_s((char*)param_elem, DPA_TEMP_STRING_LENGTH_128B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, &slen, (const char*)",",&p2str);

    while (param_token_value != NULL && slen)
    {
        param_token_length = strnlen_s((const char *)param_token_value,DPA_TEMP_STRING_LENGTH_128B);

        if(param_token_length == strnlen_s(REF_CHANNELTYPE_NAME_SD,DPA_TEMP_STRING_LENGTH_128B) &&
               ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                                (const char*) REF_CHANNELTYPE_NAME_SD,
                                strnlen_s(REF_CHANNELTYPE_NAME_SD,DPA_TEMP_STRING_LENGTH_128B), &safec_ret_status)) &&
                                (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*channel_type, DPA_JSON_REF_CHANNELTYPE_SD);
        }
        else if(param_token_length == strnlen_s(REF_CHANNELTYPE_NAME_HD,DPA_TEMP_STRING_LENGTH_128B) &&
                    ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                                (const char*) REF_CHANNELTYPE_NAME_HD,
                                strnlen_s(REF_CHANNELTYPE_NAME_HD,DPA_TEMP_STRING_LENGTH_128B), &safec_ret_status)) &&
                                (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*channel_type, DPA_JSON_REF_CHANNELTYPE_HD);
        }
        else if(param_token_length == strnlen_s(REF_CHANNELTYPE_NAME_3D,DPA_TEMP_STRING_LENGTH_128B) &&
                    ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                                (const char*) REF_CHANNELTYPE_NAME_3D,
                                strnlen_s(REF_CHANNELTYPE_NAME_HD,DPA_TEMP_STRING_LENGTH_128B), &safec_ret_status)) &&
                                (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*channel_type, DPA_JSON_REF_CHANNELTYPE_3D);
        }
        else if(param_token_length == strnlen_s(REF_CHANNELTYPE_NAME_UHD,DPA_TEMP_STRING_LENGTH_128B) &&
                    ERR_IS_OK(strncmp_s((const char *) param_token_value, param_token_length,
                                (const char*) REF_CHANNELTYPE_NAME_UHD,
                                strnlen_s(REF_CHANNELTYPE_NAME_UHD,DPA_TEMP_STRING_LENGTH_128B), &safec_ret_status)) &&
                                (!safec_ret_status))
        {
            SET_BIT_FOR_REF_DPA(*channel_type, DPA_JSON_REF_CHANNELTYPE_UHD);
        }
        else /*TODO- Add support for other channel types as required. */
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid channelType Param "));
            break;
        }

        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&slen, (const char*)",",&p2str);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

SYSTEM_STATUS DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                VWS_JSON_Context_t *json_resp)
{
#ifdef ENABLE_IBSI_SUPPORT
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handles = NULL;
    sqlite3_stmt **prep_stmt_arr = NULL;
#else
    REF_SERVICE_PREP_STMT_HANDLES *ref_service_prep_stmt_handle = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
#endif
    sqlite3_stmt *prepared_stmt = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_HandleChannelsRequestWithPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
    }
#ifdef ENABLE_IBSI_SUPPORT
    #ifdef ENABLE_ANDROID_EVOLUTION
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
    REF_IBSI_HDL_NUM_SER_ONLY, &ser_event_db_handles)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle status[0x%x]",
        status));
    }
    #else
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
    REF_IBSI_HDL_NUM, &ser_event_db_handles)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle status[0x%x]",
        status));
    }
    #endif
#else
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_LockAndGetFreeDBHandle(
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
#endif
    else
    {
        if(channels_req_params->query_locator_info.is_total_items_query)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for Channels total count \n"));
#ifdef ENABLE_IBSI_SUPPORT
            prep_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
                REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_COUNT);
            prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);
#else
            prepared_stmt =
                ref_service_prep_stmt_handle[handle_index].
                    ref_serv_prep_stmt_list[REF_PREP_STMT_IDX_GET_SERVICE_COUNT];
#endif
        }
        else
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for Channels DATA \n"));
#ifdef ENABLE_IBSI_SUPPORT
            prep_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
                REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_INFO);
            prepared_stmt = (prep_stmt_arr != NULL ? prep_stmt_arr[0] : NULL);
#else
            prepared_stmt =
                ref_service_prep_stmt_handle[handle_index].
                    ref_serv_prep_stmt_list[REF_PREP_STMT_IDX_GET_SERVICE_INFO];
#endif
        }
        if (prepared_stmt)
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
            DPA_JSON_REF_ExecuteChannelsRequest(channels_req_params, prepared_stmt, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
    }

#ifdef ENABLE_IBSI_SUPPORT
    if (ser_event_db_handles)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }
#else
    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_SERVICE_DB_HANDLE, handle_index))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Failed to release DB handle"));
    }
#endif
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindGenreValuesToQuery(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt)
{

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    USHORT genre = 0;
    ULONG genre_buffer_len = 0;
    UBYTE temp_genre_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    rsize_t genre_str_maxlen = DPA_TEMP_STRING_LENGTH_256B;
    char* p2str = NULL;
    UBYTE* genre_val = NULL;
    USHORT index = 0;

    DIAG_DECLARE_FUNCTION(("BindGenreValuesToQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        return status;
    }

    genre_buffer_len = strnlen_s((const char*)channels_req_params->genre_id,DPA_TEMP_STRING_LENGTH_256B);
    strncpy_s((char*)temp_genre_str, DPA_TEMP_STRING_LENGTH_256B, (const char*)channels_req_params->genre_id, genre_buffer_len);
    genre_val = (UBYTE *)strtok_s((char*)temp_genre_str, (rsize_t *)&genre_str_maxlen, (const char*)COMMA, &p2str);
    genre = (USHORT)atoi((const char*)genre_val);

    if(genre == REF_DEFAULT_GENRE_VALUE)
    {   /* binding default genre values */
         if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
              SERVICE_QUERY_BIND_IDX_NON_GENRE , REF_DEFAULT_GENRE_VALUE)))
          {
              DIAG_LOG_ERROR(g_dp_diag_segment_id,
                  ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sql_status));
          }
    }
    else
    {
        while(genre_val != NULL)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("genre values = %s",genre_val));
            genre = (USHORT)atoi((const char*)genre_val);
           /* binding multiple genre values in loop */
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
             (SERVICE_QUERY_BIND_IDX_GENRE_1 + index), genre)))
             {
                 DIAG_LOG_ERROR(g_dp_diag_segment_id,
                     ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sql_status));
             }
            index++;
            genre_val = (UBYTE *)strtok_s(NULL, (rsize_t *)&genre_str_maxlen, (const char*)COMMA, &p2str);
        }
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindChannelTypeValuesToQuery(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt, UBYTE bind_index)
{

    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    DPA_JSON_REF_CHANNEL_TYPE temp_channel_type = 0;
    DIAG_DECLARE_FUNCTION(("BindChannelTypeValuesToQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for (; temp_channel_type < DPA_JSON_REF_CHANNELTYPE_LASTVALUE ; ++temp_channel_type)
    {
        if (REF_DPA_CHECK_BIT(channels_req_params->ref_channel_type, temp_channel_type))
        {
            switch (temp_channel_type)
            {
                case DPA_JSON_REF_CHANNELTYPE_SD :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind SERVICE_QUERY_BIND_IDX_CHANNELTYPE_ for SD"));
                    if(SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                bind_index++, SRVC_TYPE_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE_1 : %x ",status));
                        break;
                    }
                    if(SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                 bind_index++, SRVC_TYPE_AVC_SD_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE: %x ",status));
                        break;
                    }
                    break;
                case DPA_JSON_REF_CHANNELTYPE_HD :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind SERVICE_QUERY_BIND_IDX_CHANNELTYPE_ for HD"));
                    if(SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                bind_index++, SRVC_TYPE_AVC_HD_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE : %x ",status));
                        break;
                    }
                    if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                 bind_index++, SRVC_TYPE_MPEG2_HD_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                    ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE: %x ",status));
                        break;
                    }
                    break;
                case DPA_JSON_REF_CHANNELTYPE_3D :
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind SERVICE_QUERY_BIND_IDX_CHANNELTYPE_ for 3D"));
                    if(SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                 bind_index++, SRVC_TYPE_3D_HD_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE : %x ",status));
                        break;
                    }
                    break;
                case DPA_JSON_REF_CHANNELTYPE_UHD:
                    DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Bind SERVICE_QUERY_BIND_IDX_CHANNELTYPE_ for UHD"));
                    if(SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                                bind_index++, SRVC_TYPE_HEVC_DIGITAL_TV)))
                    {
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in SERVICE_QUERY_BIND_IDX_CHANNELTYPE : %x ",status));
                        break;
                    }
                 /* TODO -Bind other ChannelType values */
                    break;
                default:
                    /* Ignore : to avoid warnings */
                    break;
                }
            }
        }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_BindChannelsRequestItems(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE3_STATUS sql_status = SQLITE_OK;
    unsigned long long triplet = 0;
    USHORT onid = 0;
    USHORT tsid = 0;
    USHORT sid = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_BindChannelsRequestItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
    }
    else if ((channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_SINGLE)
        && (channels_req_params->channel_id != NULL))
    {
        sscanf((char *)channels_req_params->channel_id, "dvb://%hx.%hx.%hx",
                        &onid, &tsid, &sid);

        triplet = FORM_TRIPLET(onid, tsid, sid);

        if (SQLITE_OK != (sql_status = sqlite3_bind_int64(prepared_stmt,
            SERVICE_QUERY_BIND_IDX_SERVICETRIPLET, triplet)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET %x ",sql_status));
        }

        if (channels_req_params->genre_id)
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                BindGenreValuesToQuery(channels_req_params, prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("BindGenreValuesToQuery failed status[0x%x]", status));
            }
        }

        if (channels_req_params->ref_channel_type)
        {
            if(!SYSTEM_STATUS_IS_OK(status =
                BindChannelTypeValuesToQuery(channels_req_params, prepared_stmt, SERVICE_QUERY_BIND_IDX_CHANNELTYPE_1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("BindChannelTypeValuesToQuery failed status[0x%x]", status));
            }
        }
        else
        {
            if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                   SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE, REF_DEFAULT_CHANNELTYPE_VALUE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in SERVICE_QUERY_BIND_IDX_IS_CHANNELTYPE : %x ",status));
            }
        }
    }
    else
    {
        do
        {
            /* If the multi user fav is enabled and active user is set
             then user id is set as the filter on favorite.
            Other wise the query by default checks the service is favorite */
            if(channels_req_params->active_user_id != ILLEGAL_USER_ID)
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    SERVICE_QUERY_BIND_IDX_USERID, channels_req_params->active_user_id)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sql_status));
                    break;
                }
            }
            if(channels_req_params->genre_id)
            {
                if(!SYSTEM_STATUS_IS_OK(status =
                    BindGenreValuesToQuery(channels_req_params, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("BindGenreValuesToQuery failed status[0x%x]", status));
                    break;
                }
            }
            /* Check if channelType filters has to be binded */
            if(channels_req_params->ref_channel_type)
            {
                if(!SYSTEM_STATUS_IS_OK(status =
                    BindChannelTypeValuesToQuery(channels_req_params, prepared_stmt,SERVICE_QUERY_BIND_IDX_CHANNELTYPE_1)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("BindChannelTypeValuesToQuery failed status[0x%x]", status));
                    break;
                }
            }
            else /* Bind default value if there is no channelType query param */
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                       SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE, REF_DEFAULT_CHANNELTYPE_VALUE)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in SERVICE_QUERY_BIND_IDX_IS_CHANNELTYPE : %x ",status));
                    break;
                }
            }
            /* Bind other filter items above this */

            /* limit and offset bind is only need for data query */
            if(sql_status == SQLITE_OK
                && channels_req_params->query_locator_info.is_total_items_query == FALSE)
            {
                if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    SERVICE_QUERY_BIND_IDX_OFFSET, channels_req_params->query_locator_info.effective_offset)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_OFFSET : %x ",sql_status));
                }
                else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
                    SERVICE_QUERY_BIND_IDX_LIMIT, channels_req_params->query_locator_info.effective_limit)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in DPA_REF_PLANNER_SIGNUP_QUERY_INDEX_LIMIT : %x ",sql_status));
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

