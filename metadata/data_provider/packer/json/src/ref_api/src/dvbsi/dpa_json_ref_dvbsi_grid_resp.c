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
*  File Name           : dpa_json_ref_grid_resp.c
*  Author              :
*
*  Description         :  This file provides the excecution of grid query and packing the json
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

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* LPS includes */
#include "lpsapi_common.h"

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

#include "event_db.h"


/************************************************* Static function declarations ***********************************************/
static SYSTEM_STATUS GetDVBSIGridInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        VWS_JSON_Context_t *json_resp, uint32_t start_db_day, uint32_t end_db_day);

static SYSTEM_STATUS BindGridRequestItems(
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS ExcecuteGridScheduleRequest (REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                         sqlite3_stmt *prepared_stmt, VWS_JSON_Context_t *json_resp,
                                                         USHORT event_index, ULONG seg_start_time);

/*********************************************** Global function definitions ************************************************/

 SYSTEM_STATUS DPA_JSON_REF_GetChannelScheduleInfo(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                                               REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                               sqlite3_stmt *prepared_stmt,VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status                = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status        = SQLITE_ERROR;
    USHORT no_of_items_in_result        = 0;
    NDS_TIME nds_time                   = {0};
    int32_t start_db_day = 0;
    int32_t end_db_day = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetChannelScheduleInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !content_instance_req_info || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        status =  DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (content_instance_req_info->params->start_date_time == 0)
    {
        if (OK == APIGetUtcNdsCurrentTime(&nds_time))
        {
            content_instance_req_info->params->start_date_time = MJD_TO_EPOCH(nds_time.mjd) + nds_time.mutc;
        }
        else
        {
            goto Exit;
        }
    }

    if (content_instance_req_info->params->duration== 0)
    {
        content_instance_req_info->params->duration = REF_GRID_TIME_MAX_LIMIT_DEFAULT_VALUE;
    }

    getDBDayForGrid(content_instance_req_info->params->start_date_time,
        (content_instance_req_info->params->start_date_time + content_instance_req_info->params->duration), &start_db_day, &end_db_day);

     VWS_JSON_StartObject(json_resp);
     VWS_JSON_AddItem(json_resp, JSON_REF_FLD_CHANNELS);
     VWS_JSON_StartArray(json_resp);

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
            VWS_JSON_AddItem(json_resp, NULL);
            no_of_items_in_result++;

            if (DP_API_STATUS_OK != (status = DPA_JSON_REF_GetJsonDataForChannelsRequest(
               channels_req_params, prepared_stmt, json_resp)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Step callback STATUS[0x%x]", status));
               break;
            }
            else
            {
                memset_s(content_instance_req_info->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                snprintf((char *)content_instance_req_info->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char *)channels_req_params->channel_id);
                GetDVBSIGridInfo(content_instance_req_info,
                                        json_resp, start_db_day, end_db_day);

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
        if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            VWS_JSON_EndArray(json_resp);

            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL,channels_req_params->query_locator_info.total_items);
                //channels_req_params->query_locator_info.total_items);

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

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetDVBSIGridInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        VWS_JSON_Context_t *json_resp, uint32_t start_db_day, uint32_t end_db_day)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    REF_CONTENT_PREP_STMT_HANDLES *ref_cont_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT st_db_idx = 0;
    USHORT end_db_idx = REF_MAX_NUM_DB_DAYS;
    SHORT handle_index = REF_INVALID_HANDLE;

    DIAG_DECLARE_FUNCTION(("GetDVBSIGridInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, "schedule");
    VWS_JSON_StartArray(json_resp);

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
        REF_CONTENT_DB_HANDLE, (void **)&ref_cont_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]", handle_index));
    }

    for(; st_db_idx < end_db_idx; st_db_idx++)
    {
        if (REF_IS_HANDLE_NOT_VALID(handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("New content query"));
            prepared_stmt = (sqlite3_stmt *)DPA_JSON_REF_PrepareNewContentQuery(
                REF_QUERY_INDEX_GET_CONTENT_FOR_CONTENT_SCHEDULE, st_db_idx);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("prepared query"));
            prepared_stmt =
            ref_cont_prep_stmt_handle[handle_index].ref_cont_prep_stmt_list[
                        REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_SCHEDULE + st_db_idx];
        }
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(!SYSTEM_STATUS_IS_OK (status = BindGridRequestItems(
                                        content_instance_req_info, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("Error in BindGridRequestItems : %x ",status));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExcecuteGridScheduleRequest(content_instance_req_info, prepared_stmt, json_resp, 0, 0)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }

        if (REF_IS_HANDLE_NOT_VALID(handle_index))
        {
            DPA_JSON_REF_ReleasePreparedQuery(prepared_stmt);
        }
    }

    if ((!REF_IS_HANDLE_NOT_VALID(handle_index)) && (DP_API_STATUS_OK !=
        DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_CONTENT_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    VWS_JSON_EndArray(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindGridRequestItems(
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, sqlite3_stmt *prepared_stmt)
{
    unsigned long long service_triplet = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    unsigned long long      min_row_id = 0;
    unsigned long long      max_row_id = 0;
    SERVICE_REF serv_ref = {0};
    ULONG                   eit_start_day;

    DIAG_DECLARE_FUNCTION(("BindGridRequestItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* find service handle for the given service tripplet from services_seq.Service table*/
    sscanf((const char *)content_instance_req_info->channel_id, REF_DVB_HEX_FORMAT_SPECIFIER, &(serv_ref.original_network_id),
                                         &(serv_ref.transport_stream_id),
                                         &(serv_ref.service_id));

    service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                            serv_ref.original_network_id,
                            serv_ref.transport_stream_id,
                            serv_ref.service_id);



    DBE_GetEITStartDay(&eit_start_day);
    min_row_id = (service_triplet << 16) |
                        (DBE_GET_EVENT_TIME_OFFSET((content_instance_req_info->params->start_date_time), eit_start_day) & 0xFFFF);
    max_row_id = (service_triplet << 16) |
                        (DBE_GET_EVENT_TIME_OFFSET((content_instance_req_info->params->start_date_time + content_instance_req_info->params->duration), eit_start_day) & 0xFFFF);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("eit_start_day:0x%X ]", eit_start_day));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("window_start_day:0x%X ]", content_instance_req_info->params->start_date_time));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("window_duration:0x%X ]", content_instance_req_info->params->duration));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("service:0x%llX WindSt:0X%llX, WindEnd:0X%llX]", service_triplet,min_row_id,max_row_id));

    if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, min_row_id))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("BindGridRequestItems: Bind index[1] Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 2, max_row_id))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("BindGridRequestItems: Bind index[2] Failed."));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExcecuteGridScheduleRequest (REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                         sqlite3_stmt *prepared_stmt, VWS_JSON_Context_t *json_resp,
                                                         USHORT event_index, ULONG seg_start_time)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT sqlite_status = SQLITE_ERROR;
    uint32_t old_saved_offset = 0U;
    bool old_firstItem = false;
    uint32_t old_depth = 0U;
    USHORT event_id = 0U;

    DIAG_DECLARE_FUNCTION(("ExcecuteGridScheduleRequest"));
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
            event_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_EVENT_ID);
            memset_s(content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            snprintf((char *)content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                "%s;%hx",content_instance_req_info->channel_id,event_id);

            /* saving the current offset in json context, as it will
                        help to clear the data till this offset to avoid
                        json formation error.
                        Schedule info is optional.*/
            old_saved_offset = content_instance_req_info->params->json_resp->offset;
            old_firstItem = content_instance_req_info->params->json_resp->firstItem;
            old_depth = content_instance_req_info->params->json_resp->depth;

            VWS_JSON_AddItem(json_resp, NULL);
            VWS_JSON_StartObject(json_resp);

            if (DP_API_STATUS_OK != (status = DPA_JSON_REF_FillContentInstanceJSONData(
                                              content_instance_req_info, prepared_stmt)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_FillContentInstanceJSONData failed STATUS[0x%x].\
                        clearing buffer, going back to saved offset.", status));
               if(!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                    (content_instance_req_info->params->json_resp, old_saved_offset, old_firstItem,old_depth)))
               {
                   DIAG_LOG_ERROR(g_dp_diag_segment_id,
                       ("VWS_JSON_ClearJsonBufferFromOffset for ExcecuteGridScheduleRequest failed"));
                   status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
               }
               break;
            }
            VWS_JSON_EndObject(json_resp);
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

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

