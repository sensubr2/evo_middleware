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
*  File Name           : dpa_json_ref_categories_resp.c
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* System common headers */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* Inter module includes */
#include "sqlite3.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_db_util.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dpa_json.h"
#include "dpa_json_util.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_categories.h"

/************* Static function declarations **********************************/

static SYSTEM_STATUS GetJsonDataForChannelGenreList(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                    VWS_JSON_Context_t *json_resp);

 static SYSTEM_STATUS  GetJsonDataForCategoriesRequestAll(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                    VWS_JSON_Context_t *json_resp);

 static SYSTEM_STATUS AddGenreJsonData(VWS_JSON_Context_t *json_resp,USHORT max_num_genre,
                                    USHORT *genre_id,UBYTE** genre_name);


/************* Global function definitions **********************************/

SYSTEM_STATUS DPA_JSON_REF_ExecuteCategoriesRequest(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                                                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!categories_req_params || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_ExecuteCategoriesRequest : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if(categories_req_params->req_type == REF_CATEGORIES_REQUEST_TYPE_ALL)
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetJsonDataForCategoriesRequestAll(categories_req_params, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("GetJsonDataForCategoriesRequest failed  status[0x%x]", status));
        }
    }
    else if(categories_req_params->req_type == REF_CATEGORIES_REQUEST_TYPE_CHANNEL_GENRE_LIST)
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetJsonDataForChannelGenreList(categories_req_params, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("GetJsonDataForChannelGenreList failed status[0x%x]", status));
        }
    }
    else if(categories_req_params->req_type == REF_CATEGORIES_REQUEST_TYPE_VOD || REF_CATEGORIES_REQUEST_TYPE_VOD_GENRE_LIST || 
                                               REF_CATEGORIES_REQUEST_TYPE_VOD_TOP_LEVEL_GENRE_LIST || REF_CATEGORIES_REQUEST_TYPE_LINEAR_GENRE_LIST )
    {
        status = DP_API_STATUS_NOT_SUPPORTED;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("GetJsonDataForCategoriesRequest failed status[0x%x]", status));
    }
    else
    {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Invalid categories request type failed status[0x%x]", status));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/************* Static function definitions **********************************/


static SYSTEM_STATUS AddGenreJsonData(VWS_JSON_Context_t *json_resp,USHORT max_num_genre,
                                   USHORT *genre_id,UBYTE** genre_name)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE  href [VWS_MAX_URI_LEN] = {0};
    USHORT genre_idx = 0;
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    DIAG_DECLARE_FUNCTION(("AddGenreJsonData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!json_resp || !max_num_genre)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" AddGenreJsonData : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    for(genre_idx = 0;genre_idx < max_num_genre;genre_idx++)
    {
        if(genre_idx)
        {
            VWS_JSON_AddItem(json_resp, NULL);
        }
        sprintf(temp_str,"%d",genre_id[genre_idx]);

        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_GENREID, (const char*)temp_str);
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_GENRE_NAME, (const char*)genre_name[genre_idx]);
        VWS_JSON_EndObject(json_resp);

        memset_s((void *)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0 ,DPA_TEMP_STRING_LENGTH_256B);
    }

    VWS_JSON_EndArray(json_resp);
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);

    FORM_CATEGORIES_TYPE_URL(href, DPA_REF_CATEGORIES_CHANNEL_GENRE_LIST);

    VWS_Format_Link_To_JSON (json_resp,(const char *)JSON_FIELD_LINK_SELF,
             (const char*) href, (const char *)HTTP_REQ_GET, false);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetJsonDataForChannelGenreList(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT max_genre = 0;
    USHORT genre_id[MAX_NUM_GENRE] = {0};
    UBYTE *genre_name[MAX_NUM_GENRE] = {0};
    USHORT genre_idx = 0;
    DIAG_DECLARE_FUNCTION(("GetJsonDataForChannelGenreList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(genre_idx = 0;genre_idx < MAX_NUM_GENRE;genre_idx++)
    {
        genre_name[genre_idx] = (UBYTE *)DP_Malloc(DPA_TEMP_STRING_LENGTH_256B);
        memset_s((void *)genre_name[genre_idx], DPA_TEMP_STRING_LENGTH_256B, 0 ,DPA_TEMP_STRING_LENGTH_256B);
    }

    if(!genre_name[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("genre_values Memory Allocation failed"));
        return status;
    }

    VWS_JSON_StartObject(json_resp);
    VWS_JSON_AddItem(json_resp, JSON_REF_FLD_GENRES);
    VWS_JSON_StartArray(json_resp);

    if (!SYSTEM_STATUS_IS_OK(status = DPA_DB_GetGenreList(&max_genre, genre_id, genre_name)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetJsonDataForChannelGenreList failed status[0x%x]", status));
    }
    else
    {
        status = AddGenreJsonData(json_resp, max_genre,genre_id,genre_name);
    }

    if(genre_name[0])
    {
        for(genre_idx = 0;genre_idx<MAX_NUM_GENRE;genre_idx++)
        {
            DP_FREE(genre_name[genre_idx]);
        }
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


static SYSTEM_STATUS GetJsonDataForCategoriesRequestAll(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                    VWS_JSON_Context_t *json_resp)
{

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE  href [VWS_MAX_URI_LEN] = {0};
    DIAG_DECLARE_FUNCTION("GetJsonDataForCategoriesRequestAll");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_StartObject(json_resp);
    VWS_JSON_AddItem(json_resp, JSON_REF_FLD_CATEGORIES);
    VWS_JSON_StartArray(json_resp);

    if (!SYSTEM_STATUS_IS_OK(status = GetJsonDataForChannelGenreList(categories_req_params, json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetJsonDataForChannelGenreList failed status[0x%x]", status));
    }
    VWS_JSON_EndArray(json_resp);
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);
    sprintf((char *)href, "/categories");
    VWS_Format_Link_To_JSON (json_resp,(const char *)JSON_FIELD_LINK_SELF,
                 (const char*) href, (const char *)HTTP_REQ_GET, false);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

