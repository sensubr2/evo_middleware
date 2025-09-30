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
*  File Name            : pvr_db.c
*  Author               :
*  Originated           :
*
*  Description          : PVR db initialization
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
#ifdef ENABLE_CDVR_CACHE_SUPPORT
#include "ppsc_api.h"
#endif /* ENABLE_CDVR_CACHE_SUPPORT */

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
#include "pvr_init.h"
#include "pvr_log.h"
#include "pvrquery.h"
#include "pvrqueryutil.h"
#include "pvrxctlg.h"
#include "db_client_internal.h"
#include "db_client_api.h"
#include "pvr_util.h"
#ifdef ENABLE_CDVR_CACHE_SUPPORT
#include "ppsc_api.h"
#include "cdvr_cache.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */
#endif /* ENABLE_CDVR_CACHE_SUPPORT */
#include "ctlg_defines.h"
#include "ctlg_msp.h"
#include "ctlg_import.h"
#include "pvr_prepared_query.h"
#include "dp_db_util.h"
#ifdef ENABLE_SYNC_AND_GO
#include "transcode_prepared_query.h"
#endif

#ifdef ENABLE_PROCESS_PRIVILEGE
#define ACCESS_PERM_666  (0666)

#define NDS_MW  10000
#define NDS_U1  10001
#endif

DP_DB_INFO g_reminderdb_info;
DP_DB_INFO g_plannerdb_info;

extern STOP_DEVICE_ACTIVITY_INFO g_stop_dev_activity_info;
static EMD_PLANNER_PROP *g_planner_catalog_props = NULL;
static ULONG g_planner_catalog_props_size = 0;
/*
PVR_DB_SCHEMA_USER_VERSION usage:
bit 31              - not used
bit 30 to bit 21    - major version (in future odd and even numbers or bit masks can be used
                        to say something about version change)
bit 20 to bit 0     - minor version

PVR_DB_SCHEMA_USER_VERSION (in binary):
val  -  0       0  0  0  0  0  0  0  0  0  0    0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  0  1
bits -  31      30 29 28 27 26 25 24 23 22 21   20 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
        |RSVD|  |       Major version       |   |                   Minor version                            |

#define PVR_DB_SCHEMA_USER_VERSION  (0x00000001)
*/




/*********** Prototype **************/
static SYSTEM_STATUS PlannerPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);


#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS PrepareTranscodeInsertUpdateStmt(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);
static SYSTEM_STATUS TranscodePostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);
#endif

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
static SYSTEM_STATUS DeletedTblPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);
#endif

static SYSTEM_STATUS PosterTblPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

static void InitializeCommonXDBProperties(void);
static SYSTEM_STATUS PopulatePlannerDBInfo(DVR_SYSTEM_MODE mode);
extern XSTATUS XtvModeCallback(XINIT_MODE_BITMASK mode, XULONG user_data);
extern XSTATUS DP_HDD_DeviceStopCallback(          XULONG  device_handle,
                                                   XINIT_STOP_DEVICE_REASON reason,
                                                   XULONG user_data);
/************** Funtion implementations ****************/

 /*!
  *   Planner DB init
  */

/* Read from config and populate planner DB info */
static SYSTEM_STATUS PopulatePlannerDBInfo(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    char            folder_path[DBP_FILE_NAME_LENGTH] = {0};
    DP_DB_INFO      *db_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);

    PVR_DECLARE_FUNCTION("PopulatePlannerDBInfo");

    /* INFORMATION!!! The checking for RAM storage for PLANNER is to validate whether
        this is a cloud DVR or not. If it is cloud DVR, Engine will be
        staying in LIVE mode only, but we can record in cloud, so
        planner.db is required */
    if (DVR_SYSTEM_MODE_LIVE == mode)
    {
        /* Reminder db is always created at RAM, hence no need of config */
        strcpy(folder_path, DP_DB_FOLDER_PATH);
        strcpy(db_info->vfx_id, DP_DB_VFX_IDENTIFIER);
        sprintf(db_info->file_name[PVRDB_INDEX_PRIMARY], "%s%s%s", folder_path, DP_REMINDER_DB_NAME, DP_DB_EXTENSION);
    }
    else
    {
        /* planner db is created based on config config */
        if(!strncmp((char *)g_pvr_configurations.storage_format, PVR_DB_STORAGE_TYPE_RAM, MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, DP_DB_FOLDER_PATH);
            strcpy(db_info->vfx_id, DP_DB_VFX_IDENTIFIER);
        }
        else if(!strncmp((char *)g_pvr_configurations.storage_format,PVR_DB_STORAGE_TYPE_PERSISTENT_EXT2,MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, PVR_DB_EXT2_FOLDER_PATH);
            /* Even for ext2 we provide the vfx id as XFS due to Linux call(open,close,remove...)failure the presist of Planner & Signup DB is not working*/
            strcpy(db_info->vfx_id, PVR_DB_XTVFS_VFX_ID); /*Previous value is PVR_DB_EXT2_VFX_ID*/
        }
        else if(!strncmp((char *)g_pvr_configurations.storage_format,PVR_DB_STORAGE_TYPE_PERSISTENT_XTVFS,MAX_STORAGE_OPTION_LEN-1))
        {
            strcpy(folder_path, "");
            strcpy(db_info->vfx_id, PVR_DB_XTVFS_VFX_ID);
        }
        else
        {
            PVR_LOG_FATAL(("PVR_DB_STORAGE_FORMAT neither RAM nor HDD in config"));
            return_status = DP_API_STATUS_NOT_OK;
        }

        sprintf(db_info->file_name[PVRDB_INDEX_PRIMARY], "%s%s%s", folder_path, DP_PLANNER_DB_NAME, DP_DB_EXTENSION);
        sprintf(db_info->file_name[PVRDB_INDEX_BACKUP], "%s%s%s", folder_path, DP_BKP_PLANNER_DB_NAME, DP_DB_EXTENSION);
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
        sprintf(db_info->file_name[PVRDB_INDEX_RAM_COPY], "%s%s%s", DP_DB_FOLDER_PATH,DP_PLANNER_DB_NAME, DP_DB_EXTENSION);
#endif
    }

    return return_status;
}

SYSTEM_STATUS PVRDB_PlannerInit(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *db_info = NULL;
    XSTATUS         xstatus = X_ERROR;
    BOOLEAN         lock_acquired = FALSE;
 #if IS_DVRLITE_OR_PVR
    XINIT_COMMAND_FUNCS command_function    = {0};
#endif /* IS_DVRLITE_OR_PVR */
    PVR_DECLARE_FUNCTION("PVRDB_PlannerInit");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PVRDB_PlannerInit mode :%d\n",mode));
    do
    {
        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE))
        {
            return_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            PVR_LOG_FATAL(("Delete DB Lock failed"));
            break;
        }
        lock_acquired = TRUE;

        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
             /*Don't access via DBP_GetCurrentSystemMode, since during bootup
                initializations this mode may not be properly set*/
            if (g_reminderdb_info.db_state >= PVRDB_STATE_INITIALIZED)
            {
                return_status = DP_API_STATUS_ALREADY_EXIST;
                break;
            }
        }
        else if (DVR_SYSTEM_MODE_PVR == mode)
        {
            /* Don't access via DBP_GetCurrentSystemMode, since during bootup
               initializations this mode may not be properly set */
            if (g_plannerdb_info.db_state >= PVRDB_STATE_INITIALIZED)
            {
                return_status = DP_API_STATUS_ALREADY_EXIST;
                break;
            }
        }
        else
        {
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        db_info = DataBaseInfoInit(PVRDB_DB_TYPE_PLANNER, mode);
        return_status = PopulatePlannerDBInfo(mode);

        if(SYSTEM_STATUS_IS_OK(return_status))
        {
            /* Data provider should register with device manager */
            /* Set the power need as true */
            if (mode == DVR_SYSTEM_MODE_PVR )
            {
#if IS_DVRLITE_OR_PVR
                /* register the xinit command functions */
                PVR_LOG_INFO1(("PVRDB_Init  xtvfs, so registering to XTV"));
                command_function.entering_mode_func = XtvModeCallback;
                command_function.stop_device_activity_func = DP_HDD_DeviceStopCallback;

                xstatus = XINIT_RegisterCommandFuncs((XCHAR*)PVRDB_CLIENT,
                                command_function, (XULONG)PVRDB_DB_TYPE_PLANNER,
                                &db_info->xtv_user_handle);
                if (X_OK != xstatus)
                {
                    PVR_LOG_FATAL(("XINIT_RegisterCommandFuncs Failed!! status [%d]", xstatus));
                    return_status = DP_API_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                    g_stop_dev_activity_info.xtv_user_handle = db_info->xtv_user_handle;
                    /* Ignoring ERROR knowingly, as let us try to create a db at worst case */
                    PVR_LOG_INFO1(("In PVR mode, thus call HandleRollForward to create/open DB"));
                    HandleRollForward(PVRDB_DB_TYPE_PLANNER);
                }
#endif
            }
#if IS_ZAPPER_OR_DVRLITE /* For PVR boxes reminder.db is not required to be created */
            else
            {
                /* Live mode, hence primary DB alone is enough */
                PVR_LOG_INFO1(("In LIVE mode, thus call PVRDB_CreateDatabase to create DB"));
                return_status = PVRDB_CreateDatabase(mode, PVRDB_INDEX_PRIMARY);
            }
#endif

#ifdef ENABLE_CDVR_CACHE_SUPPORT
            if(SYSTEM_STATUS_IS_OK(return_status))
            {
                return_status = CDVRCache_InitCloudDVRCache();
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
                if (SYSTEM_STATUS_IS_OK(return_status))
                {
                    return_status = DBP_CDVR_NH_TB_CreateTable();
                }
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */
            }
#endif /* ENABLE_CDVR_CACHE_SUPPORT */
        }

        InitializeCommonXDBProperties();
    }while(FALSE);

    if(TRUE == lock_acquired)
    {
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_INFO1(("CREATE TABLE Finished with 0x%08X", return_status));
    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS PVRDB_PlannerShutdown(DVR_SYSTEM_MODE mode)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    int32_t         sql_status = SQLITE_ERROR;
    uint32_t        indx = 0;
    DP_DB_INFO      *pvrdb_info = NULL;
    uint32_t        read_hndl_count = PVRDB_CFG_GetReadHandleCount();
    BOOLEAN         is_read_access_acquired = FALSE;
    BOOLEAN         is_write_access_acquired = FALSE;

    PVR_DECLARE_FUNCTION("PVRDB_PlannerShutdown");
    PVR_LOG_INFO1(("mode[%d]", mode));

    do
    {

            /* pvrdb_info->db_handle is null this can happen for initialization */

        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ))
        {
            PVR_LOG_FATAL(("DBC_DB_ACCESS_TYPE_READ failed"));
            break;
        }

        is_read_access_acquired = TRUE;
        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE))
        {
            PVR_LOG_FATAL(("DBC_DB_ACCESS_TYPE_WRITE failed"));
            break;
        }

        is_write_access_acquired = TRUE;
        PVR_LOG_INFO1(("Got db access, proceeding shutdown db"));
        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
        if (NULL == pvrdb_info || NULL == pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY])
        {
            PVR_LOG_ERROR(("pvrdb_info is null for mode [%d]", mode));
            break;
        }

        sstatus = DP_API_STATUS_OK;

        /* Finalize all statements for read handle */
        for (indx = 0; indx < read_hndl_count; indx ++)
        {
            if (NULL == &pvrdb_info->read_handle[indx])
            {
                PVR_LOG_INFO1(("Read hndl at index[%d], is not initialzed", indx));
                continue;
            }

            sstatus |= PVRDB_Prepared_FinalizeAll(PVRDB_DB_TYPE_PLANNER,
                    &pvrdb_info->read_handle[indx]);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_FATAL(("Failed to Finalize at read hndl index[%d], total[%d]",
                            indx, read_hndl_count));
                break;
            }
            /* readhandles needs a data base close */

            if (NULL != (pvrdb_info->read_handle[indx]).db_read_handle)
            {
                sql_status = DPUTIL_SQLITE3_CLOSE_V2((pvrdb_info->read_handle[indx]).db_read_handle);
            }

        }

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_FATAL(("Failed to Finalize at read hndl index[%d], total[%d]",
                           indx, read_hndl_count));
            /* No point in proceeding further as sqlite3_close_v2 would fail
               with a prepared statement not finalized */
            break;
        }

        sstatus = DP_DB_FinalizeInsertUpdateStmt(PVRDB_DB_TYPE_PLANNER,mode);

        /* Destroy read handle */
        if (NULL != pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY])
        {
            sql_status = DPUTIL_SQLITE3_CLOSE_V2(pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]);
        }

        if ((DVR_SYSTEM_MODE_PVR == mode) && (NULL != pvrdb_info->db_handle[PVRDB_INDEX_BACKUP]))
        {
            sql_status |= DPUTIL_SQLITE3_CLOSE_V2(pvrdb_info->db_handle[PVRDB_INDEX_BACKUP]);
        }

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
        if (SYSTEM_STATUS_IS_OK(sstatus))
        {
            pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY] = NULL;
            pvrdb_info->db_handle[PVRDB_INDEX_BACKUP] = NULL;
            pvrdb_info->db_state = PVRDB_STATE_UNINITIALIZED;
        }
    } while (false);

    if ((NULL != pvrdb_info) && (NULL != pvrdb_info->read_handle))
    {
        DP_Free(pvrdb_info->read_handle);
        pvrdb_info->read_handle = NULL;
    }

    if (TRUE == is_write_access_acquired)
    {
        PVR_LOG_INFO1(("Released DB access write!!"));
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }

    if (TRUE == is_read_access_acquired)
    {
        PVR_LOG_INFO1(("Released DB access read!!"));
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    }

    PVR_LOG_INFO1(("sstatus[0x%x], sql_status[0x%x]", sstatus, sql_status));
    return (sstatus);
}

SYSTEM_STATUS PVRDB_AddInt(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append)
{
    return DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, append);
}

/*****************************************************************************
 *  Function Name : PVRDB_AddInt64
 *****************************************************************************/
 /*!
 *  \brief          Interface to add 64 bit integer value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRDB_AddInt64(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, sqlite3_int64 filter_value, char *append)
{
    return DP_UTIL_AddInt64(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, append);
}

SYSTEM_STATUS PVRDB_AddIntWithOperand(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type,
                                        LONG filter_value, char *operand, char *append)
{
    return DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, operand, append);
}

SYSTEM_STATUS PVRDB_AddStr(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, char *filter_value, char *append)
{
    return DP_UTIL_AddStr(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, append);
}

SYSTEM_STATUS PVRDB_AddDVBLangCode(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, ISO639 code, char *append)
{
    return DP_UTIL_AddDVBLangCode(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, code, append);
}

SYSTEM_STATUS PVRDB_AddMin(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append)
{
    return DP_UTIL_AddMin(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, append);
}

SYSTEM_STATUS PVRDB_AddMax(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append)
{
    return DP_UTIL_AddMax(PVRDB_DB_TYPE_PLANNER, sql_stmt, filter_type, filter_value, append);
}

/* Checks given XTV Catalog property being there in Planner DB */
BOOLEAN PVRDB_IsXTVPropertyUpdateSupported(ULONG prop)
{
    USHORT  cnt = 0;
    BOOLEAN is_xtv_prop = FALSE;

    cnt = PVRDB_GetPvrPropertyID(prop);
    if (EMD_PLANNER_PROP_MAX > cnt)
    {
        is_xtv_prop = DP_DB_IsXTVProperty(PVRDB_DB_TYPE_PLANNER, cnt);
    }

    return is_xtv_prop;
}

EMD_PLANNER_PROP PVRDB_GetPvrPropertyID(ULONG xtv_property_id)
{
    USHORT cnt = 0;

    if (xtv_property_id != XCATALOG_PROP_ILLEGAL)
        for (; cnt < g_pvr_db_schema_prop_size; cnt++)
            if (g_pvr_db_schema_prop[cnt].xtv_property_index == xtv_property_id)
                return cnt;

    return EMD_PLANNER_PROP_MAX;
}

UBYTE *PVRDB_GetPropertyName(EMD_PLANNER_PROP indx)
{
    return DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, indx);
}

PVRDB_SQL_DATATYPE PVRDB_GetSQLDataType(EMD_PLANNER_PROP indx)
{
    PVRDB_SQL_DATATYPE pvrdb_sql_datatype = SQL_DATATYPE_NONE;
    PVR_DECLARE_FUNCTION("PVRDB_GetSQLDataType");

    pvrdb_sql_datatype = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_PLANNER, indx);
    PVR_LOG_INFO1(("PVRDB_GetPropertyType : Unsupported Index[%d] ", indx));
    return pvrdb_sql_datatype;
}

#ifdef ENABLE_SYNC_AND_GO
ULONG PVRDB_GetTransPropertyID(ULONG xtv_property_id)
{
    USHORT cnt = 0;

    if (xtv_property_id != XCATALOG_PROP_ILLEGAL)
        for (; cnt < g_trans_db_schema_prop_size; cnt++)
            if (g_trans_db_schema_prop[cnt].xtv_property_index == xtv_property_id)
                return cnt;

    return EMD_TRANSCODE_PROP_MAX;
}
#endif

/*****************************************************************************
 *  Function Name : PVRDB_GetDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get PVRDB write handle.
 *                  To read PVR DB, use PVRDB_AcqireReadHandle() method.
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - PVRDB Write handle.
 *
 *
 *****************************************************************************/

sqlite3* PVRDB_GetDBHandle(DVR_SYSTEM_MODE mode)
{
    sqlite3 *pvrdb_handle = g_reminderdb_info.db_handle[PVRDB_INDEX_PRIMARY];
    PVR_DECLARE_FUNCTION("PVRDB_GetDBHandle");

    /* Don't change this logic to read mode from
        DBP_GetCurrentSystemMode, because mode
        might not have been set when this func is
        called sometimes */
    if (DVR_SYSTEM_MODE_PVR == mode)
    {
        pvrdb_handle = g_plannerdb_info.db_handle[PVRDB_INDEX_PRIMARY];
    }
    PVR_LOG_INFO1(("PVRDB_GetDBHandle:Taken write handle[%p]",pvrdb_handle));

    return pvrdb_handle;
}

/*****************************************************************************
 *  Function Name : PVRDB_GetBackupDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get PVRDB write handle.
 *                  To read PVR DB, use PVRDB_AcqireReadHandle() method.
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - PVRDB Write handle.
 *
 *
 *****************************************************************************/

sqlite3* PVRDB_GetBackupDBHandle(DVR_SYSTEM_MODE mode)
{
    sqlite3 *pvrdb_handle = NULL;
    PVR_DECLARE_FUNCTION("PVRDB_GetBackupDBHandle");

    /* Don't change this logic to read mode from
        DBP_GetCurrentSystemMode, because mode
        might not have been set when this func is
        called sometimes */
    if (DVR_SYSTEM_MODE_PVR == mode)
    {
        pvrdb_handle = g_plannerdb_info.db_handle[PVRDB_INDEX_BACKUP];
    }
    PVR_LOG_INFO1(("PVRDB_GetDBHandle:Taken write handle[%p]",pvrdb_handle));

    return pvrdb_handle;
}

/* Returns common properties between XDB and Planner DB */
ULONG PVRDB_GetCommonXDBProperties(EMD_PLANNER_PROP **prop_list)
{
    if (NULL != prop_list)
    {
        *prop_list = g_planner_catalog_props;
    }

    return g_planner_catalog_props_size;
}

/**********************/
/* Static function definition  */
/**********************/

SYSTEM_STATUS PVRDB_CreateDatabase(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
    sqlite3         *db_handle = NULL;
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
#ifdef ENABLE_PROCESS_PRIVILEGE
    int ret = 0;
#endif

    PVR_DECLARE_FUNCTION("PVRDB_CreateDatabase");
    PVR_LOG_FN_ENTRY();
    do
    {
        if( NULL == pvrdb_info )
        {
            PVR_LOG_FATAL(("pvrdb_info is NULL"));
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
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)pvrdb_info->file_name[db_index],
                                    &pvrdb_info->db_handle[db_index],
                                    (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                    NULL);
        }
        else
#endif
        {
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)pvrdb_info->file_name[db_index],
                                                &pvrdb_info->db_handle[db_index],
                                                (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                                (const char *)pvrdb_info->vfx_id);
        }

        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("sqlite3_open_v2(PLANNER_DB_NAME: [%s]," \
                " PLANNER_DB_VFX_IDENTIFIER: [%s]) " \
                "failed with 0x%08X", pvrdb_info->file_name[db_index],
                pvrdb_info->vfx_id, sqlite_status));

            return_status = DP_API_STATUS_NOT_OK;
            if (NULL != pvrdb_info->db_handle[db_index])
            {
                PVR_LOG_FATAL(("open failed error message [%s] ",
                    sqlite3_errmsg(pvrdb_info->db_handle[db_index])));

                DPUTIL_SQLITE3_CLOSE_V2(pvrdb_info->db_handle[db_index]);
                pvrdb_info->db_handle[db_index] = NULL;
            }
            break;
        }
#ifdef ENABLE_PROCESS_PRIVILEGE
        else
        {
            if(!strncmp((char *)g_pvr_configurations.storage_format,PVR_DB_STORAGE_TYPE_PERSISTENT_EXT2,MAX_STORAGE_OPTION_LEN-1))
                {
                    ret = chown( pvrdb_info->file_name[db_index], NDS_U1, NDS_MW);
                    ret = chmod(pvrdb_info->file_name[db_index], ACCESS_PERM_666);
                }
        }
#endif
        db_handle = pvrdb_info->db_handle[db_index];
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
            PVR_LOG_FATAL(("Planner [%s] failed with 0x%08X",
                pvrdb_info->file_name[db_index], return_status));

            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        return_status = PVRDB_PlannerCreateTable(mode, db_index);

        if(DVR_SYSTEM_MODE_PVR == mode)
        {
            if(SYSTEM_STATUS_IS_OK(return_status))
            {
                return_status = PVRDB_TranscodeCreateTable(mode, db_index);
            }
            if(SYSTEM_STATUS_IS_OK(return_status))
            {
                return_status = PVRDB_DeletedTblCreateTable(mode, db_index);
                return_status |= PVRDB_PosterTblCreateTable(mode, db_index);
            }
        }
    } while(FALSE);

    PVR_LOG_INFO1(("PVRDB_CreateDatabase return_status[0x%x]", return_status));
    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS PVRDB_PlannerCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
    sqlite3         *db_handle = pvrdb_info->db_handle[db_index];
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char            *create_table_stmt = NULL;
    char            *sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_PlannerCreateTable");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(db_index >= PVRDB_INDEX_MAX)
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

        DP_DB_PrepareCreateTableStatement(create_table_stmt, g_pvr_db_schema_prop,
                        g_pvr_db_schema_prop_size,
                        (UBYTE *)TABLE_PLANNER);
        sqlite_status = sqlite3_exec(db_handle,
                                        create_table_stmt,
                                        NULL,
                                        NULL,
                                        &sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("CREATE TABLE failed in [%s] with 0x%08X error[%s]",
                pvrdb_info->file_name[db_index],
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
        return_status = PlannerPostTableCreationOp(mode, db_index);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS PlannerPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PlannerPostTableCreationOp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* For PVR Mode HandleRollForward will take care of this preparation */
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            if (PVRDB_INDEX_PRIMARY == db_index)
            {
                return_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_PLANNER, mode, db_index);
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

        /*creating indexes in primary db*/
        DP_DB_CreateIndexes(g_pvr_configurations.indexes, g_pvr_configurations.number_of_indexes,
                           PVRDB_DB_TYPE_PLANNER,pvrdb_info->db_handle[db_index]);

        /* Create new PVR DB handle for read only. It will be accessed only
         * in DBP_GetContent method.
         *
         */
        return_status = DP_DB_CreatePVRDBReadHandle(pvrdb_info, DEFAULT_READ_HANDLE_INDEX);
        pvrdb_info->db_state = PVRDB_STATE_INITIALIZED;
        if(DP_API_STATUS_OK != return_status)
        {
            PVR_LOG_FATAL(("PlannerPostTableCreationOp status [0x%08X]", return_status));
            break;
        }

        PVR_LOG_INFO1(("PlannerPostTableCreationOp db_handle[%p]", pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]));
    } while (FALSE);

    if(DP_API_STATUS_OK == return_status)
    {
#ifndef PPVR_SERIES_SUPPORTED
       DBP_SetSystemMode(mode);
       DBP_SetCurrentDVRSystemMode(mode);
#endif

        /*Not posting EVENT_DBP_DB_CREATED here since updates are in progress, sending EVENT_DBP_DB_CREATED after PVRDB_PlannerInit is done*/

#ifdef ENABLE_CDVR_CACHE_SUPPORT
        return_status = CDVRCache_InitCloudDVRCache();
#endif /* ENABLE_CDVR_CACHE_SUPPORT */
#ifdef ENABLE_PPVR_DEBUG
        PrintPPVRDB(PVRDB_DB_TYPE_PLANNER);
#endif
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

ULONG PVRDB_GetPlannerDBPropCount(void)
{
    return (ULONG)(g_pvr_db_schema_prop_size);
}

/* Initialising properties list which should be synchronised with XDB */
static void InitializeCommonXDBProperties(void)
{
    ULONG   cnt = 0;
    ULONG   indx = 0;
    ULONG   prop_total = 0;

    PVR_DECLARE_FUNCTION("InitializeCommonXDBProperties");
    PVR_LOG_FN_ENTRY();

    if (NULL == g_planner_catalog_props)
    {
        /* Finding the count of EMD properties which directly mapped with XTV also for updates */
        for (cnt = 0; cnt < g_pvr_db_schema_prop_size; cnt++)
        {
            if (g_pvr_db_schema_prop[cnt].is_xtv_prop == UPDATE_XTV_YES)
            {
                prop_total++;
            }
        }

        if (0 < prop_total)
        {
            /* For adding program id in that list by default */
            prop_total++;
            /* For adding EMD_PLANNER_PROP_IS_SYNC_WITH_XDB in that list by default */
            prop_total++;
            g_planner_catalog_props_size = prop_total;
            g_planner_catalog_props = (EMD_PLANNER_PROP *)DP_Malloc(prop_total * sizeof(EMD_PLANNER_PROP));
        }

        /* Creating the list of EMD properies which directly mapped with XTV also for updates */
        if (NULL != g_planner_catalog_props)
        {
            g_planner_catalog_props[indx++] = EMD_PLANNER_PROP_PROGRAMID;
            g_planner_catalog_props[indx++] = EMD_PLANNER_PROP_IS_SYNC_WITH_XDB;

            for (cnt = 0; cnt < g_pvr_db_schema_prop_size; cnt++)
            {
                if ((g_pvr_db_schema_prop[cnt].is_xtv_prop == UPDATE_XTV_YES) &&
                    (prop_total > indx))
                {
                    /* 'cnt' denotes 'EMD_PLANNER_PROP_XXXXX' please refer the enum @EMD_PLANNER_PROP */
                    g_planner_catalog_props[indx++] = cnt;
                }
            }
        }
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
}

SYSTEM_STATUS PVRDB_TranscodeCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
    sqlite3         *db_handle = pvrdb_info->db_handle[db_index];
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    ULONG           query_length = 0;
    char            *create_table_stmt = NULL;
    char            *sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_TranscodeCreateTable");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(db_index >= PVRDB_INDEX_MAX)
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

        DP_DB_PrepareCreateTableStatement(create_table_stmt, g_trans_db_schema_prop,
                        g_trans_db_schema_prop_size,
                        (UBYTE *)TABLE_TRANSCODE);

        sqlite_status = sqlite3_exec(db_handle,
                                        create_table_stmt,
                                        NULL,
                                        NULL,
                                        &sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("CREATE TABLE failed in [%s] with 0x%08X error[%s]",
                pvrdb_info->file_name[db_index],
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        memset(create_table_stmt, 0x0, PVR_QUERY_SIZE);
        query_length += snprintf((char *)(create_table_stmt + query_length),
                                 (PVR_QUERY_SIZE - query_length),
                                 "PRAGMA USER_VERSION=%d",
                                 PVR_DB_SCHEMA_USER_VERSION);
        PVR_LOG_INFO2(("PVRDB_TranscodeCreateTable: setting version[0x%x] for db_handle[0x%x] db[%s]",
            PVR_DB_SCHEMA_USER_VERSION, db_handle, pvrdb_info->file_name[db_index]));
        sqlite_status = sqlite3_exec(db_handle,
                                (char *)create_table_stmt,
                                NULL,
                                NULL,
                                (char **)&sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("Setting table version failed"\
                "sqliet_status[0x%x], err[%s]",
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
        }
    } while(FALSE);

    if(NULL != create_table_stmt)
    {
        DP_Free(create_table_stmt);
    }

#ifdef ENABLE_SYNC_AND_GO
    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        return_status = TranscodePostTableCreationOp(mode, db_index);
    }
#endif

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

ULONG PVRDB_GetTranscodeDBPropCount(void)
{
    return (ULONG)(g_trans_db_schema_prop_size);
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS TranscodePostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_TRANSCODE, mode);
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PlannerPostTableCreationOp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* For PVR Mode HandleRollForward will take care of this preparation */
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            if (PVRDB_INDEX_PRIMARY == db_index)
            {
                return_status = PrepareTranscodeInsertUpdateStmt(mode, db_index);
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

        /*creating indexes in primary db*/
        DP_DB_CreateIndexes(g_pvr_configurations.indexes, g_pvr_configurations.number_of_indexes,
                           PVRDB_DB_TYPE_TRANSCODE,pvrdb_info->db_handle[db_index]);
    } while (FALSE);

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS PrepareTranscodeInsertUpdateStmt(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PrepareTranscodeInsertUpdateStmt");
    PVR_LOG_FN_ENTRY();

    do
    {
        sstatus = TRANSPREPAREDQUERY_PrepareInsertStmt(mode, db_index);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Preparing insert statement failed status [0x%08X]", sstatus));
            break;
        }

        sstatus = TRANSPREPAREDQUERY_PrepareUpdateStmt(mode, db_index);
        if(DP_API_STATUS_OK != sstatus)
        {
            PVR_LOG_FATAL(("Preparing update statement failed status [0x%08X]", sstatus));
            break;
        }
    } while (FALSE);

    return sstatus;
}

#endif

SYSTEM_STATUS PVRDB_DeletedTblCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
    sqlite3         *db_handle = pvrdb_info->db_handle[db_index];
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    ULONG           query_length = 0;
    char            *create_table_stmt = NULL;
    char            *sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_DeletedTblCreateTable");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(db_index >= PVRDB_INDEX_MAX)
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

        DP_DB_PrepareCreateTableStatement(create_table_stmt, g_deleted_db_schema_prop,
                        g_deleted_db_schema_prop_size,
                        (UBYTE *)TABLE_DELETED);

        sqlite_status = sqlite3_exec(db_handle,
                                        create_table_stmt,
                                        NULL,
                                        NULL,
                                        &sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("CREATE TABLE failed in [%s] with 0x%08X error[%s]",
                pvrdb_info->file_name[db_index],
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        memset(create_table_stmt, 0x0, PVR_QUERY_SIZE);
        query_length += snprintf((char *)(create_table_stmt + query_length),
                                 (PVR_QUERY_SIZE - query_length),
                                 "PRAGMA USER_VERSION=%d",
                                 PVR_DB_SCHEMA_USER_VERSION);
        PVR_LOG_INFO2(("PVRDB_DeletedTblCreateTable: setting version[0x%x] for db_handle[0x%x] db[%s]",
            PVR_DB_SCHEMA_USER_VERSION, db_handle, pvrdb_info->file_name[db_index]));
        sqlite_status = sqlite3_exec(db_handle,
                                (char *)create_table_stmt,
                                NULL,
                                NULL,
                                (char **)&sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("Setting table version failed"\
                "sqliet_status[0x%x], err[%s]",
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
        }
    } while(FALSE);

    if(NULL != create_table_stmt)
    {
        DP_Free(create_table_stmt);
    }

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        return_status = DeletedTblPostTableCreationOp(mode, db_index);
    }
#endif

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS PVRDB_PosterTblCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    DP_DB_INFO      *pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_POSTER, mode);
    sqlite3         *db_handle = pvrdb_info->db_handle[db_index];
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    ULONG           query_length = 0;
    char            *create_table_stmt = NULL;
    char            *sqlite_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_PosterTblCreateTable");
    PVR_LOG_FN_ENTRY();

    do
    {
        if(db_index >= PVRDB_INDEX_MAX)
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

        DP_DB_PrepareCreateTableStatement(create_table_stmt, g_poster_db_schema_prop,
                        g_poster_db_schema_prop_size,
                        (UBYTE *)TABLE_POSTER);

        sqlite_status = sqlite3_exec(db_handle,
                                        create_table_stmt,
                                        NULL,
                                        NULL,
                                        &sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("CREATE TABLE failed in [%s] with 0x%08X error[%s]",
                pvrdb_info->file_name[db_index],
                sqlite_status, sqlite_message));

            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        memset(create_table_stmt, 0x0, PVR_QUERY_SIZE);
        query_length += snprintf((char *)(create_table_stmt + query_length),
                                 (PVR_QUERY_SIZE - query_length),
                                 "PRAGMA USER_VERSION=%d",
                                 PVR_DB_SCHEMA_USER_VERSION);
        PVR_LOG_INFO2(("PVRDB_PosterTblCreateTable: setting version[0x%x] for db_handle[0x%x] db[%s]",
            PVR_DB_SCHEMA_USER_VERSION, db_handle, pvrdb_info->file_name[db_index]));
        sqlite_status = sqlite3_exec(db_handle,
                                (char *)create_table_stmt,
                                NULL,
                                NULL,
                                (char **)&sqlite_message);
        if (SQLITE_OK != sqlite_status)
        {
            PVR_LOG_FATAL(("Setting table version failed"\
                "sqliet_status[0x%x], err[%s]",
                sqlite_status, sqlite_message));
            sqlite3_free(sqlite_message);
            return_status = DP_API_STATUS_NOT_OK;
        }
    } while(FALSE);

    if(NULL != create_table_stmt)
    {
        DP_Free(create_table_stmt);
    }

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
    if(SYSTEM_STATUS_IS_OK(return_status))
    {
        return_status = PosterTblPostTableCreationOp(mode, db_index);
    }
#endif

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS PosterTblPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PosterTblPostTableCreationOp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* For PVR Mode HandleRollForward will take care of this preparation */
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            if (PVRDB_INDEX_PRIMARY == db_index)
            {
                return_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_POSTER, mode, db_index);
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
    } while (FALSE);

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

ULONG PVRDB_GetPosterTblDBPropCount(void)
{
    return (ULONG)(g_poster_db_schema_prop_size);
}

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
ULONG PVRDB_GetDeletedTblDBPropCount(void)
{
    return (ULONG)(g_deleted_db_schema_prop_size);
}

static SYSTEM_STATUS DeletedTblPostTableCreationOp(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DeletedTblPostTableCreationOp");
    PVR_LOG_FN_ENTRY();

    do
    {
        /* For PVR Mode HandleRollForward will take care of this preparation */
        if (DVR_SYSTEM_MODE_LIVE == mode)
        {
            if (PVRDB_INDEX_PRIMARY == db_index)
            {
                return_status = DP_DB_PrepareInsertUpdateStmt(PVRDB_DB_TYPE_DELETED, mode, db_index);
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
    } while (FALSE);

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}
#endif /*RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC*/

