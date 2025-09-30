/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Product Name         : MDM
*  Task/Module Name     : ENC
*  File Name            : enc_toc_sqlite.c
*  Author               : Satish
*  Originated           : 29/05/2017
*
*  Description          : DB Engine file which implements the ENC Index databse.
*                         This infra supports multiple clinets as the code is thread safe
*                         there are read only global variables.
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */

#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>
#include <dirent.h>

#include <errno.h>
#include <string.h>

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

/* API includes */
#include "apitype.h"
#include "apimhc.h"
#include "systemconfig.h"
#include "xtvtypes.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "apiofs.h"
#include "x37_common.h"
#include "sam.h"
#include "diag_log.h"

#include "apimdm.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_log.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "mdm_utils.h"
#include "enc_internal.h"
#include "enc_toc_sqlite.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)   printf params; printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(params)   printf params; printf("\n");
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(params)   printf params; printf("\n");
#endif

#define CREATE_TABLE_INDEX                      (0U)
#define LINUX_FILE_SYSTEM_IDENTIFIER            "unix://"

#define INTEGRITY_STATUS_OK                     ("ok")
#define INTEGRITY_PREPARE_STMT                  ("PRAGMA quick_check;")
#define GET_USER_VERSION_STMT                   ("PRAGMA USER_VERSION;")
#define UPDATE_USER_VERSION_STMT                ("PRAGMA USER_VERSION=%d;")
#define QUERY_STRING_LEN_32                     (32)

typedef struct _ENC_TOC_QUERY
{
    uint32_t id;
    char*  query_string;
}ENC_TOC_QUERY;

static char f_enc_toc_create_table[] = " CREATE TABLE if not exists [Enc_Index] ("
                                       " [media_url] TEXT NOT NULL ON CONFLICT FAIL UNIQUE ON CONFLICT FAIL, "
                                       " [hash_key] [UNSIGNED INTEGER] PRIMARY KEY, "
                                       " [asset_size] INTEGER, "
                                       " [storage_type] INTEGER,"
                                       " [storage_path] TEXT, "
                                       " [download_time] INTEGER,"
                                       " [asset_type] INTEGER,"
                                       " [poster_status] INTEGER,"
                                       " [pid] INTEGER);" ;

/* Insert row into the index table */
static char f_enc_toc_insert_row[] = " INSERT INTO enc_index ( "
                                     " media_url, hash_key, asset_size, storage_type, "
                                     " storage_path, download_time, asset_type, poster_status, pid) "
                                     " VALUES (:A,:B,:C,:D,:E,:F,:G,:H,:I);";

/* Select an row from the TOC index table for matching hash_key & media_url */
static char f_enc_toc_select_query_by_hashkey[] = " SELECT rowid, media_url, hash_key, asset_size, storage_type, "
                                                  " storage_path, download_time, asset_type from enc_index "
                                                  " where hash_key=:A AND asset_type=:B AND media_url=:C;";

/* Delete row from the index table */
static char f_enc_toc_delete_query[] = "DELETE from enc_index where poster_status=:A AND asset_type=:B;";


/* select from the index table by poster storage status */
static char f_enc_toc_select_by_status_query[] = "SELECT storage_path from enc_index where poster_status=:A AND asset_type=:B;";

static char f_enc_toc_select_last_row[] = " SELECT rowid, media_url, hash_key, asset_size, storage_type, "
                                          " storage_path, download_time, asset_type from enc_index "                                                  
                                          " ORDER BY rowid DESC LIMIT 1;";
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
static char f_enc_toc_delete_query_by_hash[] = "DELETE from enc_index where hash_key=:A AND asset_type=:B AND media_url=:C;";
#endif

static ENC_TOC_QUERY f_enc_toc_query_list[]=
{
    {
     (uint32_t)ENC_TOC_QUERY_TYPE_INSERT_ROW,
     f_enc_toc_insert_row
    },

    {
     (uint32_t)ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY,
     f_enc_toc_select_query_by_hashkey
    },

    {
     (uint32_t)ENC_TOC_QUERY_TYPE_DELETE_QUERY,
     f_enc_toc_delete_query
    },

    {
     (uint32_t)ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY,
     f_enc_toc_select_by_status_query
    },
    
    {
     (uint32_t)ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW,
     f_enc_toc_select_last_row
    },

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
     {
      (uint32_t)ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY,
      f_enc_toc_delete_query_by_hash
     }
#endif

};

/** Static Functions Declarations **/

/**** Function Definitions ****/

/*****************************************************************************
*  Function Name : ENC_TOC_OpenDB
*****************************************************************************/
/*!
*  \brief         Opening index file in HDD
*
*  \param[in]     sqlite_db_context
*                 db_name
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_OpenDB(DBENGINE_API_DbContext **sqlite_db_context, char *db_name)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS       db_status;
    ENC_STORAGE_INFO    storage_info = {0};
    UBYTE               db_file_name[MAX_ENC_TOC_DB_PATH] = {0};
    bool                flag = false;

    MDM_DECLARE_FUNCTION("ENC_TOC_OpenDB");
    MDM_LOG_FN_ENTRY();

    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

#ifndef ENABLE_ENC_XTVFS_SUPPORT
    if (storage_info.info[1].file_system == MDM_ENC_STORAGE_TYPE_RAM)
    {
        sprintf(
            (char *)db_file_name,
            "%s%s%s",
            LINUX_FILE_SYSTEM_IDENTIFIER,
            storage_info.info[1].path,
            db_name);
    }
    else
    {
        sprintf(
            (char *)db_file_name,
            "%s%s",
            storage_info.info[1].path,
            db_name);
    }
#else
    sprintf(
             (char *)db_file_name,
             "sam://%d//%s%s%s",
             MDM_SAM_ENC_CLIENT_ID,
             storage_info.info[1].path,
             URL_SLASH_CHAR,
             db_name);
#endif

    do
    {
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open (
                                                            (const char*)db_file_name,
                                                            sqlite_db_context)))
        {
            MDM_LOG_ERROR(("Open DB failed for filename: %s, dbstatus :0x%X ,errormsg: 0x%X",
                            db_file_name, db_status,
                            ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA journal_mode=OFF;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            MDM_LOG_ERROR(("DBENGINE_API_Exec PRAGMA failed with db error: 0x%X"
                                "error message: %s", db_status,
                                ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA cache_size=100;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            MDM_LOG_ERROR(("PRAGMA cache_size set failed with db error: 0x%X"
                                "error message: %s", db_status,
                                ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA synchronous=NORMAL;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            MDM_LOG_ERROR(("PRAGMA synchronous=NORMAL set failed with db error: 0x%X"
                                "error message: %s", db_status,
                                ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "PRAGMA read_uncommitted=true;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            MDM_LOG_ERROR(("PRAGMA read_uncommitted=true set failed with db error: 0x%X"
                            "error message: %s", db_status,
                            ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
#ifdef ENABLE_ENC_XTVFS_SUPPORT        
         if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "PRAGMA locking_mode=EXCLUSIVE;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            MDM_LOG_ERROR(("PRAGMA  locking_mode=EXCLUSIVE set failed with db error: 0x%X"
                            "error message: %s", db_status,
                            ENC_TOC_DBErrorMsg(*sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
#endif  

    } while(flag);

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
*  Function Name : ENC_TOC_CloseDB
*****************************************************************************/
/*!
*  \brief         Close the TOC DB
*
*  \param[in]     sqlite_db_context
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_CloseDB(DBENGINE_API_DbContext* db_handle)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS       db_status;

    MDM_DECLARE_FUNCTION("ENC_TOC_CloseDB");
    MDM_LOG_FN_ENTRY();

    db_status = DBENGINE_API_Close(db_handle);
    if(DBENGINE_API_STATUS_OK != db_status)
    {
        MDM_LOG_ERROR(("DBENGINE_API_Close() failed with error: 0x%X "
                        "for db handle: 0x%X",
                        db_status,
                        db_handle));
        return_status = MDM_ENC_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
*  Function Name : ENC_TOC_CreateTable
*****************************************************************************/
/*!
*  \brief         Preapres & Executes 'table create' & 'index creation'statements
*
*  \param[in]     sqlite_db_context
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_CreateTable(DBENGINE_API_DbContext * sqlite_db_context)
{
    MDM_ENC_STATUS    return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS     db_status;
    bool              flag = false;
    DBENGINE_API_Stmt *create_prep_stmt_handle = NULL;
    DBENGINE_API_Stmt *index_prep_stmt_handle = NULL;

    MDM_DECLARE_FUNCTION("ENC_TOC_CreateTable");
    MDM_LOG_FN_ENTRY();

    do
    {
        /** Prepare Query CREATE_TABLE statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_create_table,
                        -1,
                        &create_prep_stmt_handle,
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_create_table,
                        create_prep_stmt_handle));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("create table failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        /** Execute Query CREATE_TABLE statement */
        db_status = DBENGINE_API_Step(create_prep_stmt_handle);
        if (DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("create table failed: [%d]"
                        "err_msg:%s", db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
        
    } while (flag);

     /* Since creation is only once, finalise the create statements here itself */
    if(NULL != create_prep_stmt_handle)
    {
        db_status = DBENGINE_API_Finalize(create_prep_stmt_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Finalisation of create_prep_stmt_handle "
                            "failed. status:%d\n error:%s\n", db_status,
                            ENC_TOC_DBErrorMsg(sqlite_db_context)));
            return_status = MDM_ENC_STATUS_NOT_OK;
        }
    }
    if(NULL != index_prep_stmt_handle)
    {
        db_status = DBENGINE_API_Finalize(index_prep_stmt_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Finalisation of index_prep_stmt_handle "
                            "failed. status:%d\n error:%s\n", db_status,
                            ENC_TOC_DBErrorMsg(sqlite_db_context)));
        }

    }
    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
*  Function Name : ENC_TOC_PrepEventStmt
*****************************************************************************/
/*!
*  \brief         Prepare TOC queries
*
*  \param[in]     sqlite_db_context
*  \param[in]     Query list
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_PrepEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                     DBENGINE_API_Stmt *prep_stmt_handle_list[])
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_NOT_OK;
    bool flag = false;

    MDM_DECLARE_FUNCTION("ENC_TOC_PrepEventStmt");
    MDM_LOG_FN_ENTRY();

    do
    {
        /** Prepare ENC_TOC_QUERY_TYPE_INSERT_ROW statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_INSERT_ROW].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_INSERT_ROW]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_INSERT_ROW].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_INSERT_ROW]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Insert row into table failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        /** Prepare ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Select from table failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        /** Prepare ENC_TOC_QUERY_TYPE_DELETE_QUERY statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_DELETE_QUERY].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_QUERY]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_DELETE_QUERY].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_QUERY]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Delete row from table failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        /** Prepare ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Select row from table by status failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }

        /** Prepare ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Select last row failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
        /** Prepare ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY statement */
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_context,
                        (char*)f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY].query_string,
                        -1,
                        &(prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY]),
                        NULL);
        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                        f_enc_toc_query_list[ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY].query_string,
                        prep_stmt_handle_list[ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY]));
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("Delete row from table by hash failed: [%d] err_msg:%s",
                        db_status,
                        ENC_TOC_DBErrorMsg(sqlite_db_context)));
            db_status = MDM_ENC_STATUS_NOT_OK;
            break;
        }
#endif
        return_status = MDM_ENC_STATUS_OK;
    } while(flag);

    MDM_LOG_FN_EXIT(return_status);
    return return_status;
}

/*****************************************************************************
*  Function Name : ENC_TOC_FinaliseEventStmt
*****************************************************************************/
/*!
*  \brief         Finalise TOC queries
*
*  \param[in]     sqlite_db_context
*  \param[in]     Query list
*  \param[in]     Number of queries
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_FinaliseEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                         DBENGINE_API_Stmt *prep_stmt_handle_list[],
                                         uint32_t num_of_prep_stmts)
{
    MDM_ENC_STATUS    return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS     db_status;
    uint32_t            u32loop;

    MDM_DECLARE_FUNCTION("ENC_TOC_FinaliseEventStmt");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Total Stmt:%u", num_of_prep_stmts));
    /* Finilase all prepare statements */
    for(u32loop = 0U; u32loop < num_of_prep_stmts; u32loop++)
    {
        if(NULL != prep_stmt_handle_list[u32loop])
        {
            db_status = DBENGINE_API_Finalize(prep_stmt_handle_list[u32loop]);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MDM_LOG_ERROR(("DBENGINE_API_Finalize() failed for prep hndl: "
                                "0x%X index %d with error: 0x%X error message: %s",
                               prep_stmt_handle_list[u32loop],
                               u32loop,
                               db_status,
                               ENC_TOC_DBErrorMsg(sqlite_db_context)));
                return_status = MDM_ENC_STATUS_NOT_OK;
                break;
            }
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return return_status;
}

/*****************************************************************************
*  Function Name : ENC_TOC_BindValues
*****************************************************************************/
/*!
*  \brief         This api will do binding with given query statement and bind value
*                  to given db file handleFinalise TOC queries
*
*  \param[in]       db_handle - db file handle. could be TOC
*  \param[in]       stmt     - The given value will be binded with this stmt.
*  \param[in]       num_binds     - num of values to be binded
*  \param[in]       ENC_TOC_BIND     - type & value to be binded
*
*  \return        Returns the status of the request as MDM_ENC_STATUS.
*                 possible values are
*                 MDM_ENC_STATUS_OK - Request executed successfully.
*                 MDM_ENC_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
MDM_ENC_STATUS ENC_TOC_BindValues(DBENGINE_API_DbContext* db_handle,
                                  DBENGINE_API_Stmt* stmt,
                                  int num_binds,
                                  ENC_TOC_BIND *binds)
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MDM_ENC_STATUS status = MDM_ENC_STATUS_OK;
    ENC_TOC_BIND *curr_bind = NULL;
    int bind_index = 0;

    MDM_DECLARE_FUNCTION("ENC_TOC_BindValues");
    MDM_LOG_FN_ENTRY();

    db_handle = db_handle;

    for (bind_index = 1; bind_index <= num_binds; bind_index++)
    {
        curr_bind = &binds[bind_index - 1];

        switch (curr_bind->type)
        {
            case ENC_TOC_BIND_TYPE_INTEGER:
            {
                MDM_LOG_INFO1(("Binding %d : INTEGER (Signed %10d, Unsigned %10u)",
                                   bind_index,
                                   (int)curr_bind->value.integer,
                                   curr_bind->value.integer));

                db_status = DBENGINE_API_BindInt(
                                stmt,
                                bind_index,
                                (int)curr_bind->value.integer);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MDM_LOG_ERROR(("Binding integer %u at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       curr_bind->value.integer,
                                       bind_index,
                                       db_status,
                                       ENC_TOC_DBErrorMsg(db_handle)));
                    status = MDM_ENC_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case ENC_TOC_BIND_TYPE_STRING:
            {
                MDM_LOG_INFO1(("Binding %d : STRING (length %u)",
                                   bind_index, curr_bind->length));
                db_status = DBENGINE_API_BindText(
                                stmt,
                                bind_index,
                                (char *)curr_bind->value.string,
                                (int)curr_bind->length);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MDM_LOG_ERROR(("Binding string at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       ENC_TOC_DBErrorMsg(db_handle)));
                    status = MDM_ENC_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid bind parameter type %d", curr_bind->type));
            }
            break;
        }
    }

    return (status);
}

/*****************************************************************************
 *  Function Name : ENC_TOC_ExecPrepStmt
 *****************************************************************************/
 /*!
 *  \brief          This function will execute the given prepare statement and
 *                  fetch the data from db and call the given callback
 *
 *  \param[in]      pPrepStmt         : prepare statement which is prepared by
 *                                      specific query string
 *  \param[out]     pArg              : input argument that is returned into callback.
 *  \param[out]     results           : number of results found
 *  \param[in]      xCallBack         : registered callback function
 *  \param[in]      is_multiple_read  : it would be below two values
 *
 *                                      false -> used to read a unique value from db
 *                                               (fetch unique value from db and reset pPrepStmt)
 *                                      true  -> used to read all records based on pPrepStmt
 *                                               basically, this value used by step.
 *                                              (fetch a record from db and don't do reset pPrepStmt
 *                                               until get DBENGINE_API_STATUS_DONE)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  DBENGINE_API_STATUS_ROW   - fetch a record successfully.
 *                  DBENGINE_API_STATUS_DONE  - finished execution on db and no more records to fetch.
 *                  DBENGINE_API_STATUS_ERROR - Unknown error occurred while fetching data from db.
 *
 *****************************************************************************/
SYSTEM_STATUS ENC_TOC_ExecPrepStmt(DBENGINE_API_Stmt*       pPrepStmt,
                                   void *                   pArg,
                                   void *                   results,
                                   ENC_TOC_PrepStmtCallBack xCallBack,
                                   uint8_t                  is_multiple_read)
{
    MDM_ENC_STATUS          status = MDM_ENC_STATUS_NOT_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    int32_t                 loop_indx = 0U;
    uint32_t                nCol = 0U;
    int8_t*                 azVals[MAX_COLUMNS_PER_TABLE]   = {0};
    int32_t                 izVals[MAX_COLUMNS_PER_TABLE]   = {0};
    int32_t                 azLen[MAX_COLUMNS_PER_TABLE]    = {0};
    DBENGINE_API_ColType    col_type;
    DBENGINE_API_Stmt*      pStmt = pPrepStmt;
    bool                    flag = true;

    MDM_DECLARE_FUNCTION("ENC_TOC_ExecPrepStmt");
    MDM_LOG_FN_ENTRY();

    (void)DBENGINE_API_CountColumns(pStmt, &nCol);

    while (flag)
    {
        db_status = DBENGINE_API_Step(pStmt);

        if (db_status == DBENGINE_API_STATUS_ROW)
        {
            for (loop_indx = 0; loop_indx < (int32_t)nCol; loop_indx++)
            {
                (void)DBENGINE_API_ColumnType(pStmt, loop_indx, &col_type);

                switch (col_type)
                {
                    case DBENGINE_API_ColTypeInteger:
                    {
                        (void)DBENGINE_API_ColumnInt(pStmt, loop_indx, &izVals[loop_indx]);
                    }
                    break;

                    case DBENGINE_API_ColTypeText:
                    {
                        (void)DBENGINE_API_ColumnText(pStmt, loop_indx, (char **)&azVals[loop_indx]);
                        (void)DBENGINE_API_ColumnBytes(pStmt, loop_indx, (int*)&azLen[loop_indx]);
                    }
                    break;

                    default :
                    {
                        MDM_LOG_ERROR(("unknown/unused col_type: %d", col_type));
                    }
                    break;
                }
            }
            if (xCallBack)
            {
                status = xCallBack(pArg, (int32_t)nCol, (const char**)azVals,
                                        azLen, izVals, results);

                if (MDM_ENC_STATUS_OK != status)
                {
                    MDM_LOG_INFO1(("xCallBack status Failed"));
                    (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
                    db_status = DBENGINE_API_STATUS_ERROR;
                    break;
                }
            }
        }
        else if (db_status == DBENGINE_API_STATUS_DONE)
        {
            (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
            break;
        }
        else
        {
            MDM_LOG_ERROR(("ENC_TOC_ExecPrepStmt failed 0x%08X", db_status));
            (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise -
                                              retain the status & return*/
            break;
        }

        /* single record read is over. so break the loop. */
        if(false == is_multiple_read)
        {
            break;
        }
    }

    MDM_LOG_FN_EXIT(db_status);
    return db_status;
}
bool ENC_IsFileExist(char* module_name, uint16_t module_name_length, uint32_t asset_type, DBENGINE_API_DbContext *db_handle, DBENGINE_API_Stmt*  pStmt)
{
    MDM_ENC_STATUS          ret_status = MDM_ENC_STATUS_OK;
    ENC_TOC_RECORD_DATA enc_toc_record = {0};
    bool ret_value = false;

    enc_toc_record.media_url = module_name;
    enc_toc_record.media_url_length = module_name_length;
    enc_toc_record.asset_type = asset_type;

    ret_status = ENC_GetRecordFromTOC(&enc_toc_record, db_handle, pStmt);
    if (ret_status == MDM_ENC_STATUS_OK)
    {
        ret_value = true;
    }

    return ret_value;
}

MDM_ENC_STATUS ENC_TOC_Select_Record_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result)
{
    MDM_ENC_STATUS          ret_status = MDM_ENC_STATUS_OK;
    ENC_TOC_RECORD_DATA *   enc_toc_record = result;
    uint32_t                col_index;
    uint32_t                str_length;

    MDM_DECLARE_FUNCTION("ENC_TOC_Select_Record_Callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    str_val = str_val;
    result = result;
    str_len = str_len;
    argc = argc;

    if(NULL != p_arg)
    {
        for(col_index = 0; col_index < (uint32_t)argc; col_index++)
        {
            switch(col_index)
            {
                case ENC_RESULT_ELEMENT_0: /* row id */
                {
                    enc_toc_record->rowid = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_1: /* media url */
                {
                    str_length = (uint32_t)str_len[col_index];
                    if(str_length != 0x00)
                    {
                        enc_toc_record->media_url_length = str_length;
                        memcpy(enc_toc_record->media_url, str_val[col_index],str_length);
                        enc_toc_record->media_url[str_length] = '\0';
                    }
                }
                break;

                case ENC_RESULT_ELEMENT_2: /* hash key */
                {
                    enc_toc_record->hash_key = (uint32_t)int_val[col_index];

                    MDM_LOG_INFO1(("Doing enc_toc_record->hash_key=%u", enc_toc_record->hash_key));
                }
                break;

                case ENC_RESULT_ELEMENT_3: /* asset size */
                {
                    enc_toc_record->asset_size = (uint32_t)int_val[col_index];;
                }
                break;

                case ENC_RESULT_ELEMENT_4:  /* storage_type */
                {
                    enc_toc_record->storage_type = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_5: /* storage path */
                {
                    str_length = (uint32_t)str_len[col_index];
                    if(str_length != 0 && enc_toc_record->storage_path != NULL)
                    {
                        enc_toc_record->storage_path_length = str_length;
                        memcpy(enc_toc_record->storage_path, str_val[col_index],str_length);
                        enc_toc_record->storage_path[str_length] = '\0';
                    }
                }
                break;

                case ENC_RESULT_ELEMENT_6: /* Download time */
                {
                    enc_toc_record->download_time = (uint32_t)int_val[col_index];
                }
                break;

                case ENC_RESULT_ELEMENT_7:  /* Asset type */
                {
                    enc_toc_record->asset_type = (uint32_t)int_val[col_index];
                }
                break;

                default:
                {
                }
                break;
                }
            }
        }
    else
    {
        MDM_LOG_FATAL(("One of the Input parameter is NULL"));
        ret_status = MDM_ENC_STATUS_INVALID_PARAMETERS;
    }

    MDM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

/* Function to check an record exists in the ENC TOC Database.
 * Only media URL has to be passed as IN Param
 * On sucess returns the TOC record as OUT put
 */
MDM_ENC_STATUS ENC_GetRecordFromTOC(ENC_TOC_RECORD_DATA *enc_toc_record, DBENGINE_API_DbContext *db_handle, DBENGINE_API_Stmt*  pStmt)
{
    ENC_TOC_BIND toc_binds[ENC_TOC_SELECT_MAX_BIND_VALUES] = {{0}};
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MDM_ENC_STATUS status = MDM_ENC_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ENC_GetRecordFromTOC");
    MDM_LOG_FN_ENTRY();

    toc_binds[0].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[0].value.integer  = MDM_UtilsGetHash(enc_toc_record->media_url);

    toc_binds[1].type = ENC_TOC_BIND_TYPE_INTEGER;
    toc_binds[1].value.integer  = enc_toc_record->asset_type;

    toc_binds[2].type = ENC_TOC_BIND_TYPE_STRING;
    toc_binds[2].value.string  = enc_toc_record->media_url;
    toc_binds[2].length  = enc_toc_record->media_url_length;

    status = ENC_TOC_BindValues(db_handle, pStmt,
                ENC_TOC_SELECT_MAX_BIND_VALUES, toc_binds);

    if (MDM_ENC_STATUS_OK != status)
    {
        MDM_LOG_ERROR(("Bind values Failed"));
        (void)DBENGINE_API_Reset(pStmt);
    }
    else
    {
        db_status = ENC_TOC_ExecPrepStmt(pStmt, (void *) enc_toc_record, (void *) enc_toc_record,
            ENC_TOC_Select_Record_Callback, false);
        if (db_status == DBENGINE_API_STATUS_ROW)
        {
            status = MDM_ENC_STATUS_OK;
            (void)DBENGINE_API_Reset(pStmt);    /*reset don't finalise*/
            MDM_LOG_INFO1(("TOC Fetch record success"));
        }
        else
        {
            status = MDM_ENC_STATUS_NOT_OK;
            MDM_LOG_ERROR(("No record matching"));
        }
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : ENC_TOC_DBErrorMsg
 ******************************************************************************/
 /*!
 *  @brief          Returns the last error value on corresponding db.
 *
 *  @param[in]      db_handle - handle of the database.
 *
 *  @return         error message
 ******************************************************************************/
const char* ENC_TOC_DBErrorMsg(DBENGINE_API_DbContext *db_handle)
{
    char *errmsg;

    MDM_DECLARE_FUNCTION("ENC_TOC_DBErrorMsg");
    MDM_LOG_FN_ENTRY();

    (void)DBENGINE_API_Errmsg(db_handle, &errmsg);

    return errmsg;
}

SYSTEM_STATUS ENC_TOC_CheckDBIntegrity(DBENGINE_API_DbContext *db_handle)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_NOT_OK;
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt   *integrity_stmt = NULL;
    char                *integ_msg = NULL;

    MDM_DECLARE_FUNCTION("ENC_TOC_CheckDBIntegrity");

    if (DBENGINE_API_STATUS_OK == (db_status = DBENGINE_API_Prepare(db_handle,
            (char *)INTEGRITY_PREPARE_STMT, -1, &integrity_stmt, NULL)))
    {
        while (DBENGINE_API_STATUS_ROW == DBENGINE_API_Step(integrity_stmt))
        {
            (void)DBENGINE_API_ColumnText(integrity_stmt, 0, &integ_msg);
            if ((NULL != integ_msg) &&
                (0 == strcmp(integ_msg, (const char *)INTEGRITY_STATUS_OK)))
            {
                return_status = MDM_ENC_STATUS_OK;
                break;
            }
        }
        (void)DBENGINE_API_Finalize(integrity_stmt);
    }
    return return_status;
}

SYSTEM_STATUS ENC_TOC_GetUserVersion(DBENGINE_API_DbContext *db_handle,
                                     int32_t                *user_version)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_NOT_OK;
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt   *user_version_stmt = NULL;

    MDM_DECLARE_FUNCTION("ENC_TOC_GetUserVersion");

    db_status = DBENGINE_API_Prepare(db_handle,
                (char *)GET_USER_VERSION_STMT, -1, &user_version_stmt, NULL);
    if (DBENGINE_API_STATUS_OK == db_status)
    {
        db_status = DBENGINE_API_Step(user_version_stmt);
        if (DBENGINE_API_STATUS_ROW == db_status)
        {
            (void)DBENGINE_API_ColumnInt(user_version_stmt, 0, user_version);
            return_status = MDM_ENC_STATUS_OK;
        }
        (void)DBENGINE_API_Reset(user_version_stmt);
        (void)DBENGINE_API_Finalize(user_version_stmt);
    }
    MDM_LOG_INFO1(("ENC_TOC_GetUserVersion: return_status[%d] *user_version[%d]",
                return_status, *user_version));
    return return_status;
}

SYSTEM_STATUS ENC_TOC_UpdateUserVersion(DBENGINE_API_DbContext *db_handle,
                                        int32_t                user_version)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_NOT_OK;
    SYSTEM_STATUS   db_status = DBENGINE_API_STATUS_ERROR;
    char            query_str[QUERY_STRING_LEN_32] = {0};

    MDM_DECLARE_FUNCTION("ENC_TOC_UpdateUserVersion");

    snprintf(query_str, QUERY_STRING_LEN_32, UPDATE_USER_VERSION_STMT, user_version);
    db_status = DBENGINE_API_Exec(db_handle, (char *)query_str, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK == db_status)
    {
        return_status = MDM_ENC_STATUS_OK;
    }
    MDM_LOG_INFO1(("ENC_TOC_UpdateUserVersion: return_status[%d] user_version[%d]",
            return_status, user_version));
    return return_status;
}

SYSTEM_STATUS ENC_TOC_RemoveFiles(char *folder_path, bool delete_folder)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_OK;
    DIR             *root_dir = NULL;
    struct dirent   *dirent_root = NULL;
    struct stat     file_stat;
    char            file_path[ENC_MAX_FILE_PATH_LENGTH] = {0,};
    int             del_stat = 0;
    size_t          folder_len = 0;
    int             str_op_ret_status = 0;

    MDM_DECLARE_FUNCTION("ENC_TOC_RemoveFiles");

    MDM_LOG_INFO1(("folder_path: %s delete_folder:%d", folder_path, delete_folder));

    /* Open the folder and delete all the files one by one */
    if ((NULL != folder_path)
#ifdef SAFEC_LIB_SUPPORT
        && (0 != (folder_len = strnlen_s(folder_path, ENC_MAX_FILE_PATH_LENGTH)))
#else
        && (0 != (folder_len = strnlen(folder_path, ENC_MAX_FILE_PATH_LENGTH)))
#endif /* SAFEC_LIB_SUPPORT */
         && (root_dir = opendir(folder_path)) != NULL)
    {
        while ((dirent_root = readdir(root_dir)) != NULL)
        {
            /* Skip the names "." and ".." as we don't want to recurse on them. */
#ifdef SAFEC_LIB_SUPPORT
            if (((EOK == strcmp_s(dirent_root->d_name, sizeof(dirent_root->d_name), ".", &str_op_ret_status)) && (0 == str_op_ret_status)) ||
                ((EOK == strcmp_s(dirent_root->d_name, sizeof(dirent_root->d_name), "..", &str_op_ret_status)) && (0 == str_op_ret_status)))
#else
            if (!strcmp(dirent_root->d_name, ".") || !strcmp(dirent_root->d_name, ".."))
#endif /* SAFEC_LIB_SUPPORT */
            {
                continue;
            }
            snprintf((char *)file_path,
                (size_t)(ENC_MAX_FILE_PATH_LENGTH - 1), "%s%s%s",
                folder_path,
                ('/' != folder_path[folder_len - 1]) ? "/" : "", dirent_root->d_name);
            MDM_LOG_INFO1(("file_name: %s", file_path));
            if (stat(file_path, &file_stat) == 0)
            {
                if (S_ISREG(file_stat.st_mode))
                {
                    MDM_LOG_INFO1(("Delete the File: %s", file_path));
                    del_stat = unlink(file_path);
                    if (del_stat != 0)
                    {
                        MDM_LOG_ERROR(("File Delete Error, ret: %d errno:%d",
                                        del_stat, errno));
                        return_status = MDM_ENC_STATUS_NOT_OK;
                        break;
                    }
                }
                else if (S_ISDIR(file_stat.st_mode))
                {
                    MDM_LOG_INFO1(("Delete the folder: %s", file_path));
                    return_status = ENC_TOC_RemoveFiles(file_path, true);
                    if (return_status != MDM_ENC_STATUS_OK)
                    {
                        MDM_LOG_ERROR(("Folder Delete Error, ret: %d errno:%d",
                                        return_status, errno));
                        return_status = MDM_ENC_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid st_mode:%d", file_stat.st_mode));
                }
            }
        }

        if ((true == delete_folder) && (MDM_ENC_STATUS_OK == return_status))
        {
            del_stat = rmdir(folder_path);
            MDM_LOG_INFO1(("rmdir:%s del_stat: %d errno: %d", folder_path, del_stat, errno));
        }
        closedir(root_dir);
    }
    MDM_LOG_INFO1(("return_status:%d", return_status));
    return return_status;
}

