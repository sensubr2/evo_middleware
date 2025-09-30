/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : IBSI
*  Task/Module Name     : IBSI DB handling
*  File Name            : db_ibsi_util.c
*  Author               : REFUsers
*  Originated           : 07-Feb-2017
*
*  Description          : Handles IBSI db access

*******************************************************************************/

/*lint -e641 */
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <semaphore.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"

/* EMD includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "event_db.h"
#include "event_log.h"
#include "event_internal.h"
#include "event_cfg.h"
#include "db_log.h"
#include "db_dir_cache.h"
#include "db_ibsi_util.h"


/*lint +e607 */

#define TEMP_STRING_LENGTH_256   (256)
#define TEMP_STRING_LENGTH_128   (128)

/********************** static apis *******************************/

static SYSTEM_STATUS GetSegmentName(DBC_IBSI_SOURCE_DB_MASK source_db,
                                          UBYTE  **db_name_list);

static SYSTEM_STATUS GetSegmentCount(DBC_IBSI_SOURCE_DB_MASK source_db,
                                            USHORT *total_no_of_db);

static void **AllocateMemoryForSegmentNames(USHORT total_no_of_db);

static void FreeMemoryForSegmentNames(SHORT total_no_of_db,
                                                 UBYTE **db_name_list);

static SYSTEM_STATUS OpenDB(SHORT db_idx, DBC_DB_ACCESS_TYPE access_type,
                               char *file_name, sqlite3 **db_handle);

static SYSTEM_STATUS AttachDB(SHORT db_idx, USHORT start_idx, SHORT count,
                                  sqlite3 **db_handle, UBYTE **segment_list);

/********************** External apis *******************************/

SYSTEM_STATUS DB_IBSI_OpenDBs(DBC_IBSI_SOURCE_DB_MASK source_db,
                                   DBC_DB_ACCESS_TYPE      access_type,
                                   sqlite3 **              db_handle)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;
    UBYTE         **db_name_list = NULL;
    SHORT         source_db_idx = 0;
    USHORT        db_index = 0;
    USHORT        total_no_of_db =0;
    BOOLEAN       db_attach = 0;

    DB_DECLARE_FUNCTION ("DB_IBSI_OpenDBs");
    DB_LOG_FN_ENTRY();
    DB_LOG_PARAMS(( "source_db_index: %d, access_type: %d",
        source_db, access_type));

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
        (access_type >= DBC_DB_ACCESS_TYPE_LAST) || (db_handle == NULL))
    {
        DB_LOG_ERROR(("Invalid params.."));
        return DP_API_STATUS_NOT_OK;
    }

    /* DBC_IBSI_SOURCE_DB_SERVICE should be always 0x01 */
    for (source_db_idx = DBC_IBSI_SOURCE_DB_SERVICE;
        source_db_idx < DBC_IBSI_SOURCE_DB_LAST; source_db_idx <<= 1)
    {
        db_index = 0;

        DB_LOG_INFO1(("DB Index : %x %x", source_db_idx, DBC_IBSI_SOURCE_DB_LAST));
        if (!(source_db & source_db_idx))
            continue;

        ret_status = GetSegmentCount(source_db_idx, &total_no_of_db);
        if (!SYSTEM_STATUS_IS_OK(ret_status))
        {
            DB_LOG_ERROR(("GetSegmentCount for %0X src db failed",
                source_db_idx));

            if (NULL == *db_handle)
            {
                /*db is not available which is need to open first so return error from here*/
                break;
            }
            continue;
        }

        db_name_list = (UBYTE**) AllocateMemoryForSegmentNames(total_no_of_db);
        if (!db_name_list)
        {
            DB_LOG_ERROR(("Not able to allocate memory total_no_of_db %d..",
                total_no_of_db));
            break;
        }

        ret_status = GetSegmentName(source_db_idx, db_name_list);
        if (!SYSTEM_STATUS_IS_OK(ret_status))
        {
            DB_LOG_ERROR(("failed to get db name for idx %d. but continuing", source_db_idx));
            ret_status = DP_API_STATUS_OK;
            continue;
        }

        /* Open first db */
        if (NULL == *db_handle)
        {
            if (DP_API_STATUS_OK != (ret_status = OpenDB(source_db_idx,
                access_type, (char *)db_name_list[db_index], db_handle)))
            {
                DB_LOG_ERROR(("OpenDB for %0X src db failed", source_db_idx));
                break;
            }
            db_index++;
            db_attach = TRUE;
        }

        /*Need to avoid attaching of first db when db handle is valid.
               Because we already open the first db while creating db handle*/
        if (FALSE == db_attach)
        {
            db_index++;
            db_attach = TRUE;
        }

        ret_status = AttachDB(source_db_idx, db_index, total_no_of_db,
            db_handle, db_name_list);
        if (DP_API_STATUS_OK != ret_status)
        {
            DB_LOG_ERROR(("AttachDB for %0X src db failed", source_db_idx));
            break;
        }

        FreeMemoryForSegmentNames(total_no_of_db, db_name_list);
        db_name_list = NULL;
    }

    if (db_name_list)
    {
        FreeMemoryForSegmentNames(total_no_of_db, db_name_list);
        db_name_list = NULL;
    }

    DB_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DB_IBSI_CloseDBs(sqlite3 **db_handle)
{
    return DBE_CloseDBs(db_handle);
}

static SYSTEM_STATUS GetSegmentName( DBC_IBSI_SOURCE_DB_MASK source_db,
                             UBYTE  **db_name_list)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;
    USHORT db_usage_type;

    DB_DECLARE_FUNCTION("GetSegmentName");
	
    if (source_db == DBC_IBSI_SOURCE_DB_SERVICE)
    {
        if (!ERR_IS_OK(strcpy_s((char *)db_name_list[0], IBSI_MAX_FILE_NAME_LENGTH,
                        DB_IBSI_SERVICE_DB_NAME)))
        {
            DB_LOG_ERROR(( "Error while copying : %s", DB_IBSI_SERVICE_DB_NAME));
            ret_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        ret_status = DB_DIR_MapSourceDBValueToDBUsageType(source_db, &db_usage_type);
        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            ret_status = DB_DIR_GetSegmentNameList(db_usage_type, db_name_list);
        }
    }

    return ret_status;
}

/********************** static apis *******************************/
static SYSTEM_STATUS GetSegmentCount( DBC_IBSI_SOURCE_DB_MASK source_db,
                                    USHORT *total_no_of_db)
{
    SYSTEM_STATUS ret_status  = DP_API_STATUS_NOT_OK;
    USHORT        db_usage_type = 0;


    DB_DECLARE_FUNCTION("GetSegmentCount");
    DB_LOG_FN_ENTRY();

    if (source_db == DBC_IBSI_SOURCE_DB_SERVICE)
    {
        *total_no_of_db = 1;
        ret_status  = DP_API_STATUS_OK;
    }
    else
    {
        ret_status = DB_DIR_MapSourceDBValueToDBUsageType(source_db, &db_usage_type);
        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            *total_no_of_db = DB_DIR_GetSegmentCount(db_usage_type);

            if (!*total_no_of_db)
                ret_status  = DP_API_STATUS_NO_DATA;
        }
    }

    DB_LOG_INFO1(("getTotalNoOfDB for db_mask %0X, usage type %d, \
        total_no_of_db %d, STATUS 0x%x ", source_db, db_usage_type,
        *total_no_of_db, ret_status));

    DB_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static void **AllocateMemoryForSegmentNames(USHORT total_no_of_db)
{
    void **db_name_list = NULL;
    SHORT db_name_index = 0;
    
     DB_DECLARE_FUNCTION("AllocateMemoryForSegmentNames");

    db_name_list = (void **)DP_Malloc(total_no_of_db * sizeof(void *));
    if (db_name_list)
    {
        for(; db_name_index < total_no_of_db; db_name_index++)
        {
            db_name_list[db_name_index] = (void *)DP_Malloc(
                                        IBSI_MAX_FILE_NAME_LENGTH);
            if (NULL == db_name_list[db_name_index])
            {
                DB_LOG_ERROR(("db_name_list for %d db index failed",
                                       db_name_index ));
                FreeMemoryForSegmentNames(db_name_index, (UBYTE **)db_name_list);
                db_name_list = NULL;
                break;
            }
        }
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return db_name_list;
}

static void FreeMemoryForSegmentNames(SHORT total_no_of_db,
                                                 UBYTE **db_name_list)
{
    SHORT db_name_idx = 0;

    if (!db_name_list)
        return;

    for(db_name_idx = 0; (db_name_list[db_name_idx]) &&
        (db_name_idx < total_no_of_db); db_name_idx++)
    {
        DP_Free(db_name_list[db_name_idx]);
        db_name_list[db_name_idx] = NULL;
    }

    DP_Free(db_name_list);
    db_name_list = NULL;
}

static SYSTEM_STATUS OpenDB(SHORT db_idx, DBC_DB_ACCESS_TYPE access_type,
    char *file_name, sqlite3 **db_handle)
{
    UBYTE temp_buffer[TEMP_STRING_LENGTH_256] = {0};
    char *db_path = NULL;
    ULONG sqlite_flags  = 0;
    STATUS sqlite_status = ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION("OpenDB");
    DB_LOG_FN_ENTRY();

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
        DB_LOG_ERROR(("Invalid access type: %d", access_type));
        sqlite_flags = SQLITE_OPEN_READONLY;
        break;
    }

    if (db_idx == DBC_IBSI_SOURCE_DB_SERVICE)
    {
        if (sprintf((char*)temp_buffer, "%s%s", DP_DB_FOLDER_PATH,
            file_name) <= 0)
        {
            DB_LOG_ERROR(("Error while formatting text"));
        }
    }
    else
    {
        db_path = DB_DIR_GetDBPath();
        if (NULL != db_path)
        {
            if (sprintf((char*)temp_buffer, "%s%s", db_path,
                file_name) <= 0)
            {
                DB_LOG_ERROR(("Error while formatting text"));
            }
        }
    }

    DB_LOG_INFO1(("Open DB: [%s]", temp_buffer));

    sqlite_status = DBE_OpenDBAndSetPragma((const char*)temp_buffer, db_handle,
            sqlite_flags, g_dbe_configurations.db_page_cache_size);

    if (OK != sqlite_status)
    {
        DB_LOG_FATAL(("DB_OpenDBAndSetPragma(db_file_name: [%s]) failed with "
            "0x%08X", file_name, sqlite_status));
        status = DP_API_STATUS_NOT_OK;
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AttachDB(SHORT db_idx, USHORT start_idx, SHORT count,
    sqlite3 **db_handle, UBYTE **segment_list)
{
    UBYTE temp_buffer[TEMP_STRING_LENGTH_256] = {0};
    UBYTE db_alias_name[TEMP_STRING_LENGTH_128] = {0};
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    char db_ext[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    char *db_path = NULL;
    int seg_index = 0;
    STATUS sqlite_status = ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION("AttachDB");
    DB_LOG_FN_ENTRY();

    db_path = DB_DIR_GetDBPath();
    if (NULL == db_path)
    {
        DB_LOG_ERROR(("DB Path not available"));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    for(; start_idx < count; start_idx++)
    {
        if (2 == sscanf((const char *)segment_list[start_idx],"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
        {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
            sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&seg_index);
        }
        else
        {
            DB_LOG_WARN(("Unrecognised DB name [%s]. Valid DB name pattern is : [A-Za-z(_-)0-9].\%[db]",
                segment_list[start_idx]));
            continue;
        }

        status = DB_DIR_GetSegmentAliasName(db_idx, seg_index, db_alias_name);
        if (DP_API_STATUS_OK != status)
        {
           DB_LOG_ERROR(("DB_DIR_GetSegmentAliasName for %0X src db failed",
                          db_idx));
            continue;
        }

        sprintf((char*)temp_buffer, "ATTACH DATABASE '%s%s' AS '%s'",
                db_path, segment_list[start_idx], db_alias_name);

        DB_LOG_INFO1(("Attach DB: [%s]", temp_buffer));

        sqlite_status = sqlite3_exec(*db_handle, (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DB_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(*db_handle)));
            /* Not returning error as we opened the db successfully */
        }
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}