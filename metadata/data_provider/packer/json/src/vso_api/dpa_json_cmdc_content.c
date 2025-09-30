/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    :
*  File Name           : dpa_json_cmdc_content.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*
******************************************************************************/

#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("CMDC: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("CMDC: "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("CMDC: ERROR "); printf y; printf("\n")

#else

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "sqlite3.h"
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* API Includes */
#include "locator.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "type.h"
#include "vws_json.h"

#include "service_db_cfg.h"

/* Inter module includes */
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dp_internal.h"
#include "dpa_json_internal.h"
#endif /* METADATA_SIMULATOR */

#ifdef DPA_PCCOMPILE_TEST
#include "cdbconfig.h"
#endif

#define BITS_16 16

#define MINUTES_PER_DAY     (24 * 60)
#define SECONDS_PER_MINUTE  (60)
#define SECONDS_PER_DAY     (86400)
#define MJD_01JAN1970       (40587)

#define MAX_NUM_SRV_ID      8
#define MAX_NUM_DB_DAYS CDB_EI_MAX_NUMBER_OF_DAYS
#define MAX_EACH_ITEM_SIZE  50

#define EPOCH_TO_MJD(time)  ((time/SECONDS_PER_DAY) + MJD_01JAN1970)
#ifdef ENABLE_LP64_SUPPORT
#define MJD_TO_EPOCH(value) ((uintptr_t)(value - MJD_01JAN1970) * SECONDS_PER_DAY)
#else
#define MJD_TO_EPOCH(value) ((value - MJD_01JAN1970) * SECONDS_PER_DAY)
#endif
#define GET_OFFSET_MINUTE_OF_DAY(time) ((time % SECONDS_PER_DAY)/ SECONDS_PER_MINUTE)


/* Have to move this macro to common place */
#define NEW_JSON_RESP_FLUSH(json, len, no_of_items)      \
        (((json->offset + ((len * no_of_items ) + (MAX_EACH_ITEM_SIZE * no_of_items))) > json->bufSize)? \
            (SYSTEM_STATUS_IS_OK(VWS_JSON_Flush_Buffer(json, false))? \
                (DP_API_STATUS_OK):(DP_API_STATUS_NOT_OK)):(DP_API_STATUS_OK))

typedef struct _STATIC_CONTENT_QUERY_PARAMS_
{
    unsigned long long serv_ref ;
    unsigned long long rowid_start ;
    unsigned long long rowid_end ;
    USHORT db_end_index;
    USHORT db_start_index;
    USHORT required_count;
}STATIC_CONTENT_QUERY_PARAMS;

typedef struct _COUNT_INFO_
{
    USHORT data_present_mask;
    USHORT count_from_each_db[MAX_NUM_DB_DAYS];
    USHORT start_offset_from_db[MAX_NUM_DB_DAYS];
    USHORT req_count_from_each_db[MAX_NUM_DB_DAYS];
    USHORT total_count;
} COUNT_INFO;

static SYSTEM_STATUS GetRowID( unsigned long long start_time,
                                                 unsigned long long end_time,
                                                 STATIC_CONTENT_QUERY_PARAMS *query_params);
static SYSTEM_STATUS GetDBWindow(unsigned long long broadcast_start_time,
                                                   unsigned long long broadcast_end_time,
                                                   USHORT *db_start_index,
                                                   USHORT *db_end_index);
static SYSTEM_STATUS GetResultCount(sqlite3_stmt *prepared_stmt,
                        COUNT_INFO *count_info, USHORT db_index);
static SYSTEM_STATUS ProcessSingleSrvIdAndBDTQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                        CMDC_REQUEST *cmdc_req_params);
static SYSTEM_STATUS ProcessMultipleSrvIdQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                        CMDC_REQUEST *cmdc_req_params);
static SYSTEM_STATUS ProcessMultipleSrvIDsAndBDTQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                        CMDC_REQUEST *cmdc_req_params);
static SYSTEM_STATUS BindValueGetResultSrvIdAndBDT(sqlite3_stmt *prepared_stmt,
                    STATIC_CONTENT_QUERY_PARAMS *cont_query_param,
                    USHORT required_count,
                    CMDC_REQUEST_TYPE req_type);
static SYSTEM_STATUS BindValueGetCountSrvIdAndBDT( STATIC_CONTENT_QUERY_PARAMS *cont_query_param,
                                                            sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS BindValueGetCountOnlySrvId(SERVICE_ID_AND_TRIPLET_INFO *triplet_srv_id,
                                                        sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS BindValueGetResultOnlySrvId(SERVICE_ID_AND_TRIPLET_INFO *triplet_srv_id,
                                                        USHORT req_count, sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS BindValueGetCountMulSrvIDAndBDT(CMDC_REQUEST *cmdc_req_params,
                                                                    sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS BindValueGetResultMulSrvIDAndBDT(CMDC_REQUEST *cmdc_req_params,
                                                        sqlite3_stmt *prepared_stmt, USHORT count);
static SYSTEM_STATUS ExecSQLGetContentList( CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                                  sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS ExecSQLGetCount(sqlite3_stmt *prepared_stmt,
                                    COUNT_INFO *count_info, USHORT db_index );
static SYSTEM_STATUS ValidateContentQueryLocatorAndDbCount(JSON_RESPONSE_CB *json_resp_cbk,
                                SHORT locator_index,
                                USHORT query_required_count,
                                COUNT_INFO *count_info );
static void ClearStaticQueryData(sqlite3_stmt *prep_stmt);

/***************Global Functions Definitions*****************************************/

SYSTEM_STATUS DPA_JSON_GetContentWithStaticQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                    CMDC_REQUEST *cmdc_req_params,CMDC_CONTENT_QUERY_TYPES content_req_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetContentWithStaticQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!cmdc_json_cbk || !cmdc_req_params)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Param"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    switch (content_req_type)
    {
    case CMDC_CONTENT_QUERY_STATIC_SINGLE_SID:
        /*For queries with single service ID and BroadcastDateTime*/
        status = ProcessSingleSrvIdAndBDTQuery(cmdc_json_cbk, cmdc_req_params);
        break;
    case CMDC_CONTENT_QUERY_STATIC_MULTI_SID:
        /*For queries with only service ID alone*/
        status = ProcessMultipleSrvIdQuery(cmdc_json_cbk, cmdc_req_params);
        break;
    case CMDC_CONTENT_QUERY_STATIC_MULTI_SID_BDT:
        /*For queries with Multiple service ID and BroadcastDateTime*/
        status = ProcessMultipleSrvIDsAndBDTQuery(cmdc_json_cbk, cmdc_req_params);
        break;
    default:
        break;
    }

    Exit:
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("return status 0x%x", status));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_GetContentRespForSchedQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    STATIC_CONTENT_QUERY_PARAMS cont_query_param = {0};
    sqlite3_stmt *prepared_stmt = NULL;
    COUNT_INFO count_info = {0};
    USHORT db_idx =0;
    VWS_JSON_Context_t *json_resp = NULL;
    USHORT temp_srv_count =0;
    SHORT temp_srv_locator_index =0;
    SHORT handle_index = INVALID_HANDLE;
    CONTENT_PREP_STMT_HANDLES *content_prep_stmt_handle = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetContentRespForSchedQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!cmdc_json_cbk) || !(cmdc_json_cbk->json_resp_cbk.json_response))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Param"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        CONTENT_DB_HANDLE, (void **)&content_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error while getting db handle INDEX[%d]", handle_index));
    }

    json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    cont_query_param.serv_ref = cmdc_json_cbk->service_triplet;
    if (!SYSTEM_STATUS_IS_OK (status = GetDBWindow(
                                        cmdc_json_cbk->event_time.window_start_time,
                                        cmdc_json_cbk->event_time.window_end_time,
                                        &cont_query_param.db_start_index,
                                        &cont_query_param.db_end_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" GetDBWindow failed.."));
    }

    if (!SYSTEM_STATUS_IS_OK (status = GetRowID(
                                        cmdc_json_cbk->event_time.window_start_time,
                                        cmdc_json_cbk->event_time.window_end_time,
                                        &cont_query_param)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in GetRowIDOfEventDB : %x ",status));
    }
    else if (status == DP_API_STATUS_OK )
    {
        temp_srv_count = cmdc_json_cbk->json_resp_cbk.count;
        cmdc_json_cbk->json_resp_cbk.count = 0;

        temp_srv_locator_index = cmdc_json_cbk->locator_index ;
        cmdc_json_cbk->locator_index = 0;

        status = NEW_JSON_RESP_FLUSH(json_resp, 0, 1);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            json_resp->offset +=
                sprintf(&json_resp->buffer[json_resp->offset]," ,\""JSON_FIELD_ITEM_CONTENT"\": [ ");
            json_resp->firstItem = true;
            status = DP_API_STATUS_OK;

            for (db_idx = cont_query_param.db_start_index; db_idx <= cont_query_param.db_end_index,
                db_idx < MAX_NUM_DB_DAYS; db_idx++)
            {
                if (IS_HANDLE_NOT_VALID(handle_index))
                {
                    prepared_stmt = DPA_JSON_PrepareNewContentQuery(GET_CONTENT_FOR_SCHEDULE_ASC, db_idx);
                }
                else
                {
                    prepared_stmt =
                    content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_GET_CONTENT_FOR_SCHEDULE_ASC + db_idx];
                }

                if (!prepared_stmt)
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepare stmt is NULL"));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK (status = BindValueGetResultSrvIdAndBDT(
                                                    prepared_stmt,
                                                    &cont_query_param,
                                                    count_info.req_count_from_each_db[db_idx],
                                                    CMDC_REQ_TYPE_SERVICE_SCHEDULE)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in BindValueGetResultSrvIdAndBDT : %x ",status));
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK (status = ExecSQLGetContentList(cmdc_json_cbk, prepared_stmt)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ExecSQLGetContentList : %x ",status));
                        break;
                    }
                ClearStaticQueryData(prepared_stmt);
            }

            if (status == DP_API_STATUS_OK || status == DP_API_STATUS_NO_DATA)
            {
                json_resp->buffer[json_resp->offset++] = ']';
                json_resp->firstItem = false;
                status = DP_API_STATUS_OK;
            }
        }
    }

    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_ReleasePreparedQuery(prepared_stmt);

    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(CONTENT_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }
    cmdc_json_cbk->json_resp_cbk.count = temp_srv_count ;
    cmdc_json_cbk->locator_index = temp_srv_locator_index;

    Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_GetServiceTriplets(CMDC_REQUEST *cmdc_req_params)
{
    SQLITE_STATUS sql_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_stmt *prepared_stmt = NULL;
    UBYTE serv_id_index = 0;
    const UBYTE *buff = NULL;
    SHORT handle_index = INVALID_HANDLE;
    LOCATOR locator = {0};
    SERVICE_COMMON_PREP_STMT_HANDLES *common_prep_stmt_handle = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetServiceTriplets");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!cmdc_req_params)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Param"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        SERVICE_COMMON_DB_HANDLE, (void **)&common_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in DPA_JSON_LockAndGetFreeDBHandle [%d]", handle_index));
    }

    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        prepared_stmt = DPA_JSON_PrepareNewCommonQuery(GET_SERV_TRIPLET_FROM_SERV_ID);
    }
    else
    {
        prepared_stmt =
        common_prep_stmt_handle[handle_index].comm_prep_stmt[GET_SERV_TRIPLET_FROM_SERV_ID];
    }

    if (!prepared_stmt )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("SQL statement not prepared"));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (cmdc_req_params->service_ids[0][0])
    {
        cmdc_req_params->triplet_srv_id_info.service_id_count = 0;

        for (serv_id_index = 0; serv_id_index < MAX_NUM_SRV_ID &&
                cmdc_req_params->service_ids[serv_id_index][0]; serv_id_index++)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("service_ids[%s] \n",
                cmdc_req_params->service_ids[serv_id_index]));
            locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

            if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetLocatorFromDVBUrl(
                    cmdc_req_params->service_ids[serv_id_index], &locator)))
            {
                cmdc_req_params->triplet_srv_id_info.service_triplet
                    [cmdc_req_params->triplet_srv_id_info.service_id_count] =
                            FORM_TRIPLET(locator.loc.srv_ref.original_network_id,
                                         locator.loc.srv_ref.transport_stream_id,
                                         locator.loc.srv_ref.service_id);

                strcpy(cmdc_req_params->triplet_srv_id_info.service_id_list
                    [cmdc_req_params->triplet_srv_id_info.service_id_count],
                    cmdc_req_params->service_ids[serv_id_index]);

                cmdc_req_params->triplet_srv_id_info.service_id_count++;
            }
            else
            {
            sql_status = sqlite3_bind_text(prepared_stmt, serv_id_index+1,
                                            (const char *)cmdc_req_params->service_ids[serv_id_index],
                                            strlen(cmdc_req_params->service_ids[serv_id_index]),
                                            SQLITE_TRANSIENT);
            if (SQLITE_OK != sql_status)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, (" sqlite3_bind_text Failed : Bind Failed \n"));
                    status = DP_API_STATUS_NOT_OK;
                break;
            }

            }
        }

        if (SQLITE_OK == sql_status &&
            SQLITE_ROW == (sql_status = sqlite3_step(prepared_stmt)))
        {
            do
            {
                cmdc_req_params->triplet_srv_id_info.service_triplet
                        [cmdc_req_params->triplet_srv_id_info.service_id_count] =
                            sqlite3_column_int64(prepared_stmt, 0);

                buff = sqlite3_column_text(prepared_stmt, 1);

                if (buff)
                {
                    strcpy(cmdc_req_params->triplet_srv_id_info.service_id_list
                        [cmdc_req_params->triplet_srv_id_info.service_id_count], buff);
                }
                cmdc_req_params->triplet_srv_id_info.service_id_count++;
                sql_status = sqlite3_step(prepared_stmt);

            } while(sql_status != SQLITE_DONE);

            if (sql_status == SQLITE_DONE)
                status = DP_API_STATUS_OK;

        }
        else if (SQLITE_DONE == sql_status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, (" NO-DATA sqlite_status[%d] ",sql_status));
            status = DP_API_STATUS_NO_DATA;
        }
        else if(status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed: sqlite_status[%d] ", sql_status));
            status = DP_API_STATUS_NOT_OK;
        }
    }

    ClearStaticQueryData(prepared_stmt);
    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_ReleasePreparedQuery(prepared_stmt);
    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(SERVICE_COMMON_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }

    Exit:
    DIAG_LOG_INFO(g_dp_diag_segment_id, (" ret_status:0x%x ", status));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_GetServIDFromServTriplet(unsigned long long serv_triplet,
                                                    UBYTE *service_id)
{
    const UBYTE *buff= NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = INVALID_HANDLE;
    SERVICE_COMMON_PREP_STMT_HANDLES *common_prep_stmt_handle = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetServIDFromServTriplet");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!service_id || (serv_triplet == 0))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Param"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        SERVICE_COMMON_DB_HANDLE, (void **)&common_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in DPA_JSON_LockAndGetFreeDBHandle [%d]", handle_index));
    }
    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        prepared_stmt = DPA_JSON_PrepareNewCommonQuery(GET_SERV_ID_FROM_SERV_TRIPLET);
    }
    else
    {
        prepared_stmt =
            common_prep_stmt_handle[handle_index].comm_prep_stmt[GET_SERV_ID_FROM_SERV_TRIPLET];
    }

    if (!prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prep stmt is NULL."));
    }

    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, serv_triplet))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("bind failed."));
    }
    else if (SQLITE_ROW == sqlite3_step(prepared_stmt))
    {
        buff = sqlite3_column_text(prepared_stmt, 0);
        if (buff)
        {
            strcpy(service_id, buff);
            status = DP_API_STATUS_OK;
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Data Not Available."));
        status = DP_API_STATUS_OK;
        /* ServiceID is not available in DB.
        So getting from service triplet it self */
        sprintf(service_id, "dvb://%x.%x.%x", EXTRACT_CHANNEL_URI(serv_triplet));
    }

    ClearStaticQueryData(prepared_stmt);
    if (IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_ReleasePreparedQuery(prepared_stmt);
    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(SERVICE_COMMON_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
        }
    }

    Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ProcessSingleSrvIdAndBDTQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                    CMDC_REQUEST *cmdc_req_params)
{
    USHORT db_idx =0;
    ULONG eit_start_day = 0;
    COUNT_INFO count_info = {0};
    sqlite3_stmt *prepared_stmt = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    STATIC_CONTENT_QUERY_PARAMS cont_query_param = {0};
    unsigned long long start_time = 0, end_time = 0;
    VWS_JSON_Context_t *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    NDS_TIME nds_time = {0};
    SHORT handle_index = INVALID_HANDLE;
    CONTENT_PREP_STMT_HANDLES *content_prep_stmt_handle = NULL;


    DIAG_DECLARE_FUNCTION("ProcessSingleSrvIdAndBDTQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        CONTENT_DB_HANDLE, (void **)&content_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("Error in DPA_JSON_LockAndGetFreeDBHandle HANDLE[%d]", handle_index));
    }

    if (!SYSTEM_STATUS_IS_OK (status = DPA_JSON_GetServiceTriplets(cmdc_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_GetServiceTriplets : %x ",status));
    }
    else
    {
        cmdc_json_cbk->triplet_srv_id_ptr = &(cmdc_req_params->triplet_srv_id_info);
        cont_query_param.serv_ref =
                cmdc_req_params->triplet_srv_id_info.service_triplet[0];

        if (cmdc_req_params->content_list.start_time && cmdc_req_params->content_list.end_time)
        {
            start_time = cmdc_req_params->content_list.start_time;
            end_time = cmdc_req_params->content_list.end_time;
        }
        else
        {
            /* Fetch current time if time is not passed in query in case of single Service Id */
            if(OK == APIGetUtcNdsCurrentTime(&nds_time))
            {
                start_time = MJD_TO_EPOCH(nds_time.mjd) + nds_time.mutc;
                /* Substraction with  NO_OF_SECONDS_PER_MINUTE is done to bring to end of last day */
                end_time = ((MJD_TO_EPOCH(nds_time.mjd + MAX_NUM_DB_DAYS))
                                + nds_time.mutc) - SECONDS_PER_MINUTE;
            }
            else
            {
                status = DP_API_STATUS_NOT_OK;
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("Error in APIGetUtcNdsCurrentTime : status[%x] ",status));
            }
        }
    }

    if (status == DP_API_STATUS_OK )
    {
        if (!SYSTEM_STATUS_IS_OK (status = GetDBWindow(
                                            start_time,
                                            end_time,
                                            &cont_query_param.db_start_index,
                                            &cont_query_param.db_end_index)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" GetDBWindow failed : %x ",status));
        }
        else if (!SYSTEM_STATUS_IS_OK (status = GetRowID(start_time,
                            end_time, &cont_query_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in GetRowIDOfEventDB : %x ",status));
        }
        else
        {
            for (db_idx = cont_query_param.db_start_index; db_idx <= cont_query_param.db_end_index; db_idx++)
            {

                if (IS_HANDLE_NOT_VALID(handle_index))
                {
                    prepared_stmt =
                    DPA_JSON_PrepareNewContentQuery(VALIDATE_LOC_FOR_SINGLE_SRVID_N_TIME, db_idx);
                }
                else
                {
                    prepared_stmt =
                    content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_VALIDATE_LOC_FOR_SINGLE_SRVID_TIME + db_idx];
                }

                if (!prepared_stmt)
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK (status =
                    BindValueGetCountSrvIdAndBDT(&cont_query_param, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_Locator_BindSQL : %x ",status));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK (status =
                    ExecSQLGetCount(prepared_stmt, &count_info, db_idx )))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_Locator_ExecSQL : %x ",status));
                    break;
                }

                ClearStaticQueryData(prepared_stmt);
                if (IS_HANDLE_NOT_VALID(handle_index))
                {
                    DPA_JSON_ReleasePreparedQuery(prepared_stmt);
                }
            }
        }
    }

    if( status == DP_API_STATUS_OK )
    {
        if(cmdc_req_params->count)
            cont_query_param.required_count = cmdc_req_params->count ;
        else
            cont_query_param.required_count = DEFAULT_COUNT;

        if(SYSTEM_STATUS_IS_OK(status = ValidateContentQueryLocatorAndDbCount
                    (&cmdc_json_cbk->json_resp_cbk,
                    cmdc_json_cbk->locator_index,
                    cont_query_param.required_count,
                    &count_info)))
        {
            status = NEW_JSON_RESP_FLUSH(json_resp, 0, 1);
            if(SYSTEM_STATUS_IS_OK(status))
            {
                json_resp->offset +=
                    sprintf(&json_resp->buffer[json_resp->offset]," { \""JSON_FIELD_ITEM_CONTENT"\": [ ");
                json_resp->firstItem = true;

                for (db_idx = cont_query_param.db_start_index; ((db_idx <= cont_query_param.db_end_index) &&
                    (db_idx < MAX_NUM_DB_DAYS)); db_idx++)
                {
                    if(count_info.req_count_from_each_db[db_idx])
                    {
                        if (IS_HANDLE_NOT_VALID(handle_index))
                        {
                            prepared_stmt =
                            DPA_JSON_PrepareNewContentQuery(GET_CONTENT_FOR_SINGLE_SRVID_N_TIME_ASC, db_idx);
                        }
                        else
                        {
                            prepared_stmt =
                            content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_GET_CONTENT_FOR_SINGLE_SRVID_TIME_ASC + db_idx];
                        }

                        if (!prepared_stmt)
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                            status = DP_API_STATUS_NOT_OK;
                            break;
                        }
                        else if(!SYSTEM_STATUS_IS_OK (status = BindValueGetResultSrvIdAndBDT(
                            prepared_stmt, &cont_query_param,
                                count_info.req_count_from_each_db[db_idx],
                                CMDC_REQ_TYPE_CONTENT)))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in BindValueGetResultSrvIdAndBDT : %x ",status));
                            break;
                        }
                        else if(!SYSTEM_STATUS_IS_OK (status =
                            ExecSQLGetContentList(cmdc_json_cbk, prepared_stmt)))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in ExecSQLGetContentList : %x ",status));
                            break;
                        }

                        ClearStaticQueryData(prepared_stmt);
                        if (IS_HANDLE_NOT_VALID(handle_index))
                        {
                            DPA_JSON_ReleasePreparedQuery(prepared_stmt);
                        }
                    }
                }

                if(status == DP_API_STATUS_OK )
                {
                    json_resp->buffer[json_resp->offset++] = ']';
                    json_resp->firstItem = false;
                }
            }
        }
    }

    if (!IS_HANDLE_NOT_VALID(handle_index) &&
        (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(CONTENT_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ProcessMultipleSrvIdQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                    CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT db_idx = 0;
    COUNT_INFO count_info = {0};
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT required_count = 0;
    VWS_JSON_Context_t *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    SHORT handle_index = INVALID_HANDLE;
    CONTENT_PREP_STMT_HANDLES *content_prep_stmt_handle = NULL;

    DIAG_DECLARE_FUNCTION("ProcessMultipleSrvIdQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
        CONTENT_DB_HANDLE, (void **)&content_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_LockAndGetFreeDBHandle HANDLE_INDEX[%d]", handle_index));
    }

    if (!SYSTEM_STATUS_IS_OK (status =
            DPA_JSON_GetServiceTriplets(cmdc_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_GetServiceTriplets : %x ",status));
    }
    else
    {
        for(db_idx=0; db_idx < MAX_NUM_DB_DAYS; db_idx++)
        {
            if (IS_HANDLE_NOT_VALID(handle_index))
            {
                prepared_stmt =
                DPA_JSON_PrepareNewContentQuery(VALIDATE_LOC_FOR_MULTI_SRVID, db_idx);
            }
            else
            {
                prepared_stmt =
                content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID + db_idx];
            }

            if (!prepared_stmt)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK (status = BindValueGetCountOnlySrvId
                (&(cmdc_req_params->triplet_srv_id_info), prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_Locator_OnlySrvId_BindSQL : %x ",status));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK (status = ExecSQLGetCount(prepared_stmt, &count_info, db_idx )))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_Locator_ExecSQL : %x ",status));
                break;
            }

            ClearStaticQueryData(prepared_stmt);
            if (IS_HANDLE_NOT_VALID(handle_index))
            {
                DPA_JSON_ReleasePreparedQuery(prepared_stmt);
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if(cmdc_req_params->count)
        {
            required_count = cmdc_req_params->count ;
        }
        else
        {
            required_count = DEFAULT_COUNT;
        }

        if ( SYSTEM_STATUS_IS_OK(status = ValidateContentQueryLocatorAndDbCount(&cmdc_json_cbk->json_resp_cbk,
                    cmdc_json_cbk->locator_index, required_count, &count_info)))
    {
        cmdc_json_cbk->triplet_srv_id_ptr = &(cmdc_req_params->triplet_srv_id_info);

            status = NEW_JSON_RESP_FLUSH(json_resp, 0, 1);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            json_resp->offset +=
                    sprintf(&json_resp->buffer[json_resp->offset]," { \""JSON_FIELD_ITEM_CONTENT"\": [ ");
            json_resp->firstItem = true;

            for(db_idx=0; db_idx < MAX_NUM_DB_DAYS; db_idx++)
            {
                if (count_info.data_present_mask & (1 << db_idx))
                {

                        if (IS_HANDLE_NOT_VALID(handle_index))
                        {
                            prepared_stmt =
                            DPA_JSON_PrepareNewContentQuery(GET_CONTENT_FOR_MULTI_SRVID_ASC, db_idx);
                        }
                        else
                        {
                            prepared_stmt =
                            content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_ASC + db_idx];
                        }

                        if (!prepared_stmt)
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                            status = DP_API_STATUS_NOT_OK;
                            break;
                        }
                        else if(!SYSTEM_STATUS_IS_OK (status = BindValueGetResultOnlySrvId
                        (&(cmdc_req_params->triplet_srv_id_info),
                        count_info.req_count_from_each_db[db_idx],
                        prepared_stmt)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_OnlySrvId_BindSQL : %x ",status));
                        break;
                    }
                    else if(!SYSTEM_STATUS_IS_OK (status = ExecSQLGetContentList(cmdc_json_cbk, prepared_stmt )))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ExecSQLGetContentList : %x ",status));
                        break;
                    }

                        ClearStaticQueryData(prepared_stmt);
                        if (IS_HANDLE_NOT_VALID(handle_index))
                        {
                            DPA_JSON_ReleasePreparedQuery(prepared_stmt);
                        }
                }
            }

            if(status == DP_API_STATUS_OK )
            {
                json_resp->buffer[json_resp->offset++] = ']';
                json_resp->firstItem = false;
            }
        }
    }
        }

    if (!IS_HANDLE_NOT_VALID(handle_index) &&
        (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(CONTENT_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ProcessMultipleSrvIDsAndBDTQuery(
    CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk, CMDC_REQUEST *cmdc_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    STATIC_CONTENT_QUERY_PARAMS cont_query_param = {0};
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT start_day_offset = 0;
    USHORT db_idx =0;
    COUNT_INFO count_info = {0};
    VWS_JSON_Context_t *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    SHORT handle_index = INVALID_HANDLE;
    CONTENT_PREP_STMT_HANDLES *content_prep_stmt_handle = NULL;

    DIAG_DECLARE_FUNCTION("ProcessMultipleSrvIDsAndBDTQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

   if (DP_API_STATUS_OK != DPA_JSON_LockAndGetFreeDBHandle(
    CONTENT_DB_HANDLE, (void **)&content_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in DPA_JSON_LockAndGetFreeDBHandle HANDLE_INDEX[%d]", handle_index));
    }

    if (!SYSTEM_STATUS_IS_OK (status =
        DPA_JSON_GetServiceTriplets(cmdc_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_GetServiceTriplets : %x ",status));
    }
    else if (OK != DBE_GetEITStartDay(&start_day_offset))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" DBE_GetEITStartDay failed.."));
        status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK (status = GetDBWindow(
                        cmdc_req_params->content_list.start_time,
                        cmdc_req_params->content_list.end_time,
                        &cont_query_param.db_start_index,
                        &cont_query_param.db_end_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" GetDBWindow failed.."));
    }
    else
    {
        cmdc_req_params->content_list.start_time =
        (cmdc_req_params->content_list.start_time -
            MJD_TO_EPOCH(start_day_offset))/SECONDS_PER_MINUTE;

        cmdc_req_params->content_list.end_time =
            (cmdc_req_params->content_list.end_time -
                MJD_TO_EPOCH(start_day_offset))/SECONDS_PER_MINUTE;

        for (db_idx = cont_query_param.db_start_index; db_idx <= cont_query_param.db_end_index; db_idx++)
        {
            if (IS_HANDLE_NOT_VALID(handle_index))
            {
                prepared_stmt =
                DPA_JSON_PrepareNewContentQuery(VALIDATE_LOC_FOR_MULTI_SRVID_N_TIME, db_idx);
            }
            else
            {
                prepared_stmt =
                content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID_TIME + db_idx];
            }

            if (!prepared_stmt)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK (status = BindValueGetCountMulSrvIDAndBDT
                                (cmdc_req_params, prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ContentQuery_MulServListAndBDT_Locator_BindSQL : %x ",status));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK (status = ExecSQLGetCount(prepared_stmt, &count_info, db_idx)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ExecSQLGetCount : %x ",status));
                break;
            }

            ClearStaticQueryData(prepared_stmt);
            if (IS_HANDLE_NOT_VALID(handle_index))
            {
                DPA_JSON_ReleasePreparedQuery(prepared_stmt);
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(status))
    {
        if(cmdc_req_params->count)
            cont_query_param.required_count = cmdc_req_params->count ;
        else
            cont_query_param.required_count = DEFAULT_COUNT;

        if( SYSTEM_STATUS_IS_OK(status = ValidateContentQueryLocatorAndDbCount(&cmdc_json_cbk->json_resp_cbk,
                    cmdc_json_cbk->locator_index, cont_query_param.required_count, &count_info)))
    {
        cmdc_json_cbk->triplet_srv_id_ptr = &(cmdc_req_params->triplet_srv_id_info);

        json_resp->offset +=
                sprintf(&json_resp->buffer[json_resp->offset]," { \""JSON_FIELD_ITEM_CONTENT"\": [ ");
        json_resp->firstItem = true;


        for (db_idx = cont_query_param.db_start_index; db_idx <= cont_query_param.db_end_index,
            db_idx < MAX_NUM_DB_DAYS; db_idx++)
        {
            /*To check if the DB has results associated with it*/
            if (count_info.data_present_mask & (1 << db_idx))
            {
                    if (IS_HANDLE_NOT_VALID(handle_index))
                    {
                        prepared_stmt =
                        DPA_JSON_PrepareNewContentQuery(GET_CONTENT_FOR_MULTI_SRVID_N_TIME_ASC, db_idx);
                    }
                    else
                    {
                        prepared_stmt =
                        content_prep_stmt_handle[handle_index].cont_prep_stmt_list[STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_TIME_ASC + db_idx];
                    }

                    if (!prepared_stmt)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
                        status = DP_API_STATUS_NOT_OK;
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK (status = BindValueGetResultMulSrvIDAndBDT(
                            cmdc_req_params, prepared_stmt,
                            count_info.req_count_from_each_db[db_idx])))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in BindValueGetResultMulSrvIDAndBDT : %x ",status));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK (status = ExecSQLGetContentList(cmdc_json_cbk, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in ExecSQLGetContentList : %x ",status));
                    break;
                }

                    ClearStaticQueryData(prepared_stmt);
                    if (IS_HANDLE_NOT_VALID(handle_index))
                    {
                        DPA_JSON_ReleasePreparedQuery(prepared_stmt);
                    }
            }
        }

        if(status == DP_API_STATUS_OK )
        {
            json_resp->buffer[json_resp->offset++] = ']';
            json_resp->firstItem = false;
        }
    }
    }

    if (!IS_HANDLE_NOT_VALID(handle_index) &&
        (DP_API_STATUS_OK != DPA_JSON_ReleaseLockedDBHandle(CONTENT_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed top release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetRowID( unsigned long long start_time,
    unsigned long long end_time, STATIC_CONTENT_QUERY_PARAMS *query_params)
{
    SYSTEM_STATUS status =  DP_API_STATUS_NOT_OK;
    ULONG eit_start_day = 0;

    DIAG_DECLARE_FUNCTION("GetRowID");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("GetRowID: MJD[%u] ServRef[%llu] Start[%llu] End[%llu] \n",
        eit_start_day, query_params->serv_ref,start_time,end_time));

    if (OK == DBE_GetEITStartDay(&eit_start_day))
    {
        query_params->rowid_start = (query_params->serv_ref << BITS_16) |
            (((EPOCH_TO_MJD(start_time) - eit_start_day) * MINUTES_PER_DAY) + GET_OFFSET_MINUTE_OF_DAY(start_time));

        query_params->rowid_end = (query_params->serv_ref << BITS_16) |
            (((EPOCH_TO_MJD(end_time) - eit_start_day) * MINUTES_PER_DAY) + GET_OFFSET_MINUTE_OF_DAY(end_time));

        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("GetRowID: ROWID  Start[%llu] End[%llu] \n",
        query_params->rowid_start, query_params->rowid_end));
    return status;
}

static SYSTEM_STATUS GetDBWindow( unsigned long long broadcast_start_time,
    unsigned long long broadcast_end_time,USHORT *db_start_index,USHORT *db_end_index)
{
    SYSTEM_STATUS dp_status =  DP_API_STATUS_NOT_OK;
    ULONG eit_start_day = 0;
    SHORT start_day = 0;
    SHORT end_day = 0;

    DIAG_DECLARE_FUNCTION("GetDBWindow");
    DIAG_LOG_INFO(g_dp_diag_segment_id,("GetDBWindow: start time[%llu] end time[%llu] ",
        broadcast_start_time, broadcast_end_time));

    if (OK == DBE_GetEITStartDay(&eit_start_day))
    {
        start_day = EPOCH_TO_MJD(broadcast_start_time) - eit_start_day;
        end_day = EPOCH_TO_MJD(broadcast_end_time) - eit_start_day;

        DIAG_LOG_INFO(g_dp_diag_segment_id,("GetDBWindow: "
                    " start_day[%d] end_day[%d] ",
                    start_day, end_day));

        dp_status = DP_API_STATUS_OK;
    }

    if (dp_status == DP_API_STATUS_OK)
    {
        if ((start_day >= (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS)) || (end_day < CURRENT_DB_START_INDEX))
        {
            dp_status = DP_API_STATUS_NOT_OK;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, (" Invalid param "));
        }
        else
        {
            if (start_day < CURRENT_DB_START_INDEX)
            {
                if ((end_day > CURRENT_DB_START_INDEX) && ((end_day < (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS))))
                {
                    start_day = CURRENT_DB_START_INDEX;
                }
                else if (end_day >= (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS))
                {
                    start_day = CURRENT_DB_START_INDEX;
                    end_day = (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS)-1;
                }
            }
            else if (start_day >= CURRENT_DB_START_INDEX)
            {
                if (end_day >= (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS))
                {
                        end_day = (CURRENT_DB_START_INDEX + MAX_NUM_DB_DAYS)-1;
                }
            }
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("GetDBWindow: dp_status %x db_start_index %d db_end_index %d",
        dp_status, start_day,end_day));

    /*converting DB day index into index between 0 and MAX_NUM_DB_DAYS*/
    *db_start_index = start_day - CURRENT_DB_START_INDEX;
    *db_end_index = end_day - CURRENT_DB_START_INDEX;
    DIAG_LOG_INFO(g_dp_diag_segment_id,("GetDBWindow: db_start_index %d db_end_index %d",
        *db_start_index,*db_end_index));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, dp_status);
    return dp_status;
}

static SYSTEM_STATUS BindValueGetCountSrvIdAndBDT( STATIC_CONTENT_QUERY_PARAMS *cont_query_param,
                                                  sqlite3_stmt *prepared_stmt)
{
    SQLITE_STATUS     sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status =  DP_API_STATUS_NOT_OK;
    USHORT i =0;

    DIAG_DECLARE_FUNCTION("BindValueGetCountSrvIdAndBDT");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("BindValueGetCountSrvIdAndBDT: END[%llu] START[%llu]",
        cont_query_param->rowid_end,cont_query_param->rowid_start));

    if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, cont_query_param->rowid_start))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountSrvIdAndBDT: Bind 1 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 2, cont_query_param->rowid_start))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountSrvIdAndBDT: Bind 2 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 3, cont_query_param->rowid_end))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountSrvIdAndBDT: Bind 3 Failed."));
    }
    else
    {
        status =  DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValueGetResultSrvIdAndBDT(sqlite3_stmt *prepared_stmt,
    STATIC_CONTENT_QUERY_PARAMS *cont_query_param, USHORT required_count, CMDC_REQUEST_TYPE req_type)
{
    LONG sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS dp_status  = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("BindValueGetResultSrvIdAndBDT");
    if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, cont_query_param->rowid_start))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: Bind rowid_start Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 2, cont_query_param->rowid_start))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: Bind rowid_start Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 3, cont_query_param->rowid_end))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: Bind rowid_end Failed."));
    }
    else if(req_type == CMDC_REQ_TYPE_CONTENT)
    {
        if (SQLITE_OK !=  sqlite3_bind_int(prepared_stmt, 4, 0))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: Bind Failed."));
        }
        else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 5,required_count))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: Bind required_count Failed."));
        }
        else
        {
            dp_status  = DP_API_STATUS_OK;
        }
    }
    else if(req_type == CMDC_REQ_TYPE_SERVICE_SCHEDULE)
    {
        dp_status =  DP_API_STATUS_OK;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("BindValueGetResultSrvIdAndBDT: status 0x%x ",dp_status));
    return dp_status;
}

static SYSTEM_STATUS  GetResultCount(sqlite3_stmt *prepared_stmt, COUNT_INFO *count_info, USHORT db_index)
{
    USHORT int_buf_32 = 0;

    DIAG_DECLARE_FUNCTION("GetResultCount");
    int_buf_32 = sqlite3_column_int(prepared_stmt, 0);

    if (int_buf_32)
    {
        count_info->count_from_each_db[db_index] = int_buf_32;
        count_info->total_count += int_buf_32;
        count_info->data_present_mask |= (1 << db_index);
    }

   DIAG_LOG_INFO(g_dp_diag_segment_id, ("data_present_mask[%u], count_frm_index[%u] total_count[%u]",
        count_info->data_present_mask, count_info->count_from_each_db[db_index], count_info->total_count));

    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS ExecSQLGetCount(sqlite3_stmt *prepared_stmt,
    COUNT_INFO *count_info, USHORT db_index )
{
    SQLITE_STATUS     sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ExecSQLGetCount");
    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
       if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("ExecSQLGetCount: No data Available"));
            break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            status = GetResultCount(prepared_stmt, count_info, db_index);
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ExecSQLGetCount: Exec Failed.[%s] "));
            status = DP_API_STATUS_NOT_OK;
            break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    return status;
}


static SYSTEM_STATUS ExecSQLGetContentList( CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk, sqlite3_stmt *prepared_stmt)
{
    SQLITE_STATUS     sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT i =0;
    VWS_JSON_Context_t      *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    ULONG eit_start_day = 0;
    unsigned long long start_day_in_epouch = 0;

    DIAG_DECLARE_FUNCTION("ExecSQLGetContentList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(OK != DBE_GetEITStartDay(&eit_start_day))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ExecSQLGetContentList: DBE_GetEITStartDay Failed "));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        start_day_in_epouch = MJD_TO_EPOCH(eit_start_day);
    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ExecSQLGetContentList: No data Available"));
            break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
                status = NEW_JSON_RESP_FLUSH(json_resp, 0,1);
            if(SYSTEM_STATUS_IS_OK(status))
            {
                if (!json_resp->firstItem)
                {
                    json_resp->buffer[json_resp->offset++] = ',';
                }

                json_resp->buffer[json_resp->offset++] = '{';
                json_resp->firstItem = true;
                status = DP_API_STATUS_OK;
            }

            if((status == DP_API_STATUS_OK) &&
                    (DP_API_STATUS_OK == (status = DPA_JSON_FrameContentResp
                        (prepared_stmt, cmdc_json_cbk, start_day_in_epouch ))))
            {

                    status = NEW_JSON_RESP_FLUSH(json_resp, 0,1);
                if(SYSTEM_STATUS_IS_OK(status))
                {
                    json_resp->buffer[json_resp->offset++] = '}';
                    json_resp->firstItem = false;
                    status = DP_API_STATUS_OK;
                    sqlite_status = sqlite3_step(prepared_stmt);
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_FrameContentResp Failed.[0x%x] ",status));
                break;
            }

        }
        else
        {
            /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("ExecSQLGetContentList: Exec Failed.[0x%x]", status));
            status = DP_API_STATUS_NOT_OK;
            break;
        }
    } while (sqlite_status != SQLITE_DONE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValueGetCountOnlySrvId(SERVICE_ID_AND_TRIPLET_INFO *triplet_srv_id,
    sqlite3_stmt *prepared_stmt)
{
    SQLITE_STATUS     sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status =  DP_API_STATUS_OK;
    USHORT i =0;

    DIAG_DECLARE_FUNCTION("BindValueGetCountOnlySrvId");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(prepared_stmt == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountOnlySrvId: Prepare be4 bind Failed."));
    }
    else
    {
        for(i=0; i < triplet_srv_id->service_id_count;i++)
        {
            if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, i+1,
                        triplet_srv_id->service_triplet[i]))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountOnlySrvId: Bind index[%d] Failed.",i+1));
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValueGetResultOnlySrvId(SERVICE_ID_AND_TRIPLET_INFO *triplet_srv_id,
                                        USHORT req_count,
                                        sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status =  DP_API_STATUS_NOT_OK;
    USHORT i =0;

    DIAG_DECLARE_FUNCTION("BindValueGetResultOnlySrvId");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (prepared_stmt == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultOnlySrvId: Prepare be4 bind Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 9, 0))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultOnlySrvId: Bind 9 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 10, req_count))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultOnlySrvId: Bind 10 Failed."));
    }
    else
    {
        status =  DP_API_STATUS_OK;
        for (i=0; i < triplet_srv_id->service_id_count; i++)
        {
            if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, i+1,
                        triplet_srv_id->service_triplet[i]))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultOnlySrvId: Bind index[%d] Failed ",i));
                status =  DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValueGetCountMulSrvIDAndBDT(
                    CMDC_REQUEST *cmdc_req_params,
                    sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status =  DP_API_STATUS_NOT_OK;
    USHORT i =0;
    UBYTE serv_index=0;

    DIAG_DECLARE_FUNCTION("BindValueGetCountMulSrvIDAndBDT");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(prepared_stmt == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountMulSrvIDAndBDT: Prepare be4 bind Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, cmdc_req_params->content_list.start_time))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountMulSrvIDAndBDT: Bind 1 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 2, cmdc_req_params->content_list.end_time))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountMulSrvIDAndBDT: Bind 2 Failed."));
    }
    else
    {
        status =  DP_API_STATUS_OK;
        for(serv_index = 0; serv_index < cmdc_req_params->triplet_srv_id_info.service_id_count; serv_index++)
        {
            if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, serv_index+3,
                cmdc_req_params->triplet_srv_id_info.service_triplet[serv_index]))
            {
                status =  DP_API_STATUS_NOT_OK;
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetCountMulSrvIDAndBDT: Bind index[%d] Failed.",
                    serv_index+3));
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValueGetResultMulSrvIDAndBDT(
                                    CMDC_REQUEST *cmdc_req_params,
                                    sqlite3_stmt *prepared_stmt,
                                    USHORT count)
{
    SYSTEM_STATUS status =  DP_API_STATUS_NOT_OK;
    UBYTE serv_index=0;

    DIAG_DECLARE_FUNCTION("BindValueGetResultMulSrvIDAndBDT");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(prepared_stmt == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Prepare be4 bind Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, cmdc_req_params->content_list.start_time))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Bind 1 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 2, cmdc_req_params->content_list.end_time))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Bind 2 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 11, 0))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Bind 11 Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 12, count))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Bind 12 Failed."));
    }
    else
    {
        status =  DP_API_STATUS_OK;
        for(serv_index = 0; serv_index < cmdc_req_params->triplet_srv_id_info.service_id_count; serv_index++)
        {
            if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, serv_index+3,
                cmdc_req_params->triplet_srv_id_info.service_triplet[serv_index]))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("BindValueGetResultMulSrvIDAndBDT: Bind index[%d] Failed.",
                    serv_index+3));
                status =  DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ValidateContentQueryLocatorAndDbCount(JSON_RESPONSE_CB *json_resp_cbk,
                                SHORT locator_index,
                                USHORT query_required_count,
                                COUNT_INFO *count_info )
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT total_count_offset = 0,each_count_offset = 0;
    USHORT db_day_idx = 0;

    DIAG_DECLARE_FUNCTION("ValidateContentQueryLocatorAndDbCount");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*
    locator is retrevied from DB if it zero then no records found with specified criteria
    then return as data unavailable.
    */
    if (count_info->total_count == 0)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ValidateLocator: No records found.. [%d][%d]",
                json_resp_cbk->count, count_info->total_count));

        json_resp_cbk->count = 0;
        status = DP_API_STATUS_NO_DATA;
    }
    /*
        if total is zero then it might be new call locator is zero,
        then return first defualt count records.
        */
    else if (json_resp_cbk->count == 0)
    {
        json_resp_cbk->count = count_info->total_count;
    }

    if (status == DP_API_STATUS_OK)
    {
        for (db_day_idx = 0; db_day_idx < MAX_NUM_DB_DAYS; db_day_idx++)
        {
            if (db_day_idx)
            {
                total_count_offset += count_info->req_count_from_each_db[db_day_idx-1];
            }

            count_info->req_count_from_each_db[db_day_idx] =
                ((each_count_offset = query_required_count - total_count_offset ) > count_info->count_from_each_db[db_day_idx])?
                    (count_info->count_from_each_db[db_day_idx]):(each_count_offset);

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("total count from db[%d]= %d req count from db = %d \n",
                db_day_idx, count_info->count_from_each_db[db_day_idx],count_info->req_count_from_each_db[db_day_idx]));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status ;
}

static void ClearStaticQueryData(sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}

