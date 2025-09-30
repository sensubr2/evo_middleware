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
 *  Project Name        : Evolution MetaData
 *  Task/Module Name    : EMD Event
 *  File Name           : db_master.c
 *  Author              : D.G. Patel
 *  Creation Date       : 13-Feb-2014
 *
 *  Description         : This file defines functions related to EMD master
 *                        DB related functionalities
 *
 ******************************************************************************/
/******************** INCLUDES *******************/
/*lint -e607 */

/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "dbengine_api.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "dbconfig.h"
#include "proggrid.h"

/* Intramodule includes */
#include "db_master.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_event.h"
#include "db_init.h"
#include "event_cfg.h"
#include "event_log.h"
#include "event_db.h"
/*lint +e607 */


/* Create table statement */
#define DB_MASTER_SQL_STMT_CREATE_TABLE \
        "CREATE TABLE IF NOT EXISTS "DP_MASTER_TABLE_NAME \
        "(master_key INTEGER PRIMARY KEY, master_value);"

/* Insert statement */
#define DB_MASTER_SQL_STMT_INSERT \
        "INSERT INTO "DP_MASTER_TABLE_NAME \
        "(master_key,master_value) VALUES " \
        "(%d, %d);"

/* Select current crc */
#define DB_MASTER_SQL_STMT_SELECT \
        "SELECT master_value "\
        "FROM "DP_MASTER_TABLE_NAME \
        " WHERE master_key=:A;"

/* Update fields - current crc */
#define DB_MASTER_SQL_STMT_UPDATE \
        "UPDATE "DP_MASTER_TABLE_NAME \
        " SET master_value=:A" \
        " WHERE master_key=:B;"

typedef enum _DB_MASTER_STMT_INDEX_
{
    DB_MASTER_STMT_INDEX_SELECT             = 0,
    DB_MASTER_STMT_INDEX_UPDATE             = 1,

    DB_MASTER_STMT_INDEX_MAX                = 2
} DB_MASTER_STMT_INDEX;

/* SQL handle & sqlite prepared statments for the CRC DB file */
static sqlite3 *        f_db_master_db_handle;
static sqlite3_stmt *   f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_MAX] = {0};

STATUS DB_Master_Init(void)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_OK;
    UBYTE   stmt_index;
    char    temp_buffer[256] = {0};
    char    query_length;

    DBE_DECLARE_FUNCTION("DB_Master_Init");
    DBE_LOG_FN_ENTRY();

    sprintf(temp_buffer, "%s%s%s",
            DP_DB_FOLDER_PATH,
            DP_MASTER_DB_NAME,
            DP_DB_EXTENSION);
    DBE_LOG_INFO1(("temp_buffer [%s]", temp_buffer));

    /* Create & open CRC DB */
    if (OK != (status = DBE_OpenDBAndSetPragma(
                            temp_buffer,
                            &f_db_master_db_handle,
                            (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                            g_dbe_configurations.db_page_cache_size)))
    {
        DBE_LOG_FATAL(("DBE_OpenDBAndSetPragma(temp_buffer: [%s]) failed with 0x%08X",
                temp_buffer, status));

        status = ERROR;
    }
    /* Create service map table */
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                f_db_master_db_handle,
                                                DB_MASTER_SQL_STMT_CREATE_TABLE,
                                                NULL, NULL, NULL )))
    {
        DBE_LOG_FATAL(("sqlite3_exec(temp_buffer: [%s], query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, DB_MASTER_SQL_STMT_CREATE_TABLE,
                sqlite_status, sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else
    {
        /* Add default values for the keys */
        sprintf(temp_buffer, DB_MASTER_SQL_STMT_INSERT, DB_MASTER_KEY_EIT_START_DAY, 0);
        DBE_LOG_INFO1(("temp_buffer [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_db_master_db_handle,
                                                    temp_buffer,
                                                    NULL, NULL, NULL )))
        {
            DBE_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    temp_buffer, sqlite_status, sqlite3_errmsg(f_db_master_db_handle)));

            status = ERROR;
        }
        else
        {
            sprintf(temp_buffer, DB_MASTER_SQL_STMT_INSERT, DB_MASTER_KEY_EIT_STORED_IN_HDD, 0);
            DBE_LOG_INFO1(("temp_buffer [%s]", temp_buffer));

            if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                        f_db_master_db_handle,
                                                        temp_buffer,
                                                        NULL, NULL, NULL )))
            {
                DBE_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                        temp_buffer, sqlite_status, sqlite3_errmsg(f_db_master_db_handle)));

                status = ERROR;
            }
            else
            {

                /* Prepare all SQL statments */
                for (stmt_index = 0; stmt_index < DB_MASTER_STMT_INDEX_MAX; stmt_index++)
                {
                    memset(temp_buffer, 0x00, sizeof(temp_buffer));
                    query_length = 0;
                    status = OK;

                    switch (stmt_index)
                    {
                        case DB_MASTER_STMT_INDEX_SELECT:
                            query_length = sprintf(temp_buffer, "%s",
                                    DB_MASTER_SQL_STMT_SELECT);
                            break;

                        case DB_MASTER_STMT_INDEX_UPDATE:
                            query_length = sprintf(temp_buffer, "%s",
                                    DB_MASTER_SQL_STMT_UPDATE);
                            break;

                        default:
                            DBE_LOG_FATAL(("Invalid stmt_index: %d", stmt_index));
                            status = ERROR;
                            break;
                    }

                    if (OK == status)
                    {
                        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                                f_db_master_db_handle,
                                                                temp_buffer,
                                                                query_length,
                                                                &f_db_master_prepared_stmts[stmt_index],
                                                                (void*)0)))
                        {
                            DBE_LOG_FATAL(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                                    sqlite_status,
                                    sqlite3_errmsg(f_db_master_db_handle),
                                    temp_buffer));

                            status = ERROR;
                        }
                    }

                    if (OK != status)
                    {
                        break;
                    }
                }
            }
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DB_Master_GetAsULONG(
            DB_MASTER_KEY   master_key,
            ULONG *         p_value)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DB_Master_GetAsULONG");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("key: [%d] value: [%p]", master_key, p_value));

    if (NULL == f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_SELECT])
    {
        DBE_LOG_FATAL(("Select prepared statment is NULL"));

        status = ERROR;
    }
    /* Table fields starts from value 1 */
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_SELECT],
                                1,
                                master_key)))
    {
        DBE_LOG_ERROR(("sqlite3_bind_int(stmt_index: %d, key %d) failed with 0x%08X [%s]",
                DB_MASTER_STMT_INDEX_SELECT, master_key, sqlite_status,
                sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else
    {
        sqlite_status = sqlite3_step(f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_SELECT]);
        if (SQLITE_ROW == sqlite_status)
        {
            *p_value = sqlite3_column_int(
                            f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_SELECT],
                            0);
            status = OK;
        }
        else if (SQLITE_DONE == sqlite_status)
        {
            *p_value = 0;
            status = OK;
        }
        else
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DB_MASTER_STMT_INDEX_SELECT, sqlite_status,
                    sqlite3_errmsg(f_db_master_db_handle)));

            status = ERROR;
        }

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_SELECT])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DB_MASTER_STMT_INDEX_SELECT, sqlite_status,
                    sqlite3_errmsg(f_db_master_db_handle)));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DB_Master_UpdateULONG(
            DB_MASTER_KEY   master_key,
            ULONG           value)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DB_Master_UpdateULONG");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("key: [%d] value: %p", master_key, value));

    if (NULL == f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_UPDATE])
    {
        DBE_LOG_FATAL(("Update prepared statment 'DB_MASTER_STMT_INDEX_UPDATE' is NULL"));

        status = ERROR;
    }
    /* Table fields starts from value 1 */
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_UPDATE],
                                1,
                                value)))
    {
        DBE_LOG_ERROR(("sqlite3_bind_int(stmt_index: %d, value: %lu) failed with 0x%08X [%s]",
                DB_MASTER_STMT_INDEX_UPDATE, value, sqlite_status,
                sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_UPDATE],
                                2,
                                master_key)))
    {

        DBE_LOG_ERROR(("sqlite3_bind_int(stmt_index: %d, key : %d) failed with 0x%08X [%s]",
                DB_MASTER_STMT_INDEX_UPDATE, master_key, sqlite_status,
                sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                                    f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_UPDATE])))
    {
        DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                DB_MASTER_STMT_INDEX_UPDATE, sqlite_status,
                sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                    f_db_master_prepared_stmts[DB_MASTER_STMT_INDEX_UPDATE])))
    {
        DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                DB_MASTER_STMT_INDEX_UPDATE, sqlite_status,
                sqlite3_errmsg(f_db_master_db_handle)));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

