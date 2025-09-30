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
*  File Name           : dpa_json_ref_channels_resp.c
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
#include "dpa_json_ref_channels.h"

/************* Static function declarations **********************************/

static SYSTEM_STATUS GetTotalItemsForChannelsRequest(
                                    REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp);

/************* Global function definitions **********************************/

SYSTEM_STATUS DPA_JSON_REF_ExecuteChannelsRequest(
                                REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                sqlite3_stmt *prepared_stmt,
                                VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS (*sql_response_for_prepared_query)
        (REF_CHANNELS_REQUEST_PARAMS *, sqlite3_stmt *, VWS_JSON_Context_t *) = NULL;
    USHORT no_of_items_in_result = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if(channels_req_params->query_locator_info.is_total_items_query)
    {
        sql_response_for_prepared_query = GetTotalItemsForChannelsRequest;
    }
    else
    {
        sql_response_for_prepared_query = DPA_JSON_REF_GetJsonDataForChannelsRequest;
    }

    if(!channels_req_params->query_locator_info.is_total_items_query)
    {
        if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            VWS_JSON_StartObject(json_resp);
            VWS_JSON_AddItem(json_resp, JSON_REF_FLD_CHANNELS);
            VWS_JSON_StartArray(json_resp);
        }
    }

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Channels SQL Done : No data Available"));
           status = DP_API_STATUS_NO_DATA;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            if(!channels_req_params->query_locator_info.is_total_items_query)
            {
                VWS_JSON_AddItem(json_resp, NULL);
            }
            no_of_items_in_result++;

            if (DP_API_STATUS_OK != (status = sql_response_for_prepared_query(
               channels_req_params, prepared_stmt, json_resp)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Step callback STATUS[0x%x]", status));
               break;
            }

            if(!channels_req_params->query_locator_info.is_total_items_query)
            {
                VWS_JSON_EndObject(json_resp);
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

    if(status == DP_API_STATUS_OK
        && !channels_req_params->query_locator_info.is_total_items_query)
    {
         /* count and Total Number need to handled only for /channels/{channelID}*/
        if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            VWS_JSON_EndArray(json_resp);

            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL,
                channels_req_params->query_locator_info.total_items);

            /* Add locator details */
            if(channels_req_params->query_locator_info.total_items > 0)
            {
                DPA_JSON_REF_AddLocatorDetails(json_resp,
                    &channels_req_params->query_locator_info, no_of_items_in_result);
                DPA_JSON_REF_AddLinkDetails(json_resp,
                    &channels_req_params->query_locator_info,
                    channels_req_params->url_query_params,
                    no_of_items_in_result);
            }
            VWS_JSON_EndObject(json_resp);
        }
    }

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/************* Static function definitions **********************************/

static SYSTEM_STATUS GetTotalItemsForChannelsRequest(
                                    REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp)
{
    ULONG items = 0;

    DIAG_DECLARE_FUNCTION(("GetTotalItemsForChannelsRequest"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    items = sqlite3_column_int(prepared_stmt, 0);
    channels_req_params->query_locator_info.total_items += items;

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("No of items in this callback [%u] total_items [%u]", (unsigned int)items,
            (unsigned int)channels_req_params->query_locator_info.total_items));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DPA_JSON_REF_GetJsonDataForChannelsRequest(
                                    REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    VWS_JSON_Context_t *json_resp)
{
    UBYTE               service_id[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE               temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE               href [VWS_MAX_URI_LEN] = {0};
    UBYTE               encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    unsigned long long  triplet = 0;
    REF_CHANNELS_SYSTEM_FLAGS sys_flag = {0};
    ULONG               flag = 0;
    ULONG               is_favorite = 0;
    ULONG               is_locked = 0;
    UBYTE               *buff = NULL;
    USHORT              service_type = 0;
    SHORT               column_value = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_GetJsonDataForChannelsRequest");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

/* ULive01955835 :
   The service "Name, Description and Provider" is always in DVB string format
   when metadata is received from broadcast HE (in current DB schema).
   This needs to be converted to UTF8 before giving it to application.

    TODO: After DB config for UTF8 or DVB string is defined,
    then a check need to be added here before converting to UTF8
*/

    if(!channels_req_params || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        return DP_API_STATUS_NOT_OK;
    }

    VWS_JSON_StartObject(json_resp);

    /* Service LCN */
    column_value = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_LCN);
    sprintf((char*)temp_str,"%d",column_value);
    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_FLD_CHANNEL_NUMBER, (const char*)temp_str);

    /* Service Name */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_NAME)))
    {
        VWS_Handle_Conversions(json_resp, JSON_REF_FLD_CHANNEL_NAME,
            (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
    }

    /* Service Locator and Service Channel */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_SERVICETRIPLET)))
    {
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)buff);
        sprintf((char*)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(triplet));
        if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            memset_s(channels_req_params->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            strcpy_s((char *)channels_req_params->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char*)temp_str);
        }
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_ID, (const char *)temp_str);
        strcpy_s((char*)service_id, DPA_TEMP_STRING_LENGTH_256B, (char*)temp_str);
    }

    /* System Flag */
    flag = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_SYSTEMFLAGS);
    memcpy_s((void *)&sys_flag,sizeof(sys_flag),(const void *)&flag,sizeof(sys_flag));
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_REF_FLD_PLAYABLE, sys_flag.is_playable);

    /* Service Favorite*/
    is_favorite = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_FAVORITE);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_REF_FLD_FAVORITE, is_favorite);

    /* Service lock */
    is_locked = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_BLOCKED);
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_REF_FLD_BLOCKED, is_locked);

    /* Service Type */
    service_type = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_TYPE);
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
    if (SYSTEM_STATUS_IS_OK(DPA_DB_GetChannelTypeValues(service_type, (char *)temp_str)))
    {
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_CHANNEL_TYPE, (const char *)temp_str);
    }

    /* video format*/
    memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_256B, 0, DPA_TEMP_STRING_LENGTH_256B);
    if (SYSTEM_STATUS_IS_OK(DPA_JSON_REF_GetVideoFormat(service_type, 0, temp_str)))
    {
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_VIDEO_FORMAT, (const char*)temp_str);
    }

    /* Add genre information */
    buff = NULL;
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_GENRE)))
    {
        DPA_JSON_REF_AddGenreToJson(json_resp, buff);
    }

    /* getting and adding media info to JSON */
    if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_MEDIA)))
    {
        VWS_Format_JSON_Property_To_JSON(json_resp, JSON_REF_FLD_MEDIA,
            (const char *)buff);
    }

    /* Create the _links field per instance*/
    {
        /*Update the individual self link*/
        VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_LINKS);
        VWS_JSON_StartObject(json_resp);

        VWS_JSON_URI_Encode((char*)service_id,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char*)encoded_str);
        FORM_CHANNEL_ID_URL(href, encoded_str);

        VWS_Format_Link_To_JSON (json_resp,(const char *)JSON_FIELD_LINK_SELF,
                     (const char*) href, (const char *)HTTP_REQ_GET, false);

        /* Include favorite link*/
        memset_s((void*)href, VWS_MAX_URI_LEN, 0, VWS_MAX_URI_LEN);


        /* favorite and locked links formation */
        DPA_JSON_REF_UTIL_FormFavBlckLinks(json_resp, encoded_str,
        is_favorite, is_locked);

        VWS_JSON_EndObject(json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

