/******************************************************************************
*           Copyright (c) 2006       : CISCO
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PVR XTV Interface
*  Task/Module Name    :  Utility Module for X37 catalog update
*  File Name           :  dp_db_util.c
*  Author              :
*  Originated          :
*
*  Description         :  Functionalities for Property and Program updates between XTV/Recorder
                          and PVR DB
*******************************************************************************/

/* Std includes */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>

#include "type.h"
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "memcfg.h"

#ifdef SAM_USED
#include "sam.h"
#endif
#include "deviceman.h"

/* Nvram */
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "pvrxsignup.h"
#include "signup_util.h"
#include "pvr_util.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"
#include "pvr_cfg.h"
#include "pvrwrap_ctlg.h"
#define MAX_EVENT_NAME_LENGTH       (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)

extern STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length);

/* Same client ID as configured in sam.cfg for SQL client */
#define SAM_CLIENT_ID_SQL               16
#define SQL_QUERY_SIZE                  512

#define SQL_STMT_CREATE_TABLE           ("CREATE TABLE if not exists ")
#define COMMA_STR                       (",")

#define INTEGRITY_STATUS_OK             ("ok")
#define INTEGRITY_PREPARE_STMT          ("PRAGMA quick_check;")

#define SQL_STMT_ATTACH_DB              ("ATTACH DATABASE '%s' as signup")

#define SQL_STMT_CREATE_INDEX           ("CREATE INDEX if not exists ")

#define PLANNER_BCK_DB_ALIAS_NAME       "PLNRBK"
#define SIGNUP_BCK_DB_ALIAS_NAME        "SGNPBK"

#define CONTENT_ADVISORY_LENGTH         (8)

#define UPDATE_PLANNER_ADDITIONAL_INFO "UPDATE MAIN.PLANNER \
    SET \
    EVTMED =(SELECT EVTMED FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID), \
    SERMED =(SELECT SERMED FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID), \
    DWLDID = (SELECT DWLDID FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID), \
    INSID = (SELECT INSID FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID), \
    IPEVTTYPE = (SELECT IPEVTTYPE FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    SYNPS = (SELECT SYNPS FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    SHOWID = (SELECT SHOWID FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    SYNMD5 = (SELECT SYNMD5 FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    RMDCI =  (SELECT RMDCI FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    RCIExp = (SELECT RCIExp FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\   
    YoR =  (SELECT YoR FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    LSynps = (SELECT LSynps FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    Actors = (SELECT Actors FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID),\
    Dirtor = (SELECT Dirtor FROM "PLANNER_BCK_DB_ALIAS_NAME".PLANNER WHERE "PLANNER_BCK_DB_ALIAS_NAME".PLANNER.PRGID = MAIN.PLANNER.PRGID)"
#define UPDATE_SIGNUP_ADDITIONAL_INFO "UPDATE MAIN.SIGNUP SET MEDIA = \
    (SELECT MEDIA FROM "SIGNUP_BCK_DB_ALIAS_NAME".SIGNUP WHERE "SIGNUP_BCK_DB_ALIAS_NAME".SIGNUP.AUTOID = MAIN.SIGNUP.AUTOID), \
    SYNFLG = (SELECT SYNFLG FROM "SIGNUP_BCK_DB_ALIAS_NAME".SIGNUP WHERE "SIGNUP_BCK_DB_ALIAS_NAME".SIGNUP.AUTOID = MAIN.SIGNUP.AUTOID)"

#define UPDATE_DELETED_ADDITIONAL_INFO "INSERT INTO MAIN.DELETED SELECT * FROM "PLANNER_BCK_DB_ALIAS_NAME".DELETED"
#define UPDATE_POSTER_ADDITIONAL_INFO "INSERT INTO MAIN.POSTER SELECT * FROM "PLANNER_BCK_DB_ALIAS_NAME".POSTER"
#define UPDATE_SIGNUP_DELETED_ADDITIONAL_INFO "INSERT INTO MAIN.DELETED SELECT * FROM "SIGNUP_BCK_DB_ALIAS_NAME".DELETED"

extern DP_DB_INFO g_reminderdb_info;
extern DP_DB_INFO g_plannerdb_info;
extern DP_DB_INFO g_signup_db_info;

static PVRDB_SQL_HANDLE  *f_combined_db_read_handles;
static PVRDB_SQL_HANDLE  *f_reminder_db_read_handle;

static const char *plnr_bck_file_nam[] = { "plnbk1.db", "plnbk2.db"};
static const char *sgnp_bck_file_nam[] = { "sgnbk1.db", "sgnbk2.db"};


extern SYSTEM_STATUS PrepareTranscodeInsertUpdateStmt(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

static PVRDB_SQL_HANDLE* GetAvailableFreeHandleFromPool(
                                        DBP_DB_TYPE db_type,
                                        DP_DB_INFO  *db_info);
static SYSTEM_STATUS HandleMigration(DBP_DB_TYPE db_type);
static SYSTEM_STATUS GetLastProgramIdFromDB(DVR_SYSTEM_MODE mode, ULONG *last_prog_id);
static SYSTEM_STATUS RestoreLastProgramIdFromDB(DVR_SYSTEM_MODE mode);
#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetLastTranscodeIdFromDB(DVR_SYSTEM_MODE mode, ULONG *last_trans_id);
static SYSTEM_STATUS RestoreLastTranscodeIdFromDB(DVR_SYSTEM_MODE mode);
#endif
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
static SYSTEM_STATUS CreateDBCopyInRAM(DBP_DB_TYPE db_type);
#endif
static SYSTEM_STATUS ImportProgramsFromXTV(DBP_DB_TYPE db_type);
static SYSTEM_STATUS HandleSchemaChangeAndPowerFailure(
                            DBP_DB_TYPE db_type,
                            BOOLEAN is_primary_db_fine,
                            BOOLEAN is_secondary_db_fine);

static SYSTEM_STATUS GetPropNamebyDBType(DBP_DB_TYPE db_type, ULONG filter_type, UBYTE **prop_name);

static SYSTEM_STATUS CheckDBIntegrity(sqlite3 *db_handle);
static SYSTEM_STATUS CreatePlannerSignUpDbHandle(PVRDB_SQL_HANDLE *combined_db_handle,
    const char* planner_db, const char* signup_db, const char* vfx_id);

static SYSTEM_STATUS CreateReminderDbHandle(PVRDB_SQL_HANDLE *reminder_db_handle,
                                                            const char* reminder_db, const char* vfx_id);

static void FillDefaultConfigValue(uint32_t cfg_value, char* cfg_str, int index, int max);

XSTATUS XtvModeCallback(XINIT_MODE_BITMASK mode, XULONG user_data);

DP_DB_INFO* DP_DB_GetDataBaseInfo(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode)
{
    DP_DB_INFO  *db_info = NULL;

    if ((PVRDB_DB_TYPE_PLANNER == db_type) ||
        (PVRDB_DB_TYPE_DELETED == db_type) ||
        (PVRDB_DB_TYPE_POSTER == db_type) ||
        (PVRDB_DB_TYPE_TRANSCODE == db_type))
    {
        /*Don't access via DBP_GetCurrentSystemMode, since during bootup
           initializations this mode may not be properly set*/
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            db_info = &g_reminderdb_info;
        }
        else
        {
            db_info = &g_plannerdb_info;
        }
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if ((PVRDB_DB_TYPE_SIGNUP == db_type)
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        || (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        )
    {
        db_info = &g_signup_db_info;
    }
#endif /* PPVR_SERIES_SUPPORTED */

    return db_info;
}

DP_DB_INFO* DataBaseInfoInit(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode)
{
    DP_DB_INFO  *db_info = NULL;

    db_info = DP_DB_GetDataBaseInfo(db_type, mode);

    if ( NULL != db_info )
    {
        db_info->db_handle[PVRDB_INDEX_PRIMARY] = NULL;
        db_info->db_handle[PVRDB_INDEX_BACKUP] = NULL;
        db_info->insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
        db_info->update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;

#ifdef ENABLE_SYNC_AND_GO
        db_info->trans_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->trans_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
        db_info->trans_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->trans_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
#endif /* ENABLE_SYNC_AND_GO */

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        db_info->deleted_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->deleted_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
        db_info->deleted_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->deleted_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */

        db_info->poster_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->poster_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
        db_info->poster_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->poster_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;

        db_info->update_series_episode_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        db_info->update_series_episode_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;

        db_info->db_state        = PVRDB_STATE_NONE;
        db_info->xtv_user_handle = XINIT_ILLEGAL_HANDLE;
        db_info->db_type         = (ULONG)db_type;
        db_info->read_handle = (PVRDB_SQL_HANDLE*)DP_Malloc(
                                        (sizeof(PVRDB_SQL_HANDLE)) * (g_pvr_configurations.number_of_read_handles));
        memset(db_info->file_name[PVRDB_INDEX_PRIMARY], 0X00, DBP_FILE_NAME_LENGTH);
        memset(db_info->file_name[PVRDB_INDEX_BACKUP], 0X00, DBP_FILE_NAME_LENGTH);
        if( NULL != db_info->read_handle )
        {
            memset(db_info->read_handle,0,(sizeof(PVRDB_SQL_HANDLE)) * (g_pvr_configurations.number_of_read_handles));
        }
    }
    return db_info;
}

static SYSTEM_STATUS CheckDBIntegrity(sqlite3 *db_handle)
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *integrity_stmt = NULL;
    UBYTE *integ_msg = NULL;
    int32_t         sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("CheckDBIntegrity");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_PARAMS(("db_handle: 0x%08X", db_handle));

    if (SQLITE_OK == (sqlite_status = DP_SQLITE3_PREPARE_V2(db_handle, (const char *)INTEGRITY_PREPARE_STMT,
                        strlen(INTEGRITY_PREPARE_STMT), &integrity_stmt, NULL)))
    {
        while (SQLITE_ROW == sqlite3_step(integrity_stmt))
        {
            integ_msg = (UBYTE *)sqlite3_column_text(integrity_stmt, 0);/* Result always will have single column only */
            PVR_LOG_INFO1(("msg [%s]", integ_msg));

            /* checking */
            if ((NULL != integ_msg) &&
                (0 == strcmp((const char *)integ_msg, (const char *)INTEGRITY_STATUS_OK)))
            {
                return_status = DP_API_STATUS_OK;
                break;
            }
        }
        DP_SQLITE3_FINALIZE(integrity_stmt);
    }

    PVR_LOG_FN_EXIT (return_status);
    return return_status;
}

SYSTEM_STATUS DP_DB_ApplyDbProperties(sqlite3 *db_handle)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DP_DB_ApplyDbProperties");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_PARAMS(("db_handle: 0x%08X", db_handle));

    if (DP_API_STATUS_OK != (return_status = DP_DB_ApplyPragma(db_handle)))
    {
        PVR_LOG_FATAL(("DP_DB_ApplyPragma() for db_handle: 0x%08X failed", db_handle));
    }
    else if (DP_API_STATUS_OK != (return_status = DP_DB_ApplyLockingModePragma(db_handle)))
    {
        PVR_LOG_FATAL(("DP_DB_ApplyLockingModePragma() for db_handle: 0x%08X failed", db_handle));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DP_DB_ApplyPragma(sqlite3 *db_handle)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    char *              sqlite_message = NULL;
    char                journal_mode_query[DP_JOURNAL_MODE_QUERY_LEN] = {0};

    PVR_DECLARE_FUNCTION("DP_DB_ApplyPragma");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_PARAMS(("db_handle: 0x%08X", db_handle));

    /* Setting journal_mode=off for planner and signup DBs .
    * With WAL, dctap was not able to access pvr db, sign up db intermittently bcoz of slowness. */

    snprintf(journal_mode_query, DP_JOURNAL_MODE_QUERY_LEN, "PRAGMA journal_mode=%s;", \
                                (const char *)DP_JOURNAL_MODE_OFF);

    PVR_LOG_INFO1(("journal_mode_query: %s", journal_mode_query));

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA read_uncommitted=true;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        PVR_LOG_FATAL(("sqlite3_exec(db_handle: 0x%08X, 'PRAGMA read_uncommitted=true;') "
            "failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA cache_size=100;", /* 1000 to 100 for HDD full case */
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        PVR_LOG_FATAL(("sqlite3_exec(db_handle: 0x%08X, 'PRAGMA cache_size=100;') "
            "failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            journal_mode_query,
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        PVR_LOG_FATAL(("sqlite3_exec(db_handle: 0x%08X, '%s') "
            "failed with 0x%08X [%s]", db_handle, journal_mode_query, sqlite_status, sqlite_message));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA synchronous=NORMAL;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        PVR_LOG_FATAL(("sqlite3_exec(db_handle: 0x%08X, 'PRAGMA synchronous=NORMAL;') "
            "failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DP_DB_ApplyLockingModePragma(sqlite3 *db_handle)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    char *              sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_ApplyLockingModePragma");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_PARAMS(("db_handle: 0x%08X", db_handle));

    /*
     * While performing cache-validation SQLITE tries to read 16byte block from
     * physical database stored in filesystem using xRead() VFS method. When
     * locking mode is NORMAL (default setting) SQLITE relinquishes file-lock
     * on physical database file after every transaction. Now for any subsequent
     * read/write transaction, SQLITE does cache-validation thinking that another
     * process might have modified DB as file-lock is relinquished. Because of
     * this there are so many read hits to physical file-system and it is costing
     * performance on PDL-Lite profiles as USB reads are slow. Reads are even more
     * slower when PDL download in background(sometimes ~1s for 16bytes read).
     * Anyhow XTVFS cannot be accessed by multiple process, for that have to go
     * for ext2 kinda FS, so we are asking SQLITE to take EXCLUSIVE DB lock
     * which avoids relinqusing file-locks and cache-validations.
     */

    if((!strncmp((char *)g_pvr_configurations.storage_format,PVR_DB_STORAGE_TYPE_PERSISTENT_XTVFS,MAX_STORAGE_OPTION_LEN - 1)))
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                db_handle,
                                                "PRAGMA locking_mode=EXCLUSIVE;",
                                                NULL,
                                                NULL,
                                                &sqlite_message)))
        {
            PVR_LOG_FATAL(("sqlite3_exec(db_handle: 0x%08X, 'PRAGMA locking_mode=EXCLUSIVE;') "
                "failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

void DP_DB_SetDBState(DBP_DB_TYPE db_type, PVRDB_STATE state)
{
    /*Don't access via DBP_GetCurrentSystemMode, since during bootup
       initializations this mode may not be properly set*/
    if ((PVRDB_DB_TYPE_PLANNER == db_type) || (PVRDB_DB_TYPE_TRANSCODE == db_type))
    {
        g_plannerdb_info.db_state = state;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        g_signup_db_info.db_state = state;
    }
#endif /* PPVR_SERIES_SUPPORTED */
}

void DP_DB_PrepareCreateTableStatement(char* statement, DP_DB_SCHEMA_PROP *prop,
                ULONG columns, UBYTE *table_name)
{
    ULONG cnt = 0;
    ULONG bytes_written = 0;

    PVR_DECLARE_FUNCTION("DP_DB_PrepareCreateTableStatement");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("Number of columns in DB: %ld", columns));

    bytes_written += sprintf(statement, "%s%s(", SQL_STMT_CREATE_TABLE, table_name);
    for (cnt = 0; cnt < columns; cnt++)
    {
        bytes_written += sprintf(statement+bytes_written, "%s %s", prop[cnt].column_name,
                            PVRUTIL_GetDBDatatypeStr(prop[cnt].sql_datatype));

        if (TRUE == prop[cnt].has_def_value)
        {
            switch(prop[cnt].sql_datatype)

            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:
                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_BOOLEAN:
                case SQL_DATATYPE_INT64:
                case SQL_DATATYPE_BIGINT:
                {
                    bytes_written += sprintf(statement+bytes_written, " DEFAULT %d", (int)prop[cnt].constraint);
                }
                break;

                case SQL_DATATYPE_VARCHAR:
                {
                    bytes_written += sprintf(statement+bytes_written, " DEFAULT %s", (char *)prop[cnt].constraint);
                }
                break;

                case SQL_DATATYPE_BLOB:
                default:
                break;
            }
        }

        bytes_written += sprintf(statement+bytes_written, "%s", COMMA_STR);
    }

    /* To replace the last comma */
    bytes_written--;
    statement[bytes_written] = ')';

    PVR_LOG_INFO1(("\n\n\n ***** SQL_STMT_CREATE_TABLE_PLANNER *****\n\n\n%s",statement));
    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
}

SYSTEM_STATUS DP_DB_CreateIndexes(INDEXING_CFG *indexes, USHORT count, DBP_DB_TYPE db_type,sqlite3 *db_handle)
{
    ULONG               bytes_written = 0;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    UBYTE *             column_name = NULL;
    UBYTE *             table_name = NULL;
    int32_t             sqlite_status = SQLITE_ERROR;
    char                create_index_stmt[PVR_QUERY_SIZE_256] = {'\0'};
    char *              sqlite_message = NULL;
    int32_t             loop_count = 0;
    DP_DB_SCHEMA_PROP * schemaProp = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_CreateIndexes");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(0 == count)
        {
            PVR_LOG_ERROR(("no indexes configured for [%d]", db_type));
            status = DP_API_STATUS_OK;
            break;
        }

        if(!indexes || !db_handle)
        {
            PVR_LOG_ERROR(("NULL pointer indexes [0x%x], db_handle [0x%x]",indexes,db_handle));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        schemaProp = DP_DB_GetSchemaProp(db_type);
        if(!schemaProp)
        {
            PVR_LOG_ERROR(("invalid DB type [%d]", db_type));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        table_name = DP_DB_GetTableName(db_type);
        if(!table_name)
        {
            PVR_LOG_ERROR(("invalid DB type [%d]", db_type));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        for(loop_count =0;loop_count < count; loop_count++)
        {
            if(db_type == indexes[loop_count].db_type)
            {
                column_name = DP_DB_GetPropertyName(db_type,indexes[loop_count].value);
                if(!column_name)
                {
                    PVR_LOG_ERROR(("invalid column index [%ld]", indexes[loop_count].value));
                    continue;
                }
                bytes_written = sprintf(create_index_stmt, "%s%s on %s(%s)", SQL_STMT_CREATE_INDEX, column_name,table_name,column_name);

                if(bytes_written > 0)
                {
                    sqlite_status = sqlite3_exec(db_handle,
                                                    create_index_stmt,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message);
                    if (SQLITE_OK != sqlite_status)
                    {/*ignoring the error. attempting to create all indexes.*/
                        PVR_LOG_FATAL(("CREATE INDEX failed for table [%s] on column [%s] with 0x%08X error[%s]",
                            table_name,column_name,sqlite_status,sqlite_message));
                        sqlite3_free(sqlite_message);
                    }
                }
            }
        }
    } while(0);

    PVR_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS DP_DB_PrepareInsertUpdateStmt(DBP_DB_TYPE type,
                        DVR_SYSTEM_MODE mode,
                        PVRDB_INDEX db_index)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DP_DB_PrepareInsertUpdateStmt");
    PVR_LOG_FN_ENTRY();

    do
    {
        sstatus = PVRPREPAREDQUERY_PrepareWriteStmt(type,
                            mode,
                            db_index,
                            PVRDB_SQL_STMT_TYPE_INSERT);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Preparing insert statement failed status [0x%08X]", sstatus));
            break;
        }

        sstatus = PVRPREPAREDQUERY_PrepareWriteStmt(type,
                            mode,
                            db_index,
                            PVRDB_SQL_STMT_TYPE_UPDATE);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Preparing update statement failed status [0x%08X]", sstatus));
            break;
        }
    } while (FALSE);

    return sstatus;
}

DP_DB_SCHEMA_PROP *DP_DB_GetSchemaProp(DBP_DB_TYPE db_type)
{
    DP_DB_SCHEMA_PROP *db_schema_prop = NULL;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        db_schema_prop = g_pvr_db_schema_prop;
    }
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        db_schema_prop = g_trans_db_schema_prop;
    }
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
    else if (PVRDB_DB_TYPE_DELETED == db_type)
    {
        db_schema_prop = g_deleted_db_schema_prop;
    }
#endif /*RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC*/
    else if (PVRDB_DB_TYPE_POSTER == db_type)
    {
        db_schema_prop = g_poster_db_schema_prop;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        db_schema_prop = g_signup_db_schema_prop;
    }
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        db_schema_prop = g_trans_signup_table_schema_prop;
    }
#endif /* PPVR_SERIES_SUPPORTED */

    return db_schema_prop;
}

ULONG DP_DB_GetSchemaPropCount(DBP_DB_TYPE db_type)
{
    ULONG   db_schema_prop_count = 0;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        db_schema_prop_count = PVRDB_GetPlannerDBPropCount();
    }
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        db_schema_prop_count = PVRDB_GetTranscodeDBPropCount();
    }
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
    if (PVRDB_DB_TYPE_DELETED== db_type)
    {
        db_schema_prop_count = PVRDB_GetDeletedTblDBPropCount();
    }
#endif
    else if (PVRDB_DB_TYPE_POSTER == db_type)
    {
        db_schema_prop_count = PVRDB_GetPosterTblDBPropCount();
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        db_schema_prop_count = SIGNUPDB_GetSignupDBPropCount();
    }
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        db_schema_prop_count = SIGNUPDB_GetTransSignupDBPropCount();
    }
#endif

    return db_schema_prop_count;
}

SYSTEM_STATUS DP_DB_CreateDatabase(DBP_DB_TYPE db_type, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        sstatus = PVRDB_CreateDatabase(DVR_SYSTEM_MODE_PVR, db_index);
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        sstatus = SIGNUPDB_CreateDatabase(DVR_SYSTEM_MODE_PVR, db_index);
    }
#endif

    return sstatus;
}

ULONG DP_DB_GetSchemaVersion(DBP_DB_TYPE db_type)
{
    ULONG   db_version = 0;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        db_version = PVR_DB_SCHEMA_USER_VERSION;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        db_version = SIGNUP_DB_SCHEMA_USER_VERSION;
    }
#endif

    return db_version;
}

PVRDB_SQL_DATATYPE DP_DB_GetSQLDataType(DBP_DB_TYPE db_type, ULONG indx)
{
    return (indx < DP_DB_GetSchemaPropCount(db_type)) ?
            ((DP_DB_SCHEMA_PROP *)DP_DB_GetSchemaProp(db_type))[indx].sql_datatype :
            SQL_DATATYPE_NONE;
}

PVRDB_XTV_DATATYPE DP_DB_GetXTVDataType(DBP_DB_TYPE db_type, ULONG indx)
{
    return (indx < DP_DB_GetSchemaPropCount(db_type)) ?
            ((DP_DB_SCHEMA_PROP *)DP_DB_GetSchemaProp(db_type))[indx].xtv_datatype :
            XTV_DATATYPE_INVALID;
}

LONG DP_DB_GetXTVPropertyID(DBP_DB_TYPE db_type, ULONG pvr_property_id)
{
    return ((DP_DB_SCHEMA_PROP *)DP_DB_GetSchemaProp(db_type))[pvr_property_id].xtv_property_index;
}

UBYTE *DP_DB_GetPropertyName(DBP_DB_TYPE db_type, ULONG prop)
{
    return (prop < DP_DB_GetSchemaPropCount(db_type)) ?
            (UBYTE *)((DP_DB_SCHEMA_PROP *)DP_DB_GetSchemaProp(db_type))[prop].column_name :
            NULL;
}

/* Though it is called db_type as param, that will includes tables in enum */
UBYTE *DP_DB_GetTableName(DBP_DB_TYPE db_type)
{
    UBYTE   *table_name = NULL;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        table_name = (UBYTE *)TABLE_PLANNER;
    }
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        table_name = (UBYTE *)TABLE_TRANSCODE;
    }
    else if (PVRDB_DB_TYPE_DELETED== db_type)
    {
        table_name = (UBYTE *)TABLE_DELETED;
    }
    else if (PVRDB_DB_TYPE_POSTER == db_type)
    {
        table_name = (UBYTE *)TABLE_POSTER;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        table_name = (UBYTE *)TABLE_SIGNUP;
    }
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        table_name = (UBYTE *)TABLE_TRANS_SIGNUP;
    }
#endif

    return table_name;
}

SYSTEM_STATUS DP_DB_AcquireDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_OK;

    if (PVRDB_DB_TYPE_PLANNER == db_type ||
        PVRDB_DB_TYPE_DELETED == db_type ||
        PVRDB_DB_TYPE_POSTER == db_type ||
        PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        sstatus = PVR_AcquireDBAccess(access_type);
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        sstatus = PVR_SignupAcquireDBAccess(access_type);
    }
#endif

    return sstatus;
}

SYSTEM_STATUS DP_DB_ReleaseDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_OK;

    if (PVRDB_DB_TYPE_PLANNER == db_type ||
        PVRDB_DB_TYPE_DELETED == db_type ||
        PVRDB_DB_TYPE_POSTER == db_type ||
        PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        sstatus = PVR_ReleaseDBAccess(access_type);
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        sstatus = PVR_SignupReleaseDBAccess(access_type);
    }
#endif

    return sstatus;
}

BOOLEAN DP_DB_IsXTVProperty(DBP_DB_TYPE db_type, ULONG property_id)
{
    BOOLEAN is_xtv_prop = FALSE;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        is_xtv_prop = (BOOLEAN)g_pvr_db_schema_prop[property_id].is_xtv_prop;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        is_xtv_prop = (BOOLEAN)g_trans_db_schema_prop[property_id].is_xtv_prop;
    }
#endif
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        is_xtv_prop = (BOOLEAN)g_signup_db_schema_prop[property_id].is_xtv_prop;
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        is_xtv_prop = (BOOLEAN)g_trans_signup_table_schema_prop[property_id].is_xtv_prop;
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif

    return is_xtv_prop;
}

ULONG DP_DB_GetCommonDbProperties(DBP_DB_TYPE db_type, ULONG **prop_list)
{
    ULONG prop_list_count = 0;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        prop_list_count = PVRDB_GetCommonXDBProperties(prop_list);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        prop_list_count = TRANSDB_GetCommonTransProperties(prop_list);
    }
#endif

    return prop_list_count;
}

BOOLEAN DP_DB_IsEventAvailableInXDB(_in_ DBP_DB_TYPE db_type, _in_ ULONG prog_id)
{
    BOOLEAN         is_avail        = FALSE;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        is_avail =PVR_WRAP_CTLG_IsEventAvailable(prog_id);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        is_avail = PVRXCTLG_IsEventAvailableInTransDB(prog_id);
    }
#endif

    return is_avail;
}

ULONG DP_DB_GetNumReadHandles(DBP_DB_TYPE db_type)
{
    ULONG   number_of_read_handles = 0;

    if (PVRDB_DB_TYPE_PLANNER == db_type || PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        number_of_read_handles = g_pvr_configurations.number_of_read_handles;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        number_of_read_handles = g_pvr_configurations.number_of_read_handles;
    }
#endif

    return number_of_read_handles;
}

/* To remove the language prefix from DVB string before applying search/sort */
static void convertToUTF8(sqlite3_context *context,
   int argc, sqlite3_value **argv)
{
    char *string_val = NULL;
    uint8_t out_str[MAX_EVENT_NAME_LENGTH] = {0};
    USHORT str_len = 0;
    ULONG dest_actual_length = 0;

    if (argc != 1)
        return;

    string_val = sqlite3_value_text(argv[0]);
    str_len = strlen(string_val);

    if ((NULL != string_val) && ('\0' != string_val[0]))
    {
        /* Exposing result as a string to SQL query if 'DPUTIL_ConvertDVBToUTF8' used */
        DPUTIL_ConvertDVBToUTF8(string_val, str_len, out_str, (MAX_EVENT_NAME_LENGTH - 2), &dest_actual_length);

        sqlite3_result_text(context, out_str, -1, SQLITE_TRANSIENT);
    }
    else
    {
        (void)sqlite3_result_null(context);
    }

    return;
}

/*****************************************************************************
 *  Function Name : DP_DB_CreatePVRDBReadHandle
 *****************************************************************************/
 /*!
 *  \brief          Utility to create a read database handle for planner
 *                  access.
 *  \parameters     DP_DB_INFO* - pvr db info to read db path.
 *                  index - pool index.
 *  \return         SYSTEM_STATUS - available free read handle.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_DB_CreatePVRDBReadHandle(DP_DB_INFO *db_info, UBYTE handle_index)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    int32_t         sql_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("DP_DB_CreatePVRDBReadHandle");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("Enter handle_index[%d]",handle_index));
    do
    {
        if(NULL == db_info)
        {
            PVR_LOG_FATAL(("Invalid parameter, db_info is null"));
            break;
        }

        /*
         * Open db for the given db name in READ_ONLY mode.
         */
        sql_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_info->file_name[PVRDB_INDEX_PRIMARY],
                                     &(db_info->read_handle[handle_index]).db_read_handle,
                                     SQLITE_OPEN_READONLY,
                                     (const char *)db_info->vfx_id);
        if (SQLITE_OK != sql_status)
        {
            PVR_LOG_FATAL(("opn failed(Name[%s],Vfx[%s]) status : 0x%x",
                    db_info->file_name[PVRDB_INDEX_PRIMARY],
                    db_info->vfx_id,
                    sql_status));

            if (NULL != (db_info->read_handle[handle_index]).db_read_handle)
            {
                PVR_LOG_FATAL(("open failed error message [%s] ",
                    sqlite3_errmsg((db_info->read_handle[handle_index]).db_read_handle)));

                DPUTIL_SQLITE3_CLOSE_V2((db_info->read_handle[handle_index]).db_read_handle);
                (db_info->read_handle[handle_index]).db_read_handle = NULL;
            }
            break;
        }
        db_info->read_handle[handle_index].is_db_in_use = FALSE;
        /*
         * Apply DB Properties
         */
        sstatus = DP_DB_ApplyDbProperties(db_info->read_handle[handle_index].db_read_handle);

        sqlite3_create_function(db_info->read_handle[handle_index].db_read_handle,
            "convertToUTF8", 1, SQLITE_ANY, NULL, convertToUTF8, NULL, NULL);


        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Apply properties failed[%s]",db_info->file_name[PVRDB_INDEX_PRIMARY]));
            break;
        }
        sstatus = DP_API_STATUS_OK;
    }while(FALSE);
    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/*****************************************************************************
 *  Function Name : GetAvailableFreeHandleFromPool
 *****************************************************************************/
 /*!
 *  \brief          Utility to find a free read handle from the pool of read handles.
 *  \parameters     DP_DB_INFO* - pvr db info to read db path.
 *  \return         Returns -PVRDB_SQL_HANDLE* - available free read handle.
 *
 *****************************************************************************/
static PVRDB_SQL_HANDLE* GetAvailableFreeHandleFromPool(
                                        DBP_DB_TYPE db_type,
                                        DP_DB_INFO  *db_info)
{
    PVRDB_SQL_HANDLE    *l_pvrdb_handle = NULL;
    PVRDB_SQL_HANDLE    *pvrdb_handle = NULL;
    SYSTEM_STATUS       sstatus = DP_API_STATUS_NOT_OK;
    UBYTE               l_index = DEFAULT_READ_HANDLE_INDEX;
    ULONG               number_of_read_handles = 0;

    PVR_DECLARE_FUNCTION("GetAvailableFreeHandleFromPool");
    PVR_LOG_FN_ENTRY();

    number_of_read_handles = DP_DB_GetNumReadHandles(db_type);

    /*
     * Iterate through the pool of db read handles.
     */
    for(l_index = DEFAULT_READ_HANDLE_INDEX;
            l_index < number_of_read_handles;
            l_index++)
    {
        l_pvrdb_handle = &(db_info->read_handle[l_index]);
        if((l_pvrdb_handle->db_read_handle != NULL )
           && (FALSE == l_pvrdb_handle->is_db_in_use))
        {
            pvrdb_handle = l_pvrdb_handle;
            break;
        }
    }
    /*
     * If not exist, try to create a new one.
     */
    if(NULL  == pvrdb_handle)
    {
        for(l_index = DEFAULT_READ_HANDLE_INDEX; l_index < number_of_read_handles; l_index++)
        {
            l_pvrdb_handle = &(db_info->read_handle[l_index]);
            if(NULL == l_pvrdb_handle->db_read_handle )
            {
                /*
                 * Create a new handle.
                 */
                sstatus = DP_DB_CreatePVRDBReadHandle(db_info,l_index);
                if( sstatus == DP_API_STATUS_OK )
                {
                    pvrdb_handle = &(db_info->read_handle[l_index]);
                    break;
                }
            }
            else if(FALSE == l_pvrdb_handle->is_db_in_use) /*If freed by some other task reuse it*/
            {
                pvrdb_handle = l_pvrdb_handle;
                break;
            }
        }
    }
    if(NULL != pvrdb_handle)
    {
        pvrdb_handle->is_db_in_use = TRUE;
    }

    PVR_LOG(("Exit handle(%p)\n",pvrdb_handle));
    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
    return pvrdb_handle;
}

/*****************************************************************************
 *  Function Name : DP_DB_AcquireReadHandle
 *****************************************************************************/
 /*!
 *  \brief          Acquire PVRDB read handle from the pool of read handles.
 *                  This interface should be used along with PVRDB_ReleaseReadHandle().
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns PVRDB_SQL_HANDLE* - pvr db read handle.
 *
 *****************************************************************************/
PVRDB_SQL_HANDLE* DP_DB_AcquireReadHandle(
                                        DBP_DB_TYPE     db_type,
                                        DVR_SYSTEM_MODE mode)
{
    PVRDB_SQL_HANDLE        *pvrdb_handle    = NULL;
    DP_DB_INFO              *plannerdb_info  = NULL;
    bool                    db_access       = false;

    /*
     * Directly check default read handle, if not exist
     * find a new one otherwise.
     */
    PVR_DECLARE_FUNCTION("DP_DB_AcquireReadHandle");
    PVR_LOG_FN_ENTRY();

     PVR_LOG_INFO3(("Enter mode(%d)", mode));

    do
    {
        /*
         * On boot up when we are in NONE(not in PVR/LIVE) mode,
         * we cannot return handle. So returning NULL.
         */
        if (DVR_SYSTEM_MODE_NONE == mode)
        {
            PVR_LOG_ERROR(("Invalid mode..."));
            break;
        }

        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_READ))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }

        /* sem is acquired */
        db_access = true;

        /* get db for mode */
        plannerdb_info = DP_DB_GetDataBaseInfo(db_type, mode);

        /* db open status */
        if (NULL == plannerdb_info->db_handle[PVRDB_INDEX_PRIMARY])
        {
            PVR_LOG_ERROR(("DB not initialized / opened mode[%d]", mode));
            break;
        }

        pvrdb_handle = GetAvailableFreeHandleFromPool(db_type, plannerdb_info);

    } while (false);

    if (db_access)
    {
        DP_DB_ReleaseDBAccess(db_type, DBC_DB_ACCESS_TYPE_READ);
    }

    PVR_LOG(("pvrdb_andle(%p)",pvrdb_handle));
    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
    return pvrdb_handle;
}

#ifdef PPVR_SERIES_SUPPORTED
void DP_DB_CloseAllPvrSignupReadHandles()
{
    PVRDB_SQL_HANDLE *l_pvrdb_handle = NULL;
    UBYTE            l_index = DEFAULT_READ_HANDLE_INDEX;
    ULONG            number_of_read_handles = 0;

    PVR_DECLARE_FUNCTION("DP_DB_CloseAllPvrSignupReadHandles");
    PVR_LOG_FN_ENTRY();

    number_of_read_handles = g_pvr_configurations.number_of_read_handles;

    if(number_of_read_handles > 0 && f_combined_db_read_handles)
    {
        PVR_LOG(("Max handles [%d]",number_of_read_handles));

        if (DP_API_STATUS_OK == PVR_PvrSignupAcquireDBReadAccess())
        {
            for(l_index = DEFAULT_READ_HANDLE_INDEX; l_index < number_of_read_handles; l_index++)
            {
                l_pvrdb_handle = &(f_combined_db_read_handles[l_index]);
                if(NULL == l_pvrdb_handle->db_read_handle)
                {
                    PVR_LOG(("handle at index[%d] is not yet initialized.",l_index));
                }
                else
                {
                    DPUTIL_SQLITE3_CLOSE_V2(l_pvrdb_handle->db_read_handle);
                    l_pvrdb_handle->db_read_handle = NULL;
                    l_pvrdb_handle->is_db_in_use = FALSE;
                    PVR_LOG(("Closed handle at index[%d]",l_index));
                }
            }

            PVR_PvrSignupReleaseDBReadAccess();
        }
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
}

SYSTEM_STATUS DP_DB_AcquirePvrSignupReadHandle(PVRDB_SQL_HANDLE **db_handle)
{
    PVRDB_SQL_HANDLE *pvrdb_handle    = NULL;
    bool             db_access       = false;
    PVRDB_SQL_HANDLE *l_pvrdb_handle = NULL;
    SYSTEM_STATUS    sstatus = DP_API_STATUS_NOT_OK;
    UBYTE            l_index = DEFAULT_READ_HANDLE_INDEX;
    ULONG            number_of_read_handles = 0;

    /*
     * Directly check default read handle, if not exist
     * find a new one otherwise.
     */
    PVR_DECLARE_FUNCTION("DP_DB_AcquirePvrSignupReadHandle");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(!db_handle)
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            PVR_LOG_ERROR(("NULL handle passed."));
            break;
        }

        /*
         * planner DB and signup DB are only available in
         * 'DVR_SYSTEM_MODE_PVR' mode.
         */
        if(DVR_SYSTEM_MODE_PVR != DBP_GetCurrentSystemMode())
        {
            sstatus = DP_API_STATUS_NOT_SUPPORTED;
            PVR_LOG_ERROR(("System not in PVR mode, cannot proceed."));
            break;
        }

        if (('\0' == g_plannerdb_info.file_name[PVRDB_INDEX_PRIMARY][0])
            || ('\0' == g_signup_db_info.file_name[PVRDB_INDEX_PRIMARY][0]))
        {
            PVR_LOG_ERROR(("planner or signup DB not initialized"));
            break;
        }

        PVR_LOG(("g_plannerdb_info.file_name[PVRDB_INDEX_PRIMARY]=[%s], g_signup_db_info.file_name[PVRDB_INDEX_PRIMARY]=[%s]",\
            g_plannerdb_info.file_name[PVRDB_INDEX_PRIMARY],g_signup_db_info.file_name[PVRDB_INDEX_PRIMARY]));

        number_of_read_handles = g_pvr_configurations.number_of_read_handles;

        PVR_LOG(("number_of_read_handles[%d]",number_of_read_handles));

        if(number_of_read_handles && !f_combined_db_read_handles)
        {
            PVR_LOG(("allocating memory for f_combined_db_read_handles"));
            f_combined_db_read_handles = (PVRDB_SQL_HANDLE*)DP_Malloc(
                                            (sizeof(PVRDB_SQL_HANDLE)) * number_of_read_handles);
            if( NULL == f_combined_db_read_handles )
            {
                PVR_LOG_ERROR(("DP_Malloc failed"));
                break;
            }
            memset(f_combined_db_read_handles,0,(sizeof(PVRDB_SQL_HANDLE)) * number_of_read_handles);
        }

        if (!SYSTEM_STATUS_IS_OK(sstatus = PVR_PvrSignupAcquireDBReadAccess()))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }

        /* sem is acquired */
        db_access = true;

        /*
         * Iterate through the pool of db read handles.
         * If not exist, try to create a new one.
         */
        for(l_index = DEFAULT_READ_HANDLE_INDEX; l_index < number_of_read_handles; l_index++)
        {
            l_pvrdb_handle = &(f_combined_db_read_handles[l_index]);
            if(NULL == l_pvrdb_handle->db_read_handle )
            {
                /*
                 * Create a new handle.
                 */
                sstatus = CreatePlannerSignUpDbHandle(l_pvrdb_handle,
                g_plannerdb_info.file_name[PVRDB_INDEX_PRIMARY],
                g_signup_db_info.file_name[PVRDB_INDEX_PRIMARY],
                g_plannerdb_info.vfx_id);
                if( sstatus == DP_API_STATUS_OK )
                {
                    pvrdb_handle = l_pvrdb_handle;
                    break;
                }
            }
            else if(FALSE == l_pvrdb_handle->is_db_in_use) /*If freed by some other task reuse it*/
            {
                pvrdb_handle = l_pvrdb_handle;
                break;
            }
        }
        if(NULL != pvrdb_handle)
        {
            pvrdb_handle->is_db_in_use = TRUE;
            *db_handle = pvrdb_handle;
            sstatus = DP_API_STATUS_OK;
        }
    } while (false);

    if (db_access && !SYSTEM_STATUS_IS_OK(sstatus = PVR_PvrSignupReleaseDBReadAccess()))
    {
        PVR_LOG_FATAL(("sem release failed"));
    }

    PVR_LOG(("pvrdb_andle(%p), *db_handle(%p)",pvrdb_handle,*db_handle));
    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}
#endif /* PPVR_SERIES_SUPPORTED */
SYSTEM_STATUS DP_DB_AcquireReminderReadHandle(PVRDB_SQL_HANDLE **db_handle)
{
    PVRDB_SQL_HANDLE *reminder_db_handle    = NULL;
    bool             db_access       = false;
    PVRDB_SQL_HANDLE *l_reminder_db_handle = NULL;
    SYSTEM_STATUS    sstatus = DP_API_STATUS_NOT_OK;
    UBYTE            l_index = DEFAULT_READ_HANDLE_INDEX;
    ULONG            number_of_read_handles = 0;

    /*
     * Directly check default read handle, if not exist
     * find a new one otherwise.
     */
    PVR_DECLARE_FUNCTION("DP_DB_AcquireReminderReadHandle");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(!db_handle)
        {
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            PVR_LOG_ERROR(("NULL handle passed."));
            break;
        }

        /*
         * reminder DB is only available in
         * 'DVR_SYSTEM_MODE_LIVE' mode.
         */
        if(DVR_SYSTEM_MODE_LIVE != DBP_GetCurrentSystemMode())
        {
            sstatus = DP_API_STATUS_NOT_SUPPORTED;
            PVR_LOG_ERROR(("System not in LIVE mode, cannot proceed."));
            break;
        }

        if ('\0' == g_reminderdb_info.file_name[PVRDB_INDEX_PRIMARY][0])
        {
            PVR_LOG_ERROR(("reminder DB not initialized"));
            break;
        }

        PVR_LOG_INFO1(("g_reminderdb_info.file_name[PVRDB_INDEX_PRIMARY]=[%s]",
                             g_reminderdb_info.file_name[PVRDB_INDEX_PRIMARY]));

        number_of_read_handles = g_pvr_configurations.number_of_read_handles;

        PVR_LOG_INFO1(("number_of_read_handles[%d]",number_of_read_handles));

        if (number_of_read_handles && !f_reminder_db_read_handle)
        {
            PVR_LOG(("allocating memory for f_reminder_db_read_handle"));
            f_reminder_db_read_handle = (PVRDB_SQL_HANDLE *)DP_Malloc(
                            number_of_read_handles * sizeof(PVRDB_SQL_HANDLE));
            if (NULL == f_reminder_db_read_handle)
            {
                PVR_LOG_ERROR(("DP_Malloc failed"));
                break;
            }
            memset_s(f_reminder_db_read_handle,
                    (number_of_read_handles * sizeof(PVRDB_SQL_HANDLE)),
                    0,
                    (number_of_read_handles * sizeof(PVRDB_SQL_HANDLE)));
        }

        if (!SYSTEM_STATUS_IS_OK(sstatus = PVR_ReminderAcquireDBReadAccess()))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }

        /* sem is acquired */
        db_access = true;
        /*
         * Iterate through the pool of db read handles.
         * If not exist, try to create a new one.
         */
        for(l_index = DEFAULT_READ_HANDLE_INDEX; l_index < number_of_read_handles; l_index++)
        {
            l_reminder_db_handle = &(f_reminder_db_read_handle[l_index]);
        if(NULL == l_reminder_db_handle->db_read_handle )
        {
            /*
             * Create a new handle.
             */
            sstatus = CreateReminderDbHandle(l_reminder_db_handle,
            g_reminderdb_info.file_name[PVRDB_INDEX_PRIMARY],
            g_reminderdb_info.vfx_id);
            if( sstatus == DP_API_STATUS_OK )
            {
                PVR_LOG_INFO3((" CreateReminderDbHandle Success"));
                PVR_LOG_INFO1((" l_reminder_db_handle[0x%x]",l_reminder_db_handle));
                reminder_db_handle = l_reminder_db_handle;
                PVR_LOG_INFO1((" reminder_db_handle[0x%x]",reminder_db_handle));
                    break;
            }
            else
            {
                PVR_LOG_INFO1((" CreateReminderDbHandle() sstatus Failed"));
            }
        }
        else if(FALSE == l_reminder_db_handle->is_db_in_use) /*If freed by some other task reuse it*/
        {
            reminder_db_handle = l_reminder_db_handle;
            break;
        }

        }

        if(NULL != reminder_db_handle)
        {
            reminder_db_handle->is_db_in_use = TRUE;
            *db_handle = reminder_db_handle;
            sstatus = DP_API_STATUS_OK;
        }

    }while (false);

    if (db_access && !SYSTEM_STATUS_IS_OK(sstatus = PVR_ReminderReleaseDBReadAccess()))
    {
        PVR_LOG_FATAL(("sem release failed"));
    }

    PVR_LOG(("reminder_db_handle(%p), *db_handle(%p)",reminder_db_handle,*db_handle));
    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}


static SYSTEM_STATUS CreatePlannerSignUpDbHandle(PVRDB_SQL_HANDLE *combined_db_handle,
                                                            const char* planner_db, const char* signup_db, const char* vfx_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    int32_t       sql_status = SQLITE_ERROR;
    char          sql_stmt[PVR_QUERY_SIZE_128] = {0};
    int32_t       snprint_count = 0;

    DIAG_DECLARE_FUNCTION(("CreatePlannerSignUpDbHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sql_status = DP_SQLITE3_SQLITE3_OPEN_V2(planner_db,
                &combined_db_handle->db_read_handle,
                SQLITE_OPEN_READONLY,
                vfx_id);
    if (SQLITE_OK != sql_status)
    {
        PVR_LOG_ERROR(("Planner Open failed status : 0x%x", sql_status));

        if (NULL != combined_db_handle->db_read_handle)
        {
            PVR_LOG_ERROR(("open failed Planner error message [%s] ",
            sqlite3_errmsg(combined_db_handle->db_read_handle)));

            DPUTIL_SQLITE3_CLOSE_V2(combined_db_handle->db_read_handle);
            combined_db_handle->db_read_handle = NULL;
        }
    }
    else
    {
        PVR_LOG_INFO3(("Planner Open success status : 0x%x", sql_status));
        if((snprint_count = snprintf(sql_stmt,PVR_QUERY_SIZE_128,SQL_STMT_ATTACH_DB,signup_db)) < 0
            || snprint_count > PVR_QUERY_SIZE_128)
        {
            PVR_LOG_ERROR(("sprintf failed snprint_count [%d]",snprint_count));
        }
        else if(SQLITE_OK != sqlite3_exec(combined_db_handle->db_read_handle, sql_stmt, NULL, NULL, NULL))
        {
            PVR_LOG_ERROR(("Attaching sign up db failed \n"));

           if (NULL != combined_db_handle->db_read_handle)
            {
                PVR_LOG_ERROR(("open failed Planner error message [%s] ",
                    sqlite3_errmsg(combined_db_handle->db_read_handle)));

                DPUTIL_SQLITE3_CLOSE_V2(combined_db_handle->db_read_handle);
                combined_db_handle->db_read_handle = NULL;
            }
        }
        else
        {
            PVR_LOG_INFO3(("Attaching sign up db Success"));
            sstatus = DP_DB_ApplyDbProperties(combined_db_handle->db_read_handle);
            if (DP_API_STATUS_OK != sstatus)
            {
                PVR_LOG_ERROR(("Apply properties failed"));
            }
            sstatus = DP_API_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, sstatus);
    return sstatus;
}
static SYSTEM_STATUS CreateReminderDbHandle(PVRDB_SQL_HANDLE *reminder_db_handle,
                                                            const char* reminder_db, const char* vfx_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    int32_t       sql_status = SQLITE_ERROR;
    char          sql_stmt[PVR_QUERY_SIZE_128] = {0};
    int32_t       snprint_count = 0;

    DIAG_DECLARE_FUNCTION(("CreateReminderDbHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sql_status = DP_SQLITE3_SQLITE3_OPEN_V2(reminder_db,
                &reminder_db_handle->db_read_handle,
                SQLITE_OPEN_READONLY,
                vfx_id);
    if (SQLITE_OK != sql_status)
    {
        PVR_LOG_ERROR(("Reminder DB Open failed status : 0x%x", sql_status));

        if (NULL != reminder_db_handle->db_read_handle)
        {
            PVR_LOG_ERROR(("open failed reminder error message [%s] ",
            sqlite3_errmsg(reminder_db_handle->db_read_handle)));

            DPUTIL_SQLITE3_CLOSE_V2(reminder_db_handle->db_read_handle);
            reminder_db_handle->db_read_handle = NULL;
        }
    }
    else
    {
        PVR_LOG_INFO1((" reminder_db_handle->db_read_handle[0x%x]",reminder_db_handle->db_read_handle));
        sstatus = DP_DB_ApplyDbProperties(reminder_db_handle->db_read_handle);
        if (DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_ERROR(("Apply properties failed"));
        }
        sstatus = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, sstatus);
    return sstatus;
}

/*****************************************************************************
 *  Function Name : PVRDB_AcqireReadHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to release PVRDB read handle which is acquired.
 *                  by the method PVRDB_AcqireReadHandle().
 *  \parameters     PVRDB_SQL_HANDLE* - pvr db read handle to be released.
 *  \return         Returns -None
 *
 *****************************************************************************/

void DP_DB_ReleaseReadHandle(DBP_DB_TYPE db_type, PVRDB_SQL_HANDLE* pvrdb_sql_handle)
{
    PVR_DECLARE_FUNCTION("PVRDB_ReleaseReadHandle");

    /* To avoid warning, since Acquire handle interface are needing this
        info, let this argument be here, in future it may be useful */
    db_type = db_type;

    if(NULL != pvrdb_sql_handle)
    {
        pvrdb_sql_handle->is_db_in_use = FALSE;
        PVR_LOG(("PVRDB_ReleaseReadHandle(%p)",pvrdb_sql_handle));
    }
}

/*****************************************************************************
 *  Function Name : DP_DB_CreateFilterForProgID
 *****************************************************************************/
 /*!
 *  \brief          Interface to apply filter property.
 *  \return         Returns -SYSTEM_STATUS
 *
 *****************************************************************************/
 SYSTEM_STATUS DP_DB_CreateFilterForProgID(_in_ DBP_DB_TYPE db_type,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_PROPERTY *filter_prop,
                                _in_ ULONG program_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DP_DB_CreateFilterForProgID");
    PVR_LOG_INFO1(("DP_DB_CreateFilterForProgID"));

    if (filter_content_element && filter_prop)
    {
        /* Fill Filter properties */
        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            filter_prop[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        }
#ifdef ENABLE_SYNC_AND_GO
        else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
        {
            filter_prop[0].pvr_property_id = EMD_TRANSCODE_PROP_TRANSCODEID;
        }
#endif
        filter_prop[0].property_value.integer_value = program_id;
        filter_content_element->num_of_properties = 1;
        filter_content_element->content_property = filter_prop;
        status = DP_API_STATUS_OK;
    }

    return status;
}

/*****************************************************************************
 *  Function Name : DP_DB_GetPropertyID
 *****************************************************************************/
 /*!
 *  \brief          to get emd prop. id
 *  \return         Returns -SYSTEM_STATUS
 *
 *****************************************************************************/
 ULONG DP_DB_GetPropertyID(_in_ DBP_DB_TYPE db_type, ULONG xtv_property_id)
{
    USHORT cnt = 0xFFFF;

    PVR_DECLARE_FUNCTION("DP_DB_GetPropertyID");
    PVR_LOG_INFO1(("DP_DB_GetPropertyID DBTYPE[%d] XTVPROP[%d]\n", db_type, xtv_property_id));

    /* TODO:: Need to generalised...*/
    if (xtv_property_id != XCATALOG_PROP_ILLEGAL)
    {
        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            return PVRDB_GetPvrPropertyID(xtv_property_id);
        }
#ifdef PPVR_SERIES_SUPPORTED
        else if (PVRDB_DB_TYPE_SIGNUP == db_type)
        {
            return SIGNUPDB_GetSignupPvrPropertyID(xtv_property_id);
        }
#endif
#ifdef ENABLE_SYNC_AND_GO
        else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
        {
            return PVRDB_GetTransPropertyID(xtv_property_id);
        }
#endif
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
        {
            /* As Transcode signup properties doesn't have any xtv reference */
            return xtv_property_id;
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        else
        {
            PVR_LOG_INFO1(("DP_DB_GetPropertyID INVALID DBTYPE[%d] XTVPROP[%d]\n", db_type));
        }
    }

    return cnt;
}

SYSTEM_STATUS DP_DB_UpdateContent(_in_ DBP_DB_TYPE db_type,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        status = DBP_UpdatePVRContent(filter_content_element,
                              update_content_element, num_of_contents);
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        status = DBP_UpdateTranscodeContent(filter_content_element,
                          update_content_element, num_of_contents);
    }
#endif /* ENABLE_SYNC_AND_GO */
#ifdef PPVR_SERIES_SUPPORTED
    else if ((PVRDB_DB_TYPE_SIGNUP == db_type)
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        || (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    )
    {
        status = PVRQUERY_SignupUpdateContent(db_type,
                                    filter_content_element,
                                    update_content_element);
    }
#endif /* PPVR_SERIES_SUPPORTED */

    return status;
}

SYSTEM_STATUS DP_DB_GetContent(DBP_DB_TYPE db_type,
                             _in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DP_DB_GetContent");
    PVR_LOG_FN_ENTRY();

    content_request->db_type = db_type;
    if ((db_type == PVRDB_DB_TYPE_PLANNER) || (db_type == PVRDB_DB_TYPE_TRANSCODE))
    {
        status = DBP_GetContent(content_request, content_result);
    }

    PVR_LOG_INFO1(("DP_DB_GetContent: INDEX[%d] STATUS[0x%x]", status));
    PVR_LOG_FN_EXIT (status);
    return status;
}

SYSTEM_STATUS DP_DB_GetPrimaryPropIDFromTableType(
                        DBP_DB_TYPE db_type,
                        ULONG prog_id,
                        ULONG *prop_id)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DP_DB_GetPrimaryPropIDFromTableType");
    PVR_LOG_FN_ENTRY();

    if((db_type != PVRDB_DB_TYPE_MAX) && (prop_id != NULL))
    {
        if(db_type == PVRDB_DB_TYPE_PLANNER)
        {
             *prop_id = EMD_PLANNER_PROP_PROGRAMID;
        }
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        else if(db_type == PVRDB_DB_TYPE_DELETED)
        {
             *prop_id = EMD_DELETED_PROP_PROGRAMID;
        }
#endif
        else if (db_type == PVRDB_DB_TYPE_POSTER)
        {
            *prop_id = EMD_POSTER_PROP_PROGRAMID;
        }
#ifdef ENABLE_SYNC_AND_GO
        else if(db_type == PVRDB_DB_TYPE_TRANSCODE)
        {
            *prop_id = EMD_TRANSCODE_PROP_TRANSCODEID;
        }
#endif
#if PPVR_SERIES_SUPPORTED
        else if(db_type == PVRDB_DB_TYPE_SIGNUP)
        {
            *prop_id = EMD_SIGNUP_PROP_AUTO_ID;
        }
        else if(db_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
        {
            if((prog_id != DBP_PROG_ID_PLANNER_OFFSET) && (prog_id < DBP_TRANS_ID_TRANSCODE_OFFSET))
            {
                *prop_id = EMD_TRANS_SIGNUP_PROP_SRC_ID;
            }
            else
            {
                *prop_id = EMD_TRANS_SIGNUP_PROP_TRANS_ID;
            }
        }
#endif /* PPVR_SERIES_SUPPORTED */
        sstatus = DP_API_STATUS_OK;

        PVR_LOG_INFO2(("db_type[%d],prop_id[%d]",db_type,*prop_id));
    }
    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}


#if IS_DVRLITE_OR_PVR
XSTATUS XtvModeCallback(XINIT_MODE_BITMASK mode, XULONG user_data)
{

    SYSTEM_STATUS sys_status = DP_API_STATUS_OK;
    XSTATUS stat = XSTATUS_ERROR;
    DEVICEMAN_POWER_STATE power_state = E_DEVICEMAN_POWER_STATE_UNDEF;

    PVR_DECLARE_FUNCTION("XtvModeCallback");
    PVR_LOG_FN_ENTRY();

#if IS_DVRLITE
    /* There is a change in  mode from pvr to live */
    /* USB safe removal is happening, so shutdown pvr.db */
    /* We need to close the xcatalog handles right here, otherwise catalog calls will fail */

    if ((mode == (XINIT_MODE_BITMASK)XINIT_MODE_LIVE_ONLY) &&
        (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode()))
    {
        /* Uninitializing the XTV booking */
        sys_status = PVRXCTLG_CloseXTVCatalogs();

        if (sys_status == DP_API_STATUS_OK) {
            /* code */
            sys_status =  PVRXTVUTIL_UninitializeBooking();
        }
    }

#endif
    if (mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    {
        /*
         * [a] When the STB boots or [b] switches from Live_Mode to PVR_Mode, update the power_state by fetching from DeviceMan.
         * If the power_state is returned as "OFF" - due to spin down or other reasons, it will be dynamically updated from DeviceMan_Callback later.
         */
        if ( (XSTATUS_OK == (stat = DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1, &power_state))) && (E_DEVICEMAN_POWER_STATE_ON == power_state) )
        {
            DBP_SetStorageState(TRUE);
        }
    }

    PVR_LOG_FN_EXIT(sys_status);
    return ((sys_status == DP_API_STATUS_OK)? XSTATUS_OK:XSTATUS_ERROR);

}

SYSTEM_STATUS DP_DB_OpenDBAndApplyPragma(const char *file_name,
                                                sqlite3 **db_handle,
                                                int flags,
                                                const char *vfx_id)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("DP_DB_OpenDBAndApplyPragma");
    PVR_LOG_FN_ENTRY();

    sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(file_name, db_handle, flags, vfx_id);
    if (SQLITE_OK == sqlite_status)
    {
        sstatus = DP_DB_ApplyDbProperties(*db_handle);
        sstatus |= CheckDBIntegrity(*db_handle);
        if (DP_API_STATUS_OK != sstatus)
        {
            DPUTIL_SQLITE3_CLOSE_V2(*db_handle);
            *db_handle = NULL;
        }
    }
    else
    {
        /* FATAL */
        sstatus = DP_API_STATUS_NOT_OK;
        if (NULL != *db_handle)
        {
            PVR_LOG_FATAL(("Sqlite open Error [%s] ", sqlite3_errmsg(*db_handle)));
            DPUTIL_SQLITE3_CLOSE_V2(*db_handle);
            *db_handle = NULL;
        }
    }

    PVR_LOG_INFO1(("file_name[%s] vfx_id[%s] sstatus[0x%x] sqlite_status[%d] ",
        file_name, vfx_id, sstatus, sqlite_status));
    return sstatus;
}

SYSTEM_STATUS DP_DB_OpenDBs(DBP_DB_TYPE db_type,
                        BOOLEAN *is_primary_db_fine,
                        BOOLEAN *is_secondary_db_fine)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *db_info = NULL;
    PVRDB_INDEX     db_index = PVRDB_INDEX_MAX;

    PVR_DECLARE_FUNCTION("DP_DB_OpenDBs");
    PVR_LOG_FN_ENTRY();

    db_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    if( NULL == db_info )
    {
        PVR_LOG_FATAL(("db_info is NULL"));
        return DP_API_STATUS_NOT_OK;
    }
    else
    {
        PVR_LOG_INFO1(("PRIMARY: db_handle[0x%x] file name[%s] BACKUP: db_handle[0x%x] file name[%s]",
            db_info->db_handle[PVRDB_INDEX_PRIMARY], db_info->file_name[PVRDB_INDEX_PRIMARY],
            db_info->db_handle[PVRDB_INDEX_BACKUP], db_info->file_name[PVRDB_INDEX_BACKUP]));

        for(db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
        {
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
            if(PVRDB_INDEX_RAM_COPY == db_index)
            {
                /* RAM copy of DB will be created and opened by CreateDBCopyInRAM() in HandleRollForward() */
                continue;
            }
#endif
            sys_status = DP_DB_OpenDBAndApplyPragma((const char *)db_info->file_name[db_index],
                                        &(db_info->db_handle[db_index]),
                                        (SQLITE_OPEN_READWRITE),
                                        (const char *)db_info->vfx_id);
             if(DP_API_STATUS_OK == sys_status)
             {
                 if(PVRDB_INDEX_PRIMARY == db_index)
                 {
                       *is_primary_db_fine = TRUE;
                 }
                 else if(PVRDB_INDEX_BACKUP == db_index)
                 {
                      *is_secondary_db_fine = TRUE;
                 }
                 PVR_LOG_INFO1(("db_index[%d], is_primary_db_fine[%d] is_secondary_db_fine[%d]",
                     db_index, *is_primary_db_fine, *is_secondary_db_fine));

                 break; /* To not to open both DBs at a time */
             }
        }

        /* DBs may or may not be there to open, so return status can be OK,
            caller has to work only based on which DB is fine. */
        sys_status = DP_API_STATUS_OK;
    }

    return sys_status;
}

SYSTEM_STATUS DP_DB_FlushAndCreateDB(DBP_DB_TYPE db_type, PVRDB_INDEX db_index)
{
#ifdef SAM_USED
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *db_info = NULL;
    SAM_STATUS      sam_status = SAM_ERROR;
    XBOOL           is_dir = XFALSE;
    char            *storage_format = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_FlushAndCreateDB");
    PVR_LOG_FN_ENTRY();

    db_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        storage_format = (char *)g_pvr_configurations.storage_format;
    }
    else
    {
        storage_format = (char *)g_signup_configurations.storage_format;
    }
    if(((!strncmp(storage_format,
                PVR_DB_STORAGE_TYPE_PERSISTENT_XTVFS,
                MAX_STORAGE_OPTION_LEN-1)) || (!strncmp(storage_format,
                PVR_DB_STORAGE_TYPE_PERSISTENT_EXT2,
                MAX_STORAGE_OPTION_LEN-1)))
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        && (db_index != PVRDB_INDEX_RAM_COPY)
#endif
     )
    {
        /* SAM_Delete is not returning proper error status when it doesn't find
            the file which was given for deletion. Rather it throws only
            SAM_ERROR. Hence this work around is implemented to cover that
            scenario */
        sam_status = SAM_IsDir(SAM_CLIENT_ID_SQL,
                        (XCHAR *)db_info->file_name[db_index], &is_dir);
        if (SAM_OK == sam_status)
        {
            sam_status = SAM_Delete(SAM_CLIENT_ID_SQL, (XCHAR *)db_info->file_name[db_index]);
            if (SAM_OK == sam_status)
            {
                sstatus = DP_API_STATUS_OK;
            }
            else
            {
                PVR_LOG_FATAL(("SAM_Delete() Failed!!!! sam_status[%d]", sam_status));
                sstatus = DP_API_STATUS_NOT_OK;
            }
        }
        else if (SAM_NOENT == sam_status)
        {
            PVR_LOG_INFO1(("SAM_IsDir() returned SAM_NOENT, so no need to delete", sam_status));
            sstatus = DP_API_STATUS_OK;
        }
        else
        {
            PVR_LOG_FATAL(("SAM_IsDir() Failed!!!! sam_status[%d]", sam_status));
            sstatus = DP_API_STATUS_NOT_OK;
        }
    }
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
    else if(db_index == PVRDB_INDEX_RAM_COPY)
    {
        sstatus = DP_API_STATUS_OK;
    }
#endif

    if (DP_API_STATUS_OK == sstatus)
    {
        PVR_LOG_INFO1(("Create database[%s]", db_info->file_name[db_index]));
        sstatus = DP_DB_CreateDatabase(db_type, db_index);
    }

    PVR_LOG_INFO1(("file_name[%s] sam_status[%d] sstatus[0x%x] ",
        db_info->file_name[db_index], sam_status, sstatus));
#else
     SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
     PVR_LOG_FATAL(("For EXT2 Implemention required Failed sstatus[0x%x]", sam_status));
#endif
    return sstatus;
}

SYSTEM_STATUS DP_DB_FlushAndCreateDBs(DBP_DB_TYPE type)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    ULONG           cnt = 0;

    for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
    {
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if(PVRDB_INDEX_RAM_COPY == cnt)
        {
            /* RAM copy of DB will be created and opened in HandleRollForward() */
            continue;
        }
#endif

        sstatus |= DP_DB_FlushAndCreateDB(type, cnt);
    }

    return sstatus;
}

SYSTEM_STATUS DP_DB_CopyDatabase(sqlite3 *db_handle_from, sqlite3 *db_handle_to)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    sqlite3_backup  *bkp = NULL;
    int             sqlite_status_to = 0;
    int             sqlite_status_from = 0;

    PVR_DECLARE_FUNCTION("DP_DB_CopyDatabase");
    PVR_LOG_FN_ENTRY();

    bkp = sqlite3_backup_init(db_handle_to, "main", db_handle_from, "main");
    PVR_LOG_INFO1(("db_handle_to[0x%x], db_handle_from[0x%x], bkp[0x%x]",
        db_handle_to, db_handle_from, bkp));
    if (NULL != bkp)
    {
        (void) sqlite3_backup_step(bkp, -1);
        (void) sqlite3_backup_finish(bkp);
    }

    sqlite_status_to = sqlite3_errcode(db_handle_to);
    PVR_LOG_INFO1(("db_handle[0x%x] sqlite_status[0x%x] %s",
        db_handle_to, sqlite_status_to,sqlite3_errmsg(db_handle_to)));

    sqlite_status_from = sqlite3_errcode(db_handle_from);
    PVR_LOG_INFO1(("db_handle[0x%x] sqlite_status[0x%x] %s",
        db_handle_from, sqlite_status_from,sqlite3_errmsg(db_handle_from)));

    if (sqlite_status_to || sqlite_status_from)
    {
        sstatus = DP_API_STATUS_NOT_OK;
    }

    return sstatus;
}

SYSTEM_STATUS DP_DB_ApplyUserVersion(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    DP_DB_INFO      *db_info = NULL;
    PVRDB_INDEX     cnt;
    UBYTE           *err_msg = NULL;
    UBYTE           *sql_query = NULL;
    ULONG           query_length = 0;
    ULONG           query_max_length = PVR_QUERY_SIZE_256;
    ULONG           db_version = 0;

    PVR_DECLARE_FUNCTION("DP_DB_ApplyUserVersion");
    PVR_LOG_FN_ENTRY();

    db_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    /* Version settings will be used for only PVR mode */
    db_version = DP_DB_GetSchemaVersion(db_type);
    sql_query = (UBYTE *)DP_Malloc(query_max_length);
    if (NULL == sql_query)
    {
        PVR_LOG_FATAL(("Memory unavailable to create sql_query"));
        return DP_API_STATUS_NOT_OK;
    }
    else
    {
        memset(sql_query, 0x00, query_max_length);
    }

    query_length = 0;
    query_length += snprintf((char *)(sql_query + query_length),
                             (query_max_length - query_length),
                             "PRAGMA USER_VERSION=%d",
                             (int)db_version);

    sys_status = DP_API_STATUS_OK;
    for (cnt = PVRDB_INDEX_PRIMARY; cnt < PVRDB_INDEX_MAX; cnt++)
    {
        PVR_LOG_INFO1(("setting version[0x%x] db_index[%d] for db_handle[0x%x]",
            db_version, cnt, db_info->db_handle[cnt]));
        sqlite_status = sqlite3_exec(db_info->db_handle[cnt],
                                (char *)sql_query,
                                NULL,
                                NULL,
                                (char **)&err_msg);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("Setting table version failed"\
                "sqliet_status[0x%x], err[%s]",
                sqlite_status, err_msg));
            sqlite3_free(err_msg);
            sys_status |= DP_API_STATUS_NOT_OK;
        }
        else
        {
            sys_status |= DP_API_STATUS_OK;
        }
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    return sys_status;
}

SYSTEM_STATUS DP_DB_HandleRollForwardColumnAddition(
                                    DBP_DB_TYPE db_type,
                                    sqlite3 *db_handle,
                                    ULONG col_cnt)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    ULONG               cnt = 0;
    UBYTE               *err_msg = NULL;
    char                *constraint = NULL;
    UBYTE               *sql_query = NULL;
    ULONG               query_max_length = PVR_QUERY_SIZE_2048;
    UBYTE               *table_name = NULL;
    DP_DB_SCHEMA_PROP   *db_schema_prop = NULL;
    ULONG               db_schema_prop_cnt = 0;

    PVR_DECLARE_FUNCTION("DP_DB_HandleRollForwardColumnAddition");
    PVR_LOG_FN_ENTRY();

    db_schema_prop = DP_DB_GetSchemaProp(db_type);
    db_schema_prop_cnt = DP_DB_GetSchemaPropCount(db_type);
    sql_query = (UBYTE *)DP_Malloc(query_max_length);
    if (NULL == sql_query)
    {
        PVR_LOG_FATAL(("Memory unavailable to create sql_query"));
        return DP_API_STATUS_NOT_OK;
    }

    table_name = DP_DB_GetTableName(db_type);
    memset(sql_query, 0x00, query_max_length);
    PVR_LOG_INFO2(("existing col cnt[%ld] new col cnt[%d]",
                col_cnt, db_schema_prop_cnt));
    for (cnt = col_cnt; cnt < db_schema_prop_cnt; cnt++)
    {
        memset(sql_query, 0x0, query_max_length);
        constraint = db_schema_prop[cnt].constraint;
        snprintf((char *)sql_query,
                 query_max_length,
                 "ALTER TABLE ""%s"" ADD COLUMN %s %s %s",
                 table_name,
                 db_schema_prop[cnt].column_name,
                 PVRUTIL_GetDBDatatypeStr(db_schema_prop[cnt].sql_datatype),
                 ((constraint != NULL) ? constraint : ""));
        PVR_LOG_INFO2(("col[%s]constraint[%s] sql_query[%s]",
            db_schema_prop[cnt].column_name,
            ((constraint != NULL) ? constraint : ""), sql_query));
        sqlite_status = sqlite3_exec(db_handle,
                                (char *)sql_query,
                                NULL,
                                NULL,
                                (char **)&err_msg);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("Adding column[%s] failed"\
                " sqlite_status[0x%x], err[%s]",
                db_schema_prop[cnt].column_name,
                sqlite_status, err_msg));
            sqlite3_free(err_msg);
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

SYSTEM_STATUS DP_DB_GetUserVersion(sqlite3 *db_handle,
                                    ULONG *user_version)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    ULONG           query_length = 0;
    sqlite3_stmt    *pStmt = NULL;
    UBYTE           *sql_query = NULL;
    ULONG           query_max_length = PVR_QUERY_SIZE_2048;

    PVR_DECLARE_FUNCTION("DP_DB_GetUserVersion");
    PVR_LOG_FN_ENTRY();

    do
    {
        sql_query = (UBYTE *)DP_Malloc(query_max_length);
        if (NULL == sql_query)
        {
            PVR_LOG_FATAL(("Memory unavailable to create sql_query"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
        else
        {
            memset(sql_query, 0x00, query_max_length);
        }

        query_length += snprintf((char *)(sql_query + query_length),
                                 (query_max_length - query_length),
                                 "PRAGMA USER_VERSION");
        sqlite_status = DP_SQLITE3_PREPARE_V2(db_handle,
                                            (char *)sql_query,
                                            (int)query_length,
                                            &pStmt,
                                            NULL);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("err[%s]", sqlite3_errmsg(db_handle)));
            break;
        }

        sqlite_status = sqlite3_step(pStmt);
        if (SQLITE_ROW == sqlite_status)
        {
            *user_version = (ULONG)sqlite3_column_int(pStmt, 0);
        }
        else
        {
            sstatus = DP_API_STATUS_NOT_OK;
            PVR_LOG_WARN(("user_version fetch failed: "\
                "sqlite3_step(stmt handle: 0x%08X) return 0x%x",
                pStmt, sqlite_status));
            break;
        }

    } while (FALSE);

    if (NULL != pStmt)
    {
        /* Reset Statement  */
        if (DP_SQLITE3_RESET(pStmt) != SQLITE_OK)
        {
            PVR_LOG_FATAL(("Could Not Reset (Execute) pStmt"));
            sstatus = DP_API_STATUS_NOT_OK;
        }

        DP_SQLITE3_FINALIZE(pStmt);
        /* Ignoring the error */
    }

    if (NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_INFO1(("user_version[0x%x]", *user_version));
    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

SYSTEM_STATUS DP_DB_PrepareStatementToGetColumns(
                        DBP_DB_TYPE db_type,
                        sqlite3 *db_handle,
                        sqlite3_stmt **pStmt)

{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    UBYTE           *sql_query = NULL;
    ULONG           query_max_length = PVR_QUERY_SIZE_256;
    ULONG           query_length = 0;
    char            *table_name = NULL;
    char            *primary_prop_name = NULL;
    ULONG           prop_index = 0;
    char sql_error_msg[PVR_QUERY_SIZE_128] = SQL_ERR_FOR_NO_TABLE_FOUND;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int str_cmp_result = 0;
#endif

    PVR_DECLARE_FUNCTION("DP_DB_PrepareStatementToGetColumns");
    PVR_LOG_FN_ENTRY();

    sstatus = DP_DB_GetPrimaryPropIDFromTableType(db_type,DBP_PROG_ID_PLANNER_OFFSET,&prop_index);
    if(sstatus == DP_API_STATUS_OK)
    {
        primary_prop_name = (char *)DP_DB_GetPropertyName(db_type, prop_index);
        table_name = (char *)DP_DB_GetTableName(db_type);

        sql_query = (UBYTE *)DP_Malloc(query_max_length);
        if (NULL == sql_query)
        {
            PVR_LOG_FATAL(("Memory unavailable to create sql_query"));
            sstatus = DP_API_STATUS_NOT_OK;
        }
        else
        {
            memset(sql_query, 0x00, query_max_length);
            *pStmt= NULL;
            query_length += snprintf((char *)(sql_query + query_length),
                             (query_max_length - query_length),
                             SQL_SELECT SQL_STAR SQL_FROM "%s" SQL_WHERE"%s>0 LIMIT 0,1",
                             table_name, primary_prop_name);
            PVR_LOG_INFO2(("sql_query[%s]", sql_query));
            sqlite_status = DP_SQLITE3_PREPARE_V2(
                                db_handle,
                                (char *)sql_query,
                                query_length,
                                pStmt,
                                NULL);
            PVR_LOG_INFO2(("sqlite_status[%d]", sqlite_status));
            if (SQLITE_OK != sqlite_status)
            {
                PVR_LOG_FATAL(("err[%s]", sqlite3_errmsg(db_handle)));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
                if(ERR_IS_OK(strncmp_s((const char *) sql_error_msg, PVR_QUERY_SIZE_128,
                            (const char*) sqlite3_errmsg(db_handle),
                            strnlen_s(sql_error_msg,PVR_QUERY_SIZE_128), &str_cmp_result)) &&
                            (!str_cmp_result))
#else
                if(!strncmp((const char *) sql_error_msg,
                            (const char*) sqlite3_errmsg(db_handle),
                            strlen(sql_error_msg)))
#endif
                {
                    sstatus = DP_API_STATUS_RESOURCE_DOES_NOT_EXIST;
                }
                else
                {
                    sstatus = DP_API_STATUS_NOT_OK;
                }
            }
        }

        if (NULL != sql_query)
        {
            DP_Free(sql_query);
        }
    }

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

/* Get the number of Columns in Schema */
SYSTEM_STATUS DP_DB_GetColumnCount(
                        DBP_DB_TYPE db_type,
                        sqlite3 *db_handle,
                        ULONG  *col_cnt)

{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *pStmt = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_GetColumnCount");
    PVR_LOG_FN_ENTRY();

    do
    {
        sys_status = DP_DB_PrepareStatementToGetColumns(db_type,
                                                db_handle,
                                                &pStmt);
        if (DP_API_STATUS_OK != sys_status)
        {
            PVR_LOG_FATAL(("TABLE reading error!!!"));
            break;
        }

        *col_cnt = sqlite3_column_count(pStmt);
        /* Reset Statement  */
        if (DP_SQLITE3_RESET(pStmt) != SQLITE_OK)
        {
            PVR_LOG_FATAL(("Could Not Reset (Execute) pStmt"));
            sys_status = DP_API_STATUS_NOT_OK;
            break;
        }

        /* Ignoring the error */
        DP_SQLITE3_FINALIZE(pStmt);
    }while(FALSE);

    return sys_status;
}

/* Prepare required insert and update statements */
SYSTEM_STATUS DP_DB_PrepareWriteStatementsForDBs(DBP_DB_TYPE db_type)
{

    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    PVRDB_INDEX db_index;

    PVR_DECLARE_FUNCTION("DP_DB_PrepareWriteStatementsForDBs");
    PVR_LOG_FN_ENTRY();

    for(db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
    {

#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if(PVRDB_INDEX_RAM_COPY == db_index)
        {
            /* Prepared statements for RAM copy of DB will be prepared in CreateDBCopyInRAM() */
            continue;
        }
#endif

        sys_status = DP_DB_PrepareInsertUpdateStmt(db_type, DVR_SYSTEM_MODE_PVR, db_index);
        PVR_LOG_INFO1(("db_type[%d] DB[%d] DP_DB_PrepareInsertUpdateStmt sys_status[0x%x]",
            db_type, db_index, sys_status));

        if(DP_API_STATUS_OK != sys_status)
        {
            break;
        }

        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
#ifdef ENABLE_SYNC_AND_GO

            sys_status = PrepareTranscodeInsertUpdateStmt(DVR_SYSTEM_MODE_PVR, db_index);
            PVR_LOG_INFO1(("DB[%d] PrepareTranscodeInsertUpdateStmt sys_status[0x%x]",
                db_index, sys_status));

            if(DP_API_STATUS_OK != sys_status)
            {
                break;
            }
#endif

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
            sys_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_DELETED, DVR_SYSTEM_MODE_PVR, db_index);
            PVR_LOG_INFO1(("DB[%d] DP_DB_PrepareInsertUpdateStmt for deleted Db sys_status[0x%x]",
                db_index, sys_status));

            if(DP_API_STATUS_OK != sys_status)
            {
                break;
            }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
            sys_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_POSTER, DVR_SYSTEM_MODE_PVR, db_index);

            if(DP_API_STATUS_OK != sys_status)
            {
                break;
            }
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (PVRDB_DB_TYPE_SIGNUP == db_type)
        {
            sys_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_TRANS_SIGNUP, DVR_SYSTEM_MODE_PVR, db_index);
            PVR_LOG_INFO1(("DB[%d] DP_DB_PrepareInsertUpdateStmt for Trans SignUp Db sys_status[0x%x]",
                db_index, sys_status));

            if(DP_API_STATUS_OK != sys_status)
            {
                break;
            }
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    }

    return sys_status;
}

/* Convert sql datatype to xtv datatype, mostly used for Trans Signup Db*/
SYSTEM_STATUS DP_DB_ConvertSqlToXtvDataType(
                                _in_ PVRDB_SQL_DATATYPE sql_type,
                                _out_ PVRDB_XTV_DATATYPE *xtv_type)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("HandleSqlDatatypeProperty");
    PVR_LOG_FN_ENTRY();

    if(xtv_type)
    {
        sstatus = DP_API_STATUS_OK;
        switch(sql_type)
        {
            case SQL_DATATYPE_INT :
            case SQL_DATATYPE_INTEGER :
            case SQL_DATATYPE_CHAR :
            case SQL_DATATYPE_BOOLEAN :
            {
                *xtv_type = XTV_DATATYPE_NUMBER;
                break;
            }
            case SQL_DATATYPE_VARCHAR :
            {
                *xtv_type = XTV_DATATYPE_STRING;
                break;
            }
            case SQL_DATATYPE_BLOB:
            {
                *xtv_type = XTV_DATATYPE_DATA;
                break;
            }
            default:
            {
                PVR_LOG_WARN(("HandleSqlDatatypeProperty : type[%d] not supported",sql_type));
                sstatus = DP_API_STATUS_INVALID_PARAMETER;
            }
        }

        PVR_LOG_INFO1(("HandleSqlDatatypeProperty : sql_type[%d] xtv_type[%d]",
            sql_type, *xtv_type));
    }

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* Handle Rool-forward, Roll-backward & Power failure recovery cases */
static SYSTEM_STATUS HandleSchemaChangeAndPowerFailure(
                            DBP_DB_TYPE db_type,
                            BOOLEAN is_primary_db_fine,
                            BOOLEAN is_secondary_db_fine)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    PVRDB_INDEX     copy_from_db_index = PVRDB_INDEX_MAX;
    PVRDB_INDEX     copy_from_db_to = PVRDB_INDEX_MAX;
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    sqlite3         *db_handle = NULL;
    ULONG           user_version = 0;
    ULONG           new_user_version = 0;
    ULONG           col_cnt = 0;

    PVR_DECLARE_FUNCTION("HandleSchemaChangeAndPowerFailure");
    PVR_LOG_FN_ENTRY();

    do
    {
        PVR_LOG_INFO1(("is_primary_db_fine[%d] is_secondary_db_fine[%d]\n",
            is_primary_db_fine, is_secondary_db_fine));
        new_user_version = DP_DB_GetSchemaVersion(db_type);
        if (TRUE == is_primary_db_fine)
        {
            /* Copy from primarty to secondary */
            copy_from_db_index = PVRDB_INDEX_PRIMARY;
            copy_from_db_to = PVRDB_INDEX_BACKUP;
        }
        else /* (FALSE == is_primary_db_fine) - primary DB has got corrupted */
        {
             /* Copy from secondary to primary */
            copy_from_db_index = PVRDB_INDEX_BACKUP;
            copy_from_db_to = PVRDB_INDEX_PRIMARY;
        }

        PVR_LOG_INFO1(("copy_from_db_index[%d]\n", copy_from_db_index));

        /* Get User version to know schema change */
        db_handle = pvrdb_info->db_handle[copy_from_db_index];
        sys_status = DP_DB_GetUserVersion(db_handle, &user_version);

        if ((DP_API_STATUS_OK != sys_status) || (0 == user_version))
        {
            /* !!! We've ONLY one db in our hand. And there are CRITICAL issues. !!
            So, Back to HandleMigration(); */
            DPUTIL_SQLITE3_CLOSE_V2(db_handle);
            PVR_LOG_FATAL(("Sys_status = 0x%x Version=0x%x !!!", sys_status, user_version));
            sys_status = HandleMigration(db_type);
            break;
        }
        else
        {
            if (TRUE == is_primary_db_fine)
            {
                /* Since primary is fine, try to delete the backup database
                whether or not it exists and copy it from primary DB */
                /* This will open secondary DB file */
                sys_status = DP_DB_FlushAndCreateDB(db_type, PVRDB_INDEX_BACKUP);
            }
            else /* (FALSE == is_primary_db_fine) - primary DB has got corrupted */
            {
                /* To arrive here, secondary DB must be fine */
                sys_status = DP_DB_FlushAndCreateDB(db_type, PVRDB_INDEX_PRIMARY);
            }

            if (DP_API_STATUS_OK != sys_status)
            {
                /* FATAL !! Creating DB failed!! */
                sys_status = DP_API_STATUS_NOT_OK;
                break;
            }

            PVR_LOG_INFO1(("VERSION INFO : new_user_version[0x%x] user_version[0x%x] ",
                new_user_version, user_version));
            if (new_user_version != user_version)
            {
                sys_status = DP_DB_GetColumnCount(db_type, db_handle, &col_cnt);
                PVR_LOG_WARN(("VERSION CHANGE DETECTED for db_type [%d] !!! new_user_version[0x%x] user_version[0x%x]",
                    db_type,new_user_version, user_version));
                if(DP_API_STATUS_OK == sys_status)
                {
                    sys_status = DP_DB_HandleRollForwardColumnAddition(
                                                db_type,
                                                db_handle,
                                                col_cnt);
                }

                /* skipping Column addition for transcode table, if Column addition for Planner fails */
                if((DP_API_STATUS_OK == sys_status) && (db_type == PVRDB_DB_TYPE_PLANNER))
                {
                    /* As Transcode Table is part of PLANNER Db, so taking care of
                                handling column addition for Transcode Table along with Planner Db */
                    col_cnt = 0;
                    sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_TRANSCODE, db_handle, &col_cnt);
                    if(DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == sys_status)
                    {
                        sys_status =  PVRDB_TranscodeCreateTable(DVR_SYSTEM_MODE_PVR, copy_from_db_index);

                        PVR_LOG_INFO1(("PVRDB_TranscodeCreateTable returned Sys_status = 0x%x for  db_index[%d]!!!",
                            sys_status, copy_from_db_index));

                        if(DP_API_STATUS_OK == sys_status)
                        {
                            sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_TRANSCODE, db_handle, &col_cnt);
                        }

                    }
                    PVR_LOG_WARN(("VERSION CHANGE DETECTED for TRANSCODE !!! new_user_version[0x%x] user_version[0x%x]",
                        new_user_version, user_version));
                    if(DP_API_STATUS_OK == sys_status)
                    {
                        sys_status = DP_DB_HandleRollForwardColumnAddition(
                                                    PVRDB_DB_TYPE_TRANSCODE,
                                                    db_handle,
                                                    col_cnt);
                    }

                    if(DP_API_STATUS_OK == sys_status)
                    {
                            /* As PlannerSync Table is part of PLANNER Db, so taking care of
                                    handling column addition for Transcode Table along with Planner Db */
                        col_cnt = 0;
                        sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_DELETED, db_handle, &col_cnt);
                        if(DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == sys_status)
                        {
                            sys_status =  PVRDB_DeletedTblCreateTable(DVR_SYSTEM_MODE_PVR, copy_from_db_index);

                            PVR_LOG_INFO1(("PVRDB_PlannerSyncCreateTable returned Sys_status = 0x%x for  db_index[%d]!!!",
                                sys_status, copy_from_db_index));

                            if(DP_API_STATUS_OK == sys_status)
                            {
                                sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_DELETED, db_handle, &col_cnt);
                            }

                        }
                        PVR_LOG_WARN(("VERSION CHANGE DETECTED for DELETED table !!! new_user_version[0x%x] user_version[0x%x]",
                            new_user_version, user_version));
                        if(DP_API_STATUS_OK == sys_status)
                        {
                            sys_status = DP_DB_HandleRollForwardColumnAddition(
                                                        PVRDB_DB_TYPE_DELETED,
                                                        db_handle,
                                                        col_cnt);
                        }

                        col_cnt = 0;
                        sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_POSTER, db_handle, &col_cnt);
                        if(DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == sys_status)
                        {
                            sys_status =  PVRDB_PosterTblCreateTable(DVR_SYSTEM_MODE_PVR, copy_from_db_index);

                            PVR_LOG_INFO1(("PVRDB_PosterTblCreateTable returned Sys_status = 0x%x for  db_index[%d]!!!",
                                sys_status, copy_from_db_index));

                            if(DP_API_STATUS_OK == sys_status)
                            {
                                sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_POSTER, db_handle, &col_cnt);
                            }

                        }
                        PVR_LOG_WARN(("VERSION CHANGE DETECTED for POSTER table !!! new_user_version[0x%x] user_version[0x%x]",
                            new_user_version, user_version));
                        if(DP_API_STATUS_OK == sys_status)
                        {
                            sys_status = DP_DB_HandleRollForwardColumnAddition(
                                                        PVRDB_DB_TYPE_POSTER,
                                                        db_handle,
                                                        col_cnt);
                        }
                    }
                }
                /* skipping Column addition for trans signup table, if Column addition for SignUp fails */
                else if((DP_API_STATUS_OK == sys_status) && (db_type == PVRDB_DB_TYPE_SIGNUP))
                {
                    /* As Transcode Signup Table is part of SIGNUP Db, so taking care of
                        handling column addition for Transcode Signup Table along with SignUp Db */
                    col_cnt = 0;
                    sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_TRANS_SIGNUP, db_handle, &col_cnt);
                    if(DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == sys_status)
                    {
                        sys_status =  SIGNUPDB_CreateTable(PVRDB_DB_TYPE_TRANS_SIGNUP, DVR_SYSTEM_MODE_PVR, copy_from_db_index);

                        PVR_LOG_INFO1(("SIGNUPDB_CreateTable for trans_signup returned Sys_status = 0x%x for  db_index[%d]!!!", sys_status, copy_from_db_index));

                        if(DP_API_STATUS_OK == sys_status)
                        {
                            sys_status = DP_DB_GetColumnCount(PVRDB_DB_TYPE_TRANS_SIGNUP, db_handle, &col_cnt);
                        }

                    }
                    PVR_LOG_WARN(("VERSION CHANGE DETECTED for TRANS_SIGNUP !!! new_user_version[0x%x] user_version[0x%x]",
                        new_user_version, user_version));
                    if(DP_API_STATUS_OK == sys_status)
                    {
                        sys_status = DP_DB_HandleRollForwardColumnAddition(
                                                    PVRDB_DB_TYPE_TRANS_SIGNUP,
                                                    db_handle,
                                                    col_cnt);
                    }
                }
            }
            else
            {
                sys_status = DP_API_STATUS_OK;
                PVR_LOG_WARN(("NO VERSION CHANGE!!! new_user_version[0x%x] user_version[0x%x]",
                    new_user_version, user_version));
            }

            if(DP_API_STATUS_OK != sys_status)
            {
                PVR_LOG_FATAL(("HandleSchemaChange() failed!! Sys_status = 0x%x !!!", sys_status));
                break;
            }

            sys_status = DP_DB_CopyDatabase(pvrdb_info->db_handle[copy_from_db_index],
                                pvrdb_info->db_handle[copy_from_db_to]);
            PVR_LOG_INFO1(("DP_DB_CopyDatabase sys_status[0x%x]", sys_status));
            if(DP_API_STATUS_OK != sys_status)
            {
                /* FATAL !! Backup failed!! */
                PVR_LOG_FATAL(("CopyDB Failed!! Sys_status = 0x%x !!!", sys_status));
                sys_status = DP_API_STATUS_NOT_OK;
                break;
            }

            sys_status = DP_DB_PrepareWriteStatementsForDBs(db_type);
        }
    } while(FALSE);

    return sys_status;
}

static SYSTEM_STATUS ImportProgramsFromXTV(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_OK;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        sys_status = PVRXCTLG_ImportProgramsFromCatalog(PVRDB_DB_TYPE_PLANNER);
        PVR_LOG_INFO1((" ImportProgramsFromXTV for Planner Table : status : %u ",sys_status));
#ifdef ENABLE_SYNC_AND_GO
        /* As Transcode Table is part of Planner DB */
        if (DP_API_STATUS_OK == sys_status)
        {
            sys_status = PVRXCTLG_ImportProgramsFromCatalog(PVRDB_DB_TYPE_TRANSCODE);
            PVR_LOG_INFO1((" ImportProgramsFromXTV for Transcode Table : status : %u ",sys_status));
        }
#endif
    }
    else
    {
        sys_status = PVRXSIGNUP_ImportPrograms();
    }

    PVR_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/* This is the case of EMD OFF to ON migration or both DBs are corrupt */
/* Both DBs are going to be fresh, hence no need to copy */
static SYSTEM_STATUS HandleMigration(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   sys_status = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);

    PVR_DECLARE_FUNCTION("HandleMigration");
    PVR_LOG_FN_ENTRY();

    /* Both DBs are either Corrupted or NOT available . So, try deleting both DBs. */
    sys_status = DP_DB_FlushAndCreateDBs(db_type);

    if(DP_API_STATUS_OK == sys_status)
    {
        /* Prepare Insert/Update statements for both DBs */
        sys_status = DP_DB_PrepareWriteStatementsForDBs(db_type);
        if(DP_API_STATUS_OK == sys_status)
        {
            /* Import the programs from Catalog to Primary DB first */
            sys_status = ImportProgramsFromXTV(db_type);
            PVR_LOG_INFO1(("ImportProgramsFromXTV returned db_type=%d status=0x%x",db_type, sys_status));
            /* Copy all records from Primary DB to Secondary DB */
            if(DP_API_STATUS_OK == sys_status)
            {
                sys_status  = DP_DB_CopyDatabase(pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY],
                    pvrdb_info->db_handle[PVRDB_INDEX_BACKUP]);
                PVR_LOG_INFO1(("DP_DB_CopyDatabase returned db_type=%d status=0x%x",db_type, sys_status));
            }
        }
    }

    PVR_LOG_INFO1(("returned status=0x%x", sys_status));
    return sys_status;
}

static SYSTEM_STATUS GetLastProgramIdFromDB(DVR_SYSTEM_MODE mode, ULONG *last_prog_id)
{
    int status          = SQLITE_ERROR;
    PVRDB_SQL_HANDLE* pvrdb_handle  = NULL;
    UBYTE   *err_msg    = 0;
    UBYTE sql_query[PVR_QUERY_SIZE_128] = {0};
    ULONG query_length = 0;

    PVR_DECLARE_FUNCTION("GetLastProgramIdFromDB");
    PVR_LOG_FN_ENTRY();

    *last_prog_id = DBP_INVALID_PROGRAM_ID;
    PVR_LOG_INFO1(("mode :%d\n",mode));
    query_length = sprintf((char *)&sql_query, SQL_SELECT SQL_MAX "(%s)" SQL_FROM TABLE_PLANNER,
                                PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID));
    pvrdb_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, mode);
    if(NULL != pvrdb_handle && NULL != pvrdb_handle->db_read_handle)
    {
        status = sqlite3_exec(pvrdb_handle->db_read_handle, (char *)&sql_query, (void *)GetTableCount,
                            last_prog_id, (char **)&err_msg);
    }

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_handle);
    PVR_LOG_INFO1(("sqlite3_exec: status[%d] "
        "sql_query[%s] Err[%s] last_program_id[%lu]",
        status, (char *)&sql_query, err_msg, *last_prog_id));
    if (err_msg != NULL)
    {
        sqlite3_free(err_msg);
    }

    PVR_LOG_FN_EXIT (status);
    return SQL_STATUS_TO_SYSTEM_STATUS(status);
}

static SYSTEM_STATUS RestoreLastProgramIdFromDB(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    ULONG   last_prog_id = DBP_INVALID_PROGRAM_ID;

    PVR_DECLARE_FUNCTION("RestoreLastProgramIdFromDB");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("mode :%d\n",mode));
    status = GetLastProgramIdFromDB(mode, &last_prog_id);
    if (DP_API_STATUS_OK == status)
    {
        if(DBP_INVALID_PROGRAM_ID == last_prog_id)
        {
            last_prog_id = DBP_PROG_ID_PLANNER_OFFSET;
        }

        PVRUTIL_SetLastProgId(last_prog_id);
    }

    PVR_LOG_INFO1(("last_prog_id[%ld]\n", last_prog_id));
    PVR_LOG_FN_EXIT (status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetLastTranscodeIdFromDB(DVR_SYSTEM_MODE mode, ULONG *last_trans_id)
{
    int                 status = SQLITE_ERROR;
    PVRDB_SQL_HANDLE   *pvrdb_handle = NULL;
    UBYTE               *err_msg = 0;
    UBYTE               sql_query[PVR_QUERY_SIZE_128] = {0};
    ULONG               query_length = 0;

    PVR_DECLARE_FUNCTION("GetLastTranscodeIdFromDB");
    PVR_LOG_FN_ENTRY();

    *last_trans_id = DBP_INVALID_TRANS_ID;

    query_length = sprintf((char *)&sql_query,
        SQL_SELECT SQL_MAX "(%s)" SQL_FROM TABLE_TRANSCODE,
        DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANSCODE, EMD_TRANSCODE_PROP_TRANSCODEID));

    pvrdb_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, mode);
    if(NULL != pvrdb_handle && NULL != pvrdb_handle->db_read_handle)
    {
        status = sqlite3_exec(pvrdb_handle->db_read_handle, (char *)&sql_query,
                (void *)GetTableCount, last_trans_id, (char **)&err_msg);
    }

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_handle);
    PVR_LOG_INFO1(("sqlite3_exec: status[%d] "
        "sql_query[%s] Err[%s] last_program_id[%lu]",
        status, (char *)&sql_query, err_msg, *last_trans_id));
    if (err_msg != NULL)
    {
        sqlite3_free(err_msg);
    }

    PVR_LOG_FN_EXIT (status);
    return SQL_STATUS_TO_SYSTEM_STATUS(status);
}

static SYSTEM_STATUS RestoreLastTranscodeIdFromDB(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    ULONG           last_trans_id = DBP_INVALID_PROGRAM_ID;

    PVR_DECLARE_FUNCTION("RestoreLastTranscodeIdFromDB");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("mode :%d\n",mode));
    status = GetLastTranscodeIdFromDB(mode, &last_trans_id);
    if (DP_API_STATUS_OK == status)
    {
        if(DBP_INVALID_PROGRAM_ID == last_trans_id)
        {
            last_trans_id = DBP_TRANS_ID_TRANSCODE_OFFSET;
        }

        PVRUTIL_SetLastTransId(last_trans_id);
    }

    PVR_LOG_INFO1(("last_trans_id[%ld]\n", last_trans_id));
    PVR_LOG_FN_EXIT (status);
    return status;
}
#endif

#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
static SYSTEM_STATUS CreateDBCopyInRAM(DBP_DB_TYPE db_type)
{

    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);

    PVR_DECLARE_FUNCTION("CreateDBCopyInRAM");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("db_type[%d]", db_type));

    do
    {
        sstatus = DP_DB_FlushAndCreateDB(db_type, PVRDB_INDEX_RAM_COPY);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("DP_DB_FlushAndCreateDB() for RAM copy failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        sstatus = DP_DB_CopyDatabase(pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY],
                                pvrdb_info->db_handle[PVRDB_INDEX_RAM_COPY]);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("DP_DB_CopyDatabase() for RAM copy failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        sstatus = DP_DB_PrepareInsertUpdateStmt(db_type, DVR_SYSTEM_MODE_PVR, PVRDB_INDEX_RAM_COPY);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("DP_DB_PrepareInsertUpdateStmt() for RAM copy failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}
#endif

static SYSTEM_STATUS DeleteFile(char *file_path)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SAM_STATUS      sam_status = SAM_ERROR;
    XBOOL           is_dir = XFALSE;

    PVR_DECLARE_FUNCTION("DeleteFile");
    PVR_LOG_FN_ENTRY();

    sam_status = SAM_IsDir(SAM_CLIENT_ID_SQL,
                    (XCHAR *)file_path, &is_dir);
    if (SAM_OK == sam_status)
    {
        sam_status = SAM_Delete(SAM_CLIENT_ID_SQL, (XCHAR *)file_path);
        if (SAM_OK == sam_status)
        {
            status = DP_API_STATUS_OK;
        }
        else
        {
            PVR_LOG_FATAL(("SAM_Delete() Failed!!!! sam_status[%d]", sam_status));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    else if (SAM_NOENT == sam_status)
    {
        PVR_LOG_INFO1(("SAM_IsDir() returned SAM_NOENT, so no need to delete", sam_status));
        status = DP_API_STATUS_OK;
    }
    else
    {
        PVR_LOG_FATAL(("SAM_IsDir() Failed!!!! sam_status[%d]", sam_status));
        status = DP_API_STATUS_NOT_OK;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AttachBackUpDB(DBP_DB_TYPE db_type, sqlite3 *db_handle)
{
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;
    PVRDB_INDEX db_index                    = PVRDB_INDEX_MAX;
    char attach_query[SQL_QUERY_SIZE]       = "";
    char **bck_db_name                      = (db_type == PVRDB_DB_TYPE_PLANNER ? &plnr_bck_file_nam : &sgnp_bck_file_nam);
    char *bck_db_alias_name                 = (db_type == PVRDB_DB_TYPE_PLANNER ? PLANNER_BCK_DB_ALIAS_NAME : SIGNUP_BCK_DB_ALIAS_NAME);

    for (db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
    {
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if(PVRDB_INDEX_RAM_COPY == db_index)
        {
            /* RAM copy of DB will be created and opened by CreateDBCopyInRAM() in HandleRollForward() */
            continue;
        }
#endif
        sprintf(attach_query, "ATTACH DATABASE '%s' AS %s", bck_db_name[db_index], bck_db_alias_name);

        if(SQLITE_OK != sqlite3_exec(db_handle, attach_query, NULL, NULL, NULL))
        {
            PVR_LOG_INFO1(("Not able to attach database [%s] error msg[%s]",
                attach_query, sqlite3_errmsg(db_handle)));
        }
        else
        {
            status = DP_API_STATUS_OK;
            break;
        }
    }
    return status;
}

static SYSTEM_STATUS UpdateAdditionalInfo(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;
    DP_DB_INFO *pvrdb_info                  = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    sqlite3 *db_handle                      = NULL;
    PVRDB_INDEX db_index                    = PVRDB_INDEX_MAX;
    char detach_query[SQL_QUERY_SIZE]      = "";
    char *bck_db_alias_name                 = (db_type == PVRDB_DB_TYPE_PLANNER ? PLANNER_BCK_DB_ALIAS_NAME : SIGNUP_BCK_DB_ALIAS_NAME);
    char *sql_query                         = (db_type == PVRDB_DB_TYPE_PLANNER ? UPDATE_PLANNER_ADDITIONAL_INFO : UPDATE_SIGNUP_ADDITIONAL_INFO);

    PVR_DECLARE_FUNCTION("UpdateAdditionalInfo");
    PVR_LOG_FN_ENTRY();


    sprintf(detach_query, "DETACH DATABASE %s", bck_db_alias_name);

    for (db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
    {
        /* Need to set sql_query for updating additional info for each db index */
        sql_query = (db_type == PVRDB_DB_TYPE_PLANNER ? UPDATE_PLANNER_ADDITIONAL_INFO : UPDATE_SIGNUP_ADDITIONAL_INFO);
        /* 1. open primary database */
        if(SQLITE_OK != DP_SQLITE3_SQLITE3_OPEN_V2((const char *)pvrdb_info->file_name[db_index],
                                            &db_handle,
                                            SQLITE_OPEN_READWRITE,
                                            (const char *)pvrdb_info->vfx_id))
        {
            PVR_LOG_INFO1(("Not able to open primary file[%s] error msg[%s]",
                pvrdb_info->file_name[db_index], sqlite3_errmsg(db_handle)));
        }
        /* 2. attach backup database */
        else if (DP_API_STATUS_OK != AttachBackUpDB(db_type, db_handle))
        {
            PVR_LOG_INFO1(("Not able to attach database error msg[%s]", sqlite3_errmsg(db_handle)));
        }
        else
        {
            /* 3. update data */
            if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
            {
                PVR_LOG_INFO1(("unable to update data error: %s", sqlite3_errmsg(db_handle)));
            }
            else
            {
                status = DP_API_STATUS_OK;
            }

            if(db_type == PVRDB_DB_TYPE_PLANNER)
            {
                /* Copy DELETED table*/
                sql_query = UPDATE_DELETED_ADDITIONAL_INFO;
                if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
                {
                    PVR_LOG_INFO1(("unable to update data error3: %s", sqlite3_errmsg(db_handle)));
                }
                else
                {
                    status = DP_API_STATUS_OK;
                }

                /*  Copy POSTER table*/
                sql_query = UPDATE_POSTER_ADDITIONAL_INFO;
                if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
                {
                    PVR_LOG_INFO1(("unable to update data error4: %s", sqlite3_errmsg(db_handle)));
                }
                else
                {
                    status = DP_API_STATUS_OK;
                }
            }

            if(db_type == PVRDB_DB_TYPE_SIGNUP)
            {
                /* Copy Signup DELETED table*/
                sql_query = UPDATE_SIGNUP_DELETED_ADDITIONAL_INFO;
                if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
                {
                    PVR_LOG_INFO1(("unable to copy signup delete table data error3: %s", sqlite3_errmsg(db_handle)));
                }
                else
                {
                    status = DP_API_STATUS_OK;
                }
            }

            /* 4. detach database */
            if(SQLITE_OK != sqlite3_exec(db_handle, detach_query, NULL, NULL, NULL))
            {
                PVR_LOG_INFO1(("unable to detach database [%s] error msg [%s]",
                    detach_query, sqlite3_errmsg(db_handle)));
            }
        }

        if (db_handle)
        {
            /* 5. close database */
            DPUTIL_SQLITE3_CLOSE_V2(db_handle);
        }
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS BackUpDBs(DBP_DB_TYPE db_type)
{

    DP_DB_INFO *pvrdb_info      = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    SYSTEM_STATUS status        = DP_API_STATUS_NOT_OK;
    PVRDB_INDEX db_index        = PVRDB_INDEX_MAX;
    char **bck_db_name           = (db_type == PVRDB_DB_TYPE_PLANNER ? &plnr_bck_file_nam : &sgnp_bck_file_nam);
    SAM_STATUS sam_status       = SAM_ERROR;

    PVR_DECLARE_FUNCTION("BackUpDBs");
    PVR_LOG_FN_ENTRY();

    for (db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
    {
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if (PVRDB_INDEX_RAM_COPY == db_index)
        {
            break; /* this is a temp db copy in RAM, no need to take back up/or it wont be available */
        }
#endif
        if (SAM_OK != (sam_status = SAM_Rename( SAM_CLIENT_ID_SQL, pvrdb_info->file_name[db_index], bck_db_name[db_index])))
        {
            PVR_LOG_FATAL(("failed to rename db : status[%d] actual file name[%s] index[%d] backup name[%s]\n",
                sam_status, pvrdb_info->file_name[db_index], db_index, bck_db_name[db_index]));
        }
        else
        {
            /* any db back up is successfull, sending status OK */
	    PVR_LOG_INFO1(("db renamed: db_type[%d] actual file name[%s] index[%d] backup name[%s]\n",
                db_type, pvrdb_info->file_name[db_index], db_index, bck_db_name[db_index]));
            status = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DeleteBackUpDBs(DBP_DB_TYPE db_type)
{
    DP_DB_INFO *pvrdb_info      = DP_DB_GetDataBaseInfo(db_type, DVR_SYSTEM_MODE_PVR);
    SYSTEM_STATUS status        = DP_API_STATUS_NOT_OK;
    PVRDB_INDEX db_index        = PVRDB_INDEX_MAX;
    char **bck_db_name          = (db_type == PVRDB_DB_TYPE_PLANNER ? &plnr_bck_file_nam : &sgnp_bck_file_nam);

    PVR_DECLARE_FUNCTION("DeleteBackUpDBs");
    PVR_LOG_FN_ENTRY();

    for (db_index = PVRDB_INDEX_PRIMARY; db_index < PVRDB_INDEX_MAX; db_index++)
    {
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if (PVRDB_INDEX_RAM_COPY == db_index)
        {
            break; /* this is a temp db copy in RAM, no need to take back up/or it wont be available */
        }
#endif
        if (DP_API_STATUS_OK != (status = DeleteFile(bck_db_name[db_index])))
        {
            PVR_LOG_FATAL(("delete file failed status[%d] file name[%s]\n", status, bck_db_name[db_index]));
        }
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS HandleRollForward(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    BOOLEAN         is_primary_db_fine = FALSE;
    BOOLEAN         is_secondary_db_fine = FALSE;

    PVR_DECLARE_FUNCTION("HandleRollForward");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("db_type[%d]", db_type));

    do
    {
        /* check config file if forceful migration required. This is done to retain planner/signup entries is case of [evo->ivp->evo->ivp] migration. */
        if(!strncmp((char *)g_db_migration_config.forceful_db_migration,PVR_DB_DO_FORCEFUL_MIGRATION,MIGRATION_FLAG_LENGTH - 1) &&
            ((db_type == PVRDB_DB_TYPE_PLANNER) || (db_type == PVRDB_DB_TYPE_SIGNUP)))
        {
            if(DP_API_STATUS_OK != BackUpDBs(db_type))
            {
                PVR_LOG_INFO1(("taking backup databases failed still continue. this may be a first time migration."));
            }
        }

        sstatus = DP_DB_OpenDBs(db_type, &is_primary_db_fine, &is_secondary_db_fine);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Opening DBs failed"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
	    /*Both DBs are corrupted or NOT available */
        if ((FALSE == is_primary_db_fine) && (FALSE == is_secondary_db_fine))
        {
	        sstatus = HandleMigration(db_type);
            PVR_LOG_INFO1(("HandleMigration sstatus[0x%x]", sstatus));

            /* check config file if forceful migration required. This is done to retain planner/signup entries is case of [evo->ivp->evo->ivp] migration. */
            if(!strncmp((char *)g_db_migration_config.forceful_db_migration,PVR_DB_DO_FORCEFUL_MIGRATION,MIGRATION_FLAG_LENGTH - 1) &&
                ((db_type == PVRDB_DB_TYPE_PLANNER) || (db_type == PVRDB_DB_TYPE_SIGNUP)))
            {
                /* updated additional info (which are not available from xcatalog) from moved database to newly created database.
                    taken care only planner and signup data */
                if(DP_API_STATUS_OK != UpdateAdditionalInfo(db_type))
                {
                    PVR_LOG_INFO1(("Updating additional information failed still continue."));
                }
                if(DP_API_STATUS_OK != DeleteBackUpDBs(db_type))
                {
                    PVR_LOG_INFO1(("deleting backup databases failed still continue. this may be a first time migration."));
                }
            }
        }
        else /* Handle Rool-forward, Roll-backward & Power failure recovery cases */
        {
            sstatus = HandleSchemaChangeAndPowerFailure(
                                    db_type,
                                    is_primary_db_fine,
                                    is_secondary_db_fine);
        }

        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        /* When IVP is enabled without ext2 support, DBs will be stored in xtvfs partition.
         * DCTAP accesses the PPVR DBs directly to populate planner. In this case, DCTAP will
         * not be able to directly read from xtvfs partition. So we are creating a RAM copy of
         * the DBs so that DCTAP can access directly.
         */

        sstatus = CreateDBCopyInRAM(db_type);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("CreateDBCopyInRAM() failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }
#endif

        sstatus = DP_DB_ApplyUserVersion(db_type);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("DP_DB_ApplyUserVersion() failed 0x%x", sstatus));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            sstatus = RestoreLastProgramIdFromDB(DVR_SYSTEM_MODE_PVR);
#ifdef ENABLE_SYNC_AND_GO
            sstatus = RestoreLastTranscodeIdFromDB(DVR_SYSTEM_MODE_PVR);
#endif
        }
        else
        {
            sstatus = PVRQUERY_RestoreLastSignupIdFromDB(PVRDB_DB_TYPE_SIGNUP);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            sstatus = PVRQUERY_RestoreLastSignupIdFromDB(PVRDB_DB_TYPE_TRANS_SIGNUP);
#endif
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}
#endif

SYSTEM_STATUS DBP_Util_IsEventBooked(_in_ ULONG rec_booking_status,
                                     _in_ ULONG content_status,
                                     _in_ ULONG xtv_event_status,
                                     _out_ BOOLEAN *is_event_booked)
{
    /* Booked, current recording (in progress or ending) will be considered as booked events. */
    if ((NULL != is_event_booked) &&
        ((E_XRECORD_BOOKING_STATUS_TO_RECORD == rec_booking_status) ||
        (E_XRECORD_BOOKING_STATUS_STARTING_RECORD == rec_booking_status) ||
        (E_XRECORD_BOOKING_STATUS_ENDING_RECORD == rec_booking_status) ||
        ((E_XRECORD_BOOKING_STATUS_RECORDING == rec_booking_status) &&
         (E_XCONTENT_STATUS_ALL == content_status)) ||
        ((E_XRECORD_BOOKING_STATUS_RECORDING == rec_booking_status) &&
         (E_XCONTENT_STATUS_PARTIAL == content_status)) ||
        (E_XEVENT_STAT_REMIND == xtv_event_status) ||
        (E_XEVENT_STAT_REMINDED == xtv_event_status) ||
        (E_XEVENT_REMIND_STAT_FAILED == xtv_event_status) ||
        (E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE == xtv_event_status) ||
        (E_XEVENT_AUTOTUNE_STAT_REMINDED == xtv_event_status) ||
        (E_XEVENT_AUTOTUNE_STAT_AUTOTUNED == xtv_event_status) ||
        (E_XEVENT_AUTOTUNE_STAT_FAILED == xtv_event_status)))
    {
        *is_event_booked = TRUE;
        return DP_API_STATUS_OK;
    }
    return DP_API_STATUS_NOT_OK;
}

static SYSTEM_STATUS GetPropNamebyDBType(DBP_DB_TYPE db_type, ULONG filter_type, UBYTE **prop_name)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    switch(db_type)
    {
        case PVRDB_DB_TYPE_PLANNER:
            if (filter_type < DP_DB_GetSchemaPropCount(db_type))
            {
                *prop_name = PVRDB_PROPERTY_NAME(filter_type);
                status = DP_API_STATUS_OK;
            }
            break;

#ifdef PPVR_SERIES_SUPPORTED
        case PVRDB_DB_TYPE_SIGNUP:
            if (filter_type < EMD_SIGNUP_PROP_MAX)
            {
                *prop_name = PVRDB_SIGNUP_PROPERTY_NAME(filter_type);
                status = DP_API_STATUS_OK;
            }
            break;
#endif
        default:
            break;
    }

    return status;
}

SYSTEM_STATUS DP_UTIL_AddInt(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    USHORT          query_index = strlen((char *)sql_stmt);
    char            *empty_str = "";
    UBYTE           *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddInt");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (NULL == append)
        {
            append = empty_str;
        }

        query_index += sprintf((char *)&sql_stmt[query_index], "%s=%ld%s", prop_name, filter_value, append);
    }

    PVR_LOG_INFO3(("DP_UTIL_AddInt: db_type[%d] filter_value[%d]", db_type, filter_value));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddIntWithOperand(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *operand, char *append)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    USHORT          query_index = strlen((char *)sql_stmt);
    UBYTE           *emptry_str = (UBYTE *)"";
    UBYTE           *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddIntWithOperand");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (NULL == operand)
        {
            operand = (char *)emptry_str;
        }

        if (NULL == append)
        {
            append = (char *)emptry_str;
        }

        if (0 != strncmp((const char *)operand, (const char *)"&", sizeof("&")))
        {
            query_index += sprintf((char *)&sql_stmt[query_index], "%s%s%ld%s",
                prop_name, operand, filter_value, append);
        }
        else
        {
            query_index += sprintf((char *)&sql_stmt[query_index], "%s%s%lu=%lu%s",
                prop_name, operand, filter_value, filter_value, append);
        }
    }
    PVR_LOG_INFO3(("DP_UTIL_AddIntWithOperand: sql_stmt[%s]", sql_stmt));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddInt64(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    sqlite3_int64 filter_value, char *append)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    USHORT          query_index = strlen((char *)sql_stmt);
    UBYTE           *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddInt64");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (append)
        {
            query_index += sprintf((char *)&sql_stmt[query_index], "%s=%lld%s", prop_name, filter_value, append);
        }
        else
        {
            query_index += sprintf((char *)&sql_stmt[query_index], "%s=%lld", prop_name, filter_value);
        }
    }
    PVR_LOG_INFO3(("DP_UTIL_AddInt64: filter_value[%d]", filter_value));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddStr(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
                char *filter_value, char *append)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT query_index = strlen((char *)sql_stmt);
    UBYTE *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddStr");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (append)
        {
            sprintf((char *)&sql_stmt[query_index], "%s='%s'%s", prop_name, filter_value, append);
        }
        else
        {
            sprintf((char *)&sql_stmt[query_index], "%s='%s'", prop_name, filter_value);
        }
    }

    PVR_LOG_INFO3(("DP_UTIL_AddStr: filter_value[%s]", filter_value));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddDVBLangCode(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    ISO639 code, char *append)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT query_index = strlen((char *)sql_stmt);
    UBYTE *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddDVBLangCode");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (append)
        {
            sprintf((char *)&sql_stmt[query_index], "%s='%.*s'%s",
                prop_name,LANG_CODE_STR_LEN,code.lang,append);
        }
        else
        {
            sprintf((char *)&sql_stmt[query_index], "%s='%.*s'",
                prop_name,LANG_CODE_STR_LEN,code.lang);
        }
    }
    PVR_LOG_INFO3(("DP_UTIL_AddDVBLangCode: code+append[%s]", &sql_stmt[query_index]));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddMin(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT query_index = strlen((char *)sql_stmt);
    UBYTE *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddMin");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);

    if (DP_API_STATUS_OK == status)
    {
        if (append)
        {
            sprintf((char *)&sql_stmt[query_index], "%s>=%ld%s", prop_name, filter_value, append);
        }
        else
        {
            sprintf((char *)&sql_stmt[query_index], "%s>=%ld ", prop_name, filter_value);
        }
    }

    PVR_LOG_INFO3(("DP_UTIL_AddMin: filter_value[%ld]", filter_value));
    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_UTIL_AddMax(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT query_index = strlen((char *)sql_stmt);
    UBYTE *prop_name = NULL;

    PVR_DECLARE_FUNCTION("DP_UTIL_AddMax");
    PVR_LOG_FN_ENTRY();

    status = GetPropNamebyDBType(db_type, filter_type, &prop_name);
    if (DP_API_STATUS_OK == status)
    {
        if (append)
        {
            sprintf((char *)&sql_stmt[query_index], "%s<=%ld%s", prop_name, filter_value, append);
        }
        else
        {
            sprintf((char *)&sql_stmt[query_index], "%s<=%ld ", prop_name, filter_value);
        }
    }
    PVR_LOG_INFO3(("DP_UTIL_AddMax: filter_value[%ld]", filter_value));
    PVR_LOG_FN_EXIT(status);
    return status;
}

sqlite3* DP_DB_GetDBHandle(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX indx)
{
    DP_DB_INFO *db_info = DP_DB_GetDataBaseInfo(db_type, mode);
    return ((db_info != NULL) ? db_info->db_handle[indx] : NULL);
}

SYSTEM_STATUS DP_DB_FinalizeInsertUpdateStmt(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   sstatus     = DP_API_STATUS_OK;
    int32_t         sql_status  = SQLITE_ERROR;
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(db_type, mode);

    PVR_DECLARE_FUNCTION("DP_DB_FinalizeInsertUpdateStmt");
    PVR_LOG_INFO1(("mode[%d]", mode));

    if (NULL != pvrdb_info->insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
    {
        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize for primary insert failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            pvrdb_info->insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        }
    }

    if (NULL != pvrdb_info->update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
    {
        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize for primary update failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            pvrdb_info->update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        }
    }

    if (NULL != pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
    {
        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize for primary update series failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        }
    }

#ifdef ENABLE_SYNC_AND_GO
    if (NULL != pvrdb_info->trans_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
    {
        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->trans_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize transcode for primary insert failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            pvrdb_info->trans_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        }
    }

    if (NULL != pvrdb_info->trans_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
    {
        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->trans_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize transcode for primary update failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            pvrdb_info->trans_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
        }
    }
#endif /* ENABLE_SYNC_AND_GO */

    if (DVR_SYSTEM_MODE_PVR == mode)
    {
        PVR_LOG_INFO1(("PVRDB_INDEX_BACKUP insert_stmt[0x%x]",
                       pvrdb_info->insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement));
        if (NULL != pvrdb_info->insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize for backup insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

        PVR_LOG_INFO1(("PVRDB_INDEX_BACKUP update_stmt[0x%x]",
                       pvrdb_info->update_stmt[PVRDB_INDEX_BACKUP].prepare_statement));
        if (NULL != pvrdb_info->update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize for backup update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize failed for backup update_series with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->update_series_episode_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

#ifdef ENABLE_SYNC_AND_GO
        if (NULL != pvrdb_info->trans_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->trans_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize transcode for backup insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->trans_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->trans_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->trans_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize transcode for backup update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->trans_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }
#endif /* ENABLE_SYNC_AND_GO */

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        if (NULL != pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for primary insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for primary update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for backup insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->deleted_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for backup update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->deleted_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */

        if (NULL != pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize poster for primary insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize poster for primary update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_PRIMARY].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for backup insert failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->poster_tbl_insert_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }

        if (NULL != pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize deleted for backup update failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                pvrdb_info->poster_tbl_update_stmt[PVRDB_INDEX_BACKUP].prepare_statement = NULL;
            }
        }
    }


    return sstatus;
}

SYSTEM_STATUS DP_DB_MapXStatusToSystemStatus(_in_ ULONG xstatus)
{
    SYSTEM_STATUS  sys_status = DP_API_STATUS_NOT_OK;

    switch(xstatus)
    {
        case XSTATUS_OK :
            sys_status = DP_API_STATUS_OK;
            break;

        case XSTATUS_ASYNCHRONOUS :
            sys_status = DP_API_STATUS_CONTINUE;
            break;

        case XSTATUS_PARAM_ERROR :
            sys_status = DP_API_STATUS_INVALID_PARAMETER;
            break;

        case XCATALOG_WARN_PROGRAM_ALREADY_EXIST:
            sys_status = DP_API_STATUS_ALREADY_EXIST;
            break;

        case XCATALOG_WARN_DIDNT_FIND_BY_ID:
            sys_status = DP_API_STATUS_RESOURCE_DOES_NOT_EXIST;
            break;

        case XCATALOG_ERR_DB_FULL:
        case XCATALOG_WARN_MAX_LIMIT_REACHED:
            sys_status = DP_API_STATUS_MAX_LIMIT_REACHED;
            break;

        default:
            sys_status = DP_API_STATUS_NOT_OK;
    }

    return sys_status;
}

ULONG DP_DB_MapSystemStatusToXstatus(_in_ SYSTEM_STATUS sys_status)
{
    XSTATUS  xstatus = XSTATUS_ERROR;

    switch(sys_status)
    {
        case DP_API_STATUS_OK:
            xstatus = XSTATUS_OK;
            break;

        case DP_API_STATUS_CONTINUE:
            xstatus = XSTATUS_ASYNCHRONOUS;
            break;

        case DP_API_STATUS_INVALID_PARAMETER:
            xstatus = XSTATUS_PARAM_ERROR;
            break;

        case DP_API_STATUS_ALREADY_EXIST:
            xstatus = XCATALOG_WARN_PROGRAM_ALREADY_EXIST;
            break;

        case DP_API_STATUS_RESOURCE_DOES_NOT_EXIST:
            xstatus = XCATALOG_WARN_DIDNT_FIND_BY_ID;
            break;

        case DP_API_STATUS_MAX_LIMIT_REACHED:
            xstatus = XCATALOG_ERR_DB_FULL;
            break;

        default:
            xstatus = XSTATUS_ERROR;
    }

    return (ULONG)xstatus;
}

static void FillDefaultConfigValue(uint32_t cfg_value, char* cfg_str, int index, int max)
{
    /* Missing the configuration section in the .cfg or key is not found, return the passed value */
    if (max == 0 || index == max)
    {
        sprintf(cfg_str, "%d", cfg_value);
    }
}

SYSTEM_STATUS DPA_DB_GetParentalRatingValues(uint32_t rating_value,
                                                          char* rating_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_pg_ratings; index++)
    {
        if (rating_value == g_ref_lib_configurations.par_rat[index].value)
        {
            strncpy(rating_name, (const char *)g_ref_lib_configurations.par_rat[index].name, MAX_STR_LEN);
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    FillDefaultConfigValue (rating_value, rating_name, index, g_ref_lib_configurations.max_num_pg_ratings);
    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetContentAdvisory(uint32_t content_discovery_value,
                                                          char* content_discovery_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_content_advisory; index++)
    {
        if (content_discovery_value== g_ref_lib_configurations.content_advisory[index].value)
        {
            strncpy_s(content_discovery_name, CONTENT_ADVISORY_LENGTH, (const char *)g_ref_lib_configurations.content_advisory[index].name, sizeof(g_ref_lib_configurations.content_advisory[index].name));
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetAudioFormatValues(uint32_t audio_format_value,
                                                    char* audio_format_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_audio_formats; index++)
    {
        if (audio_format_value == g_ref_lib_configurations.audio_format[index].value)
        {
            strncpy(audio_format_name, (const char*)g_ref_lib_configurations.audio_format[index].name, MAX_STR_LEN);
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    FillDefaultConfigValue (audio_format_value, audio_format_name, index, g_ref_lib_configurations.max_num_audio_formats);
    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetVideoFormatValues(uint32_t video_format_value,
                                                    char* video_format_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_video_formats; index++)
    {
        if (video_format_value == g_ref_lib_configurations.video_format[index].value)
        {
            strncpy(video_format_name, (const char*)g_ref_lib_configurations.video_format[index].name, MAX_STR_LEN);
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    FillDefaultConfigValue (video_format_value, video_format_name, index, g_ref_lib_configurations.max_num_video_formats);
    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetGenreList(USHORT *max_num_genre, USHORT *genre_id,UBYTE** genre_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint16_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_genre_settings; index++)
    {
        strcpy_s((char*)genre_name[index], MAX_STR_LEN, (char*)g_ref_lib_configurations.genre_values[index].name);
        genre_id[index] = g_ref_lib_configurations.genre_values[index].value;
    }
    if(index > 0)
    {
        *max_num_genre = g_ref_lib_configurations.max_num_genre_settings;
        ret_status = DP_API_STATUS_OK;
    }
    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetGenreValues(uint32_t genre, uint32_t sub_genre,
                                            char* genre_string, char* sub_genre_string)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;
    uint32_t sub_genre_idx = 0;

    for(; index < g_ref_lib_configurations.max_num_genre_settings; index++)
    {
        /* Find a matching index for genre value */
        if (genre == g_ref_lib_configurations.genre_values[index].value)
        {
            strncpy(genre_string, (const char*)g_ref_lib_configurations.genre_values[index].name, MAX_STR_LEN);
            /* Now loop through the sub genres for the matched genre value */
            for (; sub_genre_idx < g_ref_lib_configurations.max_num_sub_genre_settings[index]; sub_genre_idx++)
            {
                if (sub_genre == g_ref_lib_configurations.sub_genre_values[index][sub_genre_idx].value)
                {
                    strncpy(sub_genre_string, (const char*)g_ref_lib_configurations.sub_genre_values[index][sub_genre_idx].name, MAX_STR_LEN);
                    ret_status = DP_API_STATUS_OK;
                    break;
                }
            }
            break;
        }
    }

    FillDefaultConfigValue (genre, genre_string, index, g_ref_lib_configurations.max_num_genre_settings);
    if (ret_status != DP_API_STATUS_OK)
    {
        FillDefaultConfigValue (sub_genre, sub_genre_string, sub_genre_idx, 0);
    }
    return ret_status;
}

SYSTEM_STATUS DPA_DB_GetChannelTypeValues(uint32_t svc_type, char* svc_type_string)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t index = 0;

    for(; index < g_ref_lib_configurations.max_num_channel_types; index++)
    {
        if (svc_type == g_ref_lib_configurations.channel_types[index].value)
        {
            if (strncpy(svc_type_string, (const char*)g_ref_lib_configurations.channel_types[index].name, MAX_STR_LEN))
            {
                ret_status = DP_API_STATUS_OK;
            }
            break;
        }
    }
    FillDefaultConfigValue (svc_type, svc_type_string, index, g_ref_lib_configurations.max_num_channel_types);
    return ret_status;
}

ULONG DBP_UTIL_GetEpisodeNumberFromEventTitle(UBYTE *event_title, USHORT length)
{
    char *title = NULL;
    ULONG episode_number = 0;
    USHORT idx = 0;
    USHORT delimter_pre1_hex = g_pvr_configurations.series_prefix1_episode_delimiter;
    UBYTE *delimiter_pre2_text = g_pvr_configurations.series_prefix2_episode_delimiter;
    USHORT delimiter_pre2_len = 0;

    if ((0 == length) || !event_title || (0 == delimter_pre1_hex) || !delimiter_pre2_text)
    {
        return episode_number;
    }

    /*
        delimter_pre1_hex is hex number 0x95 will be there in title
        delimiter_pre2_text is static text where we can pick number after this text
        format:  <series_title><0x95><episode_static_string><episode_number>
        example: "ABC'0x95' Ep15"
    */
    for (idx = 0; idx < length; idx++)
    {
        if (event_title[idx] != delimter_pre1_hex)
        {
            continue;
        }

        if (EOK == strstr_s(event_title, length, delimiter_pre2_text,
                    DBP_SERIES_EPISODE_DELIMITER_LENGTH, &title))
        {
            delimiter_pre2_len = strnlen_s(delimiter_pre2_text,
                            DBP_SERIES_EPISODE_DELIMITER_LENGTH);

            if (strnlen_s(title, length) > delimiter_pre2_len)
            {
                episode_number = atoi(&title[delimiter_pre2_len]);
            }
        }
        break;
    }
    return episode_number;
}

XULONG DBP_GetEpisodeNumberFromEventTitle(XUCHAR *event_title, XUSHORT max_event_length)
{
    return (XULONG) DBP_UTIL_GetEpisodeNumberFromEventTitle((UBYTE *)event_title, (USHORT)max_event_length);
}

SYSTEM_STATUS DP_DB_UpdateDBProperties(DBP_DB_TYPE db_type, UBYTE *sql_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG   cnt = 0;
    DP_DB_INFO  *db_info = NULL;
    BOOLEAN     lock_acquired = FALSE;
    sqlite3     *db_handle = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_UpdateDBProperties");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(NULL == sql_query)
        {
            PVR_LOG_ERROR(("invalid params..sql_query:0x%x",sql_query));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* acquire write lock */
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_UPDATE))
        {
            status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("Acquire Update DB Lock failed"));
            break;
        }

        /* mark as true because write lock is acquired */
        lock_acquired = TRUE;

        db_info = DP_DB_GetDataBaseInfo(db_type, DBP_GetCurrentSystemMode());
        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_ERROR(("get DB handle is NULL for db_type:%u!!!!", db_type));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                continue;
            }

            /* dont break as we can update another db */
            if(NULL == (db_handle = db_info ->db_handle[cnt]))
            {
                PVR_LOG_WARN(("db_handle is invalid...cnt:%u",cnt));
                continue;
            }

            if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
            {
                PVR_LOG_ERROR(("update failed cnt:%u sql_query:%s error message [%s]",
                                    cnt,
                                    sql_query,
                                    sqlite3_errmsg(db_handle)));
                /* dont break as we can update another db */
            }
        }
        status = DP_API_STATUS_OK;

    }while(false);

    if(TRUE == lock_acquired)
    {
        DP_DB_ReleaseDBAccess(db_type, DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_DB_UpdateDeleteTableProp(DBP_DB_TYPE db_type, UBYTE *sql_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG   cnt = 0;
    DP_DB_INFO  *db_info = NULL;
    BOOLEAN         lock_acquired = FALSE;
    sqlite3         *db_handle = NULL;

    PVR_DECLARE_FUNCTION("DP_DB_UpdateDeleteTableProp");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(NULL == sql_query)
        {
            PVR_LOG_ERROR(("invalid params..sql_query:0x%x",sql_query));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* acquire write lock */
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_WRITE))
        {
            status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("Acquire write DB Lock failed for db_type:%u", db_type));
            break;
        }

        /* mark as true because write lock is acquired */
        lock_acquired = TRUE;

        db_info = DP_DB_GetDataBaseInfo(db_type, DBP_GetCurrentSystemMode());
        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_ERROR(("get DB handle is NULL for db_type:%u !!!!", db_type));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                continue;
            }

            /* dont break as we can update another db */
            if(NULL == (db_handle = db_info ->db_handle[cnt]))
            {
                PVR_LOG_WARN(("db_handle is invalid...cnt:%u",cnt));
                continue;
            }

            if(SQLITE_OK != sqlite3_exec(db_handle, sql_query, NULL, NULL, NULL))
            {
                PVR_LOG_ERROR(("delete table update failed cnt:%u sql_query:%s error message [%s] db_type:%u",
                                    cnt,
                                    sql_query,
                                    sqlite3_errmsg(db_handle),
                                    db_type));
                /* dont break as we can update another db */
            }
        }
        status = DP_API_STATUS_OK;

    }while(false);

    if(TRUE == lock_acquired)
    {
        DP_DB_ReleaseDBAccess(db_type, DBC_DB_ACCESS_TYPE_WRITE);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

