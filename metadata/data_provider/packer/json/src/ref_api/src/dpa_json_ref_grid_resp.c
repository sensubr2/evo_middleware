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
#include "ucos.h"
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
#include "apisienq.h"
#include "database.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"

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

/* Nvram */
#include "memcfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"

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

/************************************************* Static function declarations ***********************************************/
static SYSTEM_STATUS GetIBSIGridInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                       VWS_JSON_Context_t *json_resp, DB_SEG_INFO *db_seg_info_list);

static SYSTEM_STATUS FillIBSIGridRow(sqlite3_stmt **grid_stmts,
                                       ULONG svc_handle,
                                       VWS_JSON_Context_t *json_resp,
                                       DB_SEG_INFO *db_seg_info_list,
                                       REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);

static SYSTEM_STATUS BindGridRequestItems (ULONG svc_handle, DB_SEG_INFO *temp_list, sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS ExcecuteGridScheduleRequest (REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                         sqlite3_stmt *prepared_stmt, VWS_JSON_Context_t *json_resp,
                                                         USHORT event_index, ULONG seg_start_time);

static SYSTEM_STATUS GetEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                       VWS_JSON_Context_t *json_resp);

static void FillEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                               PROGRAM_EVENT_INFO *event_info,
                               VWS_JSON_Context_t *json_resp);

/*********************************************** Global function definitions ************************************************/

 SYSTEM_STATUS DPA_JSON_REF_GetChannelScheduleInfo(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                                               REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                               sqlite3_stmt *prepared_stmt,VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status                = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status        = SQLITE_ERROR;
    USHORT no_of_items_in_result        = 0;
    NDS_TIME nds_time                   = {0};
    DB_SEG_INFO *db_seg_info_list   = NULL;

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

    /* status check is avoided, there could be case even before directory db acquisition grid query is fired.
            Instead of sending error, atleast channel response is sent*/
    DB_DIR_GetSegmentInfo(content_instance_req_info->params->start_date_time,
                         (content_instance_req_info->params->start_date_time + content_instance_req_info->params->duration),
                         &db_seg_info_list);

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

                /* Not checking the status of schedule output . Even if schedule information is missing channel information is sent*/
                if(channels_req_params->query_locator_info.events_limit == MAX_EITPF_EVENTS)
                {
                    /* Channel event information filling from EitPF */
                    GetEitPFEventInfo(content_instance_req_info, json_resp);
                }
                else if ((db_seg_info_list) && (db_seg_info_list->total_segs != 0))
                {
                    GetIBSIGridInfo(content_instance_req_info, json_resp, db_seg_info_list);
                }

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
        else if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_SINGLE)
        {
            VWS_JSON_EndArray(json_resp);
            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL, no_of_items_in_result);
            /* Add the self link details */
            DPA_JSON_REF_AddLinkDetails(json_resp,
                    &channels_req_params->query_locator_info,
                    channels_req_params->url_query_params,
                    no_of_items_in_result);
            VWS_JSON_EndObject(json_resp);
        }
    }

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

    if (db_seg_info_list)
    {
        DB_DIR_DelSegList((void **)&db_seg_info_list);
    }

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIGridInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                            VWS_JSON_Context_t *json_resp, DB_SEG_INFO *db_seg_info_list)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG svc_handle = 0U;
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handles = NULL;
    sqlite3_stmt **stmnt_arr = NULL, **event_stmnt_arr = NULL;
    SERVICE_REF serv_ref = {0};

    DIAG_DECLARE_FUNCTION(("GetIBSIGridInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, "schedule");
    VWS_JSON_StartArray(json_resp);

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
                                         REF_IBSI_HDL_NUM_DB_EVE_QRY_GRID);

        if(!stmnt_arr || !event_stmnt_arr)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("service,event db statements not yet prepared. stmnt_arr[0x%x], event_stmnt_arr[0x%x]",
                stmnt_arr,event_stmnt_arr));
            status = DP_API_STATUS_NO_DATA;
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }

        /* find service handle for the given service tripplet from services_seq.Service table*/
        sscanf((const char *)content_instance_req_info->channel_id, "dvb://%hx.%hx.%hx", &(serv_ref.original_network_id),
                                             &(serv_ref.transport_stream_id),
                                             &(serv_ref.service_id));

         status = DPA_JSON_REF_UTIL_GetServiceHandle(stmnt_arr[0], serv_ref, &svc_handle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting service handle [%d]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }
        content_instance_req_info->params->stmt_handle = (void *)ser_event_db_handles;

         status = FillIBSIGridRow(event_stmnt_arr,svc_handle, json_resp, db_seg_info_list,content_instance_req_info);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting event row [%d]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
            break;
        }

        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }while(0);

    VWS_JSON_EndArray(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS FillIBSIGridRow(sqlite3_stmt **grid_stmts,
                                       ULONG svc_handle,
                                       VWS_JSON_Context_t *json_resp,
                                       DB_SEG_INFO *db_seg_info_list,
                                       REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DB_SEG_INFO *temp_list = NULL;

    DIAG_DECLARE_FUNCTION(("FillIBSIGridRow"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    temp_list = db_seg_info_list;

/*check for temp_list in initial stage */
    while (temp_list != NULL)
    {
        sqlite3_stmt *grid_stmt = grid_stmts[temp_list->seg_num];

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

        if(!SYSTEM_STATUS_IS_OK(status =
            BindGridRequestItems(svc_handle , temp_list, grid_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Opearation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            ExcecuteGridScheduleRequest(content_instance_req_info, grid_stmt, json_resp, temp_list->seg_num, temp_list->seg_start_time)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
        temp_list = temp_list->next;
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
            content_instance_req_info->params->start_date_time = seg_start_time;
            content_instance_req_info->params->event_seg_num = event_index;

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

static SYSTEM_STATUS BindGridRequestItems (ULONG svc_handle, DB_SEG_INFO *temp_list, sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sql_status = SQLITE_OK;
    ULONG start_rowid = 0;
    ULONG end_rowid = 0;
    ULONG max_rowid = 0;

    DIAG_DECLARE_FUNCTION(("BindGridRequestItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    start_rowid = (svc_handle << 19)| temp_list->st_time_offset;
    max_rowid = (svc_handle << 19)| temp_list->day_offset;
    end_rowid = (svc_handle << 19)| temp_list->end_time_offset;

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
    else if (SQLITE_OK != (sql_status = sqlite3_bind_int(prepared_stmt,
        CONTENT_QUERY_BIND_IDX_END_ROWID, end_rowid)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in binding CONTENT_QUERY_BIND_IDX_END_ROWID ",sql_status));
    }

    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS GetEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                       VWS_JSON_Context_t *json_resp)
{
    PROGRAM_EVENT_INFO program_event_info   = {0};
    SERVICE_REF srv_ref                     = {0};
    STATUS api_status                       = ERROR;
    UBYTE present_following                 = 0;
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time                       = {0};

    DIAG_DECLARE_FUNCTION(("GetEitPFEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered GetEitPFEventInfo"));

    if (VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, "schedule"))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed"));
    }
    else if (VWS_STATUS_OK != VWS_JSON_StartArray(json_resp))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartArray failed"));
    }
    else
    {
        do
        {
            sscanf((const char *)content_instance_req_info->channel_id, "dvb://%hx.%hx.%hx", &(srv_ref.original_network_id),
                   &(srv_ref.transport_stream_id), &(srv_ref.service_id));
            /* current event */
            api_status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&srv_ref, present_following, &program_event_info);
            if(OK != api_status)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                              ("ENGAPIDvbEimGetDVBEitPFProgramEventInfo() failed"));
                break;
            }
            FillEitPFEventInfo(content_instance_req_info, &program_event_info, json_resp);
            /* future event */
            present_following = 1;
            memset_s(&program_event_info, sizeof(PROGRAM_EVENT_INFO), 0, sizeof(PROGRAM_EVENT_INFO));
            api_status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&srv_ref, present_following, &program_event_info);
            if(OK != api_status)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                              ("ENGAPIDvbEimGetDVBEitPFProgramEventInfo() failed"));
                break;
            }
            FillEitPFEventInfo(content_instance_req_info, &program_event_info, json_resp);
        }while(0);
    }

    if(api_status == OK)
    {
        status = DP_API_STATUS_OK;
    }

    if (VWS_STATUS_OK != VWS_JSON_EndArray(json_resp))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndArray failed"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void FillEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                               PROGRAM_EVENT_INFO *event_info,
                               VWS_JSON_Context_t *json_resp)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    struct tm ts = {0};
    NDS_TIME pf_time = {0};

    DIAG_DECLARE_FUNCTION(("FillEitPFEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered FillEitPFEventInfo"));
    do
    {
        if (VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, NULL))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject failed"));
            break;
        }
        if (EOK != memset_s(content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("memset_s failed"));
            break;
        }
        snprintf((char *)content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
             "%s;%hx",content_instance_req_info->channel_id,event_info->event_id);

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_ID"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENTINSTANCE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_RESOURCE"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_SOURCE, (const char *)REF_JSON_VALUE_SOURCE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_SOURCE"));
            break;
        }
        if (EOK != memset_s(temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("memset_s failed"));
            break;
        }
        APIAnsiTimeTypeToNdsTime(&event_info->event_startTime, &pf_time);
        APIConvertNdsTimeToAnsiTime(&pf_time, &ts);
        (void)strftime((char*)temp_str, DPA_TEMP_STRING_LENGTH_64B, "%Y-%m-%dT%H:%M:%SZ", &ts);

        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_STARTDATETIME, (const char *)temp_str))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_STARTDATETIME"));
            break;
        }
        /* content object json formation start*/
        if (VWS_STATUS_OK != VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_CONTENT))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_StartObject(content_instance_req_info->params->json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject failed"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_ID"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENT))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_RESOURCE"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_CONTENTTYPE, (const char *)REF_JSON_VALUE_STANDALONE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_CONTENTTYPE"));
            break;
        }
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
            REF_JSON_FLD_DURATION, event_info->event_duration))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for REF_JSON_FLD_DURATION"));
            break;
        }
        VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_TITLE, (const char *)event_info->event_name, CONVERSION_TYPE_DVB_STRING_TO_JSON);

        /* synopsis of event */
        if (VWS_STATUS_OK != VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_SYNOPSIS))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_StartObject(content_instance_req_info->params->json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject failed"));
            break;
        }
        VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_SHORT, (const char *)event_info->event_synopsis, CONVERSION_TYPE_DVB_STRING_TO_JSON);

        if (VWS_STATUS_OK != VWS_JSON_EndObject(content_instance_req_info->params->json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
            break;
        }
        if (VWS_STATUS_OK != VWS_JSON_EndObject(content_instance_req_info->params->json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
            break;
        }
        /*content object json formation end */
        if (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
            break;
        }
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

