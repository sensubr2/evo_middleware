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
*  Task/Module Name    : middleware-connected-blocked
*  File Name           : dpa_json_mw_connected_blocked.c
*  Author              : vnagamai
*  Originated          : 15-Nov-2021
*
*  Description         : setting the blocked channel list for the current
*                        active profile when multi-user profile is enabled in
*                        connected mode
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
#include "dp_common.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_mw_connected_blocked.h"

/************* Static function declarations **********************************/

static BOOLEAN ValidateRequestParams(DPA_JSON_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ParsePayloadAndSetBlocked(DPA_JSON_REQUEST_PARAMS *request_params);

/************* Static function definitions ***********************************/

static BOOLEAN ValidateRequestParams(DPA_JSON_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_valid = FALSE;

    if(request_params
        && request_params->path
        && (request_params->path_length > 0)
        && request_params->response_callback
        && request_params->user_data)
    {
        is_valid = TRUE;
    }

    return is_valid;
}

static SYSTEM_STATUS ParsePayloadAndSetBlocked(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEMUTIL_JSON_Item_Type json_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    USHORT lcn_count = 0;
    USHORT arr_idx = 0;
    char *lcn = NULL;
    SYSTEMUTIL_JSON_Item lockchannel_root = NULL;
    SERVICE_LIST_BLOCKED service_list = {0};

    DIAG_DECLARE_FUNCTION(("ParsePayloadAndSetBlocked"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                (char*)request_params->payload);
        if (!json_root)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("json root is empty status[0x%x]", status));
            break;
        }

        json_type = SYSTEMUTIL_JSON_Item_GetType(json_root);
        DIAG_LOG_INFO(g_dp_diag_segment_id,("json_type 1: %d", json_type));
        if (json_type != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("json_type != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT status[0x%x]", status));
            break;
        }

        if (!(lockchannel_root = DPA_JSON_Malloc(sizeof(SYSTEMUTIL_JSON_Item))))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("VWS_alloc failed for media_root Item"));
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                json_root, JSON_STRING_LCN,
                (void *)lockchannel_root)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("PARAM \"lcn\" is not passed status[0x%x]", status));
            break;
        }

        lcn_count = SYSTEMUTIL_JSON_Array_GetSize(*(SYSTEMUTIL_JSON_Item *)lockchannel_root);
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Number of services in request : %u", lcn_count));

        if (!SYSTEM_STATUS_IS_OK(status = DBS_DB_ConnectedBLKDelete()))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DBS_DB_ConnectedBLKDelete( ) failed with 0x%08X", status));
            break;
        }

        service_list.no_of_services = lcn_count;
        if (NULL == (service_list.pseudo_ch = (uint16_t *)DPA_JSON_Malloc(lcn_count * sizeof(uint16_t))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_Malloc failed for service_list.pseudo_ch, lcn_count[%d]", lcn_count));
            break;
        }

        for(arr_idx = 0; arr_idx < lcn_count; arr_idx++)
        {
            if (!(json_array_item = SYSTEMUTIL_JSON_Array_GetItem(*(SYSTEMUTIL_JSON_Item *)lockchannel_root, arr_idx)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("JSON ITEM INDEX[%hu] NOT FOUND.. ", arr_idx));
                break;
            }
            lcn = (char *) SYSTEMUTIL_JSON_Item_GetString(json_array_item);
            DIAG_LOG_INFO(g_dp_diag_segment_id,("lcn at idx:%d is %s ", arr_idx, lcn));
            service_list.pseudo_ch[arr_idx] = atoi(lcn);
        }

        if (!SYSTEM_STATUS_IS_OK(status = DBS_DB_ConnectedBLKInsert(&service_list)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DBS_DB_ConnectedBLKInsert: failed with 0x%08X", status));
            break;
        }
        status = DP_API_STATUS_OK;
    } while(FALSE);

    if (service_list.pseudo_ch)
    {
        DPA_JSON_Free(service_list.pseudo_ch);
        service_list.pseudo_ch = NULL;
    }

    /* Destroy JSON items */
    if (lockchannel_root)
    {
        DPA_JSON_Free(lockchannel_root);
        lockchannel_root = NULL;
    }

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

/************* Global function definitions **********************************/

SYSTEM_STATUS DPA_JSON_MiddlewareApi_PutConnectedBlockedChannels(
                            DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UBYTE           *error_msg = "DPA Internal Error";
    BOOLEAN         is_connected_blocked_channel_impl_enabled = CLIENT_IsConnectedBlockedChannelImplEnabled();

    DIAG_DECLARE_FUNCTION(("DPA_JSON_MiddlewareApi_PutConnectedBlockedChannels"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!is_connected_blocked_channel_impl_enabled)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CLIENT_CONNECTED_BLOCKED_CHANNEL_IMPL_ENABLED is false, status[0x%x]", status));
    }
    else if (!ValidateRequestParams(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed while validating request params, status[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ParsePayloadAndSetBlocked(request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ParsePayload failed status[0x%x]", status));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        request_params->response_callback(request_params->user_data,
                                  200,
                                  0,
                                  NULL,
                                  true,
                                  NULL,
                                  NULL,
                                  0,
                                  false);
        DIAG_LOG_INFO(g_dp_diag_segment_id,("response_callback 200 OK !!"));
    }
    else
    {
        request_params->response_callback(request_params->user_data,
                                  HTTP_CODE_INTERNAL_ERROR,
                                  strlen(error_msg),
                                  "text/plain; charset=utf-8",
                                  true,
                                  NULL,
                                  (const char *) error_msg,
                                  strlen(error_msg)+1,
                                  false);
        DIAG_LOG_INFO(g_dp_diag_segment_id,("response_callback DPA Internal Error status[0x%x]", status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

