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
 *  File Name           : crc_db.c
 *  Author              : D.G. Patel
 *  Creation Date       : 13-Feb-2014
 *
 *  Description         : This file defines functions related to EMD event
 *                        CRC DB related functionalities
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
#include "api_cmm.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "dbengine_api.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "crcommon.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "dbconfig.h"
#include "proggrid.h"

/* Intramodule includes */
#include "crc_db.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_event.h"
#include "db_init.h"
#include "db_client_api.h"
#include "event_cfg.h"
#include "event_log.h"
#include "event_internal.h"
#include "event_db.h"
/*lint +e607 */


/* Create table statement */
#define DBE_CRC_SQL_STMT_CREATE_TABLE \
        "CREATE TABLE IF NOT EXISTS "DP_CRC_TABLE_NAME \
        "(crc_ServiceTriplet_section INTEGER PRIMARY KEY,crc_curr_crc INTEGER);"

/* Insert statement */
#define DBE_CRC_SQL_STMT_INSERT \
        "INSERT OR REPLACE INTO "DP_CRC_TABLE_NAME \
        "(crc_ServiceTriplet_section,crc_curr_crc) VALUES " \
        "(:A,:B);"

/* Select current crc */
#define DBE_CRC_SQL_STMT_SELECT \
        "SELECT crc_curr_crc "\
        "FROM "DP_CRC_TABLE_NAME \
        " WHERE crc_ServiceTriplet_section=:A;"

/* Select current crc */
#define DBE_CRC_SQL_STMT_SELECT_RANGE \
    "SELECT count(*) FROM crc_table "\
    "WHERE crc_ServiceTriplet_section > :A "\
    "AND crc_ServiceTriplet_section < :B AND crc_curr_crc!=0;"

/* Update fields - current crc */
#define DBE_CRC_SQL_STMT_UPDATE \
        "UPDATE "DP_CRC_TABLE_NAME \
        " SET crc_curr_crc=:A" \
        " WHERE crc_ServiceTriplet_section=:B;"

/* Delete all entry related to a service. To be use when a service monitoring for a service is stoped by EPG */
#define DBE_CRC_SQL_STMT_DELETE_SERVICE \
        "DELETE FROM "DP_CRC_TABLE_NAME \
        " WHERE crc_ServiceTriplet_section>=:A AND crc_ServiceTriplet_section<:B;"

#define DBE_CRC_SQL_STMT_DELETE_FIRST_DAY_DATA     \
        "DELETE FROM "DP_CRC_TABLE_NAME \
        " WHERE (crc_ServiceTriplet_section & 65535) <= 63;"

/* This will used during 45 days of event wrap to empty all CRC enteries */
#define DBE_CRC_SQL_STMT_DELETE_ALL \
        "DELETE FROM "DP_CRC_TABLE_NAME";"

#define DBE_CRC_SQL_STMT_REDUCE_SECTION_NUMBER_BY_64 \
        "UPDATE "DP_CRC_TABLE_NAME \
        " SET crc_ServiceTriplet_section  = crc_ServiceTriplet_section - 64;"

/*
    Service ID ------ TSID ----- ONID ---- Subtable No ---- Section No
     16 bits        16 bits     16 bits     4 bits           8 bits
*/

/* define used to generate TRIPLER SECTION WITH SUBTABLE and it should be used only this file
 * here, We have still 4bits free from msb. It is free from 64 - 60 */
#define DBE_CRC_GET_TRIPLET_SECTION(service_id, ts_id, on_id,sub_table_number,section_number) \
                               (( (sqlite_int64)service_id << 44) | \
                                ( (sqlite_int64)ts_id << 28)      | \
                                (on_id << 12) | (sub_table_number << 8) | section_number)

typedef enum _DBE_CRC_STMT_INDEX_
{
    DBE_CRC_STMT_INDEX_INSERT                       = 0,
    DBE_CRC_STMT_INDEX_SELECT                       = 1,
    DBE_CRC_STMT_INDEX_UPDATE                       = 2,
    DBE_CRC_STMT_INDEX_DELETE_SERVICE               = 3,
    DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA        = 4,
    DBE_CRC_STMT_INDEX_DELETE_ALL                   = 5,
    DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64  = 6,
    DBE_CRC_STMT_INDEX_MAX                          = 7
} DBE_CRC_STMT_INDEX;

/* SQL handle & sqlite prepared statments for the CRC DB file */
static sqlite3 *        f_dbe_crc_db_handle;
static sqlite3_stmt *   f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_MAX] = {0};

STATUS DBE_CRC_Init(void)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_OK;
    UBYTE   stmt_index;
    char    temp_buffer[256] = {0};
    char    query_length;

    DBE_DECLARE_FUNCTION("DBE_CRC_Init");
    DBE_LOG_FN_ENTRY();

    sprintf(temp_buffer, "%s%s%s",
            DP_DB_FOLDER_PATH,
            DP_CRC_DB_NAME,
            DP_DB_EXTENSION);
    DBE_LOG_INFO1(("temp_buffer [%s]", temp_buffer));

    /* Create & open CRC DB */
    if (OK != (status = DBE_OpenDBAndSetPragma(
                            temp_buffer,
                            &f_dbe_crc_db_handle,
                            (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                            g_dbe_configurations.db_page_cache_size)))
    {
        DBE_LOG_FATAL(("DBE_OpenDBAndSetPragma(temp_buffer: [%s]) failed with 0x%08X",
                temp_buffer, status));

        status = ERROR;
    }
    /* Create service map table */
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                f_dbe_crc_db_handle,
                                DBE_CRC_SQL_STMT_CREATE_TABLE,
                                NULL, NULL, NULL )))
    {
        DBE_LOG_FATAL(("sqlite3_exec(temp_buffer: [%s], query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, DBE_CRC_SQL_STMT_CREATE_TABLE,
                sqlite_status, sqlite3_errmsg(f_dbe_crc_db_handle)));

        status = ERROR;
    }
    else
    {
        /* Prepare all SQL statments */
        for (stmt_index = 0; stmt_index < DBE_CRC_STMT_INDEX_MAX; stmt_index++)
        {
            memset(temp_buffer, 0x00, sizeof(temp_buffer));
            query_length = 0;
            status = OK;

            switch (stmt_index)
            {
                case DBE_CRC_STMT_INDEX_INSERT:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_INSERT);
                    break;

                case DBE_CRC_STMT_INDEX_SELECT:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_SELECT);
                    break;

                case DBE_CRC_STMT_INDEX_UPDATE:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_UPDATE);
                    break;

                case DBE_CRC_STMT_INDEX_DELETE_SERVICE:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_DELETE_SERVICE);
                    break;

                case DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_DELETE_FIRST_DAY_DATA);
                    break;

                case DBE_CRC_STMT_INDEX_DELETE_ALL:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_DELETE_ALL);
                    break;

                case DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64:
                    query_length = sprintf(temp_buffer, "%s",
                            DBE_CRC_SQL_STMT_REDUCE_SECTION_NUMBER_BY_64);
                    break;

                default:
                    DBE_LOG_FATAL(("Invalid stmt_index: %d", stmt_index));
                    status = ERROR;
                    break;
            }

            if (OK == status)
            {
                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                        f_dbe_crc_db_handle,
                                        temp_buffer,
                                        query_length,
                                        &f_dbe_crc_prepared_stmts[stmt_index],
                                        (void*)0)))
                {
                    DBE_LOG_FATAL(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                            sqlite_status,
                            sqlite3_errmsg(f_dbe_crc_db_handle),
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

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_AddNewEntry(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG           crc)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS    local_status;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite_int64    crc_service_triplet_section = 0;

    DBE_DECLARE_FUNCTION("DBE_CRC_AddNewEntry");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("service_ref: [%d %d %d] section_number: [%d] crc: [%d]",
            service_ref->original_network_id, service_ref->transport_stream_id,
            service_ref->service_id, section_number,crc));

    if (NULL == f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_INSERT])
    {
        DBE_LOG_FATAL(("Insert prepared statment is NULL"));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        crc_service_triplet_section = (sqlite_int64)DBE_CRC_GET_TRIPLET_SECTION(
                                                                service_ref->service_id,
                                                                service_ref->transport_stream_id,
                                                                service_ref->original_network_id,
                                                                sub_table_number,
                                                                section_number);


        /* Table fields starts from value 1 */
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_INSERT],
                                    1,
                                    crc_service_triplet_section)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, service_ref: [%d %d %d] section_number : [%d]) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, service_ref->original_network_id,
                    service_ref->transport_stream_id, service_ref->service_id,section_number, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_INSERT],
                                    2,
                                    (sqlite_int64)crc)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, crc: %lu) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, crc, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_DONE != (sqlite_status = sqlite3_step(f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_INSERT])))
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_INSERT])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_GetCRC(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG *         p_crc )
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   local_status;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite_int64    crc_service_triplet_section = 0;

    DBE_DECLARE_FUNCTION("DBE_CRC_GetCRC");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("service_ref: [%d %d %d] section_number: [%d] crc: [%p]",
            service_ref->original_network_id, service_ref->transport_stream_id,
            service_ref->service_id, section_number,p_crc));

    if (NULL == f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_SELECT])
    {
        DBE_LOG_FATAL(("Select prepared statment is NULL"));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        crc_service_triplet_section = (sqlite_int64)DBE_CRC_GET_TRIPLET_SECTION(
                                                                service_ref->service_id,
                                                                service_ref->transport_stream_id,
                                                                service_ref->original_network_id,
                                                                sub_table_number,
                                                                section_number);


        /* Table fields starts from value 1 */
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_SELECT],
                                    1,
                                    crc_service_triplet_section)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, service_ref: [%d %d %d] section_number : [%d]) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_SELECT, service_ref->original_network_id,
                    service_ref->transport_stream_id, service_ref->service_id,section_number, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            sqlite_status = sqlite3_step(f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_SELECT]);
            if (SQLITE_ROW == sqlite_status)
            {
                *p_crc = sqlite3_column_int64(
                                f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_SELECT],
                                0);
                status = OK;
            }
            else if (SQLITE_DONE == sqlite_status)
            {
                *p_crc = 0;
                status = OK;
            }
            else
            {
                DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                        DBE_CRC_STMT_INDEX_SELECT, sqlite_status,
                        sqlite3_errmsg(f_dbe_crc_db_handle)));

                status = ERROR;
            }

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_SELECT])))
            {
                DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                        DBE_CRC_STMT_INDEX_SELECT, sqlite_status,
                        sqlite3_errmsg(f_dbe_crc_db_handle)));

                status = ERROR;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_UpdateCRC(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG           crc)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   local_status;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite_int64    crc_service_triplet_section = 0;

    DBE_DECLARE_FUNCTION("DBE_CRC_UpdateCRC");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("service_ref: [%d %d %d] section_number: [%d] crc: [%lu]",
            service_ref->original_network_id, service_ref->transport_stream_id,
            service_ref->service_id, section_number,crc));

    if (NULL == f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_UPDATE])
    {
        DBE_LOG_FATAL(("Update prepared statment is NULL"));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        crc_service_triplet_section = (sqlite_int64)DBE_CRC_GET_TRIPLET_SECTION(
                                                                service_ref->service_id,
                                                                service_ref->transport_stream_id,
                                                                service_ref->original_network_id,
                                                                sub_table_number,
                                                                section_number);


        /* Table fields starts from value 1 */
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_UPDATE],
                                        1,
                                        crc)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, crc: %lu) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, crc, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_UPDATE],
                                    2,
                                    (sqlite_int64)crc_service_triplet_section)))
        {

            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, service_ref: [%d %d %d] section_number : [%d]) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_UPDATE, service_ref->original_network_id,
                    service_ref->transport_stream_id, service_ref->service_id,section_number, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_UPDATE])))
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_UPDATE, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_UPDATE])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_INSERT, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_Begin_Transaction(void)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CRC_Begin_Transaction");
    DBE_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                        f_dbe_crc_db_handle,
                                        "BEGIN TRANSACTION",
                                        NULL, NULL, NULL)))
    {
        DBE_LOG_ERROR(("sqlite3_exec('BEGIN TRANSACTION') failed with 0x%08X [%s]",
                sqlite_status, sqlite3_errmsg(f_dbe_crc_db_handle)));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_Commit_Transaction(void)
{
    STATUS  status = ERROR;
    int32_t sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CRC_Commit_Transaction");
    DBE_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                        f_dbe_crc_db_handle,
                                        "COMMIT TRANSACTION",
                                        NULL,NULL, NULL)))
    {
        DBE_LOG_ERROR(("sqlite3_exec('COMMIT TRANSACTION') failed with 0x%08X [%s]",
                sqlite_status, sqlite3_errmsg(f_dbe_crc_db_handle)));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_DeleteFirstDayData(void)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   local_status;
    int32_t         sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CRC_DeleteFirstDayData");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                                f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA])))
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_FIRST_DAY_DATA, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_DeleteAll(void)
{
    STATUS          status = ERROR;
    int32_t         sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CRC_DeleteAll");
    DBE_LOG_FN_ENTRY();

    /* NOTE: Do not take any access lock here, becuase it called from event DB
     *  which takes vacuum access lock before calling this function.
     *  Any access lock would create a deadlock in the flow. */
    if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                            f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_ALL])))
    {
        DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                DBE_CRC_STMT_INDEX_DELETE_ALL, sqlite_status,
                sqlite3_errmsg(f_dbe_crc_db_handle)));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                            f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_ALL])))
    {
        DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                DBE_CRC_STMT_INDEX_DELETE_ALL, sqlite_status,
                sqlite3_errmsg(f_dbe_crc_db_handle)));

        status = ERROR;
    }
    else
    {
        /* TODO: Can perform vacuum to reduce memory fragmentation */
        status = OK;
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_ReduceSectionNumberBy64(void)
{
    STATUS          status = OK;
    SYSTEM_STATUS   local_status;
    int32_t         sqlite_status = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_New_Section_UpdateSectionCRC");
    DBE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                                f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64])))
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(
                                f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_REDUCE_SECTION_NUMBER_BY_64, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}

STATUS DBE_CRC_DeleteSegementCrcData(
                    SERVICE_REF *     service_ref,
                    UBYTE             sub_table_number,
                    UBYTE             section_number,
                    UBYTE             seg_last_sec_no)
{
    SYSTEM_STATUS   local_status;
    STATUS          status = OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite_int64    crc_service_triplet_seg_begin = 0;
    sqlite_int64    crc_service_triplet_seg_end = 0;
    UBYTE           seg_start_section_number = 0;
    UBYTE           seg_end_section_number = 0;

    DBE_DECLARE_FUNCTION("DBE_CRC_DeleteSegementCrcData");
    DBE_LOG_FN_ENTRY();

    /* calculate the start section of a segement */
    seg_start_section_number    = SEGMENT_START_SECTION_NUMBER(section_number);

    /* calculate the end section number of  a segement */
    seg_end_section_number      = ( (seg_start_section_number * MAX_SECTION_IN_SEGEMENT) + MAX_SECTION_IN_SEGEMENT);

    /* check if we have all sections for a segement. if so, deleting crc entry is not required and let it go for CRC update */
    if( (seg_end_section_number -1 ) == seg_last_sec_no )
    {
        DBE_LOG_INFO2(("update is happeninig on completet segement. crc db delete is not required"));
        status = OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(local_status = DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
    {
        DBE_LOG_FATAL(("DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X",
                local_status));

        status = ERROR;
    }
    else
    {
        /* segement got shrinked which means, earlier this segement had all sections and
            now few sections are removed from this segement. hence deleting removed  crc entry from crc_db
        */
        seg_start_section_number = seg_last_sec_no + 1;

        crc_service_triplet_seg_begin = (sqlite_int64)DBE_CRC_GET_TRIPLET_SECTION(
                                                            service_ref->service_id,
                                                            service_ref->transport_stream_id,
                                                            service_ref->original_network_id,
                                                            sub_table_number,
                                                            seg_start_section_number);

        crc_service_triplet_seg_end = (sqlite_int64)DBE_CRC_GET_TRIPLET_SECTION(
                                                            service_ref->service_id,
                                                            service_ref->transport_stream_id,
                                                            service_ref->original_network_id,
                                                            sub_table_number,
                                                            seg_end_section_number);

        /* delete all removed section entries from crc_db */
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_SERVICE],
                                    1,
                                    crc_service_triplet_seg_begin)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, service_ref: [%d %d %d] section_number : [%d]) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_SERVICE, service_ref->original_network_id,
                    service_ref->transport_stream_id, service_ref->service_id,section_number, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_SERVICE],
                                    2,
                                    (sqlite_int64)crc_service_triplet_seg_end)))
        {
            DBE_LOG_ERROR(("sqlite3_bind_int64(stmt_index: %d, crc_service_triplet_seg_end: %lu) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_SERVICE, crc_service_triplet_seg_end, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_DONE != (sqlite_status = sqlite3_step(f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_SERVICE])))
        {
            DBE_LOG_ERROR(("sqlite3_step(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_SERVICE, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_dbe_crc_prepared_stmts[DBE_CRC_STMT_INDEX_DELETE_SERVICE])))
        {
            DBE_LOG_ERROR(("sqlite3_reset(stmt_index: %d) failed with 0x%08X [%s]",
                    DBE_CRC_STMT_INDEX_DELETE_SERVICE, sqlite_status,
                    sqlite3_errmsg(f_dbe_crc_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(local_status = DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE)))
        {
            DBE_LOG_FATAL(("DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_DELETE) failed with 0x%08X",
                    local_status));

            status = ERROR;
        }
    }

    DBE_LOG_FN_EXIT(status);
    return (status);
}


