/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or  issued  to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : signup_db.c
*  Author               :
*  Originated           :
*
*  Description          : Signup db initialization and support
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <errno.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"

/* CMCF Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "deviceman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

/* API includes */
#include "xtv1_037.h"
#include "x37_ctlg_proj.h"
#include "x37_ctlg.h"
#include "xsignup.h"
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

#ifdef SAM_USED
#include "sam.h"
#endif

/* Service includes */
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "pvr_internal.h"
#include "dp_db_planner.h"
#include "pvr_access.h"
#include "pvr_cfg.h"
#include "dp_xtvutil.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvr_init.h"
#include "pvr_log.h"
#include "pvrquery.h"
#include "pvrqueryutil.h"
#include "pvrxctlg.h"
#include "db_client_internal.h"
#include "db_client_api.h"
#include "pvr_util.h"
#include "ctlg_defines.h"
#include "ctlg_msp.h"
#include "ctlg_import.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"
#include "pvrxsignup.h"

#ifdef ENABLE_PROCESS_PRIVILEGE
#define ACCESS_PERM_666  (0666)

#define NDS_MW  10000
#define NDS_U1  10001
#endif

// TODO : remove this by putting caller on PPVR_SERIES_SUPPORTED
#ifndef PPVR_SERIES_SUPPORTED
/* Stubs if not series enabled */
SYSTEM_STATUS SIGNUPDB_CreateDatabase(void)
{
    return SYSTEM_STATUS_OK;
}
#endif /* PPVR_SERIES_SUPPORTED */


static EMD_SIGNUP_PROP *g_signup_catalog_props = NULL;
static ULONG g_signup_catalog_props_size = 0;

DP_DB_INFO g_signup_db_info;

static SYSTEM_STATUS PopulateSignupDBInfo(DVR_SYSTEM_MODE mode);
static void InitializeCommonSignupProperties(void);
static SYSTEM_STATUS SignupPostTableCreationOp(DBP_DB_TYPE table_type,
                                DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);
extern XSTATUS XtvModeCallback(XINIT_MODE_BITMASK mode, XULONG user_data);

/*****************************************************************************
 *  Function Name : SIGNUPDB_GetDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get SIGNUPDB write handle.
 *                  To read SIGNUP DB, use DP_DB_AcqireReadHandle(...SIGNUP...)
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - PVRDB Write handle.
 *
 *
 *****************************************************************************/
sqlite3* SIGNUPDB_GetDBHandle(void)
{
    return g_signup_db_info.db_handle[PVRDB_INDEX_PRIMARY];
}

/*****************************************************************************
 *  Function Name : SIGNUPDB_GetBackupDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get SIGNUPDB write handle.
 *                  To read SIGNUP DB, use DP_DB_AcqireReadHandle(...SIGNUP...)
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - PVRDB Write handle.
 *
 *
 *****************************************************************************/
sqlite3* SIGNUPDB_GetBackupDBHandle(void)
{
    return g_signup_db_info.db_handle[PVRDB_INDEX_BACKUP];
}

SYSTEM_STATUS SIGNUPDB_AddInt(UBYTE *sql_stmt, EMD_SIGNUP_PROP filter_type, LONG filter_value, char *append)
{
    return DP_UTIL_AddInt(PVRDB_DB_TYPE_SIGNUP, sql_stmt, filter_type, filter_value, append);
}

SYSTEM_STATUS SIGNUPDB_AddStr(UBYTE *sql_stmt, EMD_SIGNUP_PROP filter_type, char *filter_value, char *append)
{
    return DP_UTIL_AddStr(PVRDB_DB_TYPE_SIGNUP, sql_stmt, filter_type, filter_value, append);
}

SYSTEM_STATUS SIGNUPDB_AddIntWithOperand(UBYTE *sql_stmt, EMD_SIGNUP_PROP filter_type,
    LONG filter_value, char *operand, char *append)
{
    return DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_SIGNUP, sql_stmt, filter_type, filter_value, operand, append);
}

EMD_SIGNUP_PROP SIGNUPDB_GetSignupPvrPropertyID(ULONG xtv_property_id)
{
    USHORT cnt = 0;

    if (xtv_property_id != XCATALOG_PROP_ILLEGAL)
        for (; cnt < EMD_SIGNUP_PROP_MAX; cnt++)
            if (g_signup_db_schema_prop[cnt].xtv_property_index == xtv_property_id)
                return cnt;

    return EMD_SIGNUP_PROP_MAX;
}

SYSTEM_STATUS SIGNUPDB_Init(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    DP_DB_INFO      *db_info = NULL;
    BOOLEAN         lock_acquired = FALSE;

    PVR_DECLARE_FUNCTION("SIGNUPDB_Init");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("mode :%d\n",mode));
    do
    {
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            PVR_LOG_WARN(("Signup is not supported in LIVE mode"));
            break;
        }

        if (DP_API_STATUS_OK != (return_status = PVRXSIGNUP_OpenXSignup()))
        {
            PVR_LOG_WARN(("Failed to open xsignup list handle return_status[%d]",return_status));
            break;
        }

        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_SIGNUP,
                                                DBC_DB_ACCESS_TYPE_WRITE))
        {
            return_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("Delete DB Lock failed"));
            break;
        }

        lock_acquired = TRUE;
        /*Don't access via DBP_GetCurrentSystemMode, since during bootup
           initializations this mode may not be properly set*/
        if (g_signup_db_info.db_state >= PVRDB_STATE_INITIALIZED)
        {
            return_status = DP_API_STATUS_ALREADY_EXIST;
            break;
        }

        db_info = DataBaseInfoInit(PVRDB_DB_TYPE_SIGNUP, DVR_SYSTEM_MODE_PVR);
        return_status = PopulateSignupDBInfo(DVR_SYSTEM_MODE_PVR);

        if(SYSTEM_STATUS_IS_OK(return_status))
        {
            /*Ignoring ERROR knowingly, as let us try to create a db at worst case*/
            PVR_LOG_INFO1(("In PVR mode, call HandleRollForward to create/open DB"));
            HandleRollForward(PVRDB_DB_TYPE_SIGNUP);
        }

        InitializeCommonSignupProperties();
    }while(FALSE);

    if(TRUE == lock_acquired)
    {
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_SIGNUP, DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_INFO1(("CREATE TABLE Finished with 0x%08X", return_status));
    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

/* Returns common properties between XDB and signup DB */
ULONG SIGNUPDB_GetCommonSignupProperties(EMD_SIGNUP_PROP **prop_list)
{
    if (NULL != prop_list)
    {
        *prop_list = g_signup_catalog_props;
    }

    return g_signup_catalog_props_size;
}

/* Initialising properties list which should be synchronised with XDB */
static void InitializeCommonSignupProperties(void)
{
    ULONG   cnt = 0;
    ULONG   indx = 0;
    ULONG   prop_total = 0;

    PVR_DECLARE_FUNCTION("InitializeCommonSignupProperties");
    PVR_LOG_FN_ENTRY();

    if (NULL == g_signup_catalog_props)
    {
        /* Finding the count of EMD properties which directly mapped with XTV also for updates */
        for (cnt = 0; cnt < g_signup_db_schema_prop_size; cnt++)
        {
            if (g_signup_db_schema_prop[cnt].is_xtv_prop == UPDATE_XTV_YES)
            {
                prop_total++;
            }
        }

        if (0 < prop_total)
        {
            /* For adding program id in that list by default */
            prop_total++;
            /* For adding EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB in that list by default */
            prop_total++;
            g_signup_catalog_props_size = prop_total;
            g_signup_catalog_props = (EMD_SIGNUP_PROP *)DP_Malloc(prop_total * sizeof(EMD_SIGNUP_PROP));
        }

        /* Creating the list of EMD properies which directly mapped with XTV also for updates */
        if (NULL != g_signup_catalog_props)
        {
            g_signup_catalog_props[indx++] = EMD_SIGNUP_PROP_AUTO_ID;
            g_signup_catalog_props[indx++] = EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB;

            for (cnt = 0; cnt < g_signup_db_schema_prop_size; cnt++)
            {
                if ((g_signup_db_schema_prop[cnt].is_xtv_prop == UPDATE_XTV_YES) &&
                    (prop_total > indx))
                {
                    /* 'cnt' denotes 'EMD_SIGNUP_PROP_XXXXX' please refer the enum @EMD_SIGNUP_PROP */
                    g_signup_catalog_props[indx++] = cnt;
                }
            }
        }
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
}

ULONG SIGNUPDB_GetSignupDBPropCount(void)
{
    return (ULONG)(g_signup_db_schema_prop_size);
}

ULONG SIGNUPDB_GetTransSignupDBPropCount(void)
{
    return (ULONG)(g_trans_signup_table_schema_prop_size);
}

/* Read from config and populate signup DB info */
static SYSTEM_STATUS PopulateSignupDBInfo(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    char            folder_path[DBP_FILE_NAME_LENGTH] = {0};
    DP_DB_INFO      *db_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_SIGNUP, mode);

    PVR_DECLARE_FUNCTION("PopulateSignupDBInfo");

    if (DVR_SYSTEM_MODE_PVR == mode)
    {
        /* planner db is created based on config config */
        if(!strncmp((char *)g_signup_configurations.storage_format,
            SIGNUP_DB_STORAGE_TYPE_RAM, MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, DP_DB_FOLDER_PATH);
            strcpy(db_info->vfx_id, DP_DB_VFX_IDENTIFIER);
        }
        else if(!strncmp((char *)g_signup_configurations.storage_format,
            SIGNUP_DB_STORAGE_TYPE_PERSISTENT_EXT2, MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, PVR_DB_EXT2_FOLDER_PATH);
            /* Even for ext2 we provide the vfx id as XFS due to Linux call(open,close,remove...)failure the presist of Planner & Signup DB is not working */
            strcpy(db_info->vfx_id, PVR_DB_XTVFS_VFX_ID);/*Previous value is PVR_DB_EXT2_VFX_ID*/
        }
        else if(!strncmp((char *)g_signup_configurations.storage_format,
            SIGNUP_DB_STORAGE_TYPE_PERSISTENT_XTVFS, MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, "");
            strcpy(db_info->vfx_id, PVR_DB_XTVFS_VFX_ID);
        }
        else
        {
            PVR_LOG_FATAL(("SIGNUP_DB_STORAGE_FORMAT neither RAM nor HDD in config"));
            return_status = DP_API_STATUS_NOT_OK;
        }

        sprintf(db_info->file_name[PVRDB_INDEX_PRIMARY], "%s%s%s",
            folder_path, DP_SIGNUP_DB_NAME, DP_DB_EXTENSION);
        sprintf(db_info->file_name[PVRDB_INDEX_BACKUP], "%s%s%s",
            folder_path, DP_BKP_SIGNUP_DB_NAME, DP_DB_EXTENSION);
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        sprintf(db_info->file_name[PVRDB_INDEX_RAM_COPY], "%s%s%s",
            DP_DB_FOLDER_PATH,DP_SIGNUP_DB_NAME, DP_DB_EXTENSION);
#endif
    }

    return return_status;
}

SYSTEM_STATUS SIGNUPDB_CreateDatabase(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *db_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_SIGNUP, mode);
    sqlite3         *db_handle = NULL;
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
#ifdef ENABLE_PROCESS_PRIVILEGE
    int ret = 0;
#endif
    PVR_DECLARE_FUNCTION("SIGNUPDB_CreateDatabase");
    PVR_LOG_FN_ENTRY();

    do
    {
        if( NULL == db_info )
        {
            PVR_LOG_FATAL(("db_info is NULL"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (PVRDB_INDEX_MAX <= db_index)
        {
            PVR_LOG_FATAL(("ILLEGAL db_index[%d]", db_index));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        /*This will open DB file if it is present, else it will create it and open*/
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if(PVRDB_INDEX_RAM_COPY == db_index)
        {
            /* Not needed to specify vfx_id for PVRDB_INDEX_RAM_COPY */
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_info->file_name[db_index],
                                    &db_info->db_handle[db_index],
                                    (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                    NULL);
        }
        else
#endif
        {
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_info->file_name[db_index],
                                                &db_info->db_handle[db_index],
                                                (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                                (const char *)db_info->vfx_id);
        }

        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("sqlite3_open_v2(SIGNUP_DB_NAME: [%s]," \
                " SIGNUP_DB_VFX_IDENTIFIER: [%s]) " \
                "failed with 0x%08X", db_info->file_name[db_index],
                db_info->vfx_id, sqlite_status));

            return_status = DP_API_STATUS_NOT_OK;
            if (NULL != db_info->db_handle[db_index])
            {
                PVR_LOG_FATAL(("open failed error message [%s] ",
                    sqlite3_errmsg(db_info->db_handle[db_index])));

                DPUTIL_SQLITE3_CLOSE_V2(db_info->db_handle[db_index]);
                db_info->db_handle[db_index] = NULL;
            }
            break;
        }
#ifdef ENABLE_PROCESS_PRIVILEGE
        else
        {
            if(!strncmp((char *)g_signup_configurations.storage_format,SIGNUP_DB_STORAGE_TYPE_PERSISTENT_EXT2,MAX_STORAGE_OPTION_LEN-1))
                {
                    ret = chown(db_info->file_name[db_index], NDS_U1, NDS_MW);
                    ret = chmod(db_info->file_name[db_index], ACCESS_PERM_666);
                }
        }
#endif

        db_handle = db_info->db_handle[db_index];
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        if(PVRDB_INDEX_RAM_COPY == db_index)
        {
            return_status = DP_DB_ApplyPragma(db_handle);
        }
        else
#endif
        {
            return_status = DP_DB_ApplyDbProperties(db_handle);
        }

        if (!SYSTEM_STATUS_IS_OK(return_status))
        {
            PVR_LOG_FATAL(("Signup [%s] failed with 0x%08X",
                db_info->file_name[db_index], return_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        return_status = SIGNUPDB_CreateTable(PVRDB_DB_TYPE_SIGNUP, mode, db_index);
        if(SYSTEM_STATUS_IS_OK(return_status))
        {
            return_status = SIGNUPDB_CreateTable(PVRDB_DB_TYPE_TRANS_SIGNUP, mode, db_index);
            return_status |= SIGNUPDB_CreateTable(PVRDB_DB_TYPE_DELETED, mode, db_index);
        }

    } while(FALSE);

    PVR_LOG_INFO1(("SIGNUPDB_CreateDatabase return_status[0x%x]", return_status));
    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS SIGNUPDB_CreateTable(DBP_DB_TYPE table_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *db_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_SIGNUP, mode);
    sqlite3         *db_handle = db_info->db_handle[db_index];
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char            *create_table_stmt = NULL;
    char            *sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("SIGNUPDB_CreateTable");
    PVR_LOG_FN_ENTRY();

    do
    {

        if (((table_type != PVRDB_DB_TYPE_SIGNUP)
            && (table_type != PVRDB_DB_TYPE_TRANS_SIGNUP)
            && (table_type != PVRDB_DB_TYPE_DELETED))
            || (db_index >= PVRDB_INDEX_MAX))
        {
            PVR_LOG_FATAL(("db_index is invalid [%d] ",db_index));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        create_table_stmt = (char *)DP_Malloc(PVR_QUERY_SIZE);
        if (NULL == create_table_stmt)
        {
            PVR_LOG_FATAL(("Memory unavailable to create table_stmt"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if(table_type == PVRDB_DB_TYPE_SIGNUP)
        {
            DP_DB_PrepareCreateTableStatement(create_table_stmt, g_signup_db_schema_prop,
                        g_signup_db_schema_prop_size,
                        (UBYTE *)TABLE_SIGNUP);
        }
        else if(table_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
        {
            DP_DB_PrepareCreateTableStatement(create_table_stmt, g_trans_signup_table_schema_prop,
                        g_trans_signup_table_schema_prop_size,
                        (UBYTE *)TABLE_TRANS_SIGNUP);
        }
        else if(table_type == PVRDB_DB_TYPE_DELETED)
        {
            DP_DB_PrepareCreateTableStatement(
                                    create_table_stmt,
                                    g_signup_delete_table_schema_prop,
                                    g_signup_delete_table_schema_prop_size,
                                    (UBYTE *)TABLE_DELETED);
        }

        sqlite_status = sqlite3_exec(db_handle,
                                        create_table_stmt,
                                        NULL,
                                        NULL,
                                        &sqlite_message);

        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("CREATE TABLE failed in [%s] with 0x%08X error[%s]",
                db_info->file_name[db_index],
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
            break;



        }
    } while(FALSE);

    if(NULL != create_table_stmt)
    {
        DP_Free(create_table_stmt);
    }

    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        if(table_type == PVRDB_DB_TYPE_SIGNUP)
        {
            return_status = SignupPostTableCreationOp(table_type, mode, db_index);
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if(table_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
        {
            return_status = SignupPostTableCreationOp(table_type, mode, db_index);
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS SignupPostTableCreationOp(DBP_DB_TYPE table_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *db_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_SIGNUP, mode);
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("SignupPostTableCreationOp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* For PVR Mode HandleRollForward will take care of this preparation */
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            if (PVRDB_INDEX_PRIMARY == db_index)
            {
                if(table_type == PVRDB_DB_TYPE_SIGNUP)
                {
                    return_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_SIGNUP, mode, db_index);
                }
                else if(table_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
                {
                    return_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_TRANS_SIGNUP, mode, db_index);
                }
            }
        }

        /* CAUTION!!! Don't write any logic below this break which are
            applicable for backup DB also. */
        if (PVRDB_INDEX_BACKUP == db_index)
        {
            return_status = DP_API_STATUS_OK;
            PVR_LOG_INFO1(("Breaking from here as it is for backup db only"));
            break;
        }

        if(table_type == PVRDB_DB_TYPE_SIGNUP)
        {
            /*creating indexes in primary db*/
            DP_DB_CreateIndexes(g_signup_configurations.indexes, g_signup_configurations.number_of_indexes,
                               PVRDB_DB_TYPE_SIGNUP,db_info->db_handle[db_index]);

            /* Create new PVR DB handle for read only. It will be accessed only
             * in DBP_GetContent method.
             *
             */
            return_status = DP_DB_CreatePVRDBReadHandle(db_info, DEFAULT_READ_HANDLE_INDEX);
            db_info->db_state = PVRDB_STATE_INITIALIZED;
            if(DP_API_STATUS_OK != return_status)
            {
                PVR_LOG_FATAL(("status [0x%08X]", return_status));
                break;
            }
        }
        else if(table_type == PVRDB_DB_TYPE_TRANS_SIGNUP)
        {
            /* No need to create pvr db handle since we maintain trans-signup properties only in evo-db
                and since there are fewer fields in trans_signup_table, no need of indexing also. */
            return_status = DP_API_STATUS_OK;
        }
        PVR_LOG_INFO1(("db_handle[%p]", db_info->db_handle[PVRDB_INDEX_PRIMARY]));
    } while (FALSE);

    /* Do we need to send db created notification to any client? */

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/*
 * Synchronize signup properties with xsignup properties.
 */
SYSTEM_STATUS SIGNUPDB_SynchronizeSignupWithXSignup(void)
{
    SYSTEM_STATUS   system_status;

    PVR_DECLARE_FUNCTION("SIGNUPDB_SynchronizeXSignupWithSignupDB");
    PVR_LOG_FN_ENTRY();
    /*
     * Updating XSIGNUP that the Synchronisation has been started.
     */
    PVRXSIGNUP_SetDPSyncInProgress(TRUE);

    /*
     * Remove invalid entries from dp signup and xsignup databases.
     * even it fails proceed to sync with properties.
     */
    system_status = PVRXSIGNUP_RemoveInvalidSignupEntries();
    if(DP_API_STATUS_OK != system_status)
    {
        PVR_LOG_ERROR(("Failed to remove invalid entries from signup system_status[%lu]"
            , system_status));
    }
    /*
     * Synchrnize all signup properties with xsignup properties.
     */
    system_status = PVRXSIGNUP_SynchronizeSignupWithXSignup();
    if(DP_API_STATUS_OK != system_status)
    {
        PVR_LOG_ERROR(("Failed to sync properties with signup system_status[%lu]"
            , system_status));
    }

    /*
     * Updating XSIGNUP that the Synchronisation has been done.
     */
    PVRXSIGNUP_SetDPSyncInProgress(FALSE);

    PVR_LOG_FN_EXIT (system_status);

    return system_status;
}

SYSTEM_STATUS SIGNUPDB_Shutdown(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    int32_t         sql_status = SQLITE_ERROR;
    uint32_t        indx = 0;
    DP_DB_INFO      *signup_info = NULL;
    uint32_t        read_hndl_count = SIGNUP_CFG_GetReadHandleCount();
    BOOLEAN         is_read_access_acquired = FALSE;
    BOOLEAN         is_write_access_acquired = FALSE;

    PVR_DECLARE_FUNCTION("SIGNUPDB_Shutdown");
    PVR_LOG_INFO1(("mode[%d]", mode));

    do
    {
        signup_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_SIGNUP, mode);

        if (NULL == signup_info || NULL == signup_info->db_handle[PVRDB_INDEX_PRIMARY])
        {
            /* signup_info->db_handle is null this can happen for initialization */
            PVR_LOG_ERROR(("signup_info is null for mode [%d]", mode));
            break;
        }

        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_SIGNUP,DBC_DB_ACCESS_TYPE_READ))
        {
            PVR_LOG_FATAL(("Signup_shutdown :  DB read Lock failed"));
            break;
        }

        is_read_access_acquired = TRUE;
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_SIGNUP,DBC_DB_ACCESS_TYPE_WRITE))
        {
            PVR_LOG_FATAL(("DBC_DB_ACCESS_TYPE_WRITE failed"));
            break;
        }

        is_write_access_acquired = TRUE;
        PVR_LOG_INFO1(("Got db access, proceeding shutdown db"));

        sstatus = DP_API_STATUS_OK;

        /* Finalize all statements for read handle */
        for (indx = 0; indx < read_hndl_count; indx ++)
        {

            if (NULL == &signup_info->read_handle[indx])
            {
                PVR_LOG_INFO1(("Read hndl at index[%d], is not initialzed", indx));
                continue;
            }

            sstatus |= PVRDB_Prepared_FinalizeAll(PVRDB_DB_TYPE_SIGNUP,
                                                    &signup_info->read_handle[indx]);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_FATAL(("Failed to Finalize at read hndl index[%d], total[%d]", indx, read_hndl_count));
                break;
            }
            if (NULL != signup_info->read_handle[indx].db_read_handle)
            {
                sql_status = DPUTIL_SQLITE3_CLOSE_V2(signup_info->read_handle[indx].db_read_handle);
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_FATAL(("Failed to Finalize at read hndl index[%d], total[%d]", indx, read_hndl_count));
            /* No point in proceeding further as sqlite3_close_v2 would fail
               with a prepared statement not finalized */
            break;
        }

        sstatus = DP_DB_FinalizeInsertUpdateStmt(PVRDB_DB_TYPE_SIGNUP,mode);

        /* Destroy read handle */
        if (NULL != signup_info->db_handle[PVRDB_INDEX_PRIMARY])
        {
            sql_status = DPUTIL_SQLITE3_CLOSE_V2(signup_info->db_handle[PVRDB_INDEX_PRIMARY]);
        }

        if ((DVR_SYSTEM_MODE_PVR == mode) && (NULL != signup_info->db_handle[PVRDB_INDEX_BACKUP]))
        {
            sql_status |= DPUTIL_SQLITE3_CLOSE_V2(signup_info->db_handle[PVRDB_INDEX_BACKUP]);
        }

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);

        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            signup_info->db_handle[PVRDB_INDEX_PRIMARY] = NULL;
            signup_info->db_handle[PVRDB_INDEX_BACKUP] = NULL;
            signup_info->db_state = PVRDB_STATE_UNINITIALIZED;
        }
    } while (false);


    if ((NULL != signup_info) && (NULL != signup_info->read_handle))
    {
        DP_Free(signup_info->read_handle);
        signup_info->read_handle = NULL;
    }

    if (TRUE == is_write_access_acquired)
    {
        PVR_LOG_INFO1(("Released DB access write!!"));
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_SIGNUP, DBC_DB_ACCESS_TYPE_WRITE);
    }

    if (TRUE == is_read_access_acquired)
    {
        PVR_LOG_INFO1(("Released DB access read!!"));
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_SIGNUP, DBC_DB_ACCESS_TYPE_READ);
    }

    PVR_LOG_INFO1(("sstatus[0x%x], sql_status[0x%x]", sstatus, sql_status));
    return (sstatus);

}

