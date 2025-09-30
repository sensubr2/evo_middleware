/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Event Queries for DB
*  File Name            : gridquery.c
*  Author               : Devendhiran Subbaiah
*  Originated           : 23-Mar-2015
*
*  Description          : Provides DB queries for grid event.
*
******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "sqlite3.h"

/* CMCF Includes */
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "memcfg.h"

/* DB includes */
#include "dp_db_search.h"
#include "pkn_query.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "event_db.h"
#include "event_log.h"
#include "event_cfg.h"

/* Internal includes */
#include "gridquery.h"

typedef struct _GRIDQUERY_CACHE
{
    sqlite3      *db_handle;
    sqlite3_stmt *insert_stmt;
    sqlite3_stmt *retrieval_stmt;

    USHORT       is_db_register_done;

    ULONG        max_grid_service;
                    /* Number of GRID services on which the below
                     * insert_from_event_db_stmt/get_max_duration_events_from_db
                     * prepared */

    ULONG        *no_of_db_queried;
                    /* Number of tables the below queries are prepared */
                    /* 0~(n-1) - First/Second/Third/.../N day event */
                    /* n~(2n-1) - First&Second/Second&Third/.../N-1 & N day event */

    sqlite3_stmt **insert_from_event_db_stmt;
                    /* 0~(n-1) - First/Second/Third/.../N day event */
                    /* n~(2n-1) - First&Second/Second&Third/.../N-1 & N day event */

    sqlite3_stmt **get_max_duration_events_from_db;
                    /* 0~(n-1) - First/Second/Third/.../N day event */
                    /* n~(2n-1) - First&Second/Second&Third/.../N-1 & N day event */
} GRIDQUERY_CACHE;


#define DB_NAME_LENGTH                  (64)
#define PREPARE_STATEMENT_MAX_LENGTH    (2048)
#define DB_DAY_OFFSET_INVALID           (65535)
#define MAX_GRID_PREPARE_STATEMENTS     (2 * DBE_GetNumberOfDaysOfEI())
#define IS_SINGLE_DAY_REQUESTED(start_db_day, end_db_day) \
            ((start_db_day == end_db_day) || (start_db_day == (DBE_GetNumberOfDaysOfEI() - 1)))

#define SQL_OR                      " OR "
#define SQL_WHERE                   " WHERE "
#define EVENT_CONDITION_PER_SERVICE "MY_ROWID<? AND MY_ROWID>=? AND(MY_ROWID+(e_Duration/60))> ?"

#define SQL_STMT_CREATE_TABLE \
            "CREATE TABLE IF NOT EXISTS "DP_DB_GRID_LIST_TABLE\
                " ("DBE_EVENT_CREATE_FIELDS",SessionHandle INTEGER"\
                ",ServiceTriplet INTEGER,PRIMARY KEY(MY_ROWID,SessionHandle));"

/*Query to select count(events), service_triplet, MAX(event_end_time) from "DP_DB_GRID_LIST_TABLE" */
#define SQL_STMT_SELECT_MAX_EVENT_TIME_FROM_SINGLE_DB(db_idx, where_str) \
            "SELECT COUNT(*), MY_ROWID>>16, MAX(((((e_StartDay - 40587) * 86400) + "\
                "(((MY_ROWID & 65535)%%1440)*60))+e_Duration)) FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s GROUP BY MY_ROWID>>16",\
                (db_idx ), where_str

#define SQL_STMT_SELECT_MAX_EVENT_TIME_FROM_TWO_DB(db_idx, where_str) \
            "SELECT COUNT(*), MY_ROWID>>16, MAX(((((e_StartDay - 40587) * 86400) + "\
                "(((MY_ROWID & 65535)%%1440)*60))+e_Duration)) FROM ("\
                "SELECT MY_ROWID, e_StartDay, e_Duration FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s"\
                "UNION ALL SELECT MY_ROWID, e_StartDay, e_Duration FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s) GROUP BY MY_ROWID>>16",\
                (db_idx), where_str,\
                (db_idx + 1), where_str

/* Query to fetch and insert events from event table into "DP_DB_GRID_LIST_TABLE" */
#define SQL_STMT_INSERT_FROM_SINGLE_DB(db_idx, where_str) \
            "INSERT INTO "DP_DB_GRID_LIST_TABLE" SELECT "DBE_EVENT_SELECT_FIELDS\
                ", ?, (MY_ROWID >>16) as ServiceTriplet FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s",\
                (db_idx), where_str

/* Query to fetch and insert events from event table into "DP_DB_GRID_LIST_TABLE" */
#define SQL_STMT_INSERT_FROM_TWO_DB(db_idx, where_str) \
            "INSERT INTO "DP_DB_GRID_LIST_TABLE" SELECT "DBE_EVENT_SELECT_FIELDS\
                ", ?, (MY_ROWID >>16) as ServiceTriplet FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s UNION ALL SELECT "DBE_EVENT_SELECT_FIELDS\
                ", ?, (MY_ROWID >>16) as ServiceTriplet FROM "\
                DP_EVENT_TABLE_PREFIX_NAME"%d %s GROUP BY MY_ROWID",\
                (db_idx), where_str,\
                (db_idx + 1), where_str

/* Query to create INDEX for "DP_DB_GRID_LIST_TABLE"  */
#define SQL_STMT_CREATE_INDEX \
            "CREATE INDEX IF NOT EXISTS GRID_INDEX_TRIPLET ON "\
                DP_DB_GRID_LIST_TABLE"(ServiceTriplet)"

/* Query to insert events into "DP_DB_GRID_LIST_TABLE" */
#define SQL_STMT_INSERT \
            "INSERT INTO "DP_DB_GRID_LIST_TABLE" ("DBE_EVENT_SELECT_FIELDS\
                ",SessionHandle, ServiceTriplet) VALUES "\
                "(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?"DBE_OPPV_VALUE \
                DBE_SERIES_LINK_VALUE DBE_EXT_VALUE DBE_PROGRAM_ID_LINKED_TO_DVBEVENT_VALUE ",?,?);"

#define SQL_STMT_EVENT_RETRIEVAL \
            "SELECT "DBE_EVENT_SELECT_FIELDS", (MY_ROWID >> 16) AS se_ServiceTriplet" \
                ", " PKN_QUERY_EVENT_START_TIME " AS startTime FROM "DP_DB_GRID_LIST_TABLE\
                " WHERE (MY_ROWID >= :A OR :A < (MY_ROWID + (e_Duration / 60)))"\
                " AND MY_ROWID <= :B AND SessionHandle=:C" " LIMIT %d"

/* Cache data holds the prepated statements */
static GRIDQUERY_CACHE f_query_cache;

/* Client handle for native code */
static DBC_CLIENT_HANDLE f_grid_client_handle = DP_API_INVALID_HANDLE;

static STATUS CreateGridTableAndPrepareStatements(void);

static STATUS AttachEventDBs(void);

static STATUS DetachEventDBs(void);

static USHORT GetDbDayIndex(
                    ULONG   start_time,
                    ULONG   end_time,
                    int     *start_db_day,
                    int     *end_db_day);

static STATUS PrepareMaxDurationCheckStatement(
                            UBYTE       *query_buffer,
                            UBYTE       *where_string,
                            USHORT      prepare_index,
                            int         start_db_day,
                            int         end_db_day);

static STATUS PrepareGRIDTableInsertStatement(
                                UBYTE       *query_buffer,
                                UBYTE       *where_string,
                                USHORT      prepare_index,
                                int         start_db_day,
                                int         end_db_day);

static void AppendWhereConditionBasedOnService(UBYTE *where_string);

static void FinalizeGridTableInsertStatement(void);

static void RegisterWithDBClient(void);

static void GridClientCallback(
                DBC_CLIENT_HANDLE   client_handle,
                ULONG               event,
                void *              payload);

void GRIDQUERY_InitGridPrepareStatements(void)
{
    DBE_DECLARE_FUNCTION("InitGridPrepareStatements");
    DBE_LOG_FN_ENTRY();

    memset(&f_query_cache, 0x00, sizeof(GRIDQUERY_CACHE));

    f_query_cache.no_of_db_queried = (ULONG *)DP_Malloc(
                        MAX_GRID_PREPARE_STATEMENTS * sizeof(ULONG));
    if (NULL != f_query_cache.no_of_db_queried)
    {
        memset(f_query_cache.no_of_db_queried,
               0x00,
               MAX_GRID_PREPARE_STATEMENTS * sizeof(ULONG));
    }

    /* Allocating memory to hold insert statement for number of
     * EIT day tables * 2 (for overlapping events) */
    f_query_cache.insert_from_event_db_stmt = (sqlite3_stmt **)DP_Malloc(
                MAX_GRID_PREPARE_STATEMENTS * sizeof(sqlite3_stmt *));
    if (NULL != f_query_cache.insert_from_event_db_stmt)
    {
        memset(f_query_cache.insert_from_event_db_stmt,
               0x00,
               MAX_GRID_PREPARE_STATEMENTS * sizeof(sqlite3_stmt *));
    }

    /* Allocating memory to hold insert statement for number of
     * EIT day tables * 2 (for overlapping events) */
    f_query_cache.get_max_duration_events_from_db = (sqlite3_stmt **)DP_Malloc(
                MAX_GRID_PREPARE_STATEMENTS * sizeof(sqlite3_stmt *));
    if (NULL != f_query_cache.get_max_duration_events_from_db)
    {
        memset(f_query_cache.get_max_duration_events_from_db,
               0x00,
               MAX_GRID_PREPARE_STATEMENTS * sizeof(sqlite3_stmt *));
    }

    f_query_cache.max_grid_service = EPGE_MAX_GRID_SERVICES;

    CreateGridTableAndPrepareStatements();

    DBE_LOG_FN_EXIT(OK);
    return;
}

void GRIDQUERY_GetCachedDBInfo(sqlite3      **db_handle,
                               sqlite3_stmt **insert_stmt,
                               sqlite3_stmt **retrieval_stmt)
{
    *db_handle = f_query_cache.db_handle;
    *insert_stmt = f_query_cache.insert_stmt;
    *retrieval_stmt = f_query_cache.retrieval_stmt;
}

STATUS GRIDQUERY_GetInsertFromEventDbStatement(
                ULONG           no_of_service,
                ULONG           start_time,
                ULONG           end_time,
                sqlite3_stmt    **sql_stmt,
                ULONG           *no_of_db_queried)
{
    STATUS      status = ERROR;
    USHORT      db_index = 0;
    int         start_db_day = 0;
    int         end_db_day = 0;
    UBYTE       *query_buffer = NULL;
    UBYTE       *where_string = NULL;

    DBE_DECLARE_FUNCTION("GRIDQUERY_GetInsertFromEventDbStatement");
    DBE_LOG_FN_ENTRY();

    if ((NULL == sql_stmt) || (NULL == no_of_db_queried) || (no_of_service == 0))
    {
        DBE_LOG_FN_EXIT(status);
        return status;
    }

    db_index = GetDbDayIndex(start_time, end_time, &start_db_day, &end_db_day);

    DBE_LOG_INFO1(("db_index: %d start_time: %u end_time: %u no_service: %d "
                    "max_grid_service: %d start_db_day: %d end_db_day: %d",
                    db_index, start_time, end_time, no_of_service,
                    f_query_cache.max_grid_service, start_db_day, end_db_day));

    /* Request came for different number of services */
    if (no_of_service > f_query_cache.max_grid_service)
    {
        DBE_LOG_INFO1(("Flushing out prepared statements"));

        FinalizeGridTableInsertStatement();

        f_query_cache.max_grid_service = no_of_service;
    }

    /* If prepared statement not present then prepare and return */
    if ((NULL != f_query_cache.insert_from_event_db_stmt) &&
        (NULL == f_query_cache.insert_from_event_db_stmt[db_index]))
    {
        query_buffer = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
        where_string = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
        if ((NULL != query_buffer) && (NULL != where_string))
        {
            memset(query_buffer, 0x00, PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
            memset(where_string, 0x00, PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));

            AppendWhereConditionBasedOnService(where_string);

            status = PrepareGRIDTableInsertStatement(query_buffer,
                            where_string, db_index, start_db_day, end_db_day);
        }
        if (NULL != query_buffer)
        {
            DP_Free((void *)query_buffer);
        }
        if (NULL != where_string)
        {
            DP_Free((void *)where_string);
        }
    }
    else
    {
        status = OK;
    }
    *no_of_db_queried = f_query_cache.no_of_db_queried[db_index];
    *sql_stmt = f_query_cache.insert_from_event_db_stmt[db_index];

    DBE_LOG_INFO1(("db_index: %d no_of_db_queried: %d insert_from_db: 0x%08X",
        db_index, f_query_cache.no_of_db_queried[db_index],
        f_query_cache.insert_from_event_db_stmt[db_index]));

    DBE_LOG_FN_EXIT(status);
    return status;
}

STATUS GRIDQUERY_GetMaxDurationCheckStatement(
                ULONG           no_of_service,
                ULONG           start_time,
                ULONG           end_time,
                sqlite3_stmt    **sql_stmt,
                ULONG           *no_of_db_queried)
{
    STATUS      status = ERROR;
    USHORT      db_index = 0;
    int         start_db_day = 0;
    int         end_db_day = 0;
    UBYTE       *query_buffer = NULL;
    UBYTE       *where_string = NULL;

    DBE_DECLARE_FUNCTION("GRIDQUERY_GetMaxDurationCheckStatement");
    DBE_LOG_FN_ENTRY();

    if ((NULL == sql_stmt) || (NULL == no_of_db_queried) || (no_of_service == 0))
    {
        DBE_LOG_FN_EXIT(status);
        return status;
    }

    db_index = GetDbDayIndex(start_time, end_time, &start_db_day, &end_db_day);

    DBE_LOG_INFO1(("db_index: %d start_time: %u end_time: %u no_service: %d "
                    "max_grid_service: %d start_db_day: %d end_db_day: %d",
                    db_index, start_time, end_time, no_of_service,
                    f_query_cache.max_grid_service, start_db_day, end_db_day));

    /* Request came for different number of services */
    if (no_of_service > f_query_cache.max_grid_service)
    {
        DBE_LOG_INFO1(("Flushing out prepared statements"));

        FinalizeGridTableInsertStatement();

        f_query_cache.max_grid_service = no_of_service;
    }

    if(!f_query_cache.is_db_register_done)
    {
        f_query_cache.is_db_register_done = TRUE;

        /* Register with DB client for getting DB opened/closed notifications */
        RegisterWithDBClient();

        AttachEventDBs();
    }

    /* If prepared statement not present then prepare and return */
    if ((NULL != f_query_cache.get_max_duration_events_from_db) &&
        (NULL == f_query_cache.get_max_duration_events_from_db[db_index]))
    {
        query_buffer = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
        where_string = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
        if ((NULL != query_buffer) && (NULL != where_string))
        {
            memset(query_buffer, 0x00, PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
            memset(where_string, 0x00, PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));

            AppendWhereConditionBasedOnService(where_string);

            status = PrepareMaxDurationCheckStatement(query_buffer,
                            where_string, db_index, start_db_day, end_db_day);
        }
        if (NULL != query_buffer)
        {
            DP_Free((void *)query_buffer);
        }
        if (NULL != where_string)
        {
            DP_Free((void *)where_string);
        }
    }
    else
    {
        status = OK;
    }
    *no_of_db_queried = f_query_cache.no_of_db_queried[db_index];
    *sql_stmt = f_query_cache.get_max_duration_events_from_db[db_index];

    DBE_LOG_INFO1(("db_index: %d no_of_db_queried: %d get_max_duration_stmt: 0x%08X",
                    db_index, f_query_cache.no_of_db_queried[db_index],
                    f_query_cache.get_max_duration_events_from_db[db_index]));

    DBE_LOG_FN_EXIT(status);
    return status;
}

ULONG GRIDQUERY_GetMaxGRIDService(void)
{
    return f_query_cache.max_grid_service;
}

static STATUS CreateGridTableAndPrepareStatements(void)
{
    STATUS      status = ERROR;
    int         sqlite_status = SQLITE_ERROR;
    UBYTE       *query_buffer = NULL;
    UBYTE       db_name[DB_NAME_LENGTH] = {0};

    DBE_DECLARE_FUNCTION("CreateGridTableAndPrepareStatements");
    DBE_LOG_FN_ENTRY();

    query_buffer = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
    if (NULL != query_buffer)
    {
        /* Open the DB and getting the DB handle */
        snprintf((char *)db_name,
                 DB_NAME_LENGTH,
                 "%s%s%s",
                 DP_DB_FOLDER_PATH,
                 DP_DB_GRID_LIST,
                 DP_DB_EXTENSION);

        DBE_LOG_INFO1(("db_file_name[%s]", db_name));

        if (OK != (status = DBE_OpenDBAndSetPragma((char *)db_name,
                                                   &(f_query_cache.db_handle),
                                                   (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                                   g_dbe_configurations.db_page_cache_size)))
        {
            DBE_LOG_ERROR(("DBE_OpenDBAndSetPragma failed with 0x%08X", status));
        }
        else
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_query_cache.db_handle,
                    SQL_STMT_CREATE_TABLE, NULL, NULL, NULL)))
            {
                DBE_LOG_ERROR(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    SQL_STMT_CREATE_TABLE, sqlite_status,
                    sqlite3_errmsg(f_query_cache.db_handle)));

                status = ERROR;
            }
            else
            {
                DBE_LOG_INFO1(("Table[%s] created", SQL_STMT_CREATE_TABLE));

                /* Preparing Statement for Insert */
                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                        f_query_cache.db_handle, SQL_STMT_INSERT, -1,
                        (sqlite3_stmt **)&(f_query_cache.insert_stmt),
                        NULL)))
                {
                    DBE_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                                SQL_STMT_INSERT, sqlite_status,
                                sqlite3_errmsg(f_query_cache.db_handle)));

                    status = ERROR;
                }
                else
                {
                    DBE_LOG_INFO1(("Insert stmt_handle: 0x%08X for [%s]",
                                f_query_cache.insert_stmt, SQL_STMT_INSERT));

                    status = OK;
                }
            }

            memset(query_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);

            /* Prepare Statement for Retrieval */
            snprintf((char *)query_buffer, PREPARE_STATEMENT_MAX_LENGTH,
                SQL_STMT_EVENT_RETRIEVAL,PKN_MAX_NUMBER_OF_EVENTS);

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                    f_query_cache.db_handle,
                    (char *)query_buffer, -1,
                    &(f_query_cache.retrieval_stmt),
                    NULL)))
            {
                DBE_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                    query_buffer, sqlite_status,
                    sqlite3_errmsg(f_query_cache.db_handle)));

                status = ERROR;
            }
            else
            {
                status = OK;
            }
            DBE_LOG_INFO1(("Retrieval stmt_handle: 0x%08X for [%s]",
                f_query_cache.retrieval_stmt, query_buffer));

            if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_query_cache.db_handle,
                    SQL_STMT_CREATE_INDEX, NULL, NULL, NULL)))
            {
                DBE_LOG_ERROR(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    SQL_STMT_CREATE_INDEX, sqlite_status,
                    sqlite3_errmsg(f_query_cache.db_handle)));

                status = ERROR;
            }
            DBE_LOG_INFO1(("INDEX created [%s]", SQL_STMT_CREATE_INDEX));
        }
        DP_Free((void *)query_buffer);
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

static STATUS AttachEventDBs(void)
{
    STATUS      status = ERROR;
    int         sqlite_status = SQLITE_ERROR;
    USHORT      db_index = 0;
    UBYTE       *query_buffer = NULL;

    DBE_DECLARE_FUNCTION("AttachEventDBs");
    DBE_LOG_FN_ENTRY();

    query_buffer = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
    if (NULL != query_buffer)
    {
        memset(query_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);

        for (db_index = 0U; db_index < DBE_GetNumberOfDaysOfEI(); db_index++)
        {
            /* Attach other DBs */
            snprintf((char *)query_buffer,
                    PREPARE_STATEMENT_MAX_LENGTH,
                    "ATTACH DATABASE '%s%s%d%s' AS '%s%d'",
                    DP_DB_FOLDER_PATH,
                    DP_EVENT_DB_PREFIX_NAME,
                    db_index,
                    DP_DB_EXTENSION,
                    DP_EVENT_DB_PREFIX_NAME,
                    db_index);

            if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_query_cache.db_handle,
                                                    (char *)query_buffer,
                                                    NULL,
                                                    NULL,
                                                    NULL)))
            {
                DBE_LOG_ERROR(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    query_buffer, sqlite_status, sqlite3_errmsg(f_query_cache.db_handle)));

                status = ERROR;
                break;
            }
            else
            {
                DBE_LOG_INFO1(("[%s]", query_buffer));
                status = OK;
            }
        }
        DP_Free((void *)query_buffer);
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

static STATUS DetachEventDBs(void)
{
    STATUS      status = ERROR;
    USHORT      db_index = 0;
    int         sqlite_status = SQLITE_ERROR;
    UBYTE       *query_buffer = NULL;

    DBE_DECLARE_FUNCTION("DetachEventDBs");
    DBE_LOG_FN_ENTRY();

    query_buffer = (UBYTE *)DP_Malloc(PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));
    if (NULL != query_buffer)
    {
        memset(query_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);

        for (db_index = 0U; db_index <  DBE_GetNumberOfDaysOfEI(); db_index++)
        {
            /* Attach other DBs */
            snprintf((char *)query_buffer,
                    PREPARE_STATEMENT_MAX_LENGTH,
                    "DETACH DATABASE '%s%d'",
                    DP_EVENT_DB_PREFIX_NAME,
                    db_index);

            if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_query_cache.db_handle,
                                                    (char *)query_buffer,
                                                    NULL,
                                                    NULL,
                                                    NULL)))
            {
                DBE_LOG_ERROR(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    query_buffer, sqlite_status, sqlite3_errmsg(f_query_cache.db_handle)));

                status = ERROR;
                break;
            }
            else
            {
                DBE_LOG_INFO1(("[%s]", query_buffer));
                status = OK;
            }
        }
        DP_Free((void*)query_buffer);
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

static USHORT GetDbDayIndex(
                    ULONG   start_time,
                    ULONG   end_time,
                    int     *start_db_day,
                    int     *end_db_day)
{
    USHORT db_index = 0;

    getDBDayForGrid(start_time, end_time, start_db_day, end_db_day);

    if (IS_SINGLE_DAY_REQUESTED(*start_db_day, *end_db_day))
    {
        db_index = *start_db_day;
    }
    else
    {
        db_index = *start_db_day + DBE_GetNumberOfDaysOfEI();
    }

    /* Error scenario where input time is wrong */
    if ((*start_db_day >= 0) &&
        (*end_db_day >= 0) && (*end_db_day < DBE_GetNumberOfDaysOfEI()) &&
        (db_index >= MAX_GRID_PREPARE_STATEMENTS))
    {
        *start_db_day = *end_db_day = db_index = 0;
    }
    return db_index;
}

static STATUS PrepareGRIDTableInsertStatement(
                                UBYTE       *query_buffer,
                                UBYTE       *where_string,
                                USHORT      prepare_index,
                                int         start_db_day,
                                int         end_db_day)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("PrepareGRIDTableInsertStatement");
    DBE_LOG_FN_ENTRY();

    /* If prepared statement not present then prepare and return */
    if ((NULL != f_query_cache.insert_from_event_db_stmt) &&
        (NULL == f_query_cache.insert_from_event_db_stmt[prepare_index]))
    {
        /* Reset the query buffer */
        memset(query_buffer, 0x00, PREPARE_STATEMENT_MAX_LENGTH * sizeof(UBYTE));

        if (IS_SINGLE_DAY_REQUESTED(start_db_day, end_db_day))
        {
            f_query_cache.no_of_db_queried[prepare_index] = 1;
            snprintf(
                (char *)query_buffer,
                PREPARE_STATEMENT_MAX_LENGTH,
                SQL_STMT_INSERT_FROM_SINGLE_DB(start_db_day, where_string));
        }
        else
        {
            f_query_cache.no_of_db_queried[prepare_index] = 2;
            snprintf(
                (char *)query_buffer,
                PREPARE_STATEMENT_MAX_LENGTH,
                SQL_STMT_INSERT_FROM_TWO_DB(start_db_day, where_string));
        }

        /* Preparing Statement for Insert */
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                f_query_cache.db_handle, (char *)query_buffer, -1,
                (sqlite3_stmt **)&(f_query_cache.insert_from_event_db_stmt[prepare_index]),
                NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                        query_buffer, sqlite_status,
                        sqlite3_errmsg(f_query_cache.db_handle)));

            status = ERROR;
        }
        else
        {
            DBE_LOG_INFO1(("stmt_handle: 0x%08X for [%s]",
                f_query_cache.insert_from_event_db_stmt[prepare_index], query_buffer));

            status = OK;
        }
    }
    else
    {
        status = OK;
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

static STATUS PrepareMaxDurationCheckStatement(
                            UBYTE       *query_buffer,
                            UBYTE       *where_string,
                            USHORT      prepare_index,
                            int         start_db_day,
                            int         end_db_day)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("PrepareMaxDurationCheckStatement");
    DBE_LOG_FN_ENTRY();

    if ((NULL != f_query_cache.get_max_duration_events_from_db) &&
        (NULL == f_query_cache.get_max_duration_events_from_db[prepare_index]))
    {
        if (IS_SINGLE_DAY_REQUESTED(start_db_day, end_db_day))
        {
            f_query_cache.no_of_db_queried[prepare_index] = 1;
            snprintf(
                (char *)query_buffer,
                PREPARE_STATEMENT_MAX_LENGTH,
                SQL_STMT_SELECT_MAX_EVENT_TIME_FROM_SINGLE_DB(start_db_day, where_string));
        }
        else
        {
            f_query_cache.no_of_db_queried[prepare_index] = 2;
            snprintf(
                (char *)query_buffer,
                PREPARE_STATEMENT_MAX_LENGTH,
                SQL_STMT_SELECT_MAX_EVENT_TIME_FROM_TWO_DB(start_db_day, where_string));
        }

        /* Preparing Statement for Insert */
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                f_query_cache.db_handle, (char *)query_buffer, -1,
                (sqlite3_stmt **)&(f_query_cache.get_max_duration_events_from_db[prepare_index]),
                NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                        query_buffer, sqlite_status,
                        sqlite3_errmsg(f_query_cache.db_handle)));

            status = ERROR;
        }
        else
        {
            DBE_LOG_INFO1(("stmt_handle: 0x%08X for [%s]",
                f_query_cache.get_max_duration_events_from_db[prepare_index],
                query_buffer));

            status = OK;
        }
    }
    else
    {
        status = OK;
    }
    DBE_LOG_FN_EXIT(status);
    return status;
}

static void AppendWhereConditionBasedOnService(UBYTE *where_string)
{
    USHORT    service_index = 0;
    USHORT    query_length = 0;

    /* Append WHERE string */
    query_length += snprintf((char *)&where_string[query_length],
                         (PREPARE_STATEMENT_MAX_LENGTH - query_length),
                         SQL_WHERE);

    /* Append conditions for the WHERE query */
    for (; service_index < f_query_cache.max_grid_service; service_index++)
    {
        /* Append OR string from second service onwards */
        if (service_index != 0)
        {
            query_length += snprintf((char *)&where_string[query_length],
                                 (PREPARE_STATEMENT_MAX_LENGTH - query_length),
                                 SQL_OR);
        }
        query_length += snprintf((char *)&where_string[query_length],
                                 (PREPARE_STATEMENT_MAX_LENGTH - query_length),
                                 "%s",
                                 EVENT_CONDITION_PER_SERVICE);
    }
}

static void FinalizeGridTableInsertStatement(void)
{
    USHORT statement_index = 0;

    for (; statement_index < MAX_GRID_PREPARE_STATEMENTS; statement_index ++)
    {
        if ((NULL != f_query_cache.insert_from_event_db_stmt) &&
            (NULL != f_query_cache.insert_from_event_db_stmt[statement_index]))
        {
            DP_SQLITE3_FINALIZE(f_query_cache.insert_from_event_db_stmt[statement_index]);
            f_query_cache.insert_from_event_db_stmt[statement_index] = NULL;
        }

        if ((NULL != f_query_cache.get_max_duration_events_from_db) &&
            (NULL != f_query_cache.get_max_duration_events_from_db[statement_index]))
        {
            DP_SQLITE3_FINALIZE(f_query_cache.get_max_duration_events_from_db[statement_index]);
            f_query_cache.get_max_duration_events_from_db[statement_index] = NULL;
        }
    }

    if (NULL != f_query_cache.no_of_db_queried)
    {
        memset(f_query_cache.no_of_db_queried,
               0x00,
               MAX_GRID_PREPARE_STATEMENTS * sizeof(ULONG));
    }
}

static void RegisterWithDBClient(void)
{
    DBC_CLIENT_INFO     client_info = {{0}};

    client_info.callback = (DBC_CallbackFunction)GridClientCallback;
    sprintf((char*)&client_info.name[0], "GRID PACKER");

    (void)DBC_RegisterClient(&client_info, &f_grid_client_handle);
}

static void GridClientCallback(
                DBC_CLIENT_HANDLE   client_handle,
                ULONG               event,
                void *              payload)
{

    DBE_DECLARE_FUNCTION("GridClientCallback");
    DBE_LOG_FN_ENTRY();

    if (event == EVENT_DBE_DB_OPENED)
    {
        DBE_LOG_INFO1(("GridClientCallback: client_handle: 0x%X event: 0x%X",
            client_handle, event));

           /* Attach all the DBs */
        AttachEventDBs( );
    }
    else if ((event == EVENT_DBE_DB_CLOSED)
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        ||(event == EVENT_IBSI_DB_LANG_CHANGE)
#endif
    )
    {
        DBE_LOG_INFO1(("GridClientCallback: client_handle: 0x%X event: 0x%X",
            client_handle, event));

        FinalizeGridTableInsertStatement();

        /* Detach all the DBs attached */
        DetachEventDBs();
    }
    DBE_LOG_FN_EXIT(OK);
}
#ifdef __cplusplus
}
#endif

