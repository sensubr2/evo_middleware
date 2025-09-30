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
*  File Name           : dpa_json_ref_categories_req.c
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
#include "dpa_json_ref_categories.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#endif

/************* Static function declarations **********************************/

static SYSTEM_STATUS ParseCatgoriesRequestPath(DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CATEGORIES_REQUEST_PARAMS *categories_req_params);


/************* Global function definitions **********************************/
SYSTEM_STATUS DPA_JSON_REF_GetCatgoriesList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    REF_CATEGORIES_REQUEST_PARAMS catgories_req_params = {{0}};
    VWS_JSON_Context_t json_resp = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetCatgoriesList"));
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
    else if (!SYSTEM_STATUS_IS_OK(status = ParseCatgoriesRequestPath(request_params, &catgories_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseCatgoriesRequestPath failed status[0x%x]", status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_ExecuteCategoriesRequest(&catgories_req_params, &json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_ExecuteCategoriesRequest failed status[0x%x]", status));
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp, status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("REF DPA_JSON_REF_GetCatgoriesList:\n %s",
                json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term failed.."));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/************* Static function definitions **********************************/

static SYSTEM_STATUS ParseCatgoriesRequestPath(DPA_JSON_REQUEST_PARAMS *request_params,
                                REF_CATEGORIES_REQUEST_PARAMS *categories_req_params)
{
    SYSTEM_STATUS status                = DP_API_STATUS_OK;
    USHORT count                        = 0;
    UBYTE keyword[MAX_LENGTH]           = {0};
    int str_operation_ret_status = 0;

    DIAG_DECLARE_FUNCTION(("ParseCatgoriesRequestPath"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_INVALID;

    if (!request_params->path || !request_params->path_length)
    {
        return DP_API_STATUS_NOT_OK;
    }


    count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count), keyword,
            BACKLASH_DELIMITER);
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("categories path Keyword:%s", keyword));

    /* check for 'categories' keyword */
    if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
            DPA_REF_CATEGORIES,&str_operation_ret_status)) &&
            (!str_operation_ret_status))
    {
        categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_ALL;

        while(count < (request_params->path_length-1))
        {
            count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count), keyword,
                BACKLASH_DELIMITER);
                    /*zero length means we have either
                        "/categories/" or "/categories" request URI.   */
            if(!strnlen_s((char *)keyword, DPA_TEMP_STRING_LENGTH_32B))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("categories path Keyword:%s", keyword));
                break;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                DPA_REF_CATEGORIES_VOD,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
            {
                categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_VOD;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                DPA_REF_CATEGORIES_VOD_GENRE_LIST,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
            {
                categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_VOD_GENRE_LIST;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                DPA_REF_CATEGORIES_VOD_TOP_LEVEL_GENRE_LIST,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
            {
                categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_VOD_TOP_LEVEL_GENRE_LIST;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                DPA_REF_CATEGORIES_LINEAR_GENRELIST,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
            {
                categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_LINEAR_GENRE_LIST;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                DPA_REF_CATEGORIES_CHANNEL_GENRE_LIST,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
            {
                categories_req_params->req_type = REF_CATEGORIES_REQUEST_TYPE_CHANNEL_GENRE_LIST;
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Parameter in parse path."));
                break;
            }
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("categories path Keyword:%s", keyword));
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Parameter in parse path."));
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("exit categories_req_params->req_type %d", categories_req_params->req_type));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

