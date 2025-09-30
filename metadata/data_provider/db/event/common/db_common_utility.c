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
#include "cdbconfig.h"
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
#if ENABLE_INFINITE_UX_SUPPORT
#include "dp_db_service.h"
#endif
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

SYSTEM_STATUS DBE_OpenDBs(
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    STATUS          status = ERROR;
    int32_t         sqlite_status = SQLITE_ERROR;
    uint16_t        db_index = 0;
    uint32_t        sqlite_flags = 0;
    int32_t         query_length;
    char            temp_buffer[128] = {0};

    DBE_DECLARE_FUNCTION("DBE_OpenDBs");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("access_type: %d", access_type));

    /* Open service map table and then attach other event tables */
    return_status = DP_API_STATUS_OK;

    switch (access_type)
    {
        case DBC_DB_ACCESS_TYPE_READ:
            sqlite_flags = SQLITE_OPEN_READONLY;
            break;

        case DBC_DB_ACCESS_TYPE_WRITE:
        case DBC_DB_ACCESS_TYPE_UPDATE:
        case DBC_DB_ACCESS_TYPE_DELETE:
        case DBC_DB_ACCESS_TYPE_VACUUM:
        case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
            sqlite_flags = SQLITE_OPEN_READWRITE;
            break;

        default:
            DBE_LOG_ERROR(("Invalid access type: %d", access_type));
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    /* Prepare the database file name */
    sprintf(temp_buffer, "%s%s%d%s", DP_DB_FOLDER_PATH, DP_EVENT_DB_PREFIX_NAME, 0U, DP_DB_EXTENSION);

    DBE_LOG_INFO1(("db_file_name [%s]", temp_buffer));

    /*
     * IMPORTANT!!! Make sure the database is locked before
     *  making call to this fucntion
     */
    if (!SYSTEM_STATUS_IS_OK(return_status))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    /*TODO: g_dbe_configurations*/
    else if (OK != (status = DBE_OpenDBAndSetPragma(
                                                temp_buffer,
                                                db_handle,
                                                sqlite_flags,
                                                DEFAULT_DB_PAGE_CACHE_SIZE)))
    {
        DBE_LOG_FATAL(("DBE_OpenDBAndSetPragma(db_file_name: [%s]) failed with 0x%08X",
            temp_buffer, status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for (db_index = 1U; db_index < DBE_GetNumberOfDaysOfEI(); db_index++)
        {
            /* Attache other DBs */
                query_length = sprintf(temp_buffer, "ATTACH DATABASE '%s%s%d%s' AS '%s%d'",
                                DP_DB_FOLDER_PATH,
                                DP_EVENT_DB_PREFIX_NAME,
                                db_index,
                                DP_DB_EXTENSION,
                                DP_EVENT_DB_PREFIX_NAME,
                                db_index);
            DBE_LOG_INFO1(("Attach query: [%s]", temp_buffer));

            if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                    temp_buffer,
                                                    NULL,
                                                    NULL,
                                                    NULL)))
            {
                DBE_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
                    temp_buffer, sqlite_status, sqlite3_errmsg(*db_handle)));

                /* Close the db incase of failure */
                (void)DBE_CloseDBs(db_handle);
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
        }
    }

    /* for pcLint warning */
    sqlite_status = sqlite_status;
    status        = status;

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS DBE_DetachAllDbs(sqlite3 ** db_handle )
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    sqlite3_stmt    *pStmt;
    int             rc;
    const char      *zVal1;
    int             nVal1;
    const char      *zVal2;
    int             nVal2;
    UBYTE           db_alias_name[128] = {0};
    UBYTE           sql_query[128] = {0};
    int32_t         sqlite_error = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_DetachAllDbs");
    DBE_LOG_FN_ENTRY();

    /* The "PRAGMA database_list" command returns a list of databases in the
    ** order that they were attached. */
    rc = sqlite3_prepare_v2(*db_handle, "PRAGMA database_list", -1, &pStmt, 0);
	
    if ( rc==SQLITE_OK )
    {
        while ( SQLITE_ROW == sqlite3_step(pStmt) )
        {
            memset(db_alias_name,0x0,sizeof(db_alias_name));
            zVal1 = (const char*)sqlite3_column_text(pStmt, 1);
            nVal1 = sqlite3_column_bytes(pStmt, 1);
            memcpy(db_alias_name, zVal1, nVal1+1);

            DBE_LOG_WARN(("db_alias_name: [%s]",db_alias_name));

            if (strcmp(db_alias_name,"main") && strcmp(db_alias_name,"temp"))
            {
                memset(sql_query,0x0,sizeof(sql_query));
                sprintf((char *)sql_query, "DETACH DATABASE '%s';", db_alias_name);

                DBE_LOG_WARN(("sql_query: [%s]",sql_query));

                if (SQLITE_OK != (sqlite_error =  sqlite3_exec(*db_handle, sql_query, NULL, NULL, NULL)))
                {
                    DBE_LOG_FATAL(("sqlite3_exec(db_handle:[0x%x], 'PRAGMA database_list') failed with 0x%08X [%s]",
                                   db_handle, sqlite_error, sqlite3_errmsg(*db_handle)));
                }
                else
                {
                    DBE_LOG_WARN(("Detached [%s] successfully.",db_alias_name));
                }

            }
        }
        rc = sqlite3_finalize(pStmt);
    }

    if ( rc!=SQLITE_OK )
    {
        return_status = DP_API_STATUS_NOT_OK;
        DBE_LOG_ERROR(("return_status: [%d]",return_status));
    }

    DBE_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBE_CloseDBs(sqlite3 ** db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_error = SQLITE_ERROR;

    DBE_DECLARE_FUNCTION("DBE_CloseDBs");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_WARN(("db_handle: 0x%08X",  *db_handle));

    if(DBE_DetachAllDbs(db_handle) != DP_API_STATUS_OK  )
    {
        DBE_LOG_WARN(("DBE_DetachAllDbs Failed for db_handle[0x%08x]", *db_handle));
    }

    if (SQLITE_OK != (sqlite_error = DPUTIL_SQLITE3_CLOSE_V2(*db_handle)))
    {
        DBE_LOG_WARN(("sqlite3_close(handle: 0x%08x) return 0x%08X" \
            "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
            *db_handle, sqlite_error, sqlite_error));
    }
    else
    {
        *db_handle = NULL;
        return_status = DP_API_STATUS_OK;
    }

    /* for pcLint warning */
    sqlite_error = sqlite_error;

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

#if ENABLE_INFINITE_UX_SUPPORT
STATUS DBE_OpenDBAndSetPragma(
                    const char *    db_file_path,
                    sqlite3 **      db_handle,
                    int             flags,
                    int             cache_size)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;
    char    temp_buffer[64] = {0};
    char    journal_mode_query[DP_JOURNAL_MODE_QUERY_LEN] = {0};
    char    *substring = NULL;

    DBE_DECLARE_FUNCTION("DBE_OpenDBAndSetPragma");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("db_file_path: [%s]", db_file_path));

    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                            db_file_path,
                                            db_handle,
                                            flags,
                                            DP_DB_VFX_IDENTIFIER)))
    {
        if (SQLITE_CANTOPEN == sqlite_status)
        {
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                db_file_path,
                                db_handle,
                                flags | SQLITE_OPEN_CREATE,
                                DP_DB_VFX_IDENTIFIER);
        }

        if (SQLITE_OK != sqlite_status)
        {
            DBE_LOG_FATAL(("sqlite3_open_v2(db_file_path: [%s], flags: 0x%08X) failed with 0x%08X",
                db_file_path, flags, sqlite_status));

            status = ERROR;
        }
    }

    if((EOK == strstr_s((char*)db_file_path, (DP_DB_FOLDER_PATH_LEN + DP_DB_FILE_NAME_LENGTH),
        DP_SERVICE_DB_NAME, DP_DB_FILE_NAME_LENGTH, &substring)) && (substring != NULL)
        && (SQLITE_OK == sqlite_status))
    {
        DP_GET_JOURNAL_MODE_QUERY(journal_mode_query);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                *db_handle,
                                                journal_mode_query,
                                                NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], '%s') failed with 0x%08X [%s]",
                                db_file_path, journal_mode_query, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }

        /* Journal mode failure is not a problem to open in read mode. So, go ahead with further execution. */
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                    "PRAGMA read_uncommitted=true;",
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA read_uncommitted=true;') failed with 0x%08X [%s]",
                                db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
    }

    if (SQLITE_OK == sqlite_status)
    {
        sprintf(temp_buffer, "PRAGMA cache_size=%ld;", (LONG)cache_size);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                        "PRAGMA synchronous=OFF;",
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA synchronous=OFF;') failed with 0x%08X [%s]",
                            db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }

        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                    temp_buffer,
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], %s) failed with 0x%08X [%s]",
                    db_file_path, temp_buffer, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
    /* for pcLint warning */
    sqlite_status = sqlite_status;

    DBE_LOG_FN_EXIT(status);
    return (status);
}
#else
STATUS DBE_OpenDBAndSetPragma(
                    const char *    db_file_path,
                    sqlite3 **      db_handle,
                    int             flags,
                    int             cache_size)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;
    char    temp_buffer[64] = {0};
    char    journal_mode_query[DP_JOURNAL_MODE_QUERY_LEN] = {0};

    DBE_DECLARE_FUNCTION("DBE_OpenDBAndSetPragma");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("db_file_path: [%s]", db_file_path));

    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                            db_file_path,
                                            db_handle,
                                            flags,
                                            DP_DB_VFX_IDENTIFIER)))
    {
        if (SQLITE_CANTOPEN == sqlite_status)
        {
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                db_file_path,
                                db_handle,
                                flags | SQLITE_OPEN_CREATE,
                                DP_DB_VFX_IDENTIFIER);
        }

        if (SQLITE_OK != sqlite_status)
        {
            DBE_LOG_FATAL(("sqlite3_open_v2(db_file_path: [%s], flags: 0x%08X) failed with 0x%08X",
                db_file_path, flags, sqlite_status));

            status = ERROR;
        }
    }

    if (SQLITE_OK == sqlite_status)
    {
        sprintf(temp_buffer, "PRAGMA cache_size=%ld;", (LONG)cache_size);

        DP_GET_JOURNAL_MODE_QUERY(journal_mode_query);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                *db_handle,
                                                journal_mode_query,
                                                NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], '%s') failed with 0x%08X [%s]",
                                db_file_path, journal_mode_query, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }

        /* Journal mode failure is not a problem to open in read mode. So, go ahead with further execution. */

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                        "PRAGMA synchronous=OFF;",
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA synchronous=OFF;') failed with 0x%08X [%s]",
                            db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                    "PRAGMA read_uncommitted=true;",
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA read_uncommitted=true;') failed with 0x%08X [%s]",
                                db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    *db_handle,
                                                    temp_buffer,
                                                    NULL, NULL, NULL)))
        {
            DBE_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], %s) failed with 0x%08X [%s]",
                    db_file_path, temp_buffer, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
    /* for pcLint warning */
    sqlite_status = sqlite_status;

    DBE_LOG_FN_EXIT(status);
    return (status);
}
#endif
