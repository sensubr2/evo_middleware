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
*  Project Name        : Data Provider Service Query
*  Task/Module Name    : DP service query
*  File Name           : dpa_json_cmdc_resp.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces required by the
*                           clients to interact with the data provider
*
******************************************************************************/

#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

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

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"

#include "type.h"
#include "vws_json.h"

/* Inter module includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"

#endif /* METADATA_SIMULATOR */

/***************Static Macros*****************************************/
#define MAX_TEMP_BUFFER_LENGTH      512
#define MAX_EACH_ITEM_SIZE          50

#define JSON_RESP_FLUSH(json, len, no_of_items)      \
        (((json->offset + ((len * no_of_items ) + (MAX_EACH_ITEM_SIZE * no_of_items))) > json->bufSize)? \
            (SYSTEM_STATUS_IS_OK(VWS_JSON_Flush_Buffer(json, false))? \
                (DP_API_STATUS_OK):(DP_API_STATUS_NOT_OK)):(DP_API_STATUS_OK))

/***************Static Constants***************************************/

/* Future we need to add */
static UBYTE *f_event_source[] =
        {
            "VOD ",
            "ITV ",
            "WIDGET ",
            "GROUP ",
            "PVR "
        };

static UBYTE *f_record_control[] =
    {
        "AvOnly ",
        "bookingOnly ",
        "all ",
        "noRecording "
    };

static UBYTE *f_replay_control[] =
    {
        "startBoth ",
        "AvFirst ",
        "iTVfirst ",
    };

static UBYTE *f_group_type[] =
    {
        "show",
        "series",
        "presentation",
        "push",
        "splitEvent"
    };

static UBYTE *f_service_delivery_types[] =
    {
        "satellite",
        "multicast",
        "cable",
        "abr"
    };

/***************Static Structures**************************************/
#define NITIN_PROFILING

/***************Static Variables***************************************/

#ifdef NITIN_PROFILING
extern ULONG g_start_pack_time;
extern ULONG g_pack_time;
extern ULONG g_sys_flag_time_start;
extern ULONG g_sys_flag_time;
extern sqlite3_stmt *g_get_service_prepared_stmt;
#endif

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS StartServiceJsonResponse
                                            (const UBYTE* service_query,
                                            CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                            UBYTE *error_param);

static SYSTEM_STATUS EndCMDCJsonResponse
                                            (CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                            UBYTE *error_param);

static SYSTEM_STATUS StartEventJsonResponse
                                            (CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                            UBYTE *event_query);

static int GetServiceListAsJsonClbk(void *pArg,
                                            int argc,
                                            char **argv,
                                            char **azColName);

static SYSTEM_STATUS PrepareJsonResponseFromSrvCB
                                            (CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk);
static SYSTEM_STATUS GetServiceListJSONGenre
                                            (VWS_JSON_Context_t *json_resp,
                                            UBYTE *column_field,
                                            UBYTE *column_value);

static int GetEventListAsJsonClbk(void *pArg,
                                            int argc,
                                            char **argv,
                                            char **azColName);

static SYSTEM_STATUS GetJsonParentalRating(VWS_JSON_Context_t *json_resp,
                                            UBYTE *column_field,
                                            ULONG column_value);

static SYSTEM_STATUS GetEventJSONServiceId(VWS_JSON_Context_t *json_resp,
                                            unsigned long long triplet,
                                            UBYTE *column_field);

static void GetJsonGroupType(UBYTE* group_type, USHORT col_val);

static int GetLocatorCountClbk(void *pArg, int argc, char **argv, char **azColName);

static int GetFacetListAsJsonClbk(void *pArg, int argc, char **argv, char **azColName);

static SYSTEM_STATUS FillEventIdAndLocatorInJsonResponse
                            (CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                            sqlite3_stmt *prepared_stmt);
static SYSTEM_STATUS GetServiceID(CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk,
        unsigned long long dvb_srv_triplet, UBYTE *service_id);

/***************Global Functions Definitions*****************************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteServiceSQLQuery
 *****************************************************************************/
 /*!
 *  \brief executing service sql query
 *
 *  \param[IN]cmdc_json_cbk: structure
 *
 *  \param[IN]service_query: query buffer
 *
 *  \param[OUT]error_param: to store error info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteServiceSQLQuery(const UBYTE* service_query,
                                              CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                              UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE_STATUS db_ret_status = SQLITE_OK;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_ExecuteServiceSQLQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!service_query)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_ExecuteServiceSQLQuery: Invalid Service Query Inparam/Service DB handle is null"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        strcpy(error_param,INTERNAL_ERROR_SOURCE);
    }
    else if(!SYSTEM_STATUS_IS_OK(status =
        StartServiceJsonResponse(service_query, cmdc_json_cbk, error_param)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_ExecuteServiceSQLQuery: StartServiceJsonResponse Failed "));
    }
    else
    {
        status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_ExecuteServiceSQLQuery:  - DBC_AcquireDBAccess failed!!!! [%d] ", status));
        }
        else if (SQLITE_OK != (db_ret_status = sqlite3_exec(db_handle,
            (UBYTE *)service_query, GetServiceListAsJsonClbk, (void *)cmdc_json_cbk, NULL)))
        {
            /* To verify if there was any issue in CB regrading JSON forming */
            if(!SYSTEM_STATUS_IS_OK(cmdc_json_cbk->cb_status))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_ExecuteServiceSQLQuery: Service/Event Request Process Failed :status [%d] ",
                                    cmdc_json_cbk->cb_status));
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("sqlite3_exec() Failed the database : status [%d] reason [%s] ",
                            db_ret_status, sqlite3_errmsg(db_handle)) );
            }
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(error_param,INTERNAL_ERROR_SOURCE);
        }
        else if(!SYSTEM_STATUS_IS_OK(status=VWS_JSON_EndArray(cmdc_json_cbk->json_resp_cbk.json_response)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_ExecuteServiceSQLQuery: VWS_JSON_EndArray Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            EndCMDCJsonResponse(cmdc_json_cbk,error_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_ExecuteServiceSQLQuery: EndCMDCJsonResponse Failed :status [0X%x] ",status));
        }

        if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                        DBC_DB_ACCESS_TYPE_READ))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteServiceSQLQuery DBC_ReleaseDBAccess..."));
        }

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteEventSQLQuery
 *****************************************************************************/
 /*!
 *  \brief executing event sql query
 *
 *  \param[IN]event_query: event buffer query
 *
 *  \param[IN]cmdc_json_cbk: structure contains input
 *
 *  \param[OUT]
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteEventSQLQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk, UBYTE *event_query)
{
    USHORT db_ret_status  = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    VWS_JSON_Context_t *json = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ExecuteEventSQLQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (NULL == event_query )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_ExecuteEventSQLQuery: Event Query Invalid Param "));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(!SYSTEM_STATUS_IS_OK(status = StartEventJsonResponse(cmdc_json_cbk, event_query)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_ExecuteEventSQLQuery: StartEventJsonResponse Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteContentSQLQuery
 *****************************************************************************/
 /*!
 *  \brief execute content sql query
 *
 *  \param[IN]event_query: query buffer
 *
 *  \param[IN]cmdc_json_cbk: structure contains input
 *
 *  \param[OUT]error_param: to store error info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteContentSQLQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                                                     UBYTE *event_query,
                                                                     UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_ExecuteContentSQLQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    cmdc_json_cbk->req_type = CMDC_REQ_TYPE_CONTENT;

    if(!SYSTEM_STATUS_IS_OK(status =
        StartEventJsonResponse(cmdc_json_cbk, event_query)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, (
            " StartEventJsonResponse Failed with status [%d] ",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_ExecuteValidatorQuery(UBYTE *locator_query,
                                             USHORT *loc_cnt,
                                             UBYTE *error_param,
                                             CMDC_REQUEST_TYPE req_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE_STATUS db_ret_status = SQLITE_OK;
    sqlite3 *db_handle = NULL;
    DBC_SOURCE_DB source_db = DBC_SOURCE_DB_UNDEF;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_ExecuteValidatorQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((CMDC_REQ_TYPE_SERVICE == req_type) || (CMDC_REQ_TYPE_SERVICE_SCHEDULE == req_type))
    {
        source_db = DBC_SOURCE_DB_SERVICE;
    }
    else if(CMDC_REQ_TYPE_CONTENT == req_type)
    {
        source_db = DBC_SOURCE_DB_EVENT;
    }

    status = DBC_AcquireDBAccess(client_handle, source_db,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteValidatorQuery DBC_AcquireDBAccess..."));
    }
    else if(SQLITE_OK != (db_ret_status = sqlite3_exec(db_handle,
                                (UBYTE *)locator_query, GetLocatorCountClbk,
                                (void *)loc_cnt, NULL)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while executing locator query : [%s]\n",
            sqlite3_errmsg(db_handle)));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        strcpy(error_param,INTERNAL_ERROR_SOURCE);
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, source_db,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteValidatorQuery DBC_ReleaseDBAccess..."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteFacetQuery
 *****************************************************************************/
 /*!
 *  \brief executer facet query
 *
 *  \param[IN]cmdc_json_cbk: structure contains input
 *
 *  \param[IN]facet_query: facet query buffer
 *
 *  \param[OUT]error_param: to store error info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ExecuteFacetQuery(const UBYTE* facet_query,
                                         CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                         UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SQLITE_STATUS db_ret_status = SQLITE_OK;
    sqlite3 *event_db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION("DPA_JSON_ExecuteFacetQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                        DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteFacetQuery DBC_AcquireDBAccess...\n"));
    }
    else if(SQLITE_OK != (db_ret_status = sqlite3_exec(event_db_handle,
                            (UBYTE *)facet_query, GetFacetListAsJsonClbk,
                            (void *)cmdc_json_cbk, NULL)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while executing facet query : [%s]\n",
            sqlite3_errmsg(event_db_handle)));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(cmdc_json_cbk->json_resp_cbk.json_response)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteFacetQuery VWS_JSON_EndObject...\n"));
    }

    if (event_db_handle && (!SYSTEM_STATUS_IS_OK(DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                       DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in DPA_JSON_ExecuteFacetQuery DBC_ReleaseDBAccess...\n"));
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in DPA_JSON_ExecuteFacetQuery...\n"));
        SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                        error_param, INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_FrameContentResp
 *****************************************************************************/
 /*!
 *  \brief method to pack the JSON resonse for content queries
 *
 *  \param[IN] sqlite3_stmt *prepared_stmt
 *
 *  \param[IN] CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk
 *
 *  \param[OUT]
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_FrameContentResp( sqlite3_stmt *prepared_stmt,
                        CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                        unsigned long long start_day_in_epouch)
{

    unsigned long long column_value_64 = 0;
    unsigned long long rowid_64 = 0;
    unsigned long long dvb_srv_triplet = 0;
    EVENT_SYSTEM_FLAG event_sys_flag = {0};
    VWS_JSON_Context_t *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;
    ULONG column_value_32 = 0;
    ULONG utf8_str_len = 0;
    ULONG   flag = 0;
    SHORT   len = 0;
    UBYTE group_type[MAX_TEMP_STRING_LENGTH] = {0};
    UBYTE *utf8_str = NULL;
    UBYTE    *buff = 0;
    UBYTE service_id[MAX_TEMP_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_FrameContentResp");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*
        Please make sure all fields properties and value in below if condition should be with in MAX_TEMP_BUFFER_LENGTH,
        because we are checking only once for all fields for flushing
    */

    if(DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, MAX_TEMP_BUFFER_LENGTH,1))
    {
         /* ROW_Id */
        rowid_64 = sqlite3_column_int64(prepared_stmt,DB_FIELD_E_MY_ROW_ID);

         /* triplet*/
        dvb_srv_triplet = (rowid_64 >> 16);

        /* BDT */
        {
            /* Get Event Start Time offset from ROWId and convert into seconds */
            column_value_32 = ((rowid_64 & 0xFFFF) * 60) ;

            /* Add start day epouch + start event offset to get event start time */
        column_value_64 = start_day_in_epouch+ column_value_32;
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            "\""JSON_FIELD_EVENT_BROADCAST_DATE_TIME"\": %llu", column_value_64 * MILLI_SECONDS_PER_SECOND);
        column_value_64 = 0;
        column_value_32 = 0;
        }

        /* duration */
        column_value_64 = sqlite3_column_int64(prepared_stmt,DB_FIELD_E_DURATION) * MILLI_SECONDS_PER_SECOND;
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
               ",\""JSON_FIELD_EVENT_DURATION"\": %llu", column_value_64);
        column_value_64 = 0;

        /* event_flags */
        column_value_32 = sqlite3_column_int(prepared_stmt,DB_FIELD_E_FLAGS);
#ifdef ENABLE_LP64_SUPPORT
        memcpy(&event_sys_flag , &column_value_32, sizeof(event_sys_flag));
#else
        memcpy(&event_sys_flag , &column_value_32, sizeof(ULONG));
#endif
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_ADULT"\": %s",
            event_sys_flag.adult_available? "true" : "false");
        column_value_32 = 0;

        /* parenal rating */
        column_value_32 = sqlite3_column_int(prepared_stmt,DB_FIELD_E_PARENTALRATING);
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_PARENTALRATING"\": "
            "{ \n \""JSON_FIELD_EVENT_PARENTALRATING_SCHEMA
            "\" : \""JSON_FIELD_EVENT_PARENTALRATING_SCHEMA_VALUE"\"", "");
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ", \""JSON_FIELD_EVENT_PARENTALRATING_RATING"\" : %lu }", column_value_32);
        column_value_32 = 0;

        /* groupType */
        column_value_32 = sqlite3_column_int(prepared_stmt,DB_FIELD_E_GROUP_TYPE);
        GetJsonGroupType(group_type,column_value_32);
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_GROUP_TYPE"\": \"%s\"", group_type);
        column_value_32 = 0;

        /* groupId */
        column_value_32 = sqlite3_column_int(prepared_stmt, DB_FIELD_E_GROUP_ID);
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FEILD_EVENT_PARENTGROUPID"\": %lu", column_value_32);

        /* seriesId */
        if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1],
            strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1])))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_SERIES_ID"\": %lu", column_value_32);
        }

        /* pushId */
        if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1],
            strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1])))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_PUSH_ID"\": %lu", column_value_32);
        }

        if (column_value_32 == 0)
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_SOURCE"\": \"%s\"", "LTV");
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_TYPE"\": \"%s\"", "INSTANCE");
        }
        else
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_SOURCE"\": \"%s\"", "GROUP");
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_TYPE"\": \"%s\"", "GROUP");
        }

        column_value_64 = sqlite3_column_int64(prepared_stmt, DB_FIELD_E_GROUP_EXPIRY_DATE);
        /*seriesIdExpiry*/
        if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1],
            strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1])))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_SERIES_ID_EXPIRY"\": %llu", column_value_64);
            column_value_64 = 0;
        }

        /*pushIdExpiry*/
        if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1], strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1])))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_PUSH_ID_EXPIRY"\": %llu", column_value_64);
            column_value_64 = 0;
        }
    }

    /* event_id */
    if(DP_API_STATUS_OK != FillEventIdAndLocatorInJsonResponse(
                    cmdc_json_cbk, prepared_stmt))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in FillEventIdAndLocatorInJsonResponse"));
    }

    /* Service Id */
    if (DP_API_STATUS_OK == GetServiceID(cmdc_json_cbk, dvb_srv_triplet, service_id))
    {
        if(DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(service_id), 1))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    ",\""JSON_FIELD_EVENT_SERVICE_ID"\": \"%s\"", service_id);
        }
    }


    /* event_name */
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_NAME);
    if (buff && (OK == ENGAPICmcUtilGetUtf8StringFromDvbString(
                (UBYTE *)buff, &utf8_str, &utf8_str_len))&& utf8_str)
    {
        if(DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(utf8_str),1))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_TITLE"\": \"%s\"",utf8_str);
        }
        APIFree(utf8_str);
        utf8_str = NULL;
    }
    buff = NULL;

    /* genres and sub genre*/
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_EVENT_GENRES);
    if(buff && (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(buff), 1)))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_GENRE"\": [\"%s\"]", buff);
    }
    buff = NULL;

   /* ULive01955835 :
    The event synopsis is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
    This needs to be converted to UTF8 before giving it to application
    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
    */

    /* synopsis */
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_SYNOPSIS);
    if (buff && (OK == ENGAPICmcUtilGetUtf8StringFromDvbString(
               (UBYTE *)buff, &utf8_str, &utf8_str_len)&& utf8_str))
    {
        if(DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(utf8_str),2))
        {
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FIELD_EVENT_SYNOPSIS"\": \"%s\"",utf8_str);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                ",\""JSON_FEILD_EVENT_SHORTSYNOPSIS"\": \"%s\"",utf8_str);
        }
        APIFree(utf8_str);
        utf8_str = NULL;
    }
    buff = NULL;

    /* instanceId */
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_INSTANCEID);
    if(buff && (strlen(buff) != 0) && (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(buff), 1)))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_INSTANCEID"\": \"%s\"", buff);
    }
    else if (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, MAX_TEMP_STRING_LENGTH, 1))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_INSTANCEID"\": \"dvb://%x.%x.%x;%x\"",
            EXTRACT_CHANNEL_URI(dvb_srv_triplet),cmdc_json_cbk->event_id);
    }
    buff = NULL;

    /* contentId*/
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_CONTENTID);
    if(buff && (strlen(buff) != 0)&& (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(buff), 1)))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_CONTENTID"\": \"%s\"", buff);
    }
    else if (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, MAX_TEMP_STRING_LENGTH, 1))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_CONTENTID"\": \"dvb://%x.%x.%x;%x\"",
            EXTRACT_CHANNEL_URI(dvb_srv_triplet),cmdc_json_cbk->event_id);
    }
    buff = NULL;

    /* media */
    buff = (UBYTE *)sqlite3_column_text(prepared_stmt,DB_FIELD_E_MEDIA);
    if(buff && (DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, strlen(buff), 1)))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_MEDIA"\": %s", buff);
    }
    buff = NULL;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/*****************************************************************************
 *  Function Name : StartServiceJsonResponse
 *****************************************************************************/
 /*!
 *  \brief framing json response for service
 *
 *  \param[IN]cmdc_json_cbk: structure contains sql query
 *
 *  \param[IN]service_query: service sql query
 *
 *  \param[OUT]error_param: to store error info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS StartServiceJsonResponse(const UBYTE* service_query,
                                                CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                                UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("StartServiceJsonResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_StartObject(cmdc_json_cbk->json_resp_cbk.json_response)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartServiceJsonResponse: VWS_JSON_StartObject Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_AddItem(cmdc_json_cbk->json_resp_cbk.json_response, JSON_FIELD_ITEM_CMDC)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartServiceJsonResponse: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_StartArray(cmdc_json_cbk->json_resp_cbk.json_response)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartServiceJsonResponse: VWS_JSON_StartArray Failed "));
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        strcpy(error_param,INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : EndCMDCJsonResponse
 *****************************************************************************/
 /*!
 *  \brief ending json response
 *
 *  \param[IN]cmdc_json_cbk: structure
 *
 *  \param[IN]
 *
 *  \param[OUT]error_param: to store error info
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS EndCMDCJsonResponse(CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk, UBYTE *error_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("EndCMDCJsonResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Check if data is found, else send EDataUnavailable as JSON error */
    if(cmdc_json_cbk->json_resp_cbk.count )
    {
        if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_Common_Header_To_JSON(cmdc_json_cbk->json_resp_cbk.json_response,
                        cmdc_json_cbk->json_resp_cbk.count)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_Format_Common_Header_To_JSON Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_CMDC_Error_To_JSON(cmdc_json_cbk->json_resp_cbk.json_response,NULL,NULL)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_Format_CMDC_Error_To_JSON Failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_EndObject(cmdc_json_cbk->json_resp_cbk.json_response)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("EndCMDCJsonResponse: VWS_JSON_EndObject Failed "));
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_Set_Http_Status( cmdc_json_cbk->json_resp_cbk.json_response, HTTP_CODE_SUCCESS);

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(cmdc_json_cbk->json_resp_cbk.json_response,TRUE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Flush_Buffer Failed "));
        }
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            strcpy(error_param,INTERNAL_ERROR_SOURCE);
        }
    }
    else
    {
        status = DP_API_STATUS_NO_DATA;
        strcpy(error_param,INTERNAL_ERROR_SOURCE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : StartEventJsonResponse
 *****************************************************************************/
 /*!
 *  \brief staring json response
 *
 *  \param[IN]cmdc_json_cbk: structure contains input
 *
 *  \param[IN]event_query: event query buffer
 *
 *  \param[OUT]
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS StartEventJsonResponse (CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk, UBYTE *event_query)
{
    VWS_JSON_Context_t *json = NULL;
    sqlite3 *event_db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();
    SQLITE_STATUS db_ret_status  = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("StartEventJsonResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    json = cmdc_json_cbk->json_resp_cbk.json_response;

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_EVENT,
                        DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    if(!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("StartEventJsonResponse: DBC_AcquireDBAccess Failed \n"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status=VWS_JSON_AddItem(json, JSON_FIELD_ITEM_CONTENT)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartEventJsonResponse: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status= VWS_JSON_StartArray(json)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartEventJsonResponse: VWS_JSON_StartArray Failed "));
    }
    else if (SQLITE_OK != (db_ret_status = sqlite3_exec(
        event_db_handle, (UBYTE *)event_query, GetEventListAsJsonClbk,
        (void *)cmdc_json_cbk, NULL)))
    {
        /* To verify if there was any issue in CB regrading JSON forming */
        if(!SYSTEM_STATUS_IS_OK(cmdc_json_cbk->cb_status))
        {
            status = cmdc_json_cbk->cb_status;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("GetEventListAsJsonClbk: Event Request Process Failed :status [%d] ",
                                cmdc_json_cbk->cb_status));
        }
        else
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("GetEventListAsJsonClbk: Fail to Execute SQL Event Query: status [%d] reason [%s] ",
                db_ret_status, sqlite3_errmsg(event_db_handle)));
        }
    }
    else if(!SYSTEM_STATUS_IS_OK(status=VWS_JSON_EndArray(json)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartEventJsonResponse: VWS_JSON_EndArray Failed "));
    }
    if (event_db_handle && !SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle,
        DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("StartEventJsonResponse: DBC_ReleaseDBAccess Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : GetFacetListAsJsonClbk
 *****************************************************************************/
 /*!
 *  \brief sqlite call back function for facet query
 *
 *  \param[IN] pArg: tag info
 *
 *  \param[IN] argc: number of columns for each sqlite call back
 *
 *  \param[OIN] argv: column value
 *
 *  \param[OIN] azColName: column name
 *
 *  \return SQLITE_STATUS
 *
 *****************************************************************************/
static int GetFacetListAsJsonClbk(void *pArg, int argc, char **argv, char **azColName)
{
    CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk = (CMDC_JSON_RESPONSE_CBK *)pArg;
    VWS_JSON_Context_t *json_resp = cmdc_resp_cbk->json_resp_cbk.json_response;
        SQLITE_STATUS sqlite_status = SQLITE_OK;
    USHORT column_index = 0;
    UBYTE  facet_value[FACET_VALUE_LENGTH] = "";
    UBYTE  facet_name[FACET_NAME_LENGTH] = {0};
    BOOLEAN end_array_flag = FALSE;

    for(; column_index < argc; column_index++)
    {
        switch(column_index)
        {
            case DB_FIELD_FACET_INDEX_NAME:
                if (!strcmp(argv[column_index], DB_VALUE_BROADCASTDATETIME_START_END_ARRAY))
                {
                    strcpy(facet_name, JSON_FACET_BROADCASTDATETIME);
                    end_array_flag = TRUE;
                }
                else if (!strcmp(argv[column_index], DB_VALUE_BROADCASTDATETIME_STARTARRAY))
                {
                    strcpy(facet_name, JSON_FACET_BROADCASTDATETIME);
                }
                else if (!strcmp(argv[column_index], DB_VALUE_BROADCASTDATETIME_ENDARRAY))
                {
                    end_array_flag = TRUE;
                }
                break;
            case DB_FIELD_FACET_INDEX_VALUE:
                strcpy(facet_value, argv[column_index]);
                break;
            case DB_FIELD_FACET_INDEX_COUNT:
                if (strcmp(facet_name, ""))
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_AddItem(json_resp, JSON_FIELD_FACETS)))
                    {
                        sqlite_status = SQLITE_ABORT;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(json_resp)))
                    {
                        sqlite_status = SQLITE_ABORT;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_AddItem(json_resp, facet_name)))
                    {
                        sqlite_status = SQLITE_ABORT;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartArray(json_resp)))
                    {
                        sqlite_status = SQLITE_ABORT;
                    }
                }
                else
                {
                if (!SYSTEM_STATUS_IS_OK(VWS_JSON_AddItem(json_resp, NULL)))
                {
                    sqlite_status = SQLITE_ABORT;
                }
                }
                if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(json_resp)))
                {
                    sqlite_status = SQLITE_ABORT;
                }
                else if (!SYSTEM_STATUS_IS_OK(
                    VWS_Format_Uint32_Property_To_JSON(json_resp, facet_value, atoi(argv[column_index]))))
                {
                    sqlite_status = SQLITE_ABORT;
                }
                else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(json_resp)))
                {
                    sqlite_status = SQLITE_ABORT;
        }
        if (end_array_flag)
        {
                    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndArray(json_resp)))
                    {
                        sqlite_status = SQLITE_ABORT;
                    }
        }
        break;
        }
    }

    return sqlite_status;
}

/*****************************************************************************
 *  Function Name : GetServiceListAsJsonClbk
 *****************************************************************************/
 /*!
 *  \brief sqlite call back function for service query
 *
 *  \param[IN] pArg: tag info
 *
 *  \param[IN] argc: number of columns for each sqlite call back
 *
 *  \param[OIN] argv: column value
 *
 *  \param[OIN] azColName: column name
 *
 *
 *  \return SQLITE_STATUS
 *
 *****************************************************************************/
static int GetServiceListAsJsonClbk(void *pArg, int argc, char **argv, char **azColName)
{
    CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk = (CMDC_JSON_RESPONSE_CBK *)pArg;
    VWS_JSON_Context_t *json_resp = cmdc_resp_cbk->json_resp_cbk.json_response;
    USHORT no_of_columns = argc;
    USHORT column_index = 0;
    USHORT column_value = 0;
    UBYTE locator[MAX_TEMP_STRING_LENGTH] = "";
    unsigned long long triplet = 0;

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE_STATUS sqlite_cb_status = SQLITE_OK;
    UBYTE channel_uri[MAX_TEMP_STRING_LENGTH] = "";

    DIAG_DECLARE_FUNCTION("GetServiceListAsJsonClbk");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(status = PrepareJsonResponseFromSrvCB(cmdc_resp_cbk)))
    {
        for(; column_index < no_of_columns; column_index++)
        {
            if(argv[column_index] == NULL)
            {
                continue;
            }
            switch(column_index)
            {
            case JSON_SERVICE_FIELD_INDEX_ID:
                status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ID, argv[column_index] );

                /* Id which is considered as Service Id is required For Schedule JSON Response */
                strcpy(cmdc_resp_cbk->service_id,argv[column_index]);
                break;

            case JSON_SERVICE_FIELD_INDEX_LOGICALCHANNELNUMBER:
                /*Preserving LCN column index for locator */
                status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_LOGICALCHANNELNUMBER, atoi(argv[column_index]));
                break;

            case JSON_SERVICE_FIELD_INDEX_NAME:
                /* ULive01955835 :
                    The service name is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                */
                status = VWS_Handle_Conversions(json_resp, JSON_FIELD_NAME, argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                break;

            case JSON_SERVICE_FIELD_INDEX_DESCRIPTION:
                /* ULive01955835 :
                    The service name is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                */
                status = VWS_Handle_Conversions(json_resp, JSON_FIELD_DESCRIPTION, argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                break;

            case JSON_SERVICE_FIELD_INDEX_PROVIDER:
                /* ULive01955835 :
                    The service name is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                */
                status = VWS_Handle_Conversions(json_resp, JSON_FIELD_PROVIDER, argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                break;

            case JSON_SERVICE_FIELD_INDEX_SERVICE_TRIPLET:
                triplet = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                cmdc_resp_cbk->service_triplet = triplet;
                sprintf(channel_uri, "dvb://%x.%x.%x",EXTRACT_CHANNEL_URI(triplet));
                status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_CHANNEL, channel_uri);
                sprintf(locator, "%d/%d/%lld", cmdc_resp_cbk->locator_index, cmdc_resp_cbk->json_resp_cbk.count, triplet);
                status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_LOCATOR, locator);

                /* We may not get Service ID from DB so we are framing from triplet
                and appending to  JSON response in ID field */
                if (!cmdc_resp_cbk->service_id[0])
                {
                    sprintf(channel_uri, "dvb://%x.%x.%x",
                                        EXTRACT_CHANNEL_URI(triplet));
                    status = VWS_Format_String_Property_To_JSON(json_resp,
                        JSON_FIELD_ID, channel_uri);
                }

                /*Only triplet needed to form serviceDeliveries. live streaming uri is part of serviceDeliveries.*/
                status = DPA_JSON_GetDeliveryParamsForService(json_resp, triplet);

                /*
                    ULive02081190 :

                    For Forward direction we are incrementing locator until it reaches to max count which we got in
                    validate locator function, once it reaches we will reset to 1. because event are fetched in
                    cyclic order. And for Reverse direction we are decrementing locator once it reaches to 1
                    we will set max count.
                    Locator Format: [1 - max count]/maxcount/triplet
                */
                if (cmdc_resp_cbk->direction == CMDC_SORT_DIR_DEC)
                {
                    if (cmdc_resp_cbk->locator_index == 1)
                    {
                        cmdc_resp_cbk->locator_index = cmdc_resp_cbk->json_resp_cbk.count;
                    }
                    else
                    {
                        cmdc_resp_cbk->locator_index--;
                    }
                }
                if (cmdc_resp_cbk->direction == CMDC_SORT_DIR_ASC)
                {
                    cmdc_resp_cbk->locator_index++;
                    if (cmdc_resp_cbk->locator_index > cmdc_resp_cbk->json_resp_cbk.count)
                    {
                        cmdc_resp_cbk->locator_index = 1;
                    }
                }
                break;

            case JSON_SERVICE_FIELD_INDEX_RUNNINGSTATUS:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_RUNNINGSTATUS, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_DRMPROTECTED:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_DRMPROTECTED, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_SCHEDULEAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_SCHEDULEAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_NOWNEXTAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_NOWNEXTAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_HIDDEN:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_HIDDEN, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_RECORDCONTROL:
                column_value = atoi(argv[column_index]);
                if ((column_value >= 0) && column_value < (sizeof(f_record_control)/sizeof(f_record_control[0])))
                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_RECORDCONTROL, f_record_control[column_value]);
                break;

            case JSON_SERVICE_FIELD_INDEX_REPLAYCONTROL:
                column_value = atoi(argv[column_index]);
                if ((column_value >= 0) && column_value < (sizeof(f_replay_control)/sizeof(f_replay_control[0])))
                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REPLAYCONTROL, f_replay_control[column_value]);
                break;

            case JSON_SERVICE_FIELD_INDEX_TYPE:
                status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_TYPE, argv[column_index] );
                break;

            case JSON_SERVICE_FIELD_INDEX_MEDIA:
                status = VWS_Format_JSON_Property_To_JSON(json_resp, JSON_FIELD_MEDIA, argv[column_index] );
                break;

            case JSON_SERVICE_FIELD_INDEX_GENRES:
                status = GetServiceListJSONGenre(json_resp,JSON_FIELD_GENRES,argv[column_index]);
                break;

            case JSON_SERVICE_FIELD_INDEX_SERVICENDSDRMATTRIBUTES:
                status = VWS_Format_JSON_Property_To_JSON(json_resp, JSON_FIELD_SERVICENDSDRMATTRIBUTES, argv[column_index] );
                break;

            case JSON_SERVICE_FIELD_INDEX_RESTARTAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_RESTARTAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_CATCHUPAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_CATCHUPAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_CDVRAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_CDVRAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_ADULT:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_ADULT, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_STOREAVAILABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_STOREAVAILABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_THIRD_PARTY_SERVICE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_THIRD_PARTY_SERVICE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_ISPLAYABLE:
                column_value = atoi(argv[column_index]);
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_ISPLAYABLE, (column_value & 1)?true:false);
                break;

            case JSON_SERVICE_FIELD_INDEX_RELATEDRECOMMENDATIONSAVAILABLE:
                status = VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_RELATEDRECOMMENDATIONSAVAILABLE, (column_value & 1)?true:false);
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in Service CB at column name-%s ",*azColName));
                break;
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetScheduleList(cmdc_resp_cbk)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetScheduleList Failed"));
        }

        /* Update Callback function status */
        cmdc_resp_cbk->cb_status = status;
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        sqlite_cb_status = SQLITE_ABORT;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListAsJsonClbk Failed"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, sqlite_cb_status);
    return sqlite_cb_status;
}

/*****************************************************************************
 *  Function Name : PrepareJsonResponseFromSrvCB
 *****************************************************************************/
 /*!
 *  \brief preparing json response from service call back
 *
 *  \param[IN]cmdc_resp_cbk: cmdc_resp_clbk: VWSS context
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS PrepareJsonResponseFromSrvCB(CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t *json_resp = cmdc_resp_cbk->json_resp_cbk.json_response;

    DIAG_DECLARE_FUNCTION("PrepareJsonResponseFromSrvCB");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        if(SYSTEM_STATUS_IS_OK(status) &&
            !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("PrepareJsonResponseFromSrvCB VWS_JSON_StartObject Failed "));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : GetServiceListJSONGenre
 *****************************************************************************/
 /*!
 *  \brief getting genre for service list
 *
 *  \param[IN]json_resp: VWSS context
 *
 *  \param[IN]column_field: column field
 *
 *  \param[OUT]column_value: column value
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS GetServiceListJSONGenre(VWS_JSON_Context_t *json_resp,
                                                        UBYTE *column_field, UBYTE *column_value)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT offset = 0;
    USHORT genre_as_int = 0;
    UBYTE genre_as_string[MAX_TEMP_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("GetServiceListJSONGenre");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_AddItem(json_resp, column_field)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_AddItem Failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_StartArray(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_StartArray Failed "));
    }
    else
    {
        while( *(column_value+offset) != '\0' )
        {
            offset += DPA_JSON_UTIL_GetWordFromPath(column_value+offset, genre_as_string, COMMA_DELIMITER);
            if(GET_SHORT_INT_PARAMVALUE(genre_as_string,&genre_as_int))
            {
                if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_AddItem(json_resp, NULL)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_AddItem Failed "));
                }
                else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_StartObject(json_resp)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_StartObject Failed "));
                }
                else if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_Uint32_Property_To_JSON
                    (json_resp, SELECT_FIELD_GENRES_ID, (uint32_t)genre_as_int)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("GetServiceListJSONGenre: VWS_Format_Uint32_Property_To_JSON Failed "));
                }
                else if(!SYSTEM_STATUS_IS_OK(status =VWS_JSON_EndObject(json_resp)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_EndObject Failed "));
                }
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(status)  &&
        !SYSTEM_STATUS_IS_OK(status =VWS_JSON_EndArray(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetServiceListJSONGenre: VWS_JSON_EndArray Failed "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : GetEventListAsJsonClbk
 *****************************************************************************/
 /*!
 *  \brief sqlite call back for event list
 *
 *  \brief sqlite call back function for service query
 *
 *  \param[IN] pArg: tag info
 *
 *  \param[IN] argc: number of columns for each sqlite call back
 *
 *  \param[OIN] argv: column value
 *
 *  \param[OIN] azColName: column name
 *  \return SQLITE_STATUS
 *
 *****************************************************************************/
static int GetEventListAsJsonClbk(void *pArg, int argc, char **argv, char **azColName)
{
    CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk = (CMDC_JSON_RESPONSE_CBK *)pArg;
    VWS_JSON_Context_t *json_resp = cmdc_resp_cbk->json_resp_cbk.json_response;
    USHORT no_of_columns = argc ;
    USHORT column_index = 0, i=0;
    ULONG column_value = 0;
    unsigned long long column_value_64 = 0;
    ULONG series_id = INVALID_VALUE;
    UBYTE group_type[MAX_TEMP_STRING_LENGTH] = {0};
    SQLITE_STATUS sqlite_cb_status = SQLITE_OK;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE locator[MAX_TEMP_STRING_LENGTH] = {0};
    unsigned long long dvb_srv_triplet = 0;
    UBYTE service_id[MAX_TEMP_STRING_LENGTH] = {0};
    BYTE    *utf8_str = NULL;
    ULONG   utf8_str_len = 0;

    DIAG_DECLARE_FUNCTION("GetEventListAsJsonClbk");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (VWS_JSON_Prepare_Buffer(json_resp) != VWS_STATUS_OK)
    {
        return DP_API_STATUS_NOT_OK;
    }

    if (!json_resp->firstItem)
    {
        json_resp->buffer[json_resp->offset++] = ',';
        json_resp->buffer[json_resp->offset++] = '\n';
    }
    else
    {
        json_resp->buffer[json_resp->offset++] = '\n';
    }
    json_resp->firstItem = false;

    for (; column_index < no_of_columns; column_index++)
    {
        if (argv[column_index] == NULL)
        {
             continue;
        }

        switch (column_index)
        {
        case JSON_FIELD_EVENT_INDEX_TRIPLET:
            dvb_srv_triplet = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
            status = DP_API_STATUS_OK;
            break;

        case JSON_FIELD_EVENT_INDEX_EVENTID:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            column_value = atoi(argv[column_index]);
            cmdc_resp_cbk->event_id = column_value;
            sprintf(locator, "%hd/%hu/%u", cmdc_resp_cbk->locator_index, cmdc_resp_cbk->json_resp_cbk.count, column_value);

            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "{\n\""JSON_FIELD_EVENT_EVENTID"\": %ld,",
                column_value);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_LOCATOR"\": \"%s\",",
                locator);

            if (cmdc_resp_cbk->direction == CMDC_SORT_DIR_DEC)
            {
                if (cmdc_resp_cbk->locator_index == 1)
                {
                    cmdc_resp_cbk->locator_index = cmdc_resp_cbk->json_resp_cbk.count;
                }
                else
                {
                    cmdc_resp_cbk->locator_index--;
                }
            }
            if (cmdc_resp_cbk->direction == CMDC_SORT_DIR_ASC)
            {
                cmdc_resp_cbk->locator_index++;
                if (cmdc_resp_cbk->locator_index > cmdc_resp_cbk->json_resp_cbk.count)
                {
                    cmdc_resp_cbk->locator_index = 1;
                }
            }
            break;

        case JSON_FIELD_EVENT_INDEX_CONTENTID:
            if (strlen(argv[column_index]) == 0)
            {
                status = JSON_RESP_FLUSH(json_resp, MAX_TEMP_STRING_LENGTH, 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_CONTENTID"\": \"dvb://%x.%x.%x;%x\",", EXTRACT_CHANNEL_URI(dvb_srv_triplet),
                    cmdc_resp_cbk->event_id);
            }
            else
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_CONTENTID"\": \"%s\",", argv[column_index]);
            }
            break;

        case JSON_FIELD_EVENT_INDEX_IDEXPIRY:
            column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, sizeof(column_value_64), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_IDEXPIRY"\": %llu,", argv[column_index]);
            break;
        case JSON_FIELD_EVENT_INDEX_ADULT:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, (column_value & 1)?sizeof("true"):sizeof("false"), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_ADULT"\": \"%s\",", ((column_value & 1)?"true":"false"));
            break;

        case JSON_FIELD_EVENT_INDEX_INSTANCEID:
            if (strlen(argv[column_index]) == 0)
            {
                status = JSON_RESP_FLUSH(json_resp, MAX_TEMP_STRING_LENGTH, 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_INSTANCEID"\": \"dvb://%x.%x.%x;%x\",",
                    EXTRACT_CHANNEL_URI(dvb_srv_triplet),cmdc_resp_cbk->event_id);
            }
            else
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_INSTANCEID"\": \"%s\",", argv[column_index]);
            }
            break;

        case JSON_FIELD_EVENT_INDEX_PARENTALRATING:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            column_value = atoi(argv[column_index]);
            status = GetJsonParentalRating(json_resp, JSON_FIELD_EVENT_PARENTALRATING, column_value);
            break;

        case JSON_FIELD_EVENT_INDEX_MEDIA:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_MEDIA"\": %s,", argv[column_index]);
            break;
        case JSON_FIELD_EVENT_INDEX_USAGE:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_USAGE"\": \"%s\",", argv[column_index]);
            break;
        case JSON_FIELD_EVENT_INDEX_TITLE:
           /* ULive01955835 :
                    The event title is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                    */
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            if (argv[column_index] &&
                (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)argv[column_index], &utf8_str, &utf8_str_len))
                && utf8_str)
                {
                    json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_TITLE"\": \"%s\",", utf8_str);
                }
            APIFree(utf8_str);
            utf8_str = NULL;
            break;
        case JSON_FIELD_EVENT_INDEX_GENRE:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_GENRE"\": \"%s\",", argv[column_index]);
            break;
        case JSON_FIELD_EVENT_INDEX_SERVICE_ID:
            if (SYSTEM_STATUS_IS_OK(GetServiceID(cmdc_resp_cbk, dvb_srv_triplet, service_id)))
            {
                status = JSON_RESP_FLUSH(json_resp, strlen(service_id), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_SERVICE_ID"\": \"%s\",", service_id);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_DURATION:
            /* conversion from seconds to milli seconds */
            column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index])*MILLI_SECONDS_PER_SECOND;
            status = JSON_RESP_FLUSH(json_resp, sizeof(column_value_64), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_DURATION"\": %lld,", column_value_64);
            break;
        /* To Do:GROUP Type mapping */
        case JSON_FIELD_EVENT_INDEX_GROUP_TYPE:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, sizeof(column_value), 1);
            GetJsonGroupType(group_type,column_value);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_GROUP_TYPE"\": \"%s\",", group_type);
            break;
        case JSON_FIELD_EVENT_INDEX_PARENT_GROUP_ID:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, sizeof(column_value), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FEILD_EVENT_PARENTGROUPID"\": %ld,", column_value);
            break;
        case JSON_FIELD_EVENT_INDEX_NDSDRMATTRIBUTES:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_NDSDRMATTRIBUTES"\": \"%s\",", argv[column_index]);
            break;
        case JSON_FIELD_EVENT_INDEX_SYNOPSIS:
            /*
                    ULive01955835 :
                    The event synopsis is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                    */
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            if (argv[column_index] &&
            (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)argv[column_index], &utf8_str, &utf8_str_len))
            && utf8_str)
            {
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_SYNOPSIS"\": \"%s\",", utf8_str);
            }
            APIFree(utf8_str);
            utf8_str = NULL;
            break;
        case JSON_FIELD_EVENT_INDEX_SHORT_SYNOPSIS:
            /*
                    The event short synopsis is always in DVB string format when metadata is received from broadcast HE (in current DB schema).
                    This needs to be converted to UTF8 before giving it to application

                    TODO: After DB config for UTF8 or DVB string is defined, then a check need to be added here before converting to UTF8
                    */
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            if (argv[column_index] &&
                (OK == ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)argv[column_index], &utf8_str, &utf8_str_len))
                && utf8_str)
            {
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FEILD_EVENT_SHORTSYNOPSIS"\": \"%s\",", utf8_str);
            }
            APIFree(utf8_str);
            utf8_str = NULL;
            break;
        case JSON_FIELD_EVENT_INDEX_DELIVERY_TYPE:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, sizeof(f_service_delivery_types[column_value-1]), 1);
            if(column_value > 0 && column_value <= MAX_SERVICE_DELIVERY_TYPE)
            {
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FEILD_EVENT_DELIVERYTYPE"\": \"%s\",", f_service_delivery_types[column_value-1]);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_RESTART_AVAILABLE:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, (column_value & 1)?sizeof("true"):sizeof("false"), 1);
            column_value = atoi(argv[column_index]);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_RESTARTAVAILABLE"\": \"%s\",", ((column_value & 1)?"true":"false"));
            break;
        case JSON_FIELD_EVENT_INDEX_CATCHUP_AVAILABLE:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, (column_value & 1)?sizeof("true"):sizeof("false"), 1);
            column_value = atoi(argv[column_index]);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_CATCHUPAVAILABLE"\": \"%s\",", ((column_value & 1)?"true":"false"));
            break;
        case JSON_FIELD_EVENT_INDEX_OFFERID_LIST:
            status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_OFFERIDLIST"\": \"%s\",", argv[column_index]);
            break;

        case JSON_FIELD_EVENT_INDEX_IS_PLAYABLE:
            column_value = atoi(argv[column_index]);
            status = JSON_RESP_FLUSH(json_resp, (column_value & 1)?sizeof("true"):sizeof("false"), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_ISPLAYABLE"\": \"%s\",", ((column_value & 1)?"true":"false"));
            break;
        case JSON_FIELD_EVENT_INDEX_SERIES_ID:
            if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1], strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1])))
            {
                series_id = atoi(argv[column_index]);
                status = JSON_RESP_FLUSH(json_resp, sizeof(series_id), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_SERIES_ID"\": %lu,", series_id);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_SERIES_ID_EXPIRY:
            if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1], strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES-1])))
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_SERIES_ID_EXPIRY"\": %llu,", column_value_64);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_PUSH_ID:
            if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1], strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1])))
            {
                column_value = atoi(argv[column_index]);
                status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_PUSH_ID"\": %lu,", column_value);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_PUSH_ID_EXPIRY:
            if (STRNCMP(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1], strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH-1])))
            {
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                status = JSON_RESP_FLUSH(json_resp, sizeof(argv[column_index]), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                    "\n\""JSON_FIELD_EVENT_PUSH_ID_EXPIRY"\": %llu,", column_value_64);
            }
            break;
        case JSON_FIELD_EVENT_INDEX_SOURCE:
            if (series_id == INVALID_VALUE)
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof("LTV"), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_SOURCE"\": \"%s\",", "LTV");
            }
            else
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof("GROUP"), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_SOURCE"\": \"%s\",", "GROUP");
            }
            break;
        case JSON_FIELD_EVENT_INDEX_TYPE:
            if (series_id == INVALID_VALUE)
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof("INSTANCE"), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_TYPE"\": \"%s\",", "INSTANCE");
            }
            else
            {
                status = JSON_RESP_FLUSH(json_resp, sizeof("GROUP"), 1);
                json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_TYPE"\": \"%s\",", "GROUP");
            }
            break;
        case JSON_FIELD_EVENT_INDEX_BROADCAST_DATE_TIME:
            /* conversion from seconds to milli seconds */
            column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index])*MILLI_SECONDS_PER_SECOND;
            status = JSON_RESP_FLUSH(json_resp, sizeof(column_value_64), 1);
            json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
                "\n\""JSON_FIELD_EVENT_BROADCAST_DATE_TIME"\": %lld", column_value_64);
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Error in Event CB at column name-%s ", *azColName));
            break;
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "}%s", "");
    }
    else
    {
        sqlite_cb_status = SQLITE_ABORT;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetEventListAsJsonClbk Failed"));
    }

    cmdc_resp_cbk->cb_status = status;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, sqlite_cb_status);
    return sqlite_cb_status;
}

/*****************************************************************************
 *  Function Name : GetJsonParentalRating
 *****************************************************************************/
 /*!
 *  \brief fetching parental rating
 *
 *  \param[IN]json_resp: VWSS context
 *
 *  \param[IN]column_field: column field
 *
 *  \param[OUT]column_value: column value
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS GetJsonParentalRating(VWS_JSON_Context_t *json_resp,
                                                            UBYTE *column_field, ULONG column_value)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("GetJsonParentalRating");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

     status = JSON_RESP_FLUSH(json_resp, MAX_TEMP_BUFFER_LENGTH, 3);
     json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_PARENTALRATING"\": %s", "");
     json_resp->buffer[json_resp->offset++] = '\n';

     json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "{\n\""JSON_FIELD_EVENT_PARENTALRATING_SCHEMA"\": \"%s\",",
                          JSON_FIELD_EVENT_PARENTALRATING_SCHEMA_VALUE);
     json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "\n\""JSON_FIELD_EVENT_PARENTALRATING_RATING"\": %ld",
                          column_value);
     json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset], "}%s", ",");


    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
 *  Function Name : GetEventJSONServiceId
 *****************************************************************************/
 /*!
 *  \brief getting service id from JSON
 *
 *  \param[IN]json_resp: VWSS context
 *
 *  \param[IN]triplet: trplet
 *
 *  \param[OUT]column_field: column field
 *
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS GetEventJSONServiceId(VWS_JSON_Context_t *json_resp,
                                        unsigned long long triplet, UBYTE *column_field)
{
    USHORT on_id = 0;
    USHORT ts_id = 0;
    USHORT srv_id = 0;
    UBYTE service_id[MAX_TEMP_STRING_LENGTH] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("GetEventJSONServiceId");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(triplet)
    {
        on_id = triplet & 0xFFFF;
        ts_id = (triplet >> 16) & 0xFFFF;
        srv_id = (triplet >> 32) & 0xFFFF;

        /* Forming DVB Triplet : dvb;//on_id.ts_is.srv_id */
        sprintf(service_id,"dvb://%X.%X.%X",on_id,ts_id,srv_id);

        status = VWS_Format_String_Property_To_JSON(json_resp, column_field, service_id);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/*****************************************************************************
 *  Function Name : GetLocatorCountClbk
 *****************************************************************************/
 /*!
 *  \brief sqlite call back for locator query
 *
 *  \param[IN] pArg: tag info
 *
 *  \param[IN] argc: number of columns for each sqlite call back
 *
 *  \param[OIN] argv: column value
 *
 *  \param[OIN] azColName: column name
 *
 *  \return SQLITE_STATUS
 *
 *****************************************************************************/
static int GetLocatorCountClbk(void *pArg, int argc, char **argv, char **azColName)
{
    USHORT *count = pArg;

    DIAG_DECLARE_FUNCTION("GetLocatorCountClbk");
    if(argv[0])
    {
        *count += atoi(argv[0]);
    }
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Validator Count [%d]", *count));

    return 0;

}

/*****************************************************************************
 *  Function Name : GetJsonGroupType
 *****************************************************************************/
 /*!
 *  \brief getting group type in json format
 *
 *  \param[IN]group_type: group type
 *
 *  \param[IN]col_val: column value
 *
 *  \param[OUT]
 *
 *
 *  \return void
 *
 *****************************************************************************/
static void GetJsonGroupType(UBYTE* group_type, USHORT col_val)
{
    if((col_val&SERIES_MASK) >> SERIES_SHIFT)
    {
        memcpy(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES - 1],
            strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_SERIES - 1]));
    }
    else if((col_val&PUSH_MASK) >> PUSH_SHIFT)
    {
        memcpy(group_type, f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH - 1],
            strlen(f_group_type[CMDC_CONTENT_GROUP_TYPE_PUSH - 1]));
    }
}

static SYSTEM_STATUS FillEventIdAndLocatorInJsonResponse
                            (CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                            sqlite3_stmt *prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG column_value_32 = 0;
    UBYTE column_value_int_str[64];
    UBYTE locator[MAX_TEMP_STRING_LENGTH] = {0};

    VWS_JSON_Context_t *json_resp = cmdc_json_cbk->json_resp_cbk.json_response;

    DIAG_DECLARE_FUNCTION("FillEventIdAndLocatorInJsonResponse");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*
    Please make sure all fields properties and value in below if condition should be with in MAX_TEMP_BUFFER_LENGTH,
    because we are checking only once for all fields for flushing
    */
    if(DP_API_STATUS_OK == JSON_RESP_FLUSH(json_resp, MAX_TEMP_BUFFER_LENGTH, 1))
    {
        column_value_32 = sqlite3_column_int(prepared_stmt,DB_FIELD_E_EVENT_ID);/*event id*/
        /*json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_ID"\": \"%lu\"", column_value_32);*/
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_EVENT_EVENTID"\": %lu", column_value_32);
        cmdc_json_cbk->event_id = column_value_32;


        /* Locator formation */
        sprintf(locator, "%hd/%hu/%u", cmdc_json_cbk->locator_index,
        cmdc_json_cbk->json_resp_cbk.count, column_value_32);
        json_resp->offset += sprintf(&json_resp->buffer[json_resp->offset],
            ",\""JSON_FIELD_LOCATOR"\": \"%s\"", locator);

        if (cmdc_json_cbk->direction == CMDC_SORT_DIR_DEC)
        {
            if (cmdc_json_cbk->locator_index == 1)
            {
                cmdc_json_cbk->locator_index = cmdc_json_cbk->json_resp_cbk.count;
            }
            else
            {
                cmdc_json_cbk->locator_index--;
            }
        }
        if (cmdc_json_cbk->direction == CMDC_SORT_DIR_ASC)
        {
            cmdc_json_cbk->locator_index++;
            if (cmdc_json_cbk->locator_index > cmdc_json_cbk->json_resp_cbk.count)
            {
                cmdc_json_cbk->locator_index = 1;
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetServiceID(CMDC_JSON_RESPONSE_CBK *cmdc_resp_cbk,
        unsigned long long dvb_srv_triplet, UBYTE *service_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT serv_id_index = 0;
    USHORT srv_id_count = 0;

    DIAG_DECLARE_FUNCTION("GetServiceID");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (cmdc_resp_cbk->req_type == CMDC_REQ_TYPE_SERVICE_SCHEDULE)
    {
        strcpy(service_id, cmdc_resp_cbk->service_id);
        status = DP_API_STATUS_OK;
    }
    else if (dvb_srv_triplet)
    {
        srv_id_count = cmdc_resp_cbk->triplet_srv_id_ptr->service_id_count;
        for (serv_id_index; serv_id_index < srv_id_count; serv_id_index++)
        {
            if (cmdc_resp_cbk->triplet_srv_id_ptr->service_triplet[serv_id_index] == dvb_srv_triplet)
            {
                strcpy(service_id, cmdc_resp_cbk->triplet_srv_id_ptr->service_id_list[serv_id_index]);
                status = DP_API_STATUS_OK;
                break;
            }
        }

        /* if Service Id is not found in service Id and Triplet table, then fetch it from Service Db */
        if (serv_id_index == srv_id_count)
        {
            status = DPA_JSON_GetServIDFromServTriplet(dvb_srv_triplet, cmdc_resp_cbk->service_id);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                strcpy(service_id, cmdc_resp_cbk->service_id);
                if (srv_id_count < (MAX_SERVICE_ID_SUPPORTED-1))
                {
                    cmdc_resp_cbk->triplet_srv_id_ptr->service_triplet[srv_id_count] = dvb_srv_triplet;
                    strcpy(cmdc_resp_cbk->triplet_srv_id_ptr->service_id_list[srv_id_count], service_id);
                    cmdc_resp_cbk->triplet_srv_id_ptr->service_id_count++;
                    status = DP_API_STATUS_OK;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return status;
}

