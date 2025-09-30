/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************

*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Bookmark
*  File Name            : bookmark_db.c
*  Author               : ShishiraH
*  Originated           : 07-Feb-2014
*
*  Description          : handlees updation of bookmark database
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* General Includes */
#include "sqlite3.h"
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "xtv1_037.h"
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* CMCF Includes */
#include "system_common.h"

#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "deviceman.h"

/* bookmark includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"

#include "bookmark_db.h"
#include "bookmark_db_log.h"
#include "bookmark_cfg.h"

/* Note: Any change in schema should be done carefully to accommodate the size of MAX_BOOKMARK_QUERY_SIZE */
#define MAX_BOOKMARK_QUERY_SIZE          (256)

typedef enum _BOOKMARK_STMT_HANDLE_INDEX_
{
    STMT_INDEX_INSERT_BOOKMARK                      = 0,
    MAX_BOOKMARK_STMT_INDEX                         = 1
} BOOKMARK_STMT_HANDLE_INDEX;

BOOKMARKDB_INFO g_bookmarkdb_info;

#ifndef DB_MOCK_ENABLED
   #define BOOKMARK_DB_XTV_FOLDER_PATH                   ("")
   #define BOOKMARK_DB_EXT2_FOLDER_PATH                  ("/mnt/lnxpart/")
   #define BOOKMARK_DB_EXT2_VFX_ID                       ("posix")
   #define BOOKMARK_DB_XTVFS_VFX_ID                      ("xfs://")
#else
    #define BOOKMARK_DB_XTV_FOLDER_PATH                  ("./objects/")
    #define BOOKMARK_DB_EXT2_FOLDER_PATH                 ("./objects/")
    #define BOOKMARK_DB_XTVFS_VFX_ID                     (NULL)
    #define BOOKMARK_DB_EXT2_VFX_ID                      (NULL)
#endif

#define BOOKMARK_DB_STORAGE_TYPE_PERSISTENT_EXT2         ("ext2")
#define BOOKMARK_DB_STORAGE_TYPE_PERSISTENT_XTVFS        ("xtvfs")

#define MAX_STORAGE_OPTION_LENGTH                        (8)


DIAG_LOG_uiSegmentId_t g_dbb_logging_id;

/* All Prepared statements */
static sqlite3_stmt *   f_bookmark_prepared_stmts[MAX_BOOKMARK_STMT_INDEX] = {0};

/* All static Function Declarations */
static SYSTEM_STATUS openDBB(void);

static SYSTEM_STATUS setDBBInfoParams(char *storage , char *folder_path);

static SYSTEM_STATUS prepareAllBookmarkStatements(void);

static SYSTEM_STATUS dbInit(void);

static SYSTEM_STATUS ReadDBBConfigValues(char *storage,ULONG *stoage_str_len,ULONG *partition_size);

XSTATUS XtvModeCallbackForDBB(XINIT_MODE_BITMASK mode, XULONG user_data);

static void HDDPowerStateCallbackForDBB(void * client_data,
                                        XLONG  event_data_1,
                                        XLONG  event_data_2);

static void BookmarkDBInfoInit(void);

static void BookmarkDBSetDBState(BOOKMARKDB_STATE state);

static BOOKMARKDB_STATE GetBookmarkDBState(void);


/*****************************************************************************
*
*  Function Name : DBB_Init
*
******************************************************************************/
/*!
    @brief API used to initialize bookmark db component.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS DBB_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
   
    DBB_DECLARE_FUNCTION("DBB_Init");
    DBB_LOG_FN_ENTRY();
    
    do
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
        {
            printf("DIAG_LOG_Init() failed with 0x%08X\n", return_status);

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DBB_COMP_NAME,
                                            (uint32_t)strlen((const char*)DBB_COMP_NAME),
                                            NULL,
                                            &g_dbb_logging_id))))
        {
            printf("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
                DBB_COMP_NAME, return_status);

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        /* Open DB and create table */
        if (!SYSTEM_STATUS_IS_OK((return_status = dbInit())))
        {
            DBB_LOG_FATAL(("DBB_DB_init in DBB_Init failed  with 0x%08X\n",return_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
    } while(0);
    
    DBB_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*****************************************************************************
*
*  Function Name : DBB_API_InsertIntoDB
*
******************************************************************************/
/*!
    @brief API used to insert bookmark information in ti data base.
  
    @param[in] p_bookmark_info               -      pointer to bookmark_info struct.
    @param[out]p_bookmark_id                 -      pointer to bookamrk id of inserted bookmark.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS DBB_API_InsertIntoDB ( DBB_BOOKMARK_INFO *p_bookmark_info , uint32_t *p_bookmark_id)
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    int32_t sqlite_status = SQLITE_ERROR;

    DBB_DECLARE_FUNCTION("DBB_API_InsertIntoDB");
    DBB_LOG_FN_ENTRY();

    do 
    {
        if((BOOKMARKDB_STATE_AVIALABLE != GetBookmarkDBState()))
        {
            DBB_LOG_ERROR(("Bookmark DB is not avialable"));
            break;
        }
        
        if (NULL == f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK])
        {
            DBB_LOG_ERROR(("f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK] is NULL"));
            break;
        }
        
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK])))
        {
            DBB_LOG_ERROR(("sqlite3_clear_bindings  failed with 0x%08X",sqlite_status));
            break;
           
        }
        
        sqlite_status = sqlite3_bind_int(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                         (int)BOOKMARK_FIELD_INDEX_TYPE,
                                         (int)p_bookmark_info->bookmark_type);
        
        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_int for p_bookmark_info->is_user_generated failed with 0x%08X",sqlite_status));
            break;
        }
        
        sqlite_status = sqlite3_bind_int(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                         (int)BOOKMARK_FIELD_INDEX_PROG_ID,
                                         p_bookmark_info->program_id);
        
        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_int for p_bookmark_info->program_id failed with 0x%08X",sqlite_status));
            break;
        }
        
        sqlite_status = sqlite3_bind_int(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                        (int)BOOKMARK_FIELD_INDEX_MEDIA_IMG_HEIGHT,
                                         p_bookmark_info->media_img_height);
        
        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_int for p_bookmark_info->height failed with 0x%08X",sqlite_status));
            break;
        }
        
        sqlite_status = sqlite3_bind_int(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                         (int)BOOKMARK_FIELD_INDEX_MEDIA_IMG_WIDTH,
                                         p_bookmark_info->media_img_width);
        
        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_int for p_bookmark_info->width failed with 0x%08X",sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_int(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                         (int)BOOKMARK_FIELD_INDEX_POSITION,
                                         p_bookmark_info->position_in_ms);

        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_int for p_bookmark_info->position_in_ms failed with 0x%08X",sqlite_status));
            break;
        }
    
        sqlite_status = sqlite3_bind_text(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                          (int)BOOKMARK_FIELD_INDEX_MEDIA_URI,
                                          (const char*)p_bookmark_info->p_media_uri,
                                          p_bookmark_info->media_uri_len,
                                          SQLITE_TRANSIENT);

        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_text for p_bookmark_info->p_media_uri failed with 0x%08X",sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_text(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                          (int)BOOKMARK_FIELD_INDEX_ANNOTATION,
                                          (const char*)p_bookmark_info->p_annotation,
                                          p_bookmark_info->annotation_len,
                                          SQLITE_TRANSIENT);
        
        if ( sqlite_status  != SQLITE_OK )
        {
            DBB_LOG_ERROR(("sqlite3_bind_text for p_bookmark_info->p_annotation failed with 0x%08X",sqlite_status));
            break;
        }

        sqlite_status = sqlite3_step(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK]);
        
        if ( sqlite_status  != SQLITE_DONE  )
        {
            DBB_LOG_ERROR(("sqlite3_step failed with 0x%08X",sqlite_status));
            break;
        }

        *p_bookmark_id = (uint32_t) sqlite3_last_insert_rowid(g_bookmarkdb_info.db_handle);
        
        sqlite_status = DP_SQLITE3_RESET(f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK]);
        
        if ( sqlite_status  != SQLITE_OK  )
        {
            DBB_LOG_ERROR(("sqlite3_reset failed with 0x%08X",sqlite_status));
            break;
        }
        
        return_status = DP_API_STATUS_OK ;
        
    }while(0);
    
    DBB_LOG_FN_EXIT(return_status);
    return(return_status);
}


/*****************************************************************************
*
*  Function Name : DBB_API_DeleteFromDB
*
******************************************************************************/
/*!
    @brief API used to delete bookmark information from database.
  
    @param[in] bookmark_id               -      bookmark identifier.
        
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
*/
SYSTEM_STATUS DBB_API_DeleteFromDB (uint32_t bookmark_id)
{
    int32_t sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    char sql[MAX_BOOKMARK_QUERY_SIZE] = {0};

    DBB_DECLARE_FUNCTION("DBB_API_DeleteFromDB");
    DBB_LOG_FN_ENTRY();
   
    sprintf(sql, DBB_SQL_STMT_DELETE_ROWS, bookmark_id);

    if((BOOKMARKDB_STATE_AVIALABLE == GetBookmarkDBState()))
    {
        sqlite_status = sqlite3_exec(g_bookmarkdb_info.db_handle, sql, NULL, NULL, NULL);

        if (sqlite_status == SQLITE_OK)
        {
            return_status = DP_API_STATUS_OK ;
        }
        else
        {
            DBB_LOG_ERROR(("sqlite3_step failed with status: 0x%08X, err_msg: %s", sqlite_status, sqlite3_errmsg(g_bookmarkdb_info.db_handle)));
        }
    }
    else
    {
        DBB_LOG_ERROR(("Bookmark DB is not avialable"));
    }
    
    DBB_LOG_FN_EXIT(return_status);
    return(return_status);
}


/*****************************************************************************
*
*  Function Name : DBB_API_GetDBHandle
*
******************************************************************************/
/*!
    @brief API used to return database handle.

    @param[in_out] db_handle               -      Database handle.
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
  
*/
SYSTEM_STATUS DBB_API_GetDBHandle(sqlite3** db_handle)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK; 

    DBB_DECLARE_FUNCTION("DBB_API_GetDBHandle");
    DBB_LOG_FN_ENTRY();
    
    if((BOOKMARKDB_STATE_AVIALABLE == GetBookmarkDBState()) && (db_handle != NULL))
    {
        *db_handle = g_bookmarkdb_info.db_handle;
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        DBB_LOG_ERROR(("Bookmark DB is not avialable"));
    }

    DBB_LOG_FN_EXIT(return_status);
    return(return_status);
}


/*****************************************************************************
*
*  Function Name : DBB_API_DeleteContentFromDB
*
******************************************************************************/
/*!
    @brief API used to delete all bookmarks associated with the program

    @param[in] program_id               -      XPROGRAM_ID
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
  
*/
SYSTEM_STATUS DBB_API_DeleteContentFromDB (uint32_t program_id)
{
    int32_t sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    char sql[MAX_BOOKMARK_QUERY_SIZE] = {0};

    DBB_DECLARE_FUNCTION("DBB_API_DeleteFromDB");
    DBB_LOG_FN_ENTRY();
   
    sprintf(sql, DBB_SQL_STMT_DELETE_PROGRAM_ID, program_id);

    if((BOOKMARKDB_STATE_AVIALABLE == GetBookmarkDBState()))
    {
        sqlite_status = sqlite3_exec(g_bookmarkdb_info.db_handle, sql, NULL, NULL, NULL);

        if (sqlite_status == SQLITE_OK)
        {
            return_status = DP_API_STATUS_OK ;
        }
        else
        {
            DBB_LOG_ERROR(("sqlite3_step failed with status: 0x%08X, err_msg: %s", sqlite_status, sqlite3_errmsg(g_bookmarkdb_info.db_handle)));
        }
    }
    else
    {
        DBB_LOG_ERROR(("Bookmark DB is not avialable"));
    }
    
    DBB_LOG_FN_EXIT(return_status);
    return(return_status);
}


/*****************************************************************************
*
*  Function Name : dbInit
*
******************************************************************************/
/*!
    @brief API used to initialize bookmark db.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
static SYSTEM_STATUS dbInit(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK; 
    char          storage[MAX_STORAGE_OPTION_LENGTH] = {0};
    char          folder_path[DBB_FILE_NAME_LENGTH] = {0};
    ULONG         partition_size = 0;
    ULONG         storage_str_len = MAX_STORAGE_OPTION_LENGTH;
    XSTATUS xstatus = X_ERROR;
    XINIT_COMMAND_FUNCS command_function    = {0};
    
    DBB_DECLARE_FUNCTION("dbInit");
    DBB_LOG_FN_ENTRY();

    BookmarkDBInfoInit();

    if (!SYSTEM_STATUS_IS_OK((return_status = ReadDBBConfigValues((char*)storage,&storage_str_len,&partition_size) )))
    {
        DBB_LOG_FATAL(("SYSTEMCONFIG_Reading config values ('%s') failed with 0x%08X",
                BOOKMARK_CONFIG_FILE, return_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(return_status = setDBBInfoParams(storage,folder_path)))
    {
         DBB_LOG_FATAL(("setDBBParams failed"));
    }
    else
    {
       /* register the xinit command functions */
        command_function.entering_mode_func = XtvModeCallbackForDBB;
        command_function.stop_device_activity_func = NULL;

        if (X_OK != (xstatus = XINIT_RegisterCommandFuncs((XCHAR*)BOOKMARKDB_CLIENT,
                        command_function, (XULONG)0, &g_bookmarkdb_info.xtv_user_handle)))
        {
            DBB_LOG_FATAL(("XINIT_RegisterCommandFuncs Failed!! status [%d]", xstatus));
        }
        else if(X_OK != (xstatus = DEVICEMAN_RegisterClient ((XCHAR*)BOOKMARKDB_CLIENT,
                                            F_DEVICEMAN_CLIENT_NOTIFY_DEVICE((int)E_DEVICEMAN_DEVICE_DISK1),
                                            HDDPowerStateCallbackForDBB,
                                           (void*)&g_bookmarkdb_info, 
                                           &g_bookmarkdb_info.xtv_devman_handle)))
        {
            DBB_LOG_FATAL(("DEVICEMAN_RegisterClient Failed!! status [%d]",xstatus));
        }
        else
        {
            DBB_LOG_INFO1(("Registration with Xinit and DeviceMan are success"));
            return_status = DP_API_STATUS_OK;
        }
    }
   
    DBB_LOG_FN_EXIT(return_status);
    return(return_status);
}


/*****************************************************************************
*
*  Function Name : openDBB
*
******************************************************************************/
/*!
    @brief API used to open bookmark db.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
static SYSTEM_STATUS openDBB(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3 **          sqlite_db_handle = &g_bookmarkdb_info.db_handle;
    char *              sqlite_message = NULL;
   
    DBB_DECLARE_FUNCTION("openDBB");
    DBB_LOG_FN_ENTRY();

    
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                            (const char *)g_bookmarkdb_info.file_name,
                                            sqlite_db_handle,
                                            (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                            (const char *)g_bookmarkdb_info.vfx_id)))
    {
       DBB_LOG_FATAL(("sqlite3_open_v2(db_file_path: [%s]) failed with 0x%08X %s",
            g_bookmarkdb_info.file_name,sqlite_status,sqlite3_errmsg(*sqlite_db_handle)));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA read_uncommitted=true;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        DBB_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA read_uncommitted=true;') failed with 0x%08X ",
                        g_bookmarkdb_info.file_name, sqlite_status));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA cache_size=10;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        DBB_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA cache_size=10;') failed with 0x%08X ",
                        g_bookmarkdb_info.file_name, sqlite_status));
        
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA journal_mode=OFF;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
         DBB_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA journal_mode=OFF;') failed with 0x%08X ",
                        g_bookmarkdb_info.file_name, sqlite_status));
         sqlite3_free(sqlite_message);
         return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA synchronous=OFF;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        DBB_LOG_ERROR(("sqlite3_exec(db_file_path: [%s], 'PRAGMA synchronous=OFF;') failed with 0x%08X ",
                       g_bookmarkdb_info.file_name, sqlite_status));
        sqlite3_free(sqlite_message);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    DBB_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*****************************************************************************
*
*  Function Name : prepareAllBookmarkStatements
*
******************************************************************************/
/*!
    @brief API used to prepare all sqlite statements.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
static SYSTEM_STATUS prepareAllBookmarkStatements(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3 *           sqlite_db_handle = g_bookmarkdb_info.db_handle;
    char *              sqlite_message = NULL;
    char                temp_buffer[MAX_BOOKMARK_QUERY_SIZE] = {0};

    DBB_DECLARE_FUNCTION("prepareAllBookmarkStatements");
    DBB_LOG_FN_ENTRY();

    strncpy(temp_buffer , DBB_SQL_STMT_INSERT , MAX_BOOKMARK_QUERY_SIZE);
    DBB_LOG_INFO1(("Insert Query: %s", temp_buffer));
    

    if (SQLITE_OK == (sqlite_status = DP_SQLITE3_PREPARE_V2(sqlite_db_handle,
                                                        (const char *)temp_buffer,
                                                        strnlen( temp_buffer,
                                                        MAX_BOOKMARK_QUERY_SIZE),
                                                        &f_bookmark_prepared_stmts[STMT_INDEX_INSERT_BOOKMARK],
                                                        (const char **)&sqlite_message)))
    {
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        DBB_LOG_ERROR(("sqlite3_prepare_v2  failed with 0x%08X",sqlite_status));
    }
 
   DBB_LOG_FN_EXIT(return_status);
   return (return_status);
}


/*****************************************************************************
*
*  Function Name : ReadDBBConfigValues
*
******************************************************************************/
/*!
    @brief API used to read config values from config file.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
static SYSTEM_STATUS ReadDBBConfigValues(char *storage,ULONG *stoage_str_len,ULONG *partition_size)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    BOOLEAN is_file_opened = TRUE;
    
    DBB_DECLARE_FUNCTION("ReadDBBConfigValues");
    DBB_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                                        (char *)BOOKMARK_CONFIG_FILE,
                                                        &cfg_handle))))
    {
        DBB_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                BOOKMARK_CONFIG_FILE, return_status));
        is_file_opened = FALSE;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        BOOKMARK_DB_SETTINGS,
                                                        BOOKMARK_DB_STORAGE_FORMAT,
                                                        (uint32_t *)stoage_str_len,
                                                        (char *)storage))))
    {
        DBB_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', 'File name') " \
                "failed with 0x%08X", BOOKMARK_DB_STORAGE_FORMAT, return_status));
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                                        cfg_handle,
                                                        BOOKMARK_DB_SETTINGS,
                                                        BOOKMARK_DB_PARTITION_SIZE,
                                                        (uint32_t *)partition_size))))
    {
        DBB_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', 'SCHEMA_VERSION_USED') " \
                "failed with 0x%08X", BOOKMARK_DB_PARTITION_SIZE, return_status));
    }
    else
    {
        DBB_LOG_INFO1(("ReadConfigValues storage[%s] size[%d]",storage,*partition_size));
        return_status = DP_API_STATUS_OK;
    }

    if (TRUE == is_file_opened)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_handle);
    }

    DBB_LOG_FN_EXIT(return_status);
    return return_status;
}


/*****************************************************************************
*
*  Function Name : setDBBInfoParams
*
******************************************************************************/
/*!
    @brief API used to set params of struct BOOKMARKDB_INFO.
      
    @return #DP_API_STATUS_OK                       on successful execution
    
*/
static SYSTEM_STATUS setDBBInfoParams(char *storage , char *folder_path)
{

    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    DBB_DECLARE_FUNCTION("setDBBParams");
    DBB_LOG_FN_ENTRY();
        
    if(!strncmp(storage,BOOKMARK_DB_STORAGE_TYPE_PERSISTENT_EXT2,MAX_STORAGE_OPTION_LENGTH-1))
    {
        strcpy(folder_path, BOOKMARK_DB_EXT2_FOLDER_PATH);
        g_bookmarkdb_info.vfx_id =  BOOKMARK_DB_EXT2_VFX_ID;
    }
    else if(!strncmp(storage,BOOKMARK_DB_STORAGE_TYPE_PERSISTENT_XTVFS,MAX_STORAGE_OPTION_LENGTH-1))
    {
        strcpy(folder_path, BOOKMARK_DB_XTV_FOLDER_PATH);
        g_bookmarkdb_info.vfx_id  = BOOKMARK_DB_XTVFS_VFX_ID;
    }
    else
    {
        DBB_LOG_FATAL(("BOOKMARK_DB_STORAGE_FORMAT neither RAM nor HDD in config"));
        return_status = DP_API_STATUS_NOT_OK;
    }

    sprintf(g_bookmarkdb_info.file_name, "%s%s%s", folder_path, DP_BOOKMARK_DB_NAME, DP_DB_EXTENSION);
    
    DBB_LOG_FN_EXIT(return_status);
    return return_status;
}


/*****************************************************************************
*
*  Function Name : XtvModeCallbackForDBB
*
******************************************************************************/
/*!
    @brief API used to open Db and prepare SQL statements ,this is callback from Xinit.
      
    @return #XSTATUS_OK                      on successful execution
    @return #XSTATUS_ERROR                   for any other error
*/
XSTATUS XtvModeCallbackForDBB(XINIT_MODE_BITMASK mode, XULONG user_data)
{

    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    char temp_buffer[MAX_BOOKMARK_QUERY_SIZE] = {0};
    int32_t             sqlite_status = SQLITE_ERROR;
    char *        sqlite_message = NULL;
    
    DBB_DECLARE_FUNCTION("XtvModeCallbackForDBB");
    DBB_LOG_FN_ENTRY();

    if(mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    {
       if (!SYSTEM_STATUS_IS_OK(return_status = openDBB()))
       {
           DBB_LOG_FATAL(("openDBB() failed with 0x%08X",return_status));
           /* This statement is to avoid empty block in case of release mode */
           return_status = DP_API_STATUS_NOT_OK;
       }
       else
       {
           memset(temp_buffer, 0x00, MAX_BOOKMARK_QUERY_SIZE);
           strncpy(temp_buffer, DBB_SQL_STMT_CREATE_TABLE, MAX_BOOKMARK_QUERY_SIZE);

           sqlite_status = sqlite3_exec(g_bookmarkdb_info.db_handle,
                                        temp_buffer,
                                        NULL,
                                        NULL,
                                        &sqlite_message);
           
           if (SQLITE_OK == sqlite_status)
           {   
               if ( !SYSTEM_STATUS_IS_OK(return_status = prepareAllBookmarkStatements()))
               {
                    DBB_LOG_FATAL(("prepareAllBookmarkStatements failed with return_status 0x%08X",return_status));
               } 
               else if (DP_API_STATUS_OK != (return_status =
                    DBC_NotifyClient(DP_API_INVALID_HANDLE, EVENT_DBB_DB_CREATED, NULL)))
               {
                    DBB_LOG_FATAL(("DBC_NotifyClient Failed status [0x%x]", return_status));
               }
           }
           else
           {
               sqlite3_free(sqlite_message);
               DBB_LOG_FATAL(("sqlite3_exec failed with sqlite_status 0x%08X",sqlite_status));
           }
        } 
    }
    
    if(return_status == DP_API_STATUS_OK)
    {
        BookmarkDBSetDBState(BOOKMARKDB_STATE_AVIALABLE);
    }
    
    DBB_LOG_FN_EXIT(return_status);
    return (return_status == DP_API_STATUS_OK) ? XSTATUS_OK : XSTATUS_ERROR ;
}


/*****************************************************************************
*
*  Function Name : HDDPowerStateCallbackForDBB
*
******************************************************************************/
/*!
    @brief API this is callback from DeviceMan.
      
*/
static void HDDPowerStateCallbackForDBB(void * client_data,
                                        XLONG  event_data_1,
                                        XLONG  event_data_2)
{
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    DEVICEMAN_POWER_STATE   power_state   = E_DEVICEMAN_POWER_STATE_UNDEF;

    DBB_DECLARE_FUNCTION("HDDPowerStateCallbackForDBB");
        
    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

    DBB_LOG_INFO1(("Notify type = %d",notify_type));

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
        power_state = (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        DBB_LOG_INFO1(("power state %d",power_state));
    }

    if ((power_state == E_DEVICEMAN_POWER_STATE_OFF) ||
        (notify_type == E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS))
    {
        BookmarkDBSetDBState(BOOKMARKDB_STATE_NOT_AVIALABLE);
    }
    else
    {
        BookmarkDBSetDBState(BOOKMARKDB_STATE_AVIALABLE);
    }

}


/*****************************************************************************
*
*  Function Name : BookmarkDBInfoInit
*
******************************************************************************/
/*!
    @brief API this Function Initializes BookmarkDB info.
      
*/
static void BookmarkDBInfoInit()
{
    g_bookmarkdb_info.db_handle          = NULL;
    g_bookmarkdb_info.db_state           = BOOKMARKDB_STATE_NONE;
    g_bookmarkdb_info.xtv_user_handle    = XINIT_ILLEGAL_HANDLE;
    g_bookmarkdb_info.xtv_devman_handle  = DEVICEMAN_CLIENT_HANDLE_INVALID;
}


/*****************************************************************************
*
*  Function Name : BookmarkDBSetDBState
*
******************************************************************************/
/*!
    @brief API this Functions sets DB state.
      
*/
static void BookmarkDBSetDBState(BOOKMARKDB_STATE state)
{
    g_bookmarkdb_info.db_state = state;
}


/*****************************************************************************
*
*  Function Name : GetBookmarkDBState
*
******************************************************************************/
/*!
    @brief API used to return DB state of bookmark.
    
*/
static BOOKMARKDB_STATE GetBookmarkDBState()
{
   return g_bookmarkdb_info.db_state;
}  

