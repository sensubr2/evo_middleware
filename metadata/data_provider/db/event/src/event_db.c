/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Embedded MetaData
*  Task/Module Name    : EMD Event
*  File Name           : emd_event.c
*  Author              : Johnson & D.G. Patel
*  Creation Date       : 17.07.2013
*
*  Description         : This file defines functions related to EMD event DB
*                        related functionalities
*
******************************************************************************/
/*lint -e10 -e19 -e607 -e309 -e641*/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"
#include "dbm_svm.h"
#include "apirtc.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "locator.h"
#include "service_common.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "dbengine_api.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "crcommon.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "dbconfig.h"
#include "rtc.h"

/* Intramodule includes */
#include "db_client_api.h"
#include "event_db.h"
#include "event_log.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_event.h"
#include "db_init.h"
#include "db_master.h"
#include "db_client_internal.h"
#include "event_cfg.h"
#include "dpa_native.h"
#include "event_internal.h"
#include "crc_db.h"
#include "apirtc.h"
#include "pkn_query.h"
#include "gridquery.h"
#include "dbo_search_handler.h"

/*lint +e10 +e19 -e607 -e309 */

#define ONE_HOUR_IN_MINS                (60)
#define MIN_FILE_SIZE                   (2048)
#define MAX_SERVICE_BIND_FIELDS         (3)

/* Need to sync with dvbeim.h macro */
#define SYSTEM_MAX_NUM_DVB_EVENT_CACHE  (256)

/* Global Diag log ID */
DIAG_LOG_uiSegmentId_t g_dbe_logging_id;

extern STATUS CDB_CCI_Config(
                    USHORT              no_of_hours_to_store,
                    CDB_SCHEMA_TYPE     schema_type,
                    CDB_SCHEMA_FIELDS   schema_fields,
                    USHORT              max_search_results);
extern USHORT CDB_PG_GetDBDay(
                    UBYTE                       event_day,
                    USHORT                      subtable_start_date,
                    CDB_EVENT_TABLE_DATA *      data,
                    USHORT *                    db_id);
extern SQLITE_API int sqlite3_close_v2(sqlite3 *db);

static STATUS DBE_CDB_Init(CDB_CONFIG * cdb_conf);
static STATUS DBE_CDB_Term(void);
static STATUS DBE_CDB_StoreEvent(
                    USHORT                  subtable_start_date,
                    UBYTE                   storage_bit,
                    UBYTE                   event_day,
                    CDB_EVENT_TABLE_DATA *  data);
static STATUS DBE_CDB_DeleteData(
                    SERVICE_REF *service_ref,
                    UBYTE       storage_bit,
                    UBYTE       start_day,
                    UBYTE       end_day);
static STATUS DBE_CDB_GetDBSize(
                    USHORT      db_index,
                    unsigned int*     db_size);
static void   DBE_CDB_DoVacuum(USHORT num_of_serv);
static STATUS DBE_CDB_SelectEvent_Stub(CDB_PG_EVENT_SEARCH *event_search);
static STATUS DBE_CDB_SelectEventById_Stub(CDB_PG_EVENT_ID_SEARCH* event_desc);
static void DBE_CDB_GetMemoryStatus(
                    ULONG *     free_mem,
                    ULONG *     overhead_memory,
                    UBYTE       max_num_days);
static STATUS closeEventDBs(BOOLEAN delete_db_file, BOOLEAN is_locked, BOOLEAN is_notified);
static STATUS prepareAllEventStatements(void);
/*
This function is execute when we get stmt_index value as
DBE_STMT_INDEX_INSERT    : IP/ BC event Insertion
DBE_STMT_INDEX_UPDATE_IP : IP event updation
for IP insertion and updation and BC insertion we have same fields to insert but
for BC update statement changes.
*/
static STATUS bindStoreEventValues(
                    USHORT                  db_index,
                    UBYTE                   storage_bit,
                    CDB_EVENT_TABLE_DATA *  data,
                    DBE_STMT_INDEX          stmt_index);
/*
This function is execute when we get stmt_index value as
DBE_STMT_INDEX_UPDATE_BROADCAST    : BC updation
for IP insertion and updation and BC insertion we have same fields to insert but
for BC update statement changes.
*/
static STATUS bindStoreupdateBCEventValues(
                    USHORT                  db_index,
                    UBYTE                   storage_bit,
                    CDB_EVENT_TABLE_DATA *  data,
                    DBE_STMT_INDEX          stmt_index);
static STATUS deleteDayCrossOverEvents(
                    SERVICE_REF *   service_reference,
                    UBYTE           sub_table_number,
                    UBYTE           section_number);
static STATUS deleteEvents(USHORT db_index, DBE_STMT_INDEX stmt_index,
                sqlite_int64 param_a, sqlite_int64 param_b);

static STATUS DBE_CDB_DeleteSectionEvents(
                    SERVICE_REF *   service_ref,
                    UBYTE           sub_table_number,
                    UBYTE           section_number,
                    ULONG           start_time,
                    ULONG           end_time);

static STATUS DBE_CDB_RenameAllDBs(void);

static STATUS DBE_CDB_DeleteAllEventDBs(void);

static STATUS DBE_CDB_UpdateCRC_Section_Number(void);

static STATUS DBE_CDB_DropSynopsis(USHORT num_of_serv, USHORT day_index);

static STATUS DBE_CDB_DropDB(USHORT day_index);

static SYSTEM_STATUS finalizePrepareStatements(USHORT day_index);

static STATUS notifyPrepareAndBeginTransaction(void);

static STATUS PrepareAndBeginTransaction(void);

static STATUS doVacuumPerDay(USHORT day_index);

static STATUS commitTransctionAndNotifyClients(void);

static STATUS closeEventDbPerDay(BOOLEAN delete_db_file, USHORT day_index);

static void bindServiceValues(
                        GLOBAL_SEARCH_FILTER    *gs_filter,
                        sqlite3_stmt            *stmt,
                        BOOLEAN                 bind_only_od_services,
                        USHORT                  *bind_index);

static STATUS beginTransaction(void);
static STATUS commitTransaction(void);

/* CDB class with all function pointers */
static CDB_SCHEMA_CLASS f_dbe_cdb_methods =
{
    DBE_CDB_Init,
    DBE_CDB_Term,
    DBE_CDB_StoreEvent,
    CDB_PG_GetDBDay,
    DBE_CDB_DeleteData,
    DBE_CDB_GetDBSize,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    DBE_CDB_DoVacuum,
    DBE_CDB_DropSynopsis,
    DBE_CDB_DropDB,
#ifdef EITSC_FLASH_STORAGE
    NULL,
    NULL,
#endif
#ifdef STORE_EITSC_ONLY_IN_CDB
    DBE_CDB_SelectEvent_Stub,
    DBE_CDB_SelectEventById_Stub,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
#if defined(OPPV_IDENTIFIER)
    NULL,
#endif
#ifdef SERIES_LINK
    NULL,
    NULL,
    NULL,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    NULL,
#endif
    DBE_CDB_GetMemoryStatus,
#endif
#ifdef ENHANCED_DB_CRID_SEARCH
   NULL,
   NULL,
#ifdef XPUSH_USED
   NULL,
#endif /*END #ifdef XPUSH_USED*/
#endif
    DBE_CDB_DeleteSectionEvents,
    DBE_CDB_RenameAllDBs,
    DBE_CDB_DeleteAllEventDBs,
    DBE_CDB_UpdateCRC_Section_Number
};


ULONG f_eit_start_day = 0;
/*
 * CDB configuration provided by Core
 * NOTE: This is declared in progrid_common.c in Core
 *  DO NOT RENAME OR REMOVE EXTERN for this variable
 */
extern CDB_CONFIG   f_cdb_pg_config;

/* SQLite static variables */
static sqlite3 *        f_dbe_db_handles[CDB_EI_MAX_NUMBER_OF_DAYS];
static sqlite3_stmt *   f_dbe_prepared_stmts[CDB_EI_MAX_NUMBER_OF_DAYS][DBE_STMT_INDEX_MAX];


/*******************************************************************************
 *
 *  Function Name : DBE_Init
 *  Description   : Initialize EMD event config
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS DBE_Init(void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    USHORT                  max_search_results = 0;
    STATUS                  status = ERROR;

    DBE_DECLARE_FUNCTION("DBE_Init");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        DBE_LOG_FATAL(("DIAG_LOG_Init() failed with 0x%08X\n", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DBE_COMP_NAME,
                                            (uint32_t)strlen((const char*)DBE_COMP_NAME),
                                            NULL,
                                            &g_dbe_logging_id))))
    {
        DBE_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
            DBE_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        /* Read EMD event config values and set into global cfg struct */
        if (!SYSTEM_STATUS_IS_OK((return_status = DBE_CFG_InitConfigValues())))
        {
            DBE_LOG_FATAL(("DBE_CFG_InitConfigValues() failed with 0x%08X", return_status));

            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(return_status = DBE_InitAccess()))
            {
                DBE_LOG_FATAL(("DBE_InitAccess(void) failed with 0x%08X", return_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (OK != CDB_CCI_Config(g_dbe_configurations.eit_sch_depth,
                               (CDB_SCHEMA_TYPE)g_dbe_configurations.schema_version,
                               (CDB_SCHEMA_FIELDS)0xFFFF, /* Request All Fields */
                               max_search_results))
            {
                DBE_LOG_FATAL(("CDB_CCI_Config(eit_sch_depth: %d) failed with 0x%08X",
                    g_dbe_configurations.eit_sch_depth, status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (OK != (status = DB_Master_Init()))
            {
                DBE_LOG_FATAL(("DB_Master_Init() failed with 0x%08X", status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (OK != (status = DBE_CRC_Init()))
            {
                DBE_LOG_FATAL(("DBE_CRC_Init() failed with 0x%08X", status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                DBE_LOG_INFO1(("CDB_CCI_Config(eit_sch_depth: %d)",
                    g_dbe_configurations.eit_sch_depth));

                return_status = DP_API_STATUS_OK;
            }
        }
    }

    DBE_LOG_FN_EXIT(return_status);
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_Init
 *  Description   : starts up the program grid database
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_Init(CDB_CONFIG * cdb_conf)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    STATUS          status = ERROR;

    DBE_DECLARE_FUNCTION("DBE_CDB_Init");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("CDB configs => days_of_ei_to_store: %d max_memory: %d [0x%08X]",
                    cdb_conf->days_of_ei_to_store,
                    cdb_conf->max_memory,
                    cdb_conf->max_memory));

    /* Copy CDB configs */
    f_cdb_pg_config = *cdb_conf;

    if (!SYSTEM_STATUS_IS_OK(return_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
            return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != (status = DBE_OpenEventDBs(TRUE,TRUE,TRUE,TRUE,(f_cdb_pg_config.days_of_ei_to_store))))
    {
        DBE_LOG_FATAL(("DBE_OpenEventDBs() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = DBC_NotifyClient(
                                                    DP_API_INVALID_HANDLE,
                                                    EVENT_DBE_DB_OPENED, NULL))))
    {
        DBE_LOG_ERROR(("DBC_NotifyClient() failed with 0x%08X", status));

        status = ERROR;
    }
    else if (OK != (status = prepareAllEventStatements()))
    {
        DBE_LOG_FATAL(("prepareAllEventStatements() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        /* Init GRID query to create/prepare GRID db table */
        GRIDQUERY_InitGridPrepareStatements();

        return_status = DP_API_STATUS_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_WARN(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed"));
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_Term
 *  Description   : shut down the pg db
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_Term(void)
{
    STATUS          status = ERROR;

    DBE_DECLARE_FUNCTION("DBE_CDB_Term");
    DBE_LOG_FN_ENTRY();

    status = closeEventDBs(TRUE, FALSE, FALSE);
    memset((void *)&f_cdb_pg_config, 0, sizeof(CDB_CONFIG));

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_StoreEvent
 *  Description   : To store the event into program grid db on the given day
 *
 *  Parameters    : event_day       day the event belongs to
 *                  data            event data to store
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_StoreEvent(
                    USHORT                  subtable_start_date,
                    UBYTE                   storage_bit,
                    UBYTE                   event_day,
                    CDB_EVENT_TABLE_DATA *  data)
{
    STATUS          status = ERROR;
    int             sqlite_status = SQLITE_ERROR;
    USHORT          db_index;
    USHORT          db_id = 0;
    UBYTE           day_cross_db_count = 0;
    USHORT          loop_index = 0;
    static USHORT   total_event_count = 0;
    NDS_TIME        nds_time_now;
    USHORT          time_elapsed_till_current_time = 0;
    USHORT          time_elapsed_till_event_start = 0;
    USHORT          eit_reference_day;
    DBE_STMT_INDEX	stmt_index = DBE_STMT_INDEX_UPDATE_BROADCAST;

    DBE_DECLARE_FUNCTION("DBE_CDB_StoreEvent");
    DBE_LOG_FN_ENTRY();

   if(0== data->start_day)
   {
       DBE_LOG_ERROR(("EVENT START DAY IS ZERO..."));
       return OK;
   }

    GetUtcNdsCurrentTime(&nds_time_now);

/* ULive02330430: For events which were spanning across two segments, DistillSection was ignoring such events if the box boot up
       lies in a time within that cross over segment event duration.
       Ex: Take a event from 2'o clock to 4'o clock. This is a cross segment event(Each Segment consists of 3 hrs data).
       If the box is boot up after 3'o clock, DistilSection used to ignore the previous segments and miss out to store this event into DB. Hence we
       would store the events after 4'o clock into the DB. To avoid missing such events, below logic is undertaken.

    1) Calculate the Time(in mins) elapsed till now since some reference day
    2) Calculate the Time(in mins) elapsed till the Event Start Time from the same reference day.
    3) Reference day is taken to be 5 days earlier to the box boot up day. 5 days is chosen just as a precautionary of not making
            the parameter negative when subtracted.Further 1 event wont last for 5 days practically */

    eit_reference_day = f_eit_start_day -MAX_REFERENCE_DAY_VALUE;
    time_elapsed_till_current_time = ((nds_time_now.mjd - eit_reference_day) * 1440) + (nds_time_now.mutc / 60);
    time_elapsed_till_event_start = ((data->start_day - eit_reference_day) * 1440) + (data->start_time / 60);

    /* Begin/Open the transaction for events */
    if (g_dbe_configurations.max_cache_event_to_commit > 0)
    {
        if (total_event_count == 0) /* Start the fresh transaction */
        {
            DBE_CRC_Begin_Transaction();
            beginTransaction();
        }
        total_event_count ++;
    }

    /* Compute db index & db ID */
    db_index = CDB_PG_GetDBDay(event_day, subtable_start_date, data, &db_id);

    day_cross_db_count = db_index - event_day;

    for(loop_index = 0; loop_index <= day_cross_db_count;loop_index++, db_index--)
    {
        if (NULL == f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_INSERT])
        {
            DBE_LOG_ERROR(("Stmt index 'DBE_STMT_INDEX_INSERT' is not prepared db_index: %d",
                db_index));

            status = ERROR;
        }

      /*  Check if the event broadcasting time lies within an hour buffer from the current time/more than the current time.
          One hour buffer is chosen so as to show the events 1 hour prior to the current event in  the guide*/
        if ((time_elapsed_till_current_time - ONE_HOUR_IN_MINS) < (time_elapsed_till_event_start + data->duration))
        {
            if (OK != (status = bindStoreEventValues(
                                        db_index,
                                        storage_bit,
                                        data,
                                        DBE_STMT_INDEX_INSERT)))
            {
                DBE_LOG_ERROR(("bindStoreEventValues(DBE_STMT_INDEX_INSERT) failed with 0x%08X",
                    status));

                status = ERROR;
            }
            else
            {
                if (SQLITE_DONE != (sqlite_status =
                        sqlite3_step(f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_INSERT])))
                {
                    if (SQLITE_ROW != sqlite_status)
                    {
                        DBE_LOG_INFO1(("sqlite3_step(DBE_STMT_INDEX_INSERT, db_index: %d) " \
                        "returned 0x%08X [%s], Trying to update event information",
                        db_index, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));
                     }
                    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_INSERT])))
                    {
                        DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
                            " !!! Ignoring Error [0x%08X] !!! ",
                            db_index, DBE_STMT_INDEX_INSERT, sqlite_status,
                            sqlite3_errmsg(f_dbe_db_handles[db_index]), sqlite_status));

                        status = ERROR;
                    }

                    if (data->source == SOURCE_IP)
                    {
                        stmt_index = DBE_STMT_INDEX_UPDATE_IP;
                        if (OK != (status = bindStoreEventValues( db_index,
                                                    storage_bit,
                                                    data,
                                                    stmt_index)))
                        {
                            DBE_LOG_ERROR(("bindStoreEventValues(stmt_index: %d) " \
                                "failed with 0x%08X", stmt_index, status));
                            status = ERROR;
                        }
                    }
                    else
                    {
                        stmt_index = DBE_STMT_INDEX_UPDATE_BROADCAST;
                        if (OK != (status = bindStoreupdateBCEventValues( db_index,
                                                storage_bit,
                                                data,
                                                stmt_index)))
                    {
                            DBE_LOG_ERROR(("bindStoreupdateBCEventValues(stmt_index: %d) " \
                                "failed with 0x%08X", stmt_index, status));
                        status = ERROR;
                    }
                    }

                    if ((status == OK) && (SQLITE_DONE != (sqlite_status =
                        sqlite3_step(f_dbe_prepared_stmts[db_index][stmt_index]))))
                    {
                        DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d, db_index: %d) " \
                            "returned 0x%08X [%s], Trying to update event information",
                            stmt_index, db_index, sqlite_status,
                            sqlite3_errmsg(f_dbe_db_handles[db_index])));

                        status = ERROR;
                    }
                    else
                    {
                        status = OK;
                    }

                    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_dbe_prepared_stmts[db_index][stmt_index])))
                    {
                        DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
                            " !!! Ignoring Error [0x%08X] !!! ",
                            db_index, stmt_index, sqlite_status,
                            sqlite3_errmsg(f_dbe_db_handles[db_index]), sqlite_status));

                        status = ERROR;
                    }

                }
                else
                {
                    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_INSERT])))
                    {
                        DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
                            " !!! Ignoring Error [0x%08X] !!! ",
                            db_index, DBE_STMT_INDEX_INSERT, sqlite_status,
                            sqlite3_errmsg(f_dbe_db_handles[db_index]), sqlite_status));

                        status = ERROR;
                    }

                    status = OK;
                }
            }
        }
    }

    /* for pcLint warning */
    sqlite_status = sqlite_status;

    /* Update the events present transaction to the db */
    if (g_dbe_configurations.max_cache_event_to_commit > 0)
    {
        if (total_event_count >= g_dbe_configurations.max_cache_event_to_commit)
        {
            DBE_CRC_Commit_Transaction();
            commitTransaction();

            total_event_count = 0;
        }
    }

/* If we return the status as ERROR, distill section will return from the parser.
    Assume if segment has both past and future events, then we will not store the future
    events since we are returning as ERROR to distill section. So, always return OK*/
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : deleteEvents
 *  Description   : Remove the events of the service.
 *  Parameters    : db_index    Index of the db for the events to be deleted.
 *                  stmt_index  Index of the prepared statement.
 *                  param_a     Minimum row id.
 *                  param_b     Maximum row id.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS deleteEvents(USHORT db_index, DBE_STMT_INDEX stmt_index,
                sqlite_int64 param_a, sqlite_int64 param_b)
{
    STATUS       status = OK;
    int32_t      sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_stmt = f_dbe_prepared_stmts[db_index][stmt_index];

    DBE_DECLARE_FUNCTION("deleteEvents");
    DBE_LOG_FN_ENTRY();

    if (NULL == sql_stmt)
    {
        DBE_LOG_ERROR(("Stmt index '%d' is not prepared", stmt_index));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBE_LOG_ERROR(("sqlite3_clear_bindings(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]",
              db_index, stmt_index, sqlite_status,
              sqlite3_errmsg(f_dbe_db_handles[db_index])));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                  sql_stmt, 1,  param_a)))
    {
        DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, param_a: %llu) failed with 0x%08X [%s]",
              db_index, stmt_index, param_a, sqlite_status,
              sqlite3_errmsg(f_dbe_db_handles[db_index])));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                  sql_stmt, 2, param_b)))
    {
        DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, param_b: %llu) failed with 0x%08X [%s]",
              db_index, stmt_index, param_b, sqlite_status,
              sqlite3_errmsg(f_dbe_db_handles[db_index])));

        status = ERROR;
    }
    else if (SQLITE_DONE != (sqlite_status = sqlite3_step(sql_stmt)))
    {
        DBE_LOG_ERROR(("sqlite3_step(stmt_index, db_index: %d) " \
              "returned 0x%08X [%s], ",
              db_index, sqlite_status,
              sqlite3_errmsg(f_dbe_db_handles[db_index])));
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(sql_stmt)))
    {
        DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
              " !!! Ignoring Error [0x%08X] !!! ",
              db_index, stmt_index, sqlite_status,
              sqlite3_errmsg(f_dbe_db_handles[db_index]), sqlite_status));

        status = ERROR;
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_DeleteData
 *  Description   : Remove the service from table, Discard is common for all schema's.
 *                  In future if schema changes, corresponding functions has to be written
 *  Parameters    : service_ref Service reference of the service.
 *                  start_day  Start day of the subtable, say day 0 for subtable
 *                             0-3 or day 4 for subtable 4-7.
 *                  end_day    End day of the subtable, say day 3 for subtable
 *                             0-3 or day 7 for subtable 4-7.
 *                  start_date Start date of the first event for the subtable.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_DeleteData(
                    SERVICE_REF *service_ref,
                    UBYTE       storage_bit,
                    UBYTE       start_day,
                    UBYTE       end_day)
{
    STATUS          status = ERROR;
    sqlite_int64    service_triplet = 0;
    sqlite_int64    param_a = 0;
    sqlite_int64    param_b = 0;
    USHORT          db_index = 0;
    USHORT          start_db_index = 0;
    USHORT          end_db_index = 0;

    if (CDB_INVALID_BYTE == storage_bit)
    {
        /*
         * Discard the events of the particualr service in the day range 0-7,
         * having the start day in the range of 0-3 days.
         */

        /* TODO: Make this function generic; As of now, only 7 days handled */
        if (CDB_DAY0 == start_day)
        {
            start_db_index = CDB_DAY0;
        }
        else
        {
            start_db_index = CDB_DAY4;
        }

        /* Compute start and end index */
        end_db_index = start_db_index + CDB_DAY4;

        service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_ref->original_network_id,
                                    service_ref->transport_stream_id,
                                    service_ref->service_id);

        /* All events of the given service */
        param_a = service_triplet << 16;
        param_b = param_a | 0xFFFF;

        /* Acquire write access */
        if (DP_API_STATUS_OK == DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE))
        {
            /* Reset the status */
            status = OK;
            for (db_index = start_db_index; db_index < end_db_index; db_index++)
            {
                status = deleteEvents(db_index,
                        DBE_STMT_INDEX_DELETE_SERVICE_EVENTS, param_a, param_b);
            }
            /* Cleanup release access */
            DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE);
        }
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_GetDBSize
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS DBE_CDB_GetDBSize(
                    USHORT      db_index,
                    unsigned int*     db_size)
{
    char            db_file_name[64] = {0};
    struct stat     stat_buffer;

    sprintf ((char*)db_file_name, "%s%s%d%s",
                        DP_DB_FOLDER_PATH,
                        DP_EVENT_DB_PREFIX_NAME,
                        db_index,
                        DP_DB_EXTENSION);

    stat_buffer.st_size = 0;    /* reset everytime */
    stat(db_file_name, &stat_buffer);

    /*lint -e40 */
    *db_size = stat_buffer.st_size;
    /*lint +e40 */

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : finalizePrepareStatements
 *  Description   : Finalises prepare statements forday index
 *
 *  Parameters    : day_index
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static SYSTEM_STATUS finalizePrepareStatements(USHORT day_index)
{

    USHORT          stmt_index = 0;
    SYSTEM_STATUS   status = OK;
    int             sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("finalizePrepareStatements");
    DBE_LOG_FN_ENTRY();

    for(stmt_index = 0; stmt_index < DBE_STMT_INDEX_MAX; stmt_index++)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_dbe_prepared_stmts[day_index][stmt_index])))
        {
            DBE_LOG_ERROR(("sqlite3_finalize(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]",
                day_index, stmt_index, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[day_index])));
            status = ERROR;
            break;
        }
        else
        {
            f_dbe_prepared_stmts[day_index][stmt_index] = NULL;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : commitTransctionAndNotifyClients
 *  Description   : commits transaction and notifies clients to close dbs
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS commitTransctionAndNotifyClients(void)
{

    SYSTEM_STATUS   status = OK;

    DBE_DECLARE_FUNCTION("commitTransctionAndNotifyClients");
    DBE_LOG_FN_ENTRY();

    if (OK != (status = DBE_CRC_Commit_Transaction()))
    {
        DBE_LOG_ERROR(("DBE_CRC_Commit_Transaction() failed with 0x%08X", status));
    }
    else if (OK != (status = commitTransaction()))
    {
        DBE_LOG_ERROR(("commitTransaction() failed with 0x%08X", status));
    }

    if (!SYSTEM_STATUS_IS_OK(DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBE_DB_CLOSED, NULL)))
    {
        DBE_LOG_ERROR(("DBC_NotifyClient() failed with 0x%08X", status));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : doVacuumPerDay
 *  Description   : Performs vacuum on event db of specified day_index
 *
 *  Parameters    : day_index
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS doVacuumPerDay(USHORT day_index)
{
    STATUS          status = OK;
    int             sqlite_status = SQLITE_ERROR;
    char            *err_msg = NULL;

    DBE_DECLARE_FUNCTION("doVacuumPerDay");
    DBE_LOG_FN_ENTRY();

    if(ERROR != status)
    {
            status = finalizePrepareStatements(day_index);

            sqlite_status = sqlite3_exec((sqlite3 *)f_dbe_db_handles[day_index],
                                            "VACUUM;",
                                            NULL,
                                            NULL,
                                            NULL);
            if(SQLITE_OK != sqlite_status)
            {
                err_msg = (char *)sqlite3_errmsg((sqlite3 *)f_dbe_db_handles[day_index]);
                DBE_LOG_ERROR(("sqlite3_exec failed for VACCUM, sqlite_status = %d, "
                                    "err_msg = %s", sqlite_status, err_msg));
                status = ERROR;
            }
        }

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_DoVacuum
 *  Description   : Does vacuuming to free unused(fragmented) memories of DBs
 *
 *  Parameters    : num_of_serv    total no of eit services
 *
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void DBE_CDB_DoVacuum(USHORT num_of_serv)
{
    SYSTEM_STATUS   status = OK, access_status = OK;
    USHORT          db_index = 0;

    DBE_DECLARE_FUNCTION("DBE_CDB_DoVacuum");
    DBE_LOG_FN_ENTRY();

    num_of_serv = num_of_serv;

    if (!SYSTEM_STATUS_IS_OK(access_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_ERROR(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                        status));
        status = ERROR;
    }
    else
    {
        commitTransctionAndNotifyClients();

        for (db_index = 0; db_index < f_cdb_pg_config.days_of_ei_to_store; db_index++)
        {
            status = doVacuumPerDay(db_index);
        }

        if (!SYSTEM_STATUS_IS_OK(access_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
        {
            DBE_LOG_ERROR(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                    status));
            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return;
}

/*******************************************************************************
 *
 *  Function Name : notifyPrepareAndBeginTransaction
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS notifyPrepareAndBeginTransaction(void)
{

    STATUS status = OK;

    DBE_DECLARE_FUNCTION("notifyPrepareAndBeginTransaction");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((status = DBC_NotifyClient(
                                            DP_API_INVALID_HANDLE,
                                            EVENT_DBE_DB_OPENED, NULL))))
    {
        DBE_LOG_ERROR(("DBC_NotifyClient() failed with 0x%08X", status));
        status = ERROR;
    }
    else if (OK != (status = PrepareAndBeginTransaction()))
    {
        DBE_LOG_FATAL(("PrepareAndBeginTransaction() failed with 0x%08X", status));
        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}


static STATUS PrepareAndBeginTransaction(void)
{
    STATUS status = OK;

    DBE_DECLARE_FUNCTION("PrepareAndBeginTransaction");
    DBE_LOG_FN_ENTRY();
    if (OK != (status = prepareAllEventStatements()))
    {
        DBE_LOG_FATAL(("prepareAllEventStatements() failed with 0x%08X", status));
        status = ERROR;
    }
    else if (OK != (status = DBE_CRC_Begin_Transaction()))
    {
        DBE_LOG_ERROR(("DBE_CRC_Begin_Transaction() failed with 0x%08X", status));
        status = ERROR;
    }
    else if (OK != (status = beginTransaction()))
    {
        DBE_LOG_ERROR(("beginTransaction() failed with 0x%08X", status));
        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return status;

}

#ifdef STORE_EITSC_ONLY_IN_CDB
static STATUS DBE_CDB_SelectEvent_Stub(CDB_PG_EVENT_SEARCH *event_search)
{
    event_search->num_events = 0;

    return NOT_OK;
}

static STATUS DBE_CDB_SelectEventById_Stub(CDB_PG_EVENT_ID_SEARCH* event_desc)
{
    return NOT_OK;
}
#endif

/* TODO: Remove below interface instead read from config directly */
uint32_t DBE_GetNumberOfDaysOfEI(void)
{
    return (f_cdb_pg_config.days_of_ei_to_store);
}

#ifdef STORE_EITSC_ONLY_IN_CDB
/*******************************************************************************
 *
 *  Function Name : DBE_CDB_GetMemoryStatus
 *  Description   : To get the free and overhead memory of all EIT DBs
 *
 *  Parameters    : free_mem            returns the free mem of all DBs
 *                  overhead_memory     returns the overhead mem of all DBs
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void DBE_CDB_GetMemoryStatus(
                    ULONG *     free_mem,
                    ULONG *     overhead_memory,
                    UBYTE       max_num_days)
{
    UBYTE           count = 0;
    char            db_file_name[64]= {0};
    struct stat     stat_buffer;
    ULONG           used_mem = 0;

    for (count = 0; count <= max_num_days; count++)
    {
        sprintf ((char*)db_file_name, "%s%s%d%s",
            DP_DB_FOLDER_PATH, DP_EVENT_DB_PREFIX_NAME, count, DP_DB_EXTENSION);

        stat_buffer.st_size = 0;    /* reset everytime */
        stat(db_file_name, &stat_buffer);
        used_mem += stat_buffer.st_size;
    }

    /* Total memory configured is taken from DBE configuration: 'TOTAL_ALLOWED_DB_SIZE' */
    *free_mem = (g_dbe_configurations.total_db_space - used_mem);

    /*
     * An empty file in unix has 2KB of size, marked as MIN_FILE_SIZE.
     * To do vacuum/ to drop synopsis one more file is created.
     * 2 extra are added for safety.
     */
    *overhead_memory = ( ( max_num_days + 1 + 2 ) * MIN_FILE_SIZE );
}
#endif
/*******************************************************************************
 *  Function Name : EMDE_GetSchemaMethods
 *  Description       : Callback function to fill CDB Search Result
 *                      CDB_SEARCH_RESULT for Program grid schema
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void DBE_GetSchemaMethods(CDB_SCHEMA_CLASS ** methods)
{
    /* program grid methods to use */
    *methods = &f_dbe_cdb_methods;
}

/*******************************************************************************
 *
 *  Function Name : DBE_OpenEventDBs
 *  Description   : Opens the databases
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
STATUS DBE_OpenEventDBs(BOOLEAN create_flag,BOOLEAN is_locked,BOOLEAN is_notified,BOOLEAN is_DB_drop, ULONG end_day_index)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       access_status = DP_API_STATUS_OK;
    int                 sqlite_status = SQLITE_ERROR;
    USHORT              db_index = 0;
    char                temp_buffer[EVENT_DB_QUERY_LENGTH] = {0};

    DBE_DECLARE_FUNCTION("DBE_OpenEventDBs");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("create_flag: %d, days_of_ei_to_store: %d Day end index = %u",
        create_flag, f_cdb_pg_config.days_of_ei_to_store,end_day_index));

    if(FALSE == is_locked)
    {
        access_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);
    }

    if (DP_API_STATUS_OK == access_status)
    {
        status = OK;
        if(TRUE == is_DB_drop)
        {
            for (db_index = 0U; db_index < end_day_index; db_index++)
            {
                /* Reset error status, upon any error break the loop */
                status = OK;

                /* Prepare the database file name */
                sprintf (temp_buffer, "%s%s%d%s",
                                            DP_DB_FOLDER_PATH,
                                            DP_EVENT_DB_PREFIX_NAME,
                                            db_index,
                                            DP_DB_EXTENSION);

                DBE_LOG_INFO1(("db_file_name [%s] create_flag: %d", temp_buffer, create_flag));

                if (OK != (status = DBE_OpenDBAndSetPragma(
                                        temp_buffer,
                                        &f_dbe_db_handles[db_index],
                                        (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                        g_dbe_configurations.db_page_cache_size)))
                {
                    DBE_LOG_FATAL(("DBE_OpenDBAndSetPragma(db_index: %d, db_file_name: [%s]) failed with 0x%08X",
                        db_index, temp_buffer, status));

                    break;
                }
                else if (TRUE == create_flag)
                {
                    sprintf(temp_buffer, DBE_SQL_STMT_CREATE_TABLE, DP_EVENT_TABLE_PREFIX_NAME, db_index);

                        DBE_LOG_INFO1(("Creating table [%s] for db_index: %d", temp_buffer, db_index));

                    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                            f_dbe_db_handles[db_index],
                                                            temp_buffer,
                                                            NULL, NULL, NULL)))
                    {
                        DBE_LOG_ERROR(("sqlite3_exec(db_index: %d, query: [%s]) failed with 0x%08X [%s]",
                            db_index, temp_buffer, sqlite_status,
                            sqlite3_errmsg(f_dbe_db_handles[db_index])));

                        status = ERROR;
                        break;
                    }
                }
            }
        }

        if(FALSE == is_locked)
        {
            access_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);
        }

        if((OK == status) && (FALSE == is_notified))
        {
            status = notifyPrepareAndBeginTransaction();
        }
    }


    if(DP_API_STATUS_OK == access_status)
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

static STATUS closeEventDbPerDay(BOOLEAN delete_db_file, USHORT day_index)
{

    STATUS  status = OK;
    int     sqlite_status = SQLITE_ERROR;
    char    db_file_name[64]={0};

    DBE_DECLARE_FUNCTION("closeEventDbPerDay");
    DBE_LOG_FN_ENTRY();

    /*
     * finalizePrepareStatements() should be called before calling this function
     */
    if (SQLITE_OK != (sqlite_status = sqlite3_close_v2(f_dbe_db_handles[day_index])))
    {
        DBE_LOG_ERROR(("sqlite3_close(db_index: %d) failed with 0x%08X [%s]",
            day_index, sqlite_status,
            sqlite3_errmsg(f_dbe_db_handles[day_index])));

        status = ERROR;
    }
    else
    {
        f_dbe_db_handles[day_index] = NULL;

        if (TRUE == delete_db_file)
        {
            sprintf ((char*)db_file_name, "%s%s%d%s",
                        DP_DB_FOLDER_PATH,
                        DP_EVENT_DB_PREFIX_NAME,
                        day_index,
                        DP_DB_EXTENSION);

            remove(db_file_name);
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : closeEventDBs
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS closeEventDBs(BOOLEAN delete_db_file, BOOLEAN is_locked, BOOLEAN is_notified)
{
    STATUS              status = ERROR;
    USHORT              db_index = 0;
    SYSTEM_STATUS       access_status = DP_API_STATUS_OK;

    DBE_DECLARE_FUNCTION("closeEventDBs");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("delete_db_file: %d",delete_db_file));

    if(FALSE == is_locked)
    {
        access_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);
    }

    if (DP_API_STATUS_OK == access_status)
    {

        status = OK;
        if(FALSE == is_notified)
        {
            status = commitTransctionAndNotifyClients();
        }

        if(OK == status)
        {
            for (db_index = 0; db_index < f_cdb_pg_config.days_of_ei_to_store; db_index++)
            {

                status = finalizePrepareStatements(db_index);

                if (OK != status)
                {
                    break;
                }
                else
                {
                    /*
                     * After finalizing all prepared statements for this database,
                     * close the databvase
                     */
                    status = closeEventDbPerDay(delete_db_file,db_index);
                }
            }
        }

        if(FALSE == is_locked)
        {
            access_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);
        }
    }


    if(DP_API_STATUS_OK == access_status)
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}


/*******************************************************************************
 *
 *    Function Name : DBE_CDB_DropSynopsis
 *    Description   : drop synopsis from EIT table of corresponding day index
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_DropSynopsis(USHORT num_of_serv, USHORT day_index)
{

    SYSTEM_STATUS   status = OK;
    int             sqlite_status = SQLITE_ERROR;
    char            query_buffer[255];
    char            *err_msg = NULL;

    DBE_DECLARE_FUNCTION("DBE_CDB_DropSynopsis");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("Day index = %u",day_index));

    num_of_serv = num_of_serv;

    if (!SYSTEM_STATUS_IS_OK(status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_ERROR(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                        status));
        status = ERROR;
    }
    else
    {
        commitTransctionAndNotifyClients();

        sprintf((char *)query_buffer,
                "UPDATE %s%d SET e_Synopsis=NULL" DBE_EXT_DROP,
                DP_EVENT_TABLE_PREFIX_NAME,
                day_index);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                f_dbe_db_handles[day_index],
                                                query_buffer,
                                                NULL,
                                                NULL,
                                                NULL)))
        {
            err_msg = (char *)sqlite3_errmsg((sqlite3 *)f_dbe_db_handles[day_index]);
            DBE_LOG_ERROR(("sqlite3_exec for synopsis drop failed, sqlite_status = %d, "
                                "err_msg = %s\n", sqlite_status, err_msg));
            status = ERROR;
        }

        status = doVacuumPerDay(day_index);

        if (!SYSTEM_STATUS_IS_OK(status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
        {
            DBE_LOG_ERROR(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                            status));
            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_DropDB
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : day_index       day of which db to dropped.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_DropDB(USHORT day_index)
{

    SYSTEM_STATUS   status = OK, ret_Status;

    DBE_DECLARE_FUNCTION("DBE_CDB_DropDB");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("Day index = %d \n",day_index));

    if (!SYSTEM_STATUS_IS_OK(ret_Status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_ERROR(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                        status));
        status = ERROR;
    }
    else
    {
        commitTransctionAndNotifyClients();

        finalizePrepareStatements(day_index);

        /*Finalise statements are done while vacuum so not done here*/
        status = closeEventDbPerDay(TRUE,day_index);

        if (!SYSTEM_STATUS_IS_OK(ret_Status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
        {
            DBE_LOG_ERROR(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                    status));
            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *    Function Name : prepareAllEventStatements
 *    Description   : prepares all the required query statements in advance
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS prepareAllEventStatements(void)
{
    STATUS  status = OK;
    int     sqlite_status = SQLITE_OK;
    char    query_buffer[512] = {0};
    USHORT  query_length;
    USHORT  db_index;
    USHORT  stmt_index;

    DBE_DECLARE_FUNCTION("prepareAllEventStatements");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("days_of_ei_to_store: %d", f_cdb_pg_config.days_of_ei_to_store));

    for (db_index = 0; db_index < f_cdb_pg_config.days_of_ei_to_store; db_index++)
    {
        for (stmt_index = 0; stmt_index < DBE_STMT_INDEX_MAX; stmt_index++)
        {
            switch (stmt_index)
            {
                case DBE_STMT_INDEX_INSERT:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_INSERT, DP_EVENT_TABLE_PREFIX_NAME, db_index);
                    break;

                case DBE_STMT_INDEX_UPDATE_BROADCAST:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_UPDATE_BROADCAST, db_index);
                    break;

                case DBE_STMT_INDEX_UPDATE_IP:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_UPDATE_IP, db_index);
                    break;

                case DBE_STMT_INDEX_DELETE_SERVICE_EVENTS:
                case DBE_STMT_INDEX_DELETE_SECTION_EVENTS:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_DELETE_SECTION_EVENTS, db_index);
                    break;

                case DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_SELECT_LAST_EVENT_IN_SECTION, db_index);
                    break;

                case DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT:
                    query_length = sprintf(query_buffer, DBE_SQL_STMT_DELETE_DAY_CROSSOVER_EVENT, db_index);
                    break;

                default:
                    DBE_LOG_ERROR(("Invalid stmt_index: %d", stmt_index));
                    query_length = 0;
                    break;
            }

            if (0 < query_length)
            {
                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                        f_dbe_db_handles[db_index],
                                                        query_buffer,
                                                        query_length,
                                                        &f_dbe_prepared_stmts[db_index][stmt_index],
                                                        NULL)))
                {
                    DBE_LOG_FATAL(("sqlite3_prepare_v2(db_index: %d, query: [%s]) failed with 0x%08X [%s]",
                                db_index, query_buffer, sqlite_status,
                                sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                    break;
                }
                else
                {
                    DBE_LOG_INFO1(("db_index: %d, stmt_index: %d stmt_handle: 0x%08X for [%s]",
                        db_index, stmt_index, f_dbe_prepared_stmts[db_index][stmt_index],
                        query_buffer));
                 }
            }
        }

        if (OK != status)
        {
            break;
        }
    }

    /* for pcLint warning */
    sqlite_status = sqlite_status;

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*
This function is execute when we get stmt_index value as
DBE_STMT_INDEX_UPDATE_BROADCAST    : BC updation
for IP insertion and updation and BC insertion we have same fields to insert but
for BC update statement changes.
*/
static STATUS bindStoreupdateBCEventValues(
                    USHORT                  db_index,
                    UBYTE                   storage_bit,
                    CDB_EVENT_TABLE_DATA *  data,
                    DBE_STMT_INDEX          stmt_index)
{
    STATUS              status = ERROR;
    ULONG               sqlite_status = SQLITE_OK;
    USHORT              synopsis_length = 0;
    USHORT              event_name_length = 0;
    USHORT              max_length = 0;
    UBYTE *             synopsis;
    UBYTE *             event_name;
    UBYTE               reduced_synop[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    UBYTE               reduced_event_name[32];
    UBYTE               event_genre = 0;
    UBYTE               main_genre = 0;
    UBYTE               sub_genre = 0;
    UBYTE               user_nibbles = 0;
    UBYTE               parental_rating = 0;
    UBYTE               epg_info_bits = 0;
    sqlite_int64        pk = 0;
    sqlite_int64        service_triplet = 0;
    unsigned char       day_offset_from_eit_start;
    SERVICE_REF *       service_ref;
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
    UBYTE *             extended_synp = NULL;
    USHORT              extended_info_length = 0;
    UBYTE *             reduced_extended_info = NULL;
#endif

    DBE_DECLARE_FUNCTION("bindStoreupdateBCEventValues");
    DBE_LOG_FN_ENTRY();


    if(0== data->start_day)
    {
        DBE_LOG_ERROR(("EVENT START DAY IS ZERO..."));
        return OK;
    }

    if(0U == f_eit_start_day)
    {
        DBE_LOG_ERROR(("******************* EIT Start day -- Old:%d New:%d", f_eit_start_day, data->start_day));
        if (OK != (status = DBE_SetEITStartDay(data->start_day)))
        {
            DBE_LOG_ERROR(("DBE_SetEITStartDay failed in bindStoreupdateBCEventValues"));
        }
    }

    day_offset_from_eit_start = data->start_day - f_eit_start_day;

    service_ref = data->db_service_ref;
    service_triplet= (sqlite_int64)DP_GET_SERVICE_TRIPLET(
            service_ref->original_network_id,
            service_ref->transport_stream_id,
            service_ref->service_id);

    /* converting days into seconds. so, 1440 -> 24 hours * 60 min. */
    pk = ((service_triplet << 16) | ((day_offset_from_eit_start * 1440) + (data->start_time / 60)));

    /* Chop out the bytes if unicode, so that we can reframe */
    event_name = (UBYTE*)(data->event_name);
    event_name_length = data->event_name_length;

    /* CQ 681237 */
    event_name = DVBStringCompress(
                    (UBYTE*)data->event_name,
                    reduced_event_name ,
                    &event_name_length);

    /* assigning the max length based on the input array passed */
    max_length = (event_name == (UBYTE *)data->event_name) ?
                        (CDB_MAX_EVENT_NAME_LENGTH + 1) : 32;
    DPUTIL_ConvertToDBString(event_name, &event_name_length, max_length);

    /* Chop out the bytes if unicode, so that we can reframe */
    synopsis = (UBYTE*)(data->synopsis);
    synopsis_length = data->event_synopsis_length;

    /* CQ 681237 */
    synopsis = DVBStringCompress(
                    (UBYTE*)data->synopsis,
                    reduced_synop,
                    &synopsis_length);

    /* assigning the max length based on the input array passed */
    max_length = (synopsis == (UBYTE *)data->synopsis) ?
        (CDB_MAX_EVENT_SYNOPSIS_LENGTH + 1) : CDB_MAX_EVENT_SYNOPSIS_LENGTH;
    DPUTIL_ConvertToDBString(synopsis, &synopsis_length, CDB_MAX_EVENT_SYNOPSIS_LENGTH+1);

    /* From event_genre, first MSB 4 bits are main genre(content_nibble_level_1)
     * and LSB 4 bits are sub_genre (content_nibble_level_2) */
    event_genre = ((data->event_gcre & CDB_GENRE_MASK) >> CDB_GENRE_SHIFT);
    main_genre = event_genre >> 4;
    sub_genre = event_genre & 0x0F;

    user_nibbles = (data->event_gcre & CDB_CONTENT_MASK) >> CDB_CONTENT_SHIFT;
    parental_rating = (data->event_gcre & CDB_RATING_MASK) >> CDB_RATING_SHIFT;
    epg_info_bits = (data->event_gcre & CDB_EPGINFO_MASK);

    if (NULL == f_dbe_prepared_stmts[db_index][stmt_index])
    {
        DBE_LOG_ERROR(("Stmt index '%d' is not prepared", stmt_index));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_dbe_prepared_stmts[db_index][stmt_index])))
    {
        DBE_LOG_ERROR(("sqlite3_clear_bindings(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]",
            db_index, stmt_index, sqlite_status,
            sqlite3_errmsg(f_dbe_db_handles[db_index])));

        status = ERROR;
    }
    else
    {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_ROW_ID,
                    pk)))
            {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, pk: %llu) failed with 0x%08X [%s]",
                            db_index, stmt_index, pk, sqlite_status,
                    sqlite3_errmsg(f_dbe_db_handles[db_index])));

                status = ERROR;
            }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_EVENT_ID,
                                                (int)data->event_id)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, event_id: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, data->event_id, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_EVENT_NAME,
                                                (char *)event_name,
                                                event_name_length,
                                                SQLITE_TRANSIENT)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, event_name: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, event_name, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_GENRE,
                                                main_genre)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, main_genre: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, main_genre, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_SUB_GENRE,
                                                sub_genre)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, sub_genre: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, sub_genre, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_USER_NIBBLES,
                                                user_nibbles)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, user_nibbles: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, user_nibbles, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        /*
         * NOTE! Start date of event is in ULONG in the table data structure
         * but while storing it converting to integer.
         * Even on the retrieval of any event info, start_day is
         * considered as USHORT
         * So the actual type of start_day supported is USHORT
         */
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_START_DAY,
                                                (int)data->start_day)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, start_day: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, (int)data->start_day, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_DURATION,
                                                (int)data->duration)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, duration: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, (int)data->duration, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_SYNOPSIS,
                                                (char *)synopsis,
                                                synopsis_length,
                                                SQLITE_TRANSIENT)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, synopsis: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, synopsis, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_FLAGS,
                                                (int)data->flags)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, flags: 0x%08X) failed with 0x%08X [%s]",
                db_index, stmt_index, data->flags, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_PARENTAL_RATING,
                                                (int)parental_rating)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, parental_rating: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, parental_rating, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_BC_UPDATE_BIND_EPG_INFO_BITS,
                                                (int)epg_info_bits)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, epg_info_bits: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, epg_info_bits, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else
        {
            /* Need to set status as OK */
            status = OK;

#ifdef OPPV_IDENTIFIER
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                    f_dbe_prepared_stmts[db_index][stmt_index],
                                                    DBE_BC_UPDATE_BIND_OPPV,
                                                    (char *)data->oppv_content_identifier,
                                                    5,
                                                    SQLITE_TRANSIENT)))
            {
                DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, oppv_content_identifier: [%s]) failed with 0x%08X [%s]",
                    db_index, stmt_index, data->oppv_content_identifier, sqlite_status,
                    sqlite3_errmsg(f_dbe_db_handles[db_index])));

                status = ERROR;
            }
#endif

#ifdef SERIES_LINK
            if (OK == status)
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_GROUP_TYPE,
                                                        (int)data->event_group_type)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, event_group_type: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->event_group_type, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_UPID,
                                                        (int)data->upid)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, upid: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->upid, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_UPID_EXPIRY_DATE,
                                                        (sqlite_int64)data->upid_exp_date)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, upid_exp_date: %ld) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->upid_exp_date, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_GROUP_ID,
                                                        (int)data->group_id)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, group_id: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->group_id, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_GROUP_EXPIRY_DATE,
                                                        (sqlite_int64)data->group_exp_date)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, group_exp_date: %ld) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->group_exp_date, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
            }
#endif /* SERIES_LINK */

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
            /* Chop out the bytes if unicode, so that we can reframe */
            extended_synp = (UBYTE*)(data->extended_synp);
            extended_info_length = data->extended_info_length;

            if ((OK == status) &&
                (NULL != extended_synp) &&
                (0 < extended_info_length) &&
                (NULL != (reduced_extended_info = DP_Malloc(CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH))))
            {
                extended_synp = DVBStringCompress(
                                (UBYTE*)data->extended_synp,
                                reduced_extended_info,
                                &extended_info_length);

                /* assigning the max length based on the input array passed : 2 - Unicode Null */
                DPUTIL_ConvertToDBString(extended_synp, &extended_info_length, CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH);

                if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_EXT_SYNOPSIS,
                                                        (char *)extended_synp,
                                                        extended_info_length,
                                                        SQLITE_TRANSIENT)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, synopsis: [%s]) failed with 0x%08X [%s]",
                        db_index, stmt_index, extended_synp, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }

                DP_FREE(reduced_extended_info);
            }
#endif

            if (OK == status)
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_BC_UPDATE_BIND_UPDATE_ROW_ID,
                                                        pk)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, pk: %llu) failed with 0x%08X [%s]",
                        db_index, stmt_index, pk, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
            }
        }
    }

    /* for pcLint warning */
    sqlite_status = sqlite_status;

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*
This function is execute when we get stmt_index value as
DBE_STMT_INDEX_INSERT    : IP/ BC event Insertion
DBE_STMT_INDEX_UPDATE_IP : IP event updation
for IP insertion and updation and BC insertion we have same fields to insert but
for BC update statement changes.
*/
static STATUS bindStoreEventValues(
                    USHORT                  db_index,
                    UBYTE                   storage_bit,
                    CDB_EVENT_TABLE_DATA *  data,
                    DBE_STMT_INDEX          stmt_index)
{
    STATUS              status = ERROR;
    ULONG               sqlite_status = SQLITE_OK;
    USHORT              synopsis_length = 0;
    USHORT              event_name_length = 0;
    USHORT              max_length = 0;
    UBYTE *             synopsis;
    UBYTE *             event_name;
    UBYTE               reduced_synop[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    UBYTE               reduced_event_name[32];
    UBYTE               event_genre = 0;
    UBYTE               main_genre = 0;
    UBYTE               sub_genre = 0;
    UBYTE               user_nibbles = 0;
    UBYTE               parental_rating = 0;
    UBYTE               epg_info_bits = 0;
    sqlite_int64        pk = 0;
    sqlite_int64        service_triplet = 0;
    unsigned char       day_offset_from_eit_start;
    SERVICE_REF *       service_ref;
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
    UBYTE *             extended_synp = NULL;
    USHORT              extended_info_length = 0;
    UBYTE *             reduced_extended_info = NULL;
#endif

    DBE_DECLARE_FUNCTION("bindStoreEventValues");
    DBE_LOG_FN_ENTRY();


    if(0== data->start_day)
    {
        DBE_LOG_ERROR(("EVENT START DAY IS ZERO..."));
        return OK;
    }

    if(0U == f_eit_start_day)
    {
        DBE_LOG_ERROR(("******************* EIT Start day -- Old:%d New:%d", f_eit_start_day, data->start_day));
        if (OK != (status = DBE_SetEITStartDay(data->start_day)))
        {
            DBE_LOG_ERROR(("DBE_SetEITStartDay failed in bindStoreEventValues..."));
        }

    }

    day_offset_from_eit_start = data->start_day - f_eit_start_day;

    service_ref = data->db_service_ref;
    service_triplet= (sqlite_int64)DP_GET_SERVICE_TRIPLET(
            service_ref->original_network_id,
            service_ref->transport_stream_id,
            service_ref->service_id);

    /* converting days into seconds. so, 1440 -> 24 hours * 60 min. */
    pk = ((service_triplet << 16) | ((day_offset_from_eit_start * 1440) + (data->start_time / 60)));

    /* Chop out the bytes if unicode, so that we can reframe */
    event_name = (UBYTE*)(data->event_name);
    event_name_length = data->event_name_length;

    /* CQ 681237 */
    event_name = DVBStringCompress(
                    (UBYTE*)data->event_name,
                    reduced_event_name ,
                    &event_name_length);

    /* assigning the max length based on the input array passed */
    max_length = (event_name == (UBYTE *)data->event_name) ?
                        (CDB_MAX_EVENT_NAME_LENGTH + 1) : 32;
    DPUTIL_ConvertToDBString(event_name, &event_name_length, max_length);

    /* Chop out the bytes if unicode, so that we can reframe */
    synopsis = (UBYTE*)(data->synopsis);
    synopsis_length = data->event_synopsis_length;

    /* CQ 681237 */
    synopsis = DVBStringCompress(
                    (UBYTE*)data->synopsis,
                    reduced_synop,
                    &synopsis_length);

    /* assigning the max length based on the input array passed */
    max_length = (synopsis == (UBYTE *)data->synopsis) ?
        (CDB_MAX_EVENT_SYNOPSIS_LENGTH + 1) : CDB_MAX_EVENT_SYNOPSIS_LENGTH;
    DPUTIL_ConvertToDBString(synopsis, &synopsis_length, max_length);

    /* From event_genre, first MSB 4 bits are main genre(content_nibble_level_1)
     * and LSB 4 bits are sub_genre (content_nibble_level_2) */
    event_genre = ((data->event_gcre & CDB_GENRE_MASK) >> CDB_GENRE_SHIFT);
    main_genre = event_genre >> 4;
    sub_genre = event_genre & 0x0F;

    user_nibbles = (data->event_gcre & CDB_CONTENT_MASK) >> CDB_CONTENT_SHIFT;
    parental_rating = (data->event_gcre & CDB_RATING_MASK) >> CDB_RATING_SHIFT;
    epg_info_bits = (data->event_gcre & CDB_EPGINFO_MASK);

    if (NULL == f_dbe_prepared_stmts[db_index][stmt_index])
    {
        DBE_LOG_ERROR(("Stmt index '%d' is not prepared", stmt_index));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_dbe_prepared_stmts[db_index][stmt_index])))
    {
        DBE_LOG_ERROR(("sqlite3_clear_bindings(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]",
            db_index, stmt_index, sqlite_status,
            sqlite3_errmsg(f_dbe_db_handles[db_index])));

        status = ERROR;
    }
    else
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                            f_dbe_prepared_stmts[db_index][stmt_index],
                                            DBE_INSERT_BIND_ROW_ID,
                pk)))
        {
                DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, pk: %llu) failed with 0x%08X [%s]",
                        db_index, stmt_index, pk, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_EVENT_ID,
                                                (int)data->event_id)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, event_id: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, data->event_id, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_EVENT_NAME,
                                                (char *)event_name,
                                                event_name_length,
                                                SQLITE_TRANSIENT)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, event_name: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, event_name, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_GENRE,
                                                main_genre)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, main_genre: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, main_genre, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_SUB_GENRE,
                                                sub_genre)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, sub_genre: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, sub_genre, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_USER_NIBBLES,
                                                user_nibbles)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, user_nibbles: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, user_nibbles, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        /*
         * NOTE! Start date of event is in ULONG in the table data structure
         * but while storing it converting to integer.
         * Even on the retrieval of any event info, start_day is
         * considered as USHORT
         * So the actual type of start_day supported is USHORT
         */
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_START_DAY,
                                                (int)data->start_day)))
            {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, start_day: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, (int)data->start_day, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_DURATION,
                                                (int)data->duration)))
            {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, duration: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, (int)data->duration, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_SYNOPSIS,
                                                (char *)synopsis,
                                                synopsis_length,
                                                SQLITE_TRANSIENT)))
            {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, synopsis: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, synopsis, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_FLAGS,
                                                (int)data->flags)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, flags: 0x%08X) failed with 0x%08X [%s]",
                db_index, stmt_index, data->flags, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_PARENTAL_RATING,
                                                (int)parental_rating)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, parental_rating: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, parental_rating, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_EPG_INFO_BITS,
                                                (int)epg_info_bits)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, epg_info_bits: %d) failed with 0x%08X [%s]",
                db_index, stmt_index, epg_info_bits, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

                status = ERROR;
        }
        else if ((strlen((const char*)data->content_id) != 0U) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                                        DBE_INSERT_BIND_CONTENT_ID,
                                                                        (const char *)data->content_id,
                                                                        strlen((const char*)data->content_id),
                                                                        SQLITE_TRANSIENT))))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, content_id: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, data->content_id, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if ((strlen((const char*)data->instance_id) != 0U) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                                        DBE_INSERT_BIND_INSTANCE_ID,
                                                                        (const char *)data->instance_id,
                                                                        strlen((const char*)data->instance_id),
                                                                        SQLITE_TRANSIENT))))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, instance_id: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, data->instance_id, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if ((data->media_obj != NULL) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                f_dbe_prepared_stmts[db_index][stmt_index],
                                                DBE_INSERT_BIND_MEDIA,
                                                (const char *)data->media_obj,
                                                data->media_obj_length,
                                                SQLITE_TRANSIENT))))
        {
            DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, media_obj: [%s]) failed with 0x%08X [%s]",
                db_index, stmt_index, data->media_obj, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
            }
        else
        {
            /* Need to set status as OK */
            status = OK;

#ifdef OPPV_IDENTIFIER
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                    f_dbe_prepared_stmts[db_index][stmt_index],
                                                    DBE_INSERT_BIND_OPPV,
                                                    (char *)data->oppv_content_identifier,
                                                    5,
                                                    SQLITE_TRANSIENT)))
            {
                DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, oppv_content_identifier: [%s]) failed with 0x%08X [%s]",
                    db_index, stmt_index, data->oppv_content_identifier, sqlite_status,
                    sqlite3_errmsg(f_dbe_db_handles[db_index])));

                status = ERROR;
            }
#endif

#ifdef SERIES_LINK
            if (OK == status)
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_GROUP_TYPE,
                                                        (int)data->event_group_type)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, event_group_type: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->event_group_type, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_UPID,
                                                        (int)data->upid)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, upid: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->upid, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
            }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_UPID_EXPIRY_DATE,
                                                        (sqlite_int64)data->upid_exp_date)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, upid_exp_date: %ld) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->upid_exp_date, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_GROUP_ID,
                                                        (int)data->group_id)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, group_id: %d) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->group_id, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_GROUP_EXPIRY_DATE,
                                                        (sqlite_int64)data->group_exp_date)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, group_exp_date: %ld) failed with 0x%08X [%s]",
                        db_index, stmt_index, data->group_exp_date, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
            }
#endif /* SERIES_LINK */

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
            /* Chop out the bytes if unicode, so that we can reframe */
            extended_synp = (UBYTE*)(data->extended_synp);
            extended_info_length = data->extended_info_length;

            if ((OK == status) &&
                (NULL != extended_synp) &&
                (0 < extended_info_length) &&
                (NULL != (reduced_extended_info = DP_Malloc(CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH))))

            {
                extended_synp = DVBStringCompress(
                                (UBYTE*)data->extended_synp,
                                reduced_extended_info,
                                &extended_info_length);

                /* assigning the max length based on the input array passed : 2 - Unicode Null */
                DPUTIL_ConvertToDBString(extended_synp, &extended_info_length, CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH);

                if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_EXT_SYNOPSIS,
                                                        (char *)extended_synp,
                                                        extended_info_length,
                                                        SQLITE_TRANSIENT)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_text(db_index: %d, stmt_index: %d, synopsis: [%s]) failed with 0x%08X [%s]",
                        db_index, stmt_index, extended_synp, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }

                DP_FREE(reduced_extended_info);
            }
#endif

            if ((OK == status) && (DBE_STMT_INDEX_UPDATE_IP == stmt_index))
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_dbe_prepared_stmts[db_index][stmt_index],
                                                        DBE_INSERT_BIND_UPDATE_ROW_ID,
                                                        pk)))
                {
                    DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, pk: %llu) failed with 0x%08X [%s]",
                        db_index, stmt_index, pk, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[db_index])));

                    status = ERROR;
                }
            }
        }
    }

    /* for pcLint warning */
    sqlite_status = sqlite_status;

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBE_SetEITStartDay
 *  Description   : Set the EIT start day once we got TDT/TOT
 *
 *  Parameters    : eit_start_day -> start day from box boot up
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBE_SetEITStartDay(ULONG eit_start_day)
{
    STATUS status;

    DBE_DECLARE_FUNCTION("DBE_SetEITStartDay");
    DBE_LOG_FN_ENTRY();

    if (OK != (status = DB_Master_UpdateULONG(DB_MASTER_KEY_EIT_START_DAY, eit_start_day)))
    {
        DBE_LOG_ERROR(("DB_Master_AddNewULONG('DB_MASTER_KEY_EIT_START_DAY') failed with 0x%08X",
            status));

        status = ERROR;
    }
    else
    {
        f_eit_start_day = eit_start_day;

        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBE_GetEITStartDay
 *  Description   : This function used to retrieve the eit start day
 *
 *  Parameters    : eit_start_day -> start day from box boot up
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBE_GetEITStartDay(ULONG * eit_start_day)
{
    STATUS status;

    DBE_DECLARE_FUNCTION("DBE_GetEITStartDay");
    DBE_LOG_FN_ENTRY();

    if (0 == f_eit_start_day)
    {
        if (OK != (status = DB_Master_GetAsULONG(DB_MASTER_KEY_EIT_START_DAY, &f_eit_start_day)))
        {
            DBE_LOG_ERROR(("DB_Master_GetAsULONG('DB_MASTER_KEY_EIT_START_DAY') failed with 0x%08X",
                status));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        status = OK;
    }

    *eit_start_day = f_eit_start_day;

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBE_SetEITSavedInHDD
 *  Description   : This function used to set event stored in HDD flag in master table
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
STATUS DBE_SetEITSavedInHDD(void)
{
    return DB_Master_UpdateULONG(DB_MASTER_KEY_EIT_STORED_IN_HDD, 1);
}

/*******************************************************************************
 *
 *  Function Name : DBE_GetIsEITSavedInHDD
 *  Description   : This function used to set event stored in HDD flag in master table
 *
 *  Parameters    : is_eit_saved_in_hdd will be 1 if eit saved in HDD
 *
 *                  is_eit_saved_in_hdd will be 0 if eit saved in HDD
 *
 *  Changes       : none
 *
 *  Returns       : STATUS *
 ******************************************************************************/
STATUS DBE_GetIsEITSavedInHDD(BOOLEAN * is_eit_saved_in_hdd)
{
    STATUS  status;
    ULONG   eit_saved_in_hdd = 0;

    DBE_DECLARE_FUNCTION("DBE_GetIsEITSavedInHDD");
    DBE_LOG_FN_ENTRY();

    if (OK != (status = DB_Master_GetAsULONG(DB_MASTER_KEY_EIT_STORED_IN_HDD, &eit_saved_in_hdd)))
    {
        DBE_LOG_ERROR(("DB_Master_GetAsULONG('DB_MASTER_KEY_EIT_STORED_IN_HDD') failed with 0x%08X",
            status));

        status = ERROR;
    }
    else
    {
        *is_eit_saved_in_hdd = ((eit_saved_in_hdd == 1) ? TRUE : FALSE);

        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : beginTransaction
 *  Description   : This function used to begin the transcation for event information
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
static STATUS beginTransaction(void)
{
    STATUS      status = ERROR;
    int32_t     sqlite_error = SQLITE_ERROR;
    char *      sqlite_error_message;
    uint32_t    loop_index = 0;

    DBE_DECLARE_FUNCTION("beginTransaction");
    DBE_LOG_FN_ENTRY();

    for (loop_index  = 0; loop_index  < f_cdb_pg_config.days_of_ei_to_store; loop_index ++)
    {
        if (SQLITE_OK != (sqlite_error = sqlite3_exec(
                                                f_dbe_db_handles[loop_index ],
                                                "BEGIN TRANSACTION",
                                                NULL,
                                                NULL,
                                                &sqlite_error_message)))
        {
            DBE_LOG_ERROR(("sqlite3_exec('BEGIN TRANSACTION') for %i db handle: 0x%08X " \
                "failed with 0x%08X [%s]",
                loop_index , f_dbe_db_handles[loop_index ], sqlite_error, sqlite_error_message));

            sqlite3_free(sqlite_error_message);
            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : commitTransaction
 *  Description   : This function used to commit all event information
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
static STATUS commitTransaction(void)
{
    STATUS      status = ERROR;
    int32_t     sqlite_error = SQLITE_ERROR;
    char *      sqlite_error_message;
    uint32_t    loop_index  = 0;

    DBE_DECLARE_FUNCTION("commitTransaction");
    DBE_LOG_FN_ENTRY();

    for (loop_index  = 0; loop_index  < f_cdb_pg_config.days_of_ei_to_store; loop_index ++)
    {
        if (SQLITE_OK != (sqlite_error = sqlite3_exec(
                                                f_dbe_db_handles[loop_index ],
                                                "COMMIT TRANSACTION",
                                                NULL,
                                                NULL,
                                                &sqlite_error_message)))
        {
            DBE_LOG_ERROR(("sqlite3_exec('COMMIT TRANSACTION') for %i db handle: 0x%08X " \
                "failed with 0x%08X [%s]",
                loop_index , f_dbe_db_handles[loop_index ], sqlite_error, sqlite_error_message));

            sqlite3_free(sqlite_error_message);
            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }

    DBE_LOG_FN_EXIT(status);

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_DeleteSectionEvents
 *  Description   : This function used delete the all events which are available
 *                  in the segement. The segement will be calculated based on section_number
 *
 *  Parameters    : service_ref -> Which service event to be deleted
 *
 *  Parameters    : sub_table_number -> which subtable the section is belongs to
 *
 *  Parameters    : section_number -> used to calculate the segment
 *
 *  Parameters    : start_time -> start time of event which to be considered for deletion
 *
 *  Parameters    : end_time -> end time of event which to be considered for deletion
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DBE_CDB_DeleteSectionEvents(
                            SERVICE_REF *   service_ref,
                            UBYTE           sub_table_number,
                            UBYTE           section_number,
                            ULONG           start_time,
                            ULONG           end_time)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   local_status = DP_API_STATUS_NOT_OK;
    sqlite_int64    service_triplet = 0;
    sqlite_int64    param_a = 0;
    sqlite_int64    param_b = 0;
    USHORT          db_index;
    NDS_TIME        nds_time;
    ULONG           eit_start_day;

    DBE_DECLARE_FUNCTION("DBE_CDB_DeleteSectionEvents");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X",
            local_status));

        status = ERROR;
    }
    else
    {
        if (OK != (status = deleteDayCrossOverEvents(service_ref, sub_table_number, section_number)))
        {
            DBE_LOG_FATAL(("deleteDayCrossOverEvents(service_ref: %d.%d.%d, section_number: %d) failed with 0x%08X",
                service_ref->original_network_id, service_ref->transport_stream_id, service_ref->service_id,
                section_number, status));

            status = ERROR;
        }
        else if (OK != (status = APIGetUtcNdsCurrentTime(&nds_time)))
        {
            DBE_LOG_FATAL(("APIGetUtcNdsCurrentTime() failed with 0x%08X",
                status));

            status = ERROR;
        }
        else if (OK != (status = DBE_GetEITStartDay(&eit_start_day)))
        {
            DBE_LOG_FATAL(("DBE_GetEITStartDay() failed with 0x%08X",
                status));

            status = ERROR;
        }
        else
        {
            db_index = section_number / 64;

            /* calculating db index based on sub table number as well.*/
            db_index += 4 * sub_table_number;

            service_triplet = DP_GET_SERVICE_TRIPLET(
                                    service_ref->original_network_id,
                                    service_ref->transport_stream_id,
                                    service_ref->service_id);

            param_a = ((service_triplet << 16) | ((db_index * 1440) + (start_time / 60)));
            param_b = ((service_triplet << 16) | ((db_index * 1440) + (end_time / 60)));

            DBE_LOG_INFO1(("db_index: %d service_triplet: %llu section_number: %d " \
                "param_a %llu param_b %llu",
                db_index, service_triplet, section_number, param_a, param_b));

            status = deleteEvents(db_index,
                        DBE_STMT_INDEX_DELETE_SECTION_EVENTS, param_a, param_b);
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
        {
            DBE_LOG_WARN(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X" \
                  "!!! Ignoring error [0x%08X] !!!",
                  local_status, local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : deleteDayCrossOverEvents
 *
 *  Description   : This function used delete the events which are getting cross over a day
 *
 *  Parameters    : service_ref -> Which service event to be deleted
 *
 *  Parameters    : sub_table_number -> which subtable the section is belongs to
 *
 *  Parameters    : section_number -> used to calculate the segment
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS deleteDayCrossOverEvents(
                  SERVICE_REF *   service_reference,
                  UBYTE           sub_table_number,
                  UBYTE           section_number)
{
    STATUS                  status = ERROR;
    int                     sqlite_status = SQLITE_ERROR;
    sqlite_int64            service_triplet = 0;
    sqlite_int64            param_a = 0;
    sqlite_int64            param_b = 0;
    USHORT                  eit_offset_start = 0;
    USHORT                  segment_start_time = (((section_number % 64) / 8) * 3);
    USHORT                  db_index = section_number / 64;
    NDS_TIME                nds_time;
    ULONG                   eit_start_day;
    UBYTE                   db_start_day;
    sqlite_int64            pk;
    USHORT                  db_end_day;
    ULONG                   loop_index = 0;

    DBE_DECLARE_FUNCTION("deleteDayCrossOverEvents");
    DBE_LOG_FN_ENTRY();

    if (OK != (status = APIGetUtcNdsCurrentTime(&nds_time)))
    {
        DBE_LOG_ERROR(("APIGetUtcNdsCurrentTime() failed with 0x%08X", status));

        status = ERROR;
    }
    else if (OK != (status = DBE_GetEITStartDay(&eit_start_day)))
    {
        DBE_LOG_ERROR(("DBE_GetEITStartDay() failed with 0x%08X", status));

        status = ERROR;
    }
    else
    {
        eit_offset_start = (((nds_time.mjd + (section_number / 64)) - eit_start_day) * 1440);

        DBE_LOG_INFO1(("eit_offset_start %u segment_start_time %u",
            eit_offset_start, segment_start_time));

        service_triplet = DP_GET_SERVICE_TRIPLET(
                                  service_reference->original_network_id,
                                  service_reference->transport_stream_id,
                                  service_reference->service_id);

        param_b = ( (service_triplet << 16) |
                  (eit_offset_start + ((segment_start_time * 60) + 180))); /* 3hrs * 60min = 180 */

        param_a = ( (service_triplet << 16) |
                  (eit_offset_start + (segment_start_time * 60)));

        DBE_LOG_INFO1(("service_triplet %llu  param_a %llu param_b %llu",
            service_triplet, param_a,param_b));

        /* calculating db index based on sub table number as well.*/
        db_index += 4 * sub_table_number;

        if (NULL == f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION])
        {
            DBE_LOG_ERROR(("Stmt index '%d' is not prepared", DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION])))
        {
            DBE_LOG_ERROR(("sqlite3_clear_bindings(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]",
                db_index, DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                      f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION],
                      1,
                      param_a)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int(db_index: %d, stmt_index: %d, param_a: %llu) failed with 0x%08X [%s]",
                db_index, DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION, param_a, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                      f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION],
                      2,
                      param_b)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, param_b: %llu) failed with 0x%08X [%s]",
                db_index, DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION, param_b, sqlite_status,
                sqlite3_errmsg(f_dbe_db_handles[db_index])));

            status = ERROR;
        }
        else
        {
            sqlite_status = sqlite3_step(f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION]);
            if (SQLITE_ROW == sqlite_status)
            {
                db_start_day = db_index + 1;

                pk = sqlite3_column_int64(
                          f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION],
                          0);

                db_end_day = sqlite3_column_int(
                                  f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION],
                                  1);

                DBE_LOG_INFO1(("db_end_day in db %u", db_end_day));

                db_end_day = db_start_day + (db_end_day / 1440); /* 1440 Minutes per day */

                if (db_end_day > f_cdb_pg_config.days_of_ei_to_store)
                {
                    db_end_day = f_cdb_pg_config.days_of_ei_to_store;
                }

                DBE_LOG_INFO1(("db_start_day %u pk %llu db_end_day %u",
                    db_start_day, pk, db_end_day));

                for (loop_index = db_start_day; loop_index < db_end_day; loop_index++)
                {
                    if (NULL == f_dbe_prepared_stmts[loop_index][DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT])
                    {
                        DBE_LOG_ERROR(("Stmt loop_index '%d' is not prepared loop_index %d",
                            DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT, loop_index));

                        status = ERROR;
                        break;
                    }
                    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_dbe_prepared_stmts[loop_index][DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT],
                                                    1,
                                                    pk)))
                    {
                        DBE_LOG_ERROR(("sqlite3_bind_int64(db_index: %d, stmt_index: %d, pk: %llu) failed with 0x%08X [%s]",
                                                            loop_index, DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT, pk, sqlite_status,
                                                            sqlite3_errmsg(f_dbe_db_handles[loop_index])));

                        status = ERROR;
                        break;
                    }
                    else if (SQLITE_DONE !=(sqlite_status = sqlite3_step(
                                    f_dbe_prepared_stmts[loop_index][DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT])))
                    {
                        DBE_LOG_ERROR(("sqlite3_step(DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT, db_index: %d) " \
                        "returned 0x%08X [%s], ",
                        loop_index, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[loop_index])));

                        status = ERROR;
                        break;
                    }
                    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                            f_dbe_prepared_stmts[loop_index][DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT])))
                    {
                        DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
                        " !!! Ignoring Error [0x%08X] !!! ",
                        loop_index, DBE_STMT_INDEX_DELETE_DAY_CROSSOVER_EVENT, sqlite_status,
                        sqlite3_errmsg(f_dbe_db_handles[loop_index]), sqlite_status));

                        status = ERROR;
                        break;
                    }
                }
            }
            else if (SQLITE_DONE != sqlite_status)
            {
                DBE_LOG_ERROR(("sqlite3_step(DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION, db_index: %d) " \
                    "returned 0x%08X [%s], ",
                    db_index, sqlite_status,
                    sqlite3_errmsg(f_dbe_db_handles[db_index])));

                status = ERROR;
            }
            else
            {
                status = OK;
            }

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                f_dbe_prepared_stmts[db_index][DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION])))
            {
                DBE_LOG_ERROR(("sqlite3_reset(db_index: %d, stmt_index: %d) failed with 0x%08X [%s]" \
                    " !!! Ignoring Error [0x%08X] !!! ",
                    db_index, DBE_STMT_INDEX_SELECT_LAST_EVENT_IN_SECTION, sqlite_status,
                    sqlite3_errmsg(f_dbe_db_handles[db_index]), sqlite_status));

                status = ERROR;
            }
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_RenameAllDBs
 *  Description   : This function used to Rename second day events to first day event data base
 *                  since we crosed a day . Like that it will does for all event database except
 *                  first day database. since first day database will be holding all expired
 *                  events and that database will be deleted.
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
static STATUS DBE_CDB_RenameAllDBs(void)
{
    STATUS          status = OK;
    char            db_file_from[512] = {0};
    char            db_file_to[64] = {0};
    int             system_call_status = 0;
    uint16_t        loop_index = 0;
    char            *err_msg = NULL;
    int32_t         sqlite_error = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CDB_RenameAllDBs");
    DBE_LOG_FN_ENTRY();

    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);

    if (OK != (status = closeEventDBs(FALSE, TRUE, FALSE)))
    {
        DBE_LOG_FATAL(("closeEventDBs() failed with 0x%08X", status));

        status = ERROR;
    }
    else
    {
        sprintf ((char*)db_file_from, "%s%s%d%s",
                            DP_DB_FOLDER_PATH,
                            DP_EVENT_DB_PREFIX_NAME,
                            0,
                            DP_DB_EXTENSION);

        if (0 != (system_call_status = remove(db_file_from)))
        {
            DBE_LOG_FATAL(("remove(db_file_name: [%s]) failed with 0x%08X, !!! system shall ignore this error !!!",
                db_file_from, system_call_status));

            status = ERROR;
        }
        else
        {
            /* rename all the database */
            for (loop_index = 1U; loop_index <= ( f_cdb_pg_config.days_of_ei_to_store - 1); loop_index++)
            {
                sprintf ((char*)db_file_from, "%s%s%d%s",
                                    DP_DB_FOLDER_PATH,
                                    DP_EVENT_DB_PREFIX_NAME,
                                    loop_index,
                                    DP_DB_EXTENSION);

                sprintf ((char*)db_file_to, "%s%s%d%s",
                                    DP_DB_FOLDER_PATH,
                                    DP_EVENT_DB_PREFIX_NAME,
                                    loop_index - 1,
                                    DP_DB_EXTENSION);

                if (0 != (system_call_status = rename(db_file_from, db_file_to)))
                {
                    DBE_LOG_FATAL(("rename failed from:%s To:%s with 0x%08X, !!! system shall ignore this error !!!",
                        db_file_from, db_file_to, system_call_status));

                    status = ERROR;
                }
            }
        }
    }

    status = DBE_OpenEventDBs(FALSE,TRUE,TRUE,TRUE, f_cdb_pg_config.days_of_ei_to_store);

    if(OK == status)
    {
        /* create table for last day since we renamed rest of the database tables  */
        sprintf(db_file_from, DBE_SQL_STMT_CREATE_TABLE, DP_EVENT_TABLE_PREFIX_NAME, (f_cdb_pg_config.days_of_ei_to_store - 1));
        sqlite3_exec( f_dbe_db_handles[(f_cdb_pg_config.days_of_ei_to_store - 1)], db_file_from, NULL, NULL, NULL);

        /* rename all database tables */
        for (loop_index = 1U; loop_index <= (f_cdb_pg_config.days_of_ei_to_store -1) ; loop_index++)
        {
            sprintf ((char*)db_file_from, "ALTER TABLE %s%d RENAME TO %s%d",
                                DP_EVENT_TABLE_PREFIX_NAME,
                                loop_index,
                                DP_EVENT_TABLE_PREFIX_NAME,
                                (loop_index -1));

            if (SQLITE_OK != (sqlite_error = sqlite3_exec(f_dbe_db_handles[loop_index - 1],
                                                        db_file_from, NULL, NULL, &err_msg)))
            {
                sqlite3_free(err_msg);
                DBE_LOG_FATAL(("renaming table failed (db_handle[0x%08X], [%s]) failed "\
                            "with 0x%08X [%s]", f_dbe_db_handles[loop_index - 1],
                            db_file_from, sqlite_error, err_msg));
            }
        }
    }

    /* since need to do renaming tables, give notification to client only here */
    PrepareAndBeginTransaction();

    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM);

    DBC_NotifyClient(DP_API_INVALID_HANDLE,
                     EVENT_DBE_DB_OPENED, NULL);

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_UpdateCRC_Section_Number
 *  Description   : This function used to delete first day CRC records from CRC data base
 *                  and also CRC will be updated for rest of the events which is
 *                  present in CRC table since we crosed a day
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
static STATUS DBE_CDB_UpdateCRC_Section_Number(void)
{
    STATUS status = ERROR;

    DBE_DECLARE_FUNCTION("DBE_CDB_UpdateCRC_Section_Number");
    DBE_LOG_FN_ENTRY();

    if (OK != (status = DBE_CRC_DeleteFirstDayData()))
    {
        DBE_LOG_ERROR(("DBE_CRC_DeleteFirstDayData() failed with 0x%08X", status));

        status = ERROR;
    }
    else if (OK != (status = DBE_CRC_ReduceSectionNumberBy64()))
    {
        DBE_LOG_ERROR(("DBE_CRC_ReduceSectionNumberBy64() failed with 0x%08X", status));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DBE_CDB_DeleteAllEventDBs
 *  Description   : This function used to remove all event data base files
 *                  from stored path
 *
 *  Changes       : none
 *  Returns       : STATUS *
 ******************************************************************************/
static STATUS DBE_CDB_DeleteAllEventDBs(void)
{
    STATUS          status = OK;
    SYSTEM_STATUS   local_status = DP_API_STATUS_NOT_OK;
    char            db_file_name[64] = {0};
    int             system_call_status = 0;
    USHORT          loop_index;
    NDS_TIME        nds_time_curr_day;

    DBE_DECLARE_FUNCTION("DBE_CDB_DeleteAllEventDBs");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        if (OK != (status = APIGetUtcNdsCurrentTime(&nds_time_curr_day)))
        {
            DBE_LOG_ERROR(("APIGetUtcNdsCurrentTime() failed with 0x%08X", status));

            status = ERROR;
        }
        else if (OK != (status = closeEventDBs(FALSE, TRUE, FALSE)))
        {
            DBE_LOG_FATAL(("closeEventDBs() failed with 0x%08X", status));

            status = ERROR;
        }
        else
        {
            status = OK;

            /* Delete all DB as we need to restart table collection */
            for (loop_index = 0U ; loop_index < f_cdb_pg_config.days_of_ei_to_store; loop_index++)
            {
                sprintf ((char*)db_file_name, "%s%s%d%s",
                                    DP_DB_FOLDER_PATH,
                                    DP_EVENT_DB_PREFIX_NAME,
                                    loop_index,
                                    DP_DB_EXTENSION);

                DBE_LOG_INFO1(("Deleting DB file [%s]", db_file_name));
                if (0 != (system_call_status = remove(db_file_name)))
                {
                    DBE_LOG_FATAL(("remove(db_file_name: [%s]) failed with 0x%08X", db_file_name, system_call_status));

                    status = ERROR;
                    break;
                }
            }

            if (OK == status)
            {
                if (OK != (status = DBE_CRC_DeleteAll()))
                {
                    DBE_LOG_FATAL(("DBE_CRC_DeleteAll() failed with 0x%08X",
                        status));

                    status = ERROR;
                }
                else if (OK != (status = DBE_SetEITStartDay(nds_time_curr_day.mjd)))
                {
                    DBE_LOG_FATAL(("DBE_SetEITStartDay(MJD: %d) failed with 0x%08X",
                        nds_time_curr_day.mjd, status));

                    status = ERROR;
                }
                else
                {
#ifdef ENABLE_CDB_DIAG
                    CDB_CCI_UpdateSchemaDiags(VACUUM_PROCESS, &status);
#endif
                }
            }
            status = DBE_OpenEventDBs(TRUE,TRUE,TRUE,TRUE, f_cdb_pg_config.days_of_ei_to_store);

            if (OK == status)
            {
                PrepareAndBeginTransaction();
            }
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_VACUUM) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }

        DBC_NotifyClient(DP_API_INVALID_HANDLE,
                         EVENT_DBE_DB_OPENED, NULL);
    }

    DBE_LOG_FN_EXIT(status);
    return status;
}

static void bindServiceValues(
                        GLOBAL_SEARCH_FILTER    *gs_filter,
                        sqlite3_stmt            *stmt,
                        BOOLEAN                 bind_only_od_services,
                        USHORT                  *bind_index)
{
    int                     sqlite_status = SQLITE_ERROR;
    USHORT                  service_index = 0U;
    unsigned long long      service_triplet = 0;
    unsigned long long      param_a = 0;
    unsigned long long      param_b = 0;
    unsigned long long      param_c = 0;
    LOCATOR                 *locator = NULL;
    ULONG                   eit_start_day = 0;
    ULONG                   max_grid_service = GRIDQUERY_GetMaxGRIDService();
    USHORT                  num_service_binded = 0;
    USHORT                  loop_index = 0;
    BOOLEAN                 is_od_request_required = FALSE;

    DBE_DECLARE_FUNCTION("bindServiceValues");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_INFO1(("max_events: %d no_of_loc: %d",
                    gs_filter->max_events, gs_filter->no_of_loc));
    DBE_GetEITStartDay(&eit_start_day);

    /* Bind the condition for valid services */
    locator = gs_filter->locator;
    for (service_index = 0;
         service_index < gs_filter->no_of_loc;
         service_index++, locator++)
    {
        if (TRUE == bind_only_od_services) // Ignore SAT services
        {
            /* If below FD is enabled meaning the SI is always prefered from IP when
            its not availabe in cache. Hence setting the is_od_request_required
            to TRUE so that the od_request_mask will be set. */
#ifdef SI_PREFERRED_FROM_IP_OVER_SAT
            /* Check Only for BAT services, since FTA services should not go for OOB */
            if (LOCATOR_CACHE_TYPE_DVB_SI == locator->extra_info.cache_info.cache_type)
            {
                is_od_request_required = TRUE;
            }
            else
            {
                is_od_request_required = FALSE;
            }
#else
            is_od_request_required = IS_IP_DELIVERY(locator->extra_info.cache_info.cache_index);
#endif
            if (TRUE == is_od_request_required)
            {
                /* Set the mask to go for OD if data not available */
                gs_filter->od_request_mask |= (1 << service_index);
            }
            /*This condition check has been added to get the event count for content
                    list query when  source is SI and origin is local */
            else if ((GSA_SEARCH_TYPE_NORMAL_SEARCH == gs_filter->search_type) &&
                (TRUE == DBO_IsLocalOriginFilterTypeSetForSourceSI(&gs_filter->origin_filter_list)))
            {
                DBE_LOG_INFO1(("Binding service for LOCAL origin"));
            }
            else
            {
                DBE_LOG_INFO1(("Ignore SAT services to bind at %d", service_index));
                continue;
            }
        }
        else // Ignore IP (OD) services
        {
            if (gs_filter->od_request_mask & (1 << service_index))
            {
                DBE_LOG_INFO1(("Ignore IP services to bind at %d", service_index));
                continue;
            }
        }
        num_service_binded ++;
        service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                locator->loc.srv_ref.original_network_id,
                                locator->loc.srv_ref.transport_stream_id,
                                locator->loc.srv_ref.service_id);

        param_b = (service_triplet << 16);
        param_c = param_b | DBE_GET_EVENT_TIME_OFFSET(gs_filter->start_time, eit_start_day);
        param_a = param_b | DBE_GET_EVENT_TIME_OFFSET(gs_filter->end_time, eit_start_day);
        DBE_LOG_INFO1(("service_index: %u param_a:%llu param_b:%llu param_c:%llu",
                        service_index, param_a, param_b, param_c));

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    stmt,
                                                    ++(*bind_index),
                                                    param_a)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(bind_index: %d,failed with 0x%08X param_a",
                    (*bind_index), sqlite_status));
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    stmt,
                                                    ++(*bind_index),
                                                    param_b)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(bind_index: %d,failed with 0x%08X param_b",
                    (*bind_index), sqlite_status));
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    stmt,
                                                    ++(*bind_index),
                                                    param_c)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(bind_index: %d,failed with 0x%08X param_c",
                    (*bind_index), sqlite_status));
        }
    }

    DBE_LOG_INFO1(("bind_index: %d", *bind_index));

    if (num_service_binded > 0)
    {
        /* Bind the rest of field with invalid data */
        for (;loop_index < ((max_grid_service - num_service_binded) * MAX_SERVICE_BIND_FIELDS); loop_index++)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    stmt,
                                                    ++(*bind_index),
                                                    0LLU)))
            {
                DBE_LOG_ERROR(("sqlite3_bind_int64(bind_index: %d,failed with 0x%08X",
                        (*bind_index), sqlite_status));
            }
        }
    }
    DBE_LOG_FN_EXIT(OK);
}

/* gs_filter->od_request_mask will be set for the services need OD query */
BOOLEAN DBE_IsDataAvailableInCache(GLOBAL_SEARCH_FILTER *gs_filter, USHORT *total_event_count)
{
    int                     sqlite_status = SQLITE_ERROR;
    uint16_t                bind_index = 0U;
    USHORT                  db_index = 0U;
    USHORT                  no_of_events = 0U;
    BOOLEAN                 data_in_cache = FALSE;
    BOOLEAN                 is_data_available = FALSE;
    ULONG                   last_event_end_time = 0U;
    USHORT                  service_index = 0U;
    unsigned long long      service_triplet = 0;
    LOCATOR                 *locator = NULL;
    SERVICE_REF             serv_ref = {0};
    sqlite3_stmt            *sql_stmt = NULL;
    ULONG                   no_of_db_queried = 0U;

    DBE_DECLARE_FUNCTION(__FUNCTION__);
    DBE_LOG_FN_ENTRY();

    /* If the query is for reverse grid, then data will not be available in cache */
    if(gs_filter->grid_query_direction == GRID_QUERY_DIRECTION_REVERSE)
    {
        for(service_index = 0; service_index < gs_filter->no_of_loc; service_index++)
        {
            gs_filter->od_request_mask |= (1 << service_index);
        }
        DBE_LOG_INFO1(("Grid Query direction is Reverse"));
    }
    else
    {
        DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

        GRIDQUERY_GetMaxDurationCheckStatement(gs_filter->no_of_loc,
                    gs_filter->start_time,
                    gs_filter->end_time,
                    &sql_stmt,
                    &no_of_db_queried);

        if ((NULL != sql_stmt) && (no_of_db_queried > 0))
        {
            DP_SQLITE3_CLEAR_BINDINGS(sql_stmt);

            for (db_index = 0; db_index < no_of_db_queried; db_index++)
            {
                bindServiceValues(gs_filter, sql_stmt, TRUE, &bind_index);

                /* No service binded */
                if (bind_index == 0)
                {
                    break;
                }
            }

            DBE_LOG_INFO1(("bind_index: %d max_events: %u sql_stmt: %x",
                bind_index, gs_filter->max_events, sql_stmt));

            /* Proceed only if some valid services are binded */
            if (bind_index > 0)
            {
                while (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_stmt)))
                {
                    no_of_events = sqlite3_column_int(sql_stmt, 0);
                    service_triplet = (sqlite_int64)sqlite3_column_int64(sql_stmt, 1);
                    last_event_end_time = sqlite3_column_int(sql_stmt, 2);

                    DBE_LOG_INFO1(("no_of_events:%u service_triplet: %llu "
                           "last_event_end_time: %lu gs_filter->end_time: %lu"
                           " gs_filter->max_events: %u",
                            no_of_events, service_triplet, last_event_end_time,
                            gs_filter->end_time, gs_filter->max_events));

                    data_in_cache = TRUE;

                    if (last_event_end_time < gs_filter->end_time)
                    {
                        data_in_cache = FALSE; /*to indicate we need to go OOB */
                    }
                    else if (gs_filter->max_events < (SYSTEM_MAX_NUM_DVB_EVENT_CACHE / gs_filter->no_of_loc))
                    {
                        if (no_of_events < gs_filter->max_events)
                        {
                            data_in_cache = FALSE; /*to indicate we need to go OOB */
                        }
                    }
                    /* Updating the total counts so if there are multiple services then this
                                    total_event_count will be holding sumittion of no_of_events across
                                    all the services */
                    *total_event_count = *total_event_count + no_of_events;

                    /* Update the OD mask to gor for OD query */
                    if (data_in_cache == TRUE)
                    {
                        DP_GET_SERVICE_REF(service_triplet, (&serv_ref));

                        locator = gs_filter->locator;
                        for (service_index = 0;
                             service_index < gs_filter->no_of_loc;
                             service_index++, ++locator)
                        {
                            if ((serv_ref.service_id == locator->loc.srv_ref.service_id) &&
                                (serv_ref.transport_stream_id == locator->loc.srv_ref.transport_stream_id) &&
                                (serv_ref.original_network_id == locator->loc.srv_ref.original_network_id))
                            {
                                /* Reset the mask as data already available */
                                gs_filter->od_request_mask &= ~(1 << service_index);

                                DBE_LOG_INFO1(("OD mask[0x%X] set for <%d %d %d>",
                                    gs_filter->od_request_mask,
                                    serv_ref.service_id,
                                    serv_ref.transport_stream_id,
                                    serv_ref.original_network_id));
                                break;
                            }
                        }
                    }
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
            is_data_available = (gs_filter->od_request_mask == 0) ? TRUE : FALSE;
        }
        DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    }
    DBE_LOG_FN_EXIT(is_data_available);
    return is_data_available;
}

void DBE_CopyEventsToGridDB(ULONG                  session_handle,
                            GLOBAL_SEARCH_FILTER   *gs_filter)
{
    int             sqlite_status = SQLITE_ERROR;
    USHORT          bind_index = 0U;
    USHORT          db_index = 0U;
    sqlite3_stmt    *sql_stmt = NULL;
    ULONG           no_of_db_queried = 0U;

    DBE_DECLARE_FUNCTION(__FUNCTION__);
    DBE_LOG_FN_ENTRY();

    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    GRIDQUERY_GetInsertFromEventDbStatement(
                                gs_filter->no_of_loc,
                                gs_filter->start_time,
                                gs_filter->end_time,
                                &sql_stmt,
                                &no_of_db_queried);

    if ((NULL != sql_stmt) && (no_of_db_queried > 0))
    {
        DP_SQLITE3_CLEAR_BINDINGS(sql_stmt);

        for (db_index = 0; db_index < no_of_db_queried; db_index++)
        {
            /* Bind the session_handle */
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    ++bind_index,
                                    session_handle)))
            {
                DBE_LOG_ERROR(("sqlite3_bind_int(bind_index: %d,failed with 0x%08X session_handle: %d",
                        bind_index, sqlite_status, session_handle));
            }
            bindServiceValues(gs_filter, sql_stmt, FALSE, &bind_index);

            /* No service binded */
            if (bind_index == 0)
            {
                break;
            }
        }

        DBE_LOG_INFO1(("bind_index: %d max_events: %u session_handle: %d sql_stmt: %x",
            bind_index, gs_filter->max_events, session_handle, sql_stmt));

        /* Proceed only if some valid services are binded */
        if (bind_index > 0)
        {
            sqlite_status = sqlite3_step(sql_stmt);
            DBE_LOG_INFO1(("sqlite3_step status:%d", sqlite_status));

            DP_SQLITE3_RESET(sql_stmt);
        }
    }
    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    DBE_LOG_FN_EXIT(0);
    return;
}

