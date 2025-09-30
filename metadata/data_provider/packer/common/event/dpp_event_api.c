/*****************************************************************************
*  Copyright (c) 2015  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Data Provider Packer Event
*  File Name           : dpp_event_api.c
*  Author              : Shruthi Muralidhar
*  Creation Date       : 01-Jul-2015
*
*  Description         : This module is resposible for exposing event db APIs to be used by other middleware components.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"
#include "content_util.h"
#include "appbase.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "dbengine_api.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "cdbconfig.h"

/* Intramodule includes */
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_db_event.h"
#include "dp_api.h"
#include "dp_log.h"
#include "event_db.h"
#include "dpp_event_api.h"
#include "dpp_service_api.h"
#include "pkr_db.h"
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
#include "db_dir_cache.h"
#endif

#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi_event.h"
#endif

/* Macros */
#define MAX_SQL_QUERY_LENGTH 4096
#define SQL_QUERY_LENGTH 256

#define EPOCH_TO_MJD(time)  ((time/NUM_SECONDS_IN_A_DAY) + MJD_01JAN1970)

#define FORM_TRIPLET(onid, tsid, sid) (((unsigned long long)sid << 32) \
    | ((unsigned long long)tsid << 16) | ((unsigned long long)onid))

/* Event Queries */
#define SQL_STMT_GET_EVENT_FOR_SERV_REF_START_TIME \
            "SELECT "DBE_EVENT_SELECT_FIELDS" FROM "DP_EVENT_TABLE_PREFIX_NAME"%d " \
            "WHERE (:A >= MY_ROWID) AND (:A) < (MY_ROWID + (e_duration/60))"

#define SQL_STMT_GET_EVENTLOC_FOR_CONTENT_INSTANCE_ID \
        "SELECT "DBE_EVENT_SELECT_FIELDS" FROM "DP_EVENT_TABLE_PREFIX_NAME"%d " \
        "WHERE e_ContentID LIKE :A and e_InstanceID LIKE :B"

#define SQL_STMT_GET_STARTTIME_FOR_EVENTLOC \
        "SELECT e_row_id FROM Event " \
        "WHERE (:1 == e_event_id) "

#define SQL_SSQ_GET_SHANDLE_FROM_TRIPLET  "SELECT S_HANDLE FROM SERVICE \
        WHERE S_NETWORK_ID = (:1) AND S_TS_ID = (:2) AND S_SERVICE_ID = (:3) "

#define SQL_STMT_GET_EID_FROM_SHANDLE_AND_START_TIME \
    "SELECT E_EVENT_ID, E_GROUP_ID FROM %s.EVENT WHERE (E_ROW_ID>>19) = %d \
    AND ((E_ROW_ID&0X7FFFF) - E_DURATION) = %ld"

#define SQL_STMT_GET_EID_FROM_SHANDLE_AND_CURRENT_TIME \
    "SELECT E_EVENT_ID, E_GROUP_ID FROM %s.EVENT WHERE \
    ((E_ROW_ID & 524287) - E_DURATION) <= %lu \
    AND (E_ROW_ID & 524287) >= %lu AND (E_ROW_ID >> 19) = %d"

typedef enum DPPE_STMT_IDX_
{
    DPPE_STMT_IDX_GET_EVENT_FOR_SERV_REF_START_TIME           = 0,
    DPPE_STMT_IDX_GET_EVENTLOC_FOR_CONT_INST_ID               = 1,
    DPPE_STMT_IDX_GET_STARTTIME_FOR_EVENTLOC                  = 2,
    /* Add new prepared statements above this line */
    DPPE_STMT_IDX_MAX
} DPPE_STMT_IDX;

/* Static variables */
static sqlite3_stmt *   f_dppe_prepared_stmts[CDB_EI_MAX_NUMBER_OF_DAYS][DPPE_STMT_IDX_MAX];
static sqlite3_stmt *f_sql_ssq_serv_phndl = NULL;
static sqlite3_stmt *f_sql_event_phndl = NULL;

/* Static Functions */
static sqlite3_stmt *PrepareNewQuery(USHORT query_index, USHORT db_index, sqlite3 * db_handle);

static SYSTEM_STATUS getEventRefAndSeriesId(_in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ ULONG *series_id);

static SYSTEM_STATUS getEventIdFromServHandleAndStartTime(
                            _in_ sqlite3 *db_handle,
                            _in_ USHORT service_handle,
                            _in_ ULONG event_start_time,
                            _out_ DVB_EVENT_REF *event_ref,
                            _out_ ULONG *series_id);

static SYSTEM_STATUS getServicehandleFromServiceRef(sqlite3 *db_handle,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ USHORT *service_handle);

static SYSTEM_STATUS GetCurrentEpochTimeInSecs(ULONG *time_in_secs);

#ifdef ENABLE_MHSI_SUPPORT
static SYSTEM_STATUS getSeriesInfoFromDB(_in_ DVB_EVENT_REF event_ref, _out_ CRID_INFO *crid_info);
#endif /* ENABLE_MHSI_SUPPORT */

/***************Global Functions Definitions*****************************************/
/******Global APIs to follow DPPEvent_API_<> naming convention ***********************/
SYSTEM_STATUS DPPEvent_API_GetEventIDFromStartTimeServRef(_in_ SERVICE_REF serv_ref, _in_ uint32_t event_start_time,
                                                                        _out_ USHORT* event_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT sqlite_status = SQLITE_ERROR;
    unsigned long long service_triplet = 0;
    unsigned long long row_id = 0;
    ULONG eit_start_day = 0;
    SHORT start_day = 0;
    SHORT db_index = 0;
    sqlite3_stmt *prepared_stmt = NULL;
    sqlite3 *event_db_handle = NULL;

    DP_DECLARE_FUNCTION("DPPEvent_API_GetEventIDFromStartTimeServRef");
    DP_LOG_FN_ENTRY();

    if (event_id == NULL )
    {
        DP_LOG_ERROR(("Invalid Input Params!!"));
        return DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    if (DP_API_INVALID_HANDLE == PKR_DB_GetDBHandle())
    {
        DP_LOG_ERROR(("Invalid Client Handle!!"));
        status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != DBE_GetEITStartDay(&eit_start_day))
    {
        DP_LOG_ERROR(("ERROR in getting eit start day"));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        start_day = EPOCH_TO_MJD(event_start_time) - eit_start_day;
        if (start_day >= CDB_EI_MAX_NUMBER_OF_DAYS)
        {
            DP_LOG_ERROR((" Invalid param"));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                serv_ref.original_network_id,
                                serv_ref.transport_stream_id,
                                serv_ref.service_id);
            row_id = (service_triplet << 16) |
                DBE_GET_EVENT_TIME_OFFSET(event_start_time, eit_start_day);
            /*converting DB day index into index between 0 and CDB_EI_MAX_NUMBER_OF_DAYS*/
            db_index = start_day;

            #ifdef ENABLE_IBSI_SUPPORT
            status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(),
                    DBC_IBSI_SOURCE_DB_EVENT,
                    DBC_DB_ACCESS_TYPE_READ,
                    &event_db_handle);
            #else
            status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_EVENT,
                                        DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
            #endif
            if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
            {
                DP_LOG_ERROR(("Failed in  DBC_AcquireDBAccess"));
                status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                prepared_stmt = f_dppe_prepared_stmts[db_index][DPPE_STMT_IDX_GET_EVENT_FOR_SERV_REF_START_TIME];
                if (!prepared_stmt)
                {
                    /* Prepare New Query */
                    prepared_stmt = PrepareNewQuery(DPPE_STMT_IDX_GET_EVENT_FOR_SERV_REF_START_TIME, db_index, event_db_handle);
                    if (!prepared_stmt)
                    {
                        DP_LOG_ERROR(("Prepared statement is NULL"));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* In case of first time DB access, status will be DP_API_STATUS_NEW_DB_HANDLE*/
                        status = DP_API_STATUS_OK;
                    }
                }

                if (DP_API_STATUS_OK != status)
                {
                    DP_LOG_ERROR(("ERROR while preparing statement!"));
                }
                else
                {
                    /* Bind rowd_id values and exec */
                    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(prepared_stmt, 1, row_id)))
                    {
                        DP_LOG_ERROR(("sqlite3_bind_int64(stmt handle: 0x%08X failed with 0x%08X",
                                prepared_stmt,
                                sqlite_status));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        sqlite_status = sqlite3_step(prepared_stmt);

                        if (sqlite_status == SQLITE_ROW)
                        {
                            *event_id = sqlite3_column_int(prepared_stmt, DBE_COL_INDEX_EVENT_ID);
                            DP_LOG_INFO1(("event_id [%d]",*event_id));
                            status = DP_API_STATUS_OK;
                        }
                        else if (sqlite_status == SQLITE_DONE)
                        {
                            DP_LOG_ERROR(("ExecSQL: No data Available. Failed with status: 0x%08X",
                                            sqlite_status));
                            status = DP_API_STATUS_NOT_OK;
                        }
                        else
                        {
                            /* Aborted due to other SQLite errors. */
                            DP_LOG_ERROR(("ExecSQL: Exec Failed with status: 0x%08X",
                                            sqlite_status));
                            status = DP_API_STATUS_NOT_OK;
                        }
                    }

                    DP_SQLITE3_RESET(prepared_stmt);
                    DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
                }

                #ifdef ENABLE_IBSI_SUPPORT
                if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                          DBC_DB_ACCESS_TYPE_READ, &event_db_handle))
                #else
                if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                          DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
                #endif
                {
                    DP_LOG_ERROR(("Failed to release DB access"));
                    status = DP_API_STATUS_NOT_OK;
                }
            }
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : PrepareNewQuery
* Description   : Function to prepare new event query
* Parameters    : query index, event_db_day_index, db_handle
* Returns       : Prepared SQL Statement
*****************************************************************************/
static sqlite3_stmt *PrepareNewQuery(USHORT query_index, USHORT db_index, sqlite3 * db_handle)
{
    sqlite3_stmt *sql_stmt = NULL;
    UBYTE *sql_buff = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint32_t query_length = 0;
    uint32_t total_days_to_query = 0;
    uint32_t day_index = 0;


    DP_DECLARE_FUNCTION("PrepareNewQuery");
    DP_LOG_FN_ENTRY();


    total_days_to_query = DBE_GetNumberOfDaysOfEI();

    DP_LOG_INFO1(("total_days_to_query [%d] query_index [%d] ",total_days_to_query,query_index));

    if (query_index >= DPPE_STMT_IDX_MAX)
    {
        DP_LOG_ERROR(("Invalid Query Index"));
    }
    else
    {
        if (NULL == (sql_buff = (uint8_t*)DP_Malloc(MAX_SQL_QUERY_LENGTH)))
        {
            DP_LOG_ERROR(("Malloc failed during Prepare Static Query"));
        }
        else
        {
            memset(sql_buff, 0x00, MAX_SQL_QUERY_LENGTH);
            switch (query_index)
            {
                case DPPE_STMT_IDX_GET_EVENT_FOR_SERV_REF_START_TIME:
                    snprintf((char*)sql_buff, MAX_SQL_QUERY_LENGTH, (char *)SQL_STMT_GET_EVENT_FOR_SERV_REF_START_TIME, db_index);
                    break;

                case DPPE_STMT_IDX_GET_EVENTLOC_FOR_CONT_INST_ID:
                    query_length = 0;
                    for (day_index = 0U; day_index < total_days_to_query; day_index++)
                    {
                        if (0 < query_length)
                        {
                            query_length += snprintf((char*)(sql_buff+query_length), (MAX_SQL_QUERY_LENGTH - query_length), " UNION ALL ");
                        }
                        query_length += snprintf((char*)(sql_buff+query_length), (MAX_SQL_QUERY_LENGTH - query_length), SQL_STMT_GET_EVENTLOC_FOR_CONTENT_INSTANCE_ID, day_index);
                    }
                    strcat((char *)sql_buff, " LIMIT 1");
                    break;

                case DPPE_STMT_IDX_GET_STARTTIME_FOR_EVENTLOC:
                {
                    snprintf((char*)sql_buff, MAX_SQL_QUERY_LENGTH, (char *)SQL_STMT_GET_STARTTIME_FOR_EVENTLOC);
                    strcat((char *)sql_buff, " LIMIT 1");
                }
                break;

                default:
                    DP_LOG_ERROR(("stmt_idx not found: %d",
                        query_index));
                    break;
            }

            if (strlen((char*)sql_buff) != 0)
            {
                DP_LOG_INFO1(("SQL Statement[%s]",sql_buff));
                if (SQLITE_OK != DP_SQLITE3_PREPARE_V2(db_handle, (char *)sql_buff,
                    strlen((char*)sql_buff), &sql_stmt, NULL))
                {
                    DP_LOG_ERROR(("Error while Preparing content Query INDEX[%d]:ERROR[%s]\n [%s]",
                        query_index, sqlite3_errmsg(db_handle), sql_buff));
                }
                else
                {
                    f_dppe_prepared_stmts[db_index][query_index] = sql_stmt;
                    status = DP_API_STATUS_OK;
                }
            }

            DP_Free(sql_buff);
            sql_buff = NULL;
        }
    }
    if (DP_API_STATUS_OK != status)
    {
        DP_LOG_ERROR(("PrepareNewQuery Failed"));
    }

    DP_LOG_INFO1(("status:%d",status));
    DP_LOG_FN_EXIT(status);
    return sql_stmt;

}

/*****************************************************************************
* Function Name : DPPEvent_FreeAllPreparedStatements
* Description   : Function to free all prepared queries
* Parameters    : NONE
* Returns       : return_status
*****************************************************************************/
SYSTEM_STATUS DPPEvent_FreeAllPreparedStatements(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    USHORT db_index = 0;
    USHORT sql_stmt_idx = 0;

    DP_DECLARE_FUNCTION("DPPEvent_FreeAllPreparedStatements");
    DP_LOG_FN_ENTRY();

    for (db_index = 0; db_index < CDB_EI_MAX_NUMBER_OF_DAYS ; db_index++)
    {
        for (sql_stmt_idx = 0; sql_stmt_idx < DPPE_STMT_IDX_MAX; sql_stmt_idx++)
        {
            if (NULL != (f_dppe_prepared_stmts[db_index][sql_stmt_idx]))
            {
                if (SQLITE_OK != (return_status =
                        DP_SQLITE3_FINALIZE(f_dppe_prepared_stmts[db_index][sql_stmt_idx])))
                {
                    DP_LOG_ERROR((
                        "sqlite3_finalize(stmt_handle: 0x%08X) failed with 0x%08X " \
                        "!!! Ignoring error [0x%08x] !!!",
                            f_dppe_prepared_stmts[db_index][sql_stmt_idx],
                            return_status, return_status));
                }
                else
                {
                    f_dppe_prepared_stmts[db_index][sql_stmt_idx] = NULL;
                    return_status = DP_API_STATUS_OK;
                }
            }
            else
            {
                DP_LOG_INFO1(("Already Released/Not prepared"));
            }
        }
    }

    DP_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DPPEvent_API_GetEventLocFromContentInstanceID(_out_ DVB_EVENT_REF *event_ref, _in_ UBYTE  *content_id,
                                                                        _in_ UBYTE  *instance_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT sqlite_status = SQLITE_ERROR;
    unsigned long long row_id = 0;
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT event_id = 0;
    SERVICE_REF serv_ref = {0};
    sqlite3 *event_db_handle = NULL;

    DP_DECLARE_FUNCTION("DPPEvent_API_GetEventLocFromContentInstanceID");
    DP_LOG_FN_ENTRY();

    if (event_ref == NULL ||
        content_id == NULL ||
        instance_id == NULL)
    {
        DP_LOG_ERROR(("Invalid Input Params!!"));
        return DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    if (DP_API_INVALID_HANDLE == PKR_DB_GetDBHandle())
    {
        DP_LOG_ERROR(("Invalid Client Handle!!"));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        #ifdef ENABLE_IBSI_SUPPORT
        status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(),
                DBC_IBSI_SOURCE_DB_EVENT,
                DBC_DB_ACCESS_TYPE_READ,
                &event_db_handle);
        #else
        status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(), DBC_SOURCE_DB_EVENT,
                                    DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
        #endif

        if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
        {
            DP_LOG_ERROR(("Failed in  DBC_AcquireDBAccess..."));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            prepared_stmt = f_dppe_prepared_stmts[0][DPPE_STMT_IDX_GET_EVENTLOC_FOR_CONT_INST_ID];
            if (!prepared_stmt)
            {
                /* Prepare New Query */
                /* db_index is sent as 0 as the query has to run on all the existing db's*/
                prepared_stmt = PrepareNewQuery(DPPE_STMT_IDX_GET_EVENTLOC_FOR_CONT_INST_ID, 0, event_db_handle);
            }

            /* Bind content_id & instance_id values and exec */
            if (prepared_stmt)
            {
                if (SQLITE_OK != sqlite3_bind_text(prepared_stmt, 1, (const char*)content_id,
                               strlen((const char*)content_id),SQLITE_TRANSIENT))
                {
                    DP_LOG_ERROR(("Bind Failed for content_id"));
                    status = DP_API_STATUS_NOT_OK;
                }
                else if (SQLITE_OK != sqlite3_bind_text(prepared_stmt, 2, (const char*)instance_id,
                                    strlen((const char*)instance_id),SQLITE_TRANSIENT))
                {
                    DP_LOG_ERROR(("Bind Failed for instance_id"));
                    status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    sqlite_status = sqlite3_step(prepared_stmt);

                    if (sqlite_status == SQLITE_ROW)
                    {
                        row_id = sqlite3_column_int64(prepared_stmt, DBE_COL_INDEX_ROW_ID);
                        DP_LOG_INFO1(("row_id [%llu]",row_id));

                        event_id = sqlite3_column_int(prepared_stmt, DBE_COL_INDEX_EVENT_ID);
                        DP_LOG_INFO1(("event_id [%d]",event_id));

                        DP_GET_SERVICE_REF((row_id >> 16), (&serv_ref));

                        event_ref->event_id = event_id;
                        event_ref->original_network_id = serv_ref.original_network_id;
                        event_ref->transport_stream_id = serv_ref.transport_stream_id;
                        event_ref->service_id = serv_ref.service_id;

                        status = DP_API_STATUS_OK;
                    }
                    else
                    {
                        /* Aborted due to other SQLite errors. */
                        DP_LOG_ERROR(("ExecSQL: Exec failed with 0x%08X  [%s]",sqlite_status,sqlite3_errmsg(event_db_handle)));
                        status = DP_API_STATUS_NOT_OK;
                    }
                }

                DP_SQLITE3_RESET(prepared_stmt);
                DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
            }
            else
            {
                DP_LOG_ERROR(("ERROR while preparing statement!"));
            }

            #ifdef ENABLE_IBSI_SUPPORT
            if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                      DBC_DB_ACCESS_TYPE_READ, &event_db_handle))
            #else
            if (DP_API_STATUS_OK != DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                      DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ))
            #endif
            {
                DP_LOG_ERROR(("Failed to release DB access"));
                status = DP_API_STATUS_NOT_OK;
            }
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPEvent_API_GetSchEventInfoByEventID(DVB_EVENT_REF dvb_evt_ref, GRID_EVENT_INFO *event_info,int synopsis_max_size,int event_name_len)
{
 return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : DPPEvent_API_IsFutureEvent
* Description   : API To indicate whether a given event is a future event or not.
* \param[in]    : content_id
* \param[out]   : is_future_event
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_IsFutureEvent(_in_ UBYTE *content_id, _out_ BOOLEAN *is_future)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG event_start_time = 0;
    ULONG ansi_time = 0;
    DVB_EVENT_REF event_ref = {0};
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_EVENT_INPUT_CRITERIA       input_criteria = {MHSI_API_EVENT_REQUEST_TYPE_UNDEF};
    MHSI_API_EVENT_INPUT_BY_EVENT_ID    by_event_id = {{0U}};
    MHSI_API_EVENT_OUTPUT               output_event = {0U};
    MHSI_API_EVENT_INFO                 event_info = {{0U}};
#endif /* ENABLE_MHSI_SUPPORT */

    DP_DECLARE_FUNCTION("DPPEvent_API_IsFutureEvent");
    DP_LOG_FN_ENTRY();

    if ((content_id == NULL) || (is_future == NULL))
    {
        DP_LOG_ERROR(("Invalid Input Params!!"));
        return DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    if (OK != CU_GetContentReference(content_id, CU_GET_REF_TYPE_EVENT_REF,
                                    (void *)&event_ref, sizeof(DVB_EVENT_REF)))
    {
        DP_LOG_ERROR(("Invalid Input Params - Not a DVB URL !!"));
        return DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

#if defined (ENABLE_MHSI_SUPPORT)
    by_event_id.event_id = event_ref.event_id;
    by_event_id.service_ref.service_id = event_ref.service_id;
    by_event_id.service_ref.ts_id = event_ref.transport_stream_id;
    by_event_id.service_ref.network_id = event_ref.original_network_id;

    input_criteria.criteria.by_event_id = &by_event_id;
    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
    output_event.elem.event_info = &event_info;

    /* Going for API call instead of DB handle approach since this works for both MHSI and IBSI.
     * This API gets called before reminder booking. Multiple request doesn't come frequently at a time. */
    status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
    DP_LOG_INFO1(("MHSI_API_GetEventInformation: status[%d] start_date_time[%u]", status, event_info.start_date_time));
    if (MHSI_API_STATUS_OK == status)
    {
        status = DP_API_STATUS_OK;
        event_start_time = event_info.start_date_time;
    }
#endif /* ENABLE_MHSI_SUPPORT */

    if (DP_API_STATUS_OK == status)
    {
        DP_LOG_INFO1(("ENGAPIAppBaseGetCurrentUTCTimeAsLong"));
        if (OK == ENGAPIAppBaseGetCurrentUTCTimeAsLong(&ansi_time))
        {
            *is_future = event_start_time > ansi_time;
            DP_LOG_INFO2(("ansi_time[%u] is_future [%d]", ansi_time, *is_future));
        }
        else
        {
            DP_LOG_ERROR(("Failed to get current time"));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventLocAndSeriesId
* Description   : API to get event ref from channel id and start time .
* \param[in]    : channel_id, start_time in seconds in GMT
* \param[out]   : event_ref, series_id
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventLocAndSeriesId(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ ULONG *series_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("DPPEvent_API_GetEventLocAndSericeId");
    DP_LOG_FN_ENTRY();

    if (!event_ref || !series_id)
    {
        DP_LOG_ERROR(("DPPEvent_API_GetEventLocAndSericeId invalid params.."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    status = getEventRefAndSeriesId(service_id, event_start_time, event_ref, series_id);

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : DPPEvent_API_GetEventLocFromServiceIDStartTime
* Description   : API to get event ref from channel id and start time .
* \param[in]    : channel_id, start_time in seconds in GMT
* \param[out]   : event_ref
* Returns       : DP_API_STATUS_OK/DP_API_STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS DPPEvent_API_GetEventLocFromServiceIDStartTime(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG series_id = 0;

    DP_DECLARE_FUNCTION("DPPEvent_API_GetEventLocFromServiceIDStartTime");
    DP_LOG_FN_ENTRY();

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    if (!event_ref)
    {
        DP_LOG_ERROR(("DPPEvent_API_GetEventLocFromServiceIDStartTime invalid params.."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    status = getEventRefAndSeriesId(service_id, event_start_time, event_ref, &series_id);

#endif
    DP_LOG_FN_EXIT(status);
    return status;
}

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
static SYSTEM_STATUS getEventRefAndSeriesId(_in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ ULONG *series_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT service_handle = 0;
    sqlite3 *event_db_handle = NULL;

    DP_DECLARE_FUNCTION("getEventRefAndSeriesId");
    DP_LOG_FN_ENTRY();

    /* get triplet from service key */
    if (DP_API_STATUS_OK != (status = DPPService_API_GetDVBRefBySerivceKey(
                                                                service_id,
                                                                event_ref)))
    {
        DP_LOG_ERROR(("DPPService_API_GetDVBRefBySerivceKey failed status[%x]", status));
        goto Exit;
    }


    status = DBC_IBSI_AcquireDBAccess(PKR_DB_GetDBHandle(),
                DBC_IBSI_SOURCE_DB_SERVICE_SEQ | DBC_IBSI_SOURCE_DB_EVENT,
                DBC_DB_ACCESS_TYPE_READ,
                &event_db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DP_LOG_ERROR(("Failed to acquire db handle :: DBC_IBSI_AcquireDBAccess"));
        goto Exit;
    }

    /* get service handle from service ref */
    if (DP_API_STATUS_OK != (status = getServicehandleFromServiceRef(
                                                event_db_handle,
                                                event_ref,
                                                &service_handle)))
    {
        DP_LOG_ERROR(("getServicehandleFromServiceRef failed :: status[%x]", status));
    }
    /* get event id from service handle and start time */
    else if (DP_API_STATUS_OK != (status = getEventIdFromServHandleAndStartTime(
                                            event_db_handle,
                                            service_handle,
                                            event_start_time,
                                            event_ref,
                                            series_id)))
    {
        DP_LOG_ERROR(("getEventIdFromServHandleAndStartTime failed :: status[%x]", status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    /* releasing db handle */
    if (DP_API_STATUS_OK != DBC_IBSI_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                          DBC_DB_ACCESS_TYPE_READ, &event_db_handle))
    {
        DP_LOG_ERROR(("Failed to release DB access"));
        status = DP_API_STATUS_NOT_OK;
    }

    Exit:
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS getEventIdFromServHandleAndStartTime(
                            _in_ sqlite3 *db_handle,
                            _in_ USHORT service_handle,
                            _in_ ULONG event_start_time,
                            _out_ DVB_EVENT_REF *event_ref,
                            _out_ ULONG *series_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *sqlite_status_message = NULL;
    UBYTE alias_name[64] = "";
    UBYTE query[512] = "";
    int seg_num = 0;
    uint32_t dir_start_time = 0;
    ULONG time_in_secs = event_start_time;

    DP_DECLARE_FUNCTION("getEventIdFromServHandleAndStartTime");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("service_handle[%d] event_start_time[%lu]\n",
        service_handle, event_start_time));

    if ((time_in_secs == 0) &&
        (DP_API_STATUS_OK != GetCurrentEpochTimeInSecs(&time_in_secs)))
    {
        DP_LOG_ERROR(("Fetching current time failed status[%x]", DP_API_STATUS_NOT_OK));
        goto Exit;
    }

    if (DP_API_STATUS_OK != DB_DIR_GetSegmentInfoFromStartTime(time_in_secs,
                                            DIRECTORY_DB_USAGE_TYPE_EVENT_DB,
                                            &seg_num,
                                            &dir_start_time))
    {
        DP_LOG_ERROR(("DB_DIR_GetSegmentInfoFromStartTime failed :: status[%x]", status));
        goto Exit;
    }

    if (DP_API_STATUS_OK != DB_DIR_GetSegmentAliasName(
                                            DBC_IBSI_SOURCE_DB_EVENT,
                                            seg_num,
                                            alias_name))
    {
        DP_LOG_ERROR(("DB_DIR_GetSegmentAliasName failed :: status[%x]", status));
        goto Exit;
    }

    if(event_start_time != 0) {
        sprintf((char *)query, SQL_STMT_GET_EID_FROM_SHANDLE_AND_START_TIME,
        alias_name, service_handle, (LONG)(event_start_time - dir_start_time));
    } else {
        sprintf((char *)query, SQL_STMT_GET_EID_FROM_SHANDLE_AND_CURRENT_TIME,
        alias_name, (time_in_secs - dir_start_time), (time_in_secs - dir_start_time), service_handle);
    }

    DP_LOG_INFO1(("getEventIdFromServHandleAndStartTime  query[%s]", query));

    /* preparing statement */
    if (f_sql_event_phndl == NULL)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2( db_handle,
                                    (char *)query, -1, &f_sql_event_phndl,
                                    (const char **)&sqlite_status_message)))
        {
            DP_LOG_ERROR(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                sqlite_status, sqlite_status_message, query));
            goto Exit;
        }
    }

    /* excuting statement */
    sqlite_status = sqlite3_step(f_sql_event_phndl);
    if (SQLITE_ROW == sqlite_status)
    {
        event_ref->event_id = sqlite3_column_int(f_sql_event_phndl, 0);
        *series_id = sqlite3_column_int(f_sql_event_phndl, 1);

        DP_LOG_INFO1(("sqlite3_step() found event id[%hu], Series_id [%lu]" , event_ref->event_id, *series_id));
        status = DP_API_STATUS_OK;
    }
    else if ((SQLITE_OK == sqlite_status) || (SQLITE_DONE == sqlite_status))
    {
        DP_LOG_ERROR(("sqlite3_step() no record found status 0x%08X", sqlite_status));
        status = DP_API_STATUS_OK;
    }
    else
    {
        DP_LOG_ERROR(("sqlite3_step() failed with 0x%08X", sqlite_status));
    }

Exit:
    /* Clearing and Finalizing the statements. */
    if (f_sql_event_phndl)
    {
        DP_SQLITE3_RESET(f_sql_event_phndl);
        DP_SQLITE3_CLEAR_BINDINGS(f_sql_event_phndl);

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sql_event_phndl)))
        {
            DP_LOG_ERROR(("sqlite3_finalize(SQL_EVENT_ID_FROM_ROWID) failed with \
                0x%08X", sqlite_status));
        }

        f_sql_event_phndl  = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCurrentEpochTimeInSecs(ULONG *time_in_secs)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time = {};

    DP_DECLARE_FUNCTION("GetCurrentEpochTimeInSecs");
    DP_LOG_FN_ENTRY();

    if (OK != APIGetUtcNdsCurrentTime(&nds_time))
    {
        DP_LOG_ERROR(("getting time from APIGetUtcNdsCurrentTimeInMs failed.."));
    }
    else if (OK != APINdsTimeToAnsiTimeType(&nds_time, time_in_secs))
    {
        DP_LOG_ERROR(("failed while converting nds time to ansi time.."));
    }
    else
    {
        DP_LOG_INFO1(("Current time in SECS[%lu]", *time_in_secs));
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS getServicehandleFromServiceRef(sqlite3 *db_handle,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ USHORT *service_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *sqlite_status_message = NULL;

    DP_DECLARE_FUNCTION("getServicehandleFromServiceRef");
    DP_LOG_FN_ENTRY();


    if (!db_handle || !event_ref || !service_handle)
    {
        DP_LOG_ERROR(("getServicehandleFromServiceRef invalid params"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    /* preparing statement */
    if (f_sql_ssq_serv_phndl == NULL)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
            db_handle, SQL_SSQ_GET_SHANDLE_FROM_TRIPLET, -1,
            &f_sql_ssq_serv_phndl, (const char **)&sqlite_status_message)))
        {
            DP_LOG_ERROR(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                sqlite_status, sqlite_status_message, SQL_SSQ_GET_SHANDLE_FROM_TRIPLET));

            goto Exit;
        }
    }

    /* binding values */
    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sql_ssq_serv_phndl,
                                1, event_ref->original_network_id)))
    {
         DP_LOG_ERROR(("sqlite3_bind_int (onid: %llu) failed with 0x%08X",
            event_ref->original_network_id, sqlite_status));
        goto Exit;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sql_ssq_serv_phndl,
                                2, event_ref->transport_stream_id)))
    {
        DP_LOG_ERROR(("sqlite3_bind_int (tsid: %llu) failed with 0x%08X",
            event_ref->transport_stream_id, sqlite_status));
        goto Exit;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sql_ssq_serv_phndl,
                                3, event_ref->service_id)))
    {
        DP_LOG_ERROR(("sqlite3_bind_int (sid: %llu) failed with 0x%08X",
            event_ref->service_id, sqlite_status));
         goto Exit;
    }

    /* executing statement */
    sqlite_status = sqlite3_step(f_sql_ssq_serv_phndl);
    if (SQLITE_ROW == sqlite_status)
    {
        *service_handle = sqlite3_column_int(f_sql_ssq_serv_phndl, 0);
        status = DP_API_STATUS_OK;
        DP_LOG_INFO1(("fetched service handle [%d]\n", *service_handle));
    }
    else if ((SQLITE_OK == sqlite_status) || (SQLITE_DONE == sqlite_status))
    {
        DP_LOG_ERROR(("sqlite3_step() no record found status 0x%08X", sqlite_status));
    }
    else
    {
        DP_LOG_ERROR(("sqlite3_step() failed with 0x%08X", sqlite_status));
    }

Exit:
    /* Clearing and Finalizing the statements. */
    if (f_sql_ssq_serv_phndl)
    {
        DP_SQLITE3_RESET(f_sql_ssq_serv_phndl);
        DP_SQLITE3_CLEAR_BINDINGS(f_sql_ssq_serv_phndl);

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sql_ssq_serv_phndl)))
        {
            DP_LOG_ERROR(("sqlite3_finalize(SQL_SSQ_GET_SHANDLE_FROM_TRIPLET) failed with 0x%08X", sqlite_status));
        }

        f_sql_ssq_serv_phndl  = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}
#elif defined(ENABLE_MHSI_SUPPORT)
static SYSTEM_STATUS getEventRefAndSeriesId(_in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref,
                                        _out_ ULONG *series_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_DATE_TIME event_date_time;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EVENT_INFO event_info = {0};
    USHORT event_index = 0;
    CRID_INFO crid_info = {0};
    DVB_EVENT_REF event_ref_from_mhsi = { 0 };

    DP_DECLARE_FUNCTION("getEventRefAndSeriesId");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("service_id[%d] event_start_time[%d]", service_id, event_start_time));

    /* get triplet from service key */
    if (DP_API_STATUS_OK != (status = DPPService_API_GetDVBRefBySerivceKey(
                                                                service_id,
                                                                event_ref)))
    {
        DP_LOG_ERROR(("DPPService_API_GetDVBRefBySerivceKey failed status[%x] for service_id[%d]", status, service_id));
        DP_LOG_FN_EXIT(status);

        return status;
    }

    event_date_time.start_date_time = event_start_time;
    event_date_time.service_ref.service_id = event_ref->service_id;
    event_date_time.service_ref.ts_id = event_ref->transport_stream_id;
    event_date_time.service_ref.network_id = event_ref->original_network_id;
    event_date_time.num_of_events = 1;

    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
    input_criteria.criteria.event_date_time = &event_date_time;

    output_event.elem.event_info = &event_info;
    /* ULive01144387 - Series link icon is seen for events which is not a series event
       after tuning from series event service to non series event service */

    mhsi_status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
    if (MHSI_API_STATUS_OK != mhsi_status)
    {
        DP_LOG_ERROR(("MHSI_API_GetEventInformation failed mhsi_status[%x]", mhsi_status));

        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        *series_id = 0;
        event_ref_from_mhsi.event_id = event_info.event_id;
        event_ref_from_mhsi.original_network_id = event_info.sref.network_id;
        event_ref_from_mhsi.transport_stream_id = event_info.sref.ts_id;
        event_ref_from_mhsi.service_id = event_info.sref.service_id;

        DP_LOG_INFO1(("event_id[%d] event_ref_service_id[%d]",
                        event_ref_from_mhsi.event_id, event_ref->service_id));

        if (event_ref->service_id == event_info.sref.service_id)
        {
            mhsi_status = getSeriesInfoFromDB(event_ref_from_mhsi, &crid_info);

            DP_LOG_INFO1(("getSeriesInfoFromDB series_id[%d] mhsi_status[0x%X]",
                                    crid_info.series_id, mhsi_status));

            if (mhsi_status == MHSI_API_STATUS_OK)
            {
                *series_id = crid_info.series_id;
                status = DP_API_STATUS_OK;
            }
        }
        /*
         * TODO: Currently group db is not supported in Airtel-EvoConnect so sending OK status,
         * in future it will be handled as part of the series implementation
         */
        status = DP_API_STATUS_OK;
    }

    DP_LOG_INFO1(("getEventRefAndSeriesId status[0x%X] mhsi_status[0x%X] series_id[%d]", status, mhsi_status, *series_id));

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS getSeriesInfoFromDB(_in_ DVB_EVENT_REF event_ref, _out_ CRID_INFO *crid_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_GROUP_INPUT_CRID_INFO crid_info_loc;
    MHSI_API_GROUP_OUTPUT crid_info_mhsi = {0};
    MHSI_API_CRID_INFO crid_output = {0};
    USHORT crid_index = 0;

    DP_DECLARE_FUNCTION("getEventRefAndSeriesId");

    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_CRID_INFO;
    crid_info_loc.event_id = event_ref.event_id;
    crid_info_loc.service_ref.service_id = event_ref.service_id;
    crid_info_loc.service_ref.ts_id = event_ref.transport_stream_id;
    crid_info_loc.service_ref.network_id = event_ref.original_network_id;
    input_criteria.criteria.crid_info = &crid_info_loc;
    crid_info_mhsi.elem.crid_info = &crid_output;

    mhsi_status = MHSI_API_GetGroupInformation(&input_criteria, &crid_info_mhsi);
    if ((MHSI_API_STATUS_OK == mhsi_status) && (crid_info_mhsi.num_of_results > 0))
    {
        for (crid_index = 0; crid_index < crid_info_mhsi.elem.crid_info->num_of_groups; crid_index++)
        {
            if (crid_info_mhsi.elem.crid_info->group_info[crid_index].group_type == MHSI_API_GROUP_TYPE_SERIES)
            {
                crid_info->series_id = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_id;
                crid_info->series_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_expiration_time;
                crid_info->upid = crid_info_mhsi.elem.crid_info->program_id;
                crid_info->upid_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->program_expiration_time;
                status = DP_API_STATUS_OK;
                DP_LOG_INFO1(("series_id[%d] series_exp_date[%u]",
                                        crid_info->series_id, crid_info->series_exp_date));
                break;
            }
        }
    }

    DP_LOG_INFO1(("getSeriesInfoFromDB status[0x%X] mhsi_status[0x%X] num_of_results[%d]", status, mhsi_status, crid_info_mhsi.num_of_results));
    return status;
}
#endif

