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
*  Task/Module Name     : Database Engine Implementation using SQLite
*  File Name            : mdm_dbe_sqlite.c
*  Author               : Shruthi GM/Sirajbabu S
*  Originated           : 22/11/2012
*
*  Description          : DB Engine file which implements the databse
*                         interfaces defined by mdm_dbe_sqlite.h file. This file
*                         uses sqlite as database engine to achieve required
*                         functionality.
*
*                         In future we can simpler such file if we were have to
*                         change the database type for MDM.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */

/* ANSI Includes */
#include <string.h>
#include <nds/xstd.h>
/* lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 */

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "dbengine_api.h"

/* MDM API Includes  */
#include "apiofs.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_log.h"

#define CREATE_TABLE_INDEX  (0U)

/* DB configuration information is cached in this static variable */
static MDM_DBE_CONFIG       f_sqlite_dbe_config;

/* DB Queries details, memory to this is allocated during init */
static SQLITE_DB_HANDLE *   f_sqlite_db_handle;

/* TNL Mutex for DB Synchronisation */
static SYSTEMUTIL_THR_Mutex_t f_tnl_db_mutex;

/* CHL Mutex for DB Synchronisation */
static SYSTEMUTIL_THR_Mutex_t f_chl_db_mutex;

/** Functions local to this file **/
static SYSTEM_STATUS MDM_DBE_ExecPrepStmt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            void *pArg,
                            void *results,
                            MDM_DB_PrepStmtCallBack xCallBack,
                            uint8_t is_multiple_read);

static uint32_t MDM_DBE_Row_Count_Callback(
                                    void* p_arg,
                                    int32_t argc,
                                    const char** str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void* result);

static uint32_t MDM_DBE_Max_DataLength_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result);

static const char* MDM_DBE_DBErrorMsg(DBENGINE_API_DbContext *db_handle);

static MDM_INT_STATUS MDM_DBE_CreateTable(
                            SQLITE_DB_HANDLE *  sqlite_db_handle);

/*****************************************************************************
 *  Function Name : MDM_DBE_LockDbAccessMutex
 *****************************************************************************/
 /*!
 *  \brief          This function Locks DB Access Mutex
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_LockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_DBE_LockDbAccessMutex");
    MDM_LOG_FN_ENTRY();

    switch(mdm_dbe_client_type)
    {
        case MDM_DBE_CLIENT_TYPE_TNL:
        {
            if(SYSTEMUTIL_STATUS_OK ==
                        SYSTEMUTIL_THR_MutexLock(&f_tnl_db_mutex))
            {
                status = MDM_INT_STATUS_OK;
            }
        }
        break;

        case MDM_DBE_CLIENT_TYPE_CHL:
        {
            if(SYSTEMUTIL_STATUS_OK ==
                        SYSTEMUTIL_THR_MutexLock(&f_chl_db_mutex))
            {
                status = MDM_INT_STATUS_OK;
            }
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("MDM Client type %d not supported",mdm_dbe_client_type));
        }
        break;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_DBE_UnLockDbAccessMutex
 *****************************************************************************/
 /*!
 *  \brief          This function Unlocks DB Access Mutex
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_UnLockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_DBE_UnLockDbAccessMutex");
    MDM_LOG_FN_ENTRY();

    switch(mdm_dbe_client_type)
    {
        case MDM_DBE_CLIENT_TYPE_TNL:
        {
            if(SYSTEMUTIL_STATUS_OK ==
                        SYSTEMUTIL_THR_MutexUnlock(&f_tnl_db_mutex))
            {
                status = MDM_INT_STATUS_OK;
            }
        }
        break;

        case MDM_DBE_CLIENT_TYPE_CHL:
        {
            if(SYSTEMUTIL_STATUS_OK ==
                        SYSTEMUTIL_THR_MutexUnlock(&f_chl_db_mutex))
            {
                status = MDM_INT_STATUS_OK;
            }
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("MDM Client type %d not supported",mdm_dbe_client_type));
        }
        break;
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
 *  Function Name : MDM_DBE_Init
 *****************************************************************************/
 /*!
 *  \brief          This Function allocates the data structure which is required
 *                  to manage database engine
 *
 *  \param[in]      dbe_config : reference which will hold no of data structure to
 *                               be allocated
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Init(
                    MDM_DBE_CONFIG * dbe_config)
{
    MDM_INT_STATUS  return_status = MDM_INT_STATUS_NOT_OK;
    uint32_t        u32loop;

    MDM_DECLARE_FUNCTION("MDM_DBE_Init");
    MDM_LOG_FN_ENTRY();

    if (NULL == dbe_config)
    {
        MDM_LOG_ERROR(("dbe_config is NULL"));
        return_status = MDM_INT_STATUS_INVALID_PARAM;
    }
    else if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                    dbe_config->max_number_of_db_files * sizeof(SQLITE_DB_HANDLE),
                                    (void **)(&f_sqlite_db_handle)))
    {
        MDM_LOG_ERROR(("Could not allocation memory for DB files structure of size %d ",
                            dbe_config->max_number_of_db_files * sizeof(SQLITE_DB_HANDLE)));
    }
    else
    {
        /* Copy db configuratio for internal use */
        f_sqlite_dbe_config = *dbe_config;

        for (u32loop = 0U; u32loop < f_sqlite_dbe_config.max_number_of_db_files; u32loop++)
        {
            f_sqlite_db_handle[u32loop].db_context          = NULL;
            f_sqlite_db_handle[u32loop].prep_stmt_handle    = NULL;
            f_sqlite_db_handle[u32loop].db_queries          = NULL;
            f_sqlite_db_handle[u32loop].client_type         = MDM_DBE_CLIENT_TYPE_INVALID;
            f_sqlite_db_handle[u32loop].file_type           = MDM_DBE_FILE_TYPE_START;
            f_sqlite_db_handle[u32loop].num_of_prep_stmts   =  0U;
        }
        return_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Term
 *****************************************************************************/
 /*!
 *  \brief          This function will Delete all the data structure which are used
 *                  for database engine
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - terminated successfully.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Term(void)
{
    MDM_INT_STATUS  return_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_DBE_Term");
    MDM_LOG_FN_ENTRY();

    if(f_sqlite_db_handle)
    {
        MDM_CTRL_FreeMemory(f_sqlite_db_handle);
        memset(&f_sqlite_dbe_config,0x00,sizeof(MDM_DBE_CONFIG));
        f_sqlite_db_handle = NULL;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Register
 *****************************************************************************/
 /*!
 *  \brief          This function will give the dbe handle to called based on
 *                  client type
 *
 *  \param[in]      client_type       : it could be TNL,CHL...
 *  \param[out]     dbe_handle        : database engine handle which will be returned to
 *                                      caller based on client type
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - if invalid client type is given.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Register(
                    MDM_DBE_CLIENT_TYPE     client_type,
                    MDM_DBE_HANDLE *        dbe_handle)
{
    MDM_INT_STATUS  return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  sys_status = SYSTEMUTIL_STATUS_NULL_POINTER;

    MDM_DECLARE_FUNCTION("MDM_DBE_Register");
    MDM_LOG_FN_ENTRY();

    switch (client_type)
    {
        case MDM_DBE_CLIENT_TYPE_TNL:
        {
            if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                              &f_tnl_db_mutex,
                                              NULL,
                                              NULL)))
            {
                MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X",
                                                sys_status));
                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                *dbe_handle = (MDM_DBE_HANDLE)MDM_DBE_TNL_GetData();
            }
        }
        break;

        case MDM_DBE_CLIENT_TYPE_CHL:
        {
            if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexInit(
                                              &f_chl_db_mutex,
                                              NULL,
                                              NULL)))
            {
                MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit failed sys_status 0x%X",
                                                sys_status));
                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                *dbe_handle = (MDM_DBE_HANDLE)MDM_DBE_CHL_GetData();
            }
        }
        break;

        default:
        {
            *dbe_handle = NULL;
            return_status = MDM_INT_STATUS_INVALID_PARAM;
        }
        break;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_DeRegister
 *****************************************************************************/
 /*!
 *  \brief          This function will give the dbe handle to called based on
 *                  client type
 *
 *  \param[out]     dbe_handle        : database engine handle which will be returned to
 *                                      caller based on client type
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - if invalid client type is given.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_DeRegister(
                    MDM_DBE_HANDLE * dbe_handle)
{
    MDM_INT_STATUS  return_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS  sys_status = SYSTEMUTIL_STATUS_NULL_POINTER;

    MDM_DECLARE_FUNCTION("MDM_DBE_DeRegister");
    MDM_LOG_FN_ENTRY();

    if(NULL != dbe_handle)
    {
        switch (((MDM_DBE_SQLITE_INFO *)dbe_handle)->client_type)
        {
            case MDM_DBE_CLIENT_TYPE_TNL:
            {
                if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexDestroy(
                                                  &f_tnl_db_mutex)))
                {
                    MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexDestroy failed sys_status 0x%X",
                                                    sys_status));
                    return_status = MDM_INT_STATUS_NOT_OK;
                }
                else
                {
                    *dbe_handle = NULL;
                    return_status = MDM_INT_STATUS_OK;
                }
            }
            break;

            case MDM_DBE_CLIENT_TYPE_CHL:
            {
                if(SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_MutexDestroy(
                                                  &f_chl_db_mutex)))
                {
                    MDM_LOG_ERROR(("SYSTEMUTIL_THR_MutexDestroy failed sys_status 0x%X",
                                                    sys_status));
                    return_status = MDM_INT_STATUS_NOT_OK;
                }
                else
                {
                    *dbe_handle = NULL;
                    return_status = MDM_INT_STATUS_OK;
                }
            }
            break;

            default:
            {
                *dbe_handle = NULL;
                return_status = MDM_INT_STATUS_INVALID_PARAM;
            }
            break;
        }        
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_CreateTable
 *****************************************************************************/
 /*!
 *  \brief          This function used to create a table based on registered
 *                  client db handle
 *
 *  \param[in]      sqlite_db_handle   : registered dbe handle of specific client
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_DBE_CreateTable(
                            SQLITE_DB_HANDLE *  sqlite_db_handle)
{
    MDM_INT_STATUS    return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS     db_status;

    MDM_DECLARE_FUNCTION("MDM_DBE_CreateTable");
    MDM_LOG_FN_ENTRY();

    if(NULL != sqlite_db_handle)
    {
    
        /*To create the table. This is to be done before any prepare statement execution.*/
        db_status = DBENGINE_API_Prepare(
                        sqlite_db_handle->db_context,
                        (char*)sqlite_db_handle->db_queries[CREATE_TABLE_INDEX],
                        -1,
                        &(sqlite_db_handle->prep_stmt_handle[CREATE_TABLE_INDEX]),
                        NULL);

        MDM_LOG_INFO1(("DBENGINE_API_Prepare for query: %s  prep hndl: 0x%X ",
                        sqlite_db_handle->db_queries[CREATE_TABLE_INDEX],
                        sqlite_db_handle->prep_stmt_handle[CREATE_TABLE_INDEX]));

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MDM_LOG_ERROR(("create table failed: [%d] err_msg:%s",
                        db_status,
                        MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));

            return_status = MDM_INT_STATUS_NOT_OK;

        }

        db_status = DBENGINE_API_Step(
                        sqlite_db_handle->prep_stmt_handle[CREATE_TABLE_INDEX]);

        if (DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("create table failed: [%d]"
                        "err_msg:%s", db_status,
                        MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
            return_status = MDM_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("Null input param"));
        return_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);}

/*****************************************************************************
 *  Function Name : MDM_DBE_OpenDB
 *****************************************************************************/
 /*!
 *  \brief          This function open the Database file
 *
 *  \param[in]      dbe_handle      : dbe handle of specific client
 *  \param[in]      db_file_name    : database file name
 *  \param[in]      db_file_type    : file type could be toc/cfg
 *  \param[out]     db_handle       : particular database file handle
 *                                     it could be toc/cfg)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_OpenDB(
                    MDM_DBE_HANDLE      dbe_handle,
                    uint8_t*            db_file_name,
                    MDM_DBE_FILE_TYPE   db_file_type,
                    MDM_DB_HANDLE *     db_handle)
{
    MDM_INT_STATUS      return_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       db_status;
    uint32_t            u32loop;
    SQLITE_DB_HANDLE *  sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_OpenDB");
    MDM_LOG_FN_ENTRY();

    if( (NULL == dbe_handle) ||
        (NULL == db_file_name) ||
        (NULL == db_handle))
    {
        MDM_LOG_ERROR(("DBE handle:0x%x File name:0x%X DB handle:0x%X",
                        dbe_handle,db_file_name,db_handle));
        return_status = MDM_INT_STATUS_INVALID_PARAM;
    }
    else
    {
        MDM_LOG_PARAMS(("file name:%s dbe_handle:%x db_file_type:%d",
                                db_file_name,dbe_handle,db_file_type));
        *db_handle = NULL;

        if(MDM_INT_STATUS_OK == MDM_DBE_LockDbAccessMutex(((MDM_DBE_SQLITE_INFO *)dbe_handle)->client_type))
        {
            /* Find the free slot for file */
            for(u32loop = 0U; u32loop < f_sqlite_dbe_config.max_number_of_db_files; u32loop++)
            {
                MDM_LOG_INFO1(("file handle: %d", f_sqlite_db_handle[u32loop].db_context));

                if (NULL == f_sqlite_db_handle[u32loop].db_context)
                {
                    /* Set the file handle */
                    sqlite_db_handle = &f_sqlite_db_handle[u32loop];

                    MDM_LOG_INFO1(("db handle:%x", sqlite_db_handle));

                    break;
                }
            }

            if (NULL == sqlite_db_handle)
            {
                MDM_LOG_ERROR(("Could not find empty slot for db file storage"));
                return_status = MDM_INT_STATUS_MAX_REQUESTS_REACHED;
            }
            else if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open (
                                                                (const char*)db_file_name,
                                                                &(sqlite_db_handle->db_context))))
            {
                MDM_LOG_ERROR(("Open DB failed for filename: %s, dbstatus :0x%X ,errormsg: 0x%X",
                                db_file_name, db_status,
                                MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));

                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                                sqlite_db_handle->db_context,
                                                                (char*)"PRAGMA journal_mode=OFF;",
                                                                NULL,
                                                                NULL,
                                                                NULL)))
            {
                MDM_LOG_ERROR(("DBENGINE_API_Exec PRAGMA failed with db error: 0x%X"
                                    "error message: %s", db_status,
                                    MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));

                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                                sqlite_db_handle->db_context,
                                                                (char*)"PRAGMA cache_size=-1;",
                                                                NULL,
                                                                NULL,
                                                                NULL)))
            {
                MDM_LOG_ERROR(("PRAGMA cache_size set failed with db error: 0x%X"
                                    "error message: %s", db_status,
                                    MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                                sqlite_db_handle->db_context,
                                                                (char*)"PRAGMA synchronous=NORMAL;",
                                                                NULL,
                                                                NULL,
                                                                NULL)))
            {
                MDM_LOG_ERROR(("PRAGMA synchronous=NORMAL set failed with db error: 0x%X"
                                    "error message: %s", db_status,
                                    MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                return_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                /* Store file type, query array & max number queries for future use */
                sqlite_db_handle->file_type = db_file_type;

                /* Store the client type for locking/unlocking the appropriate mutex */
                sqlite_db_handle->client_type = ((MDM_DBE_SQLITE_INFO *)dbe_handle)->client_type;

                if (MDM_DBE_FILE_TYPE_CFG == db_file_type)
                {
                    sqlite_db_handle->num_of_prep_stmts =
                                    ((MDM_DBE_SQLITE_INFO *)dbe_handle)->num_cfg_queries;
                    sqlite_db_handle->db_queries =
                            ((MDM_DBE_SQLITE_INFO *)dbe_handle)->config_file_queries;
                }
                else if (MDM_DBE_FILE_TYPE_TOC == db_file_type)
                {
                    sqlite_db_handle->num_of_prep_stmts =
                                    ((MDM_DBE_SQLITE_INFO *)dbe_handle)->num_toc_queries;
                    sqlite_db_handle->db_queries =
                            ((MDM_DBE_SQLITE_INFO *)dbe_handle)->toc_file_queries;
                }
                else if (MDM_DBE_FILE_TYPE_VOD == db_file_type)
                {
                    sqlite_db_handle->num_of_prep_stmts =
                                ((MDM_DBE_SQLITE_INFO *)dbe_handle)->num_vod_queries;
                    sqlite_db_handle->db_queries =
                                ((MDM_DBE_SQLITE_INFO *)dbe_handle)->vod_queries;
                }
                else
                {
                    sqlite_db_handle->num_of_prep_stmts = 0U;
                    sqlite_db_handle->db_queries = NULL;
                }

                sqlite_db_handle->prep_stmt_handle = NULL;

                if (sqlite_db_handle->num_of_prep_stmts == 0U)
                {
                    MDM_LOG_ERROR(("Invalid num_of_prep_stmts: %d for file %s",
                                    sqlite_db_handle->num_of_prep_stmts,
                                    db_file_name));
                    return_status = MDM_INT_STATUS_NOT_OK;
                }
                /*
                 * Every thing is ok, allocate memory to store prepare statements
                 * based on file type
                 */
                else if (MDM_INT_STATUS_OK !=
                            (return_status = MDM_CTRL_AllocateMemory(
                                                sqlite_db_handle->num_of_prep_stmts *
                                                    sizeof(DBENGINE_API_Stmt *),
                                                (void **)&(sqlite_db_handle->prep_stmt_handle))))
                {
                    MDM_LOG_ERROR(("Failed to allocate memory of size %d ",
                                        sqlite_db_handle->num_of_prep_stmts * sizeof(DBENGINE_API_Stmt)));
                    return_status = MDM_INT_STATUS_NOT_OK;
                }
                else
                {
                    memset(sqlite_db_handle->prep_stmt_handle, 0x00, sqlite_db_handle->num_of_prep_stmts * sizeof(DBENGINE_API_Stmt *));

                    /* VOD DB is fetched from the server and stored in HDD so no need to create the table */
                    if (MDM_DBE_FILE_TYPE_VOD != db_file_type)
                    {
                        u32loop = 1;
                        return_status = MDM_DBE_CreateTable(sqlite_db_handle);
                    }
                    else
                    {
                        u32loop = 0;
                        return_status = MDM_INT_STATUS_OK;
                    }

                    if (MDM_INT_STATUS_OK == return_status)
                    {
                        /* Now prepare all the statements */
                        for(; u32loop < sqlite_db_handle->num_of_prep_stmts; u32loop++)
                        {
                            db_status = DBENGINE_API_Prepare(
                                            sqlite_db_handle->db_context,
                                            (char*)sqlite_db_handle->db_queries[u32loop],
                                            -1,
                                            &(sqlite_db_handle->prep_stmt_handle[u32loop]),
                                            NULL);

                            if(DBENGINE_API_STATUS_OK != db_status)
                            {
                                MDM_LOG_ERROR(("DBENGINE_API_Prepare failed for dbstatus: 0x%X error message: %s",
                                                db_status,
                                                MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                                return_status = MDM_INT_STATUS_NOT_OK;
                                break;
                            }
                        }
                        if (MDM_INT_STATUS_OK == return_status)
                        {
                            *db_handle = (MDM_DB_HANDLE )sqlite_db_handle;

                            MDM_LOG_INFO1(("DB Open for file name: %s, DB handle: 0x%X",
                                                db_file_name, db_handle));
                        }
                    }
                }
            }
            if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(((MDM_DBE_SQLITE_INFO *)dbe_handle)->client_type))
            {
                MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Locking the DB Access mutex failed"));
        }
    }

    if ( (MDM_INT_STATUS_OK != return_status) && sqlite_db_handle )
    {
        /* CSCuy79960: In case of DB Schema change: Open DB is happening, only prepare statement is failing.
        so need to close the database otherwise XTV shutdown is not happening in case of format */
        MDM_DBE_CloseDB((MDM_DB_HANDLE )sqlite_db_handle);    
        sqlite_db_handle->db_context = NULL;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_CloseDB
 *****************************************************************************/
 /*!
 *  \brief          This Function Close the data base file based on given db handle
 *
 *  \param[in]      db_handle    : particular database file handle( it could be toc/cfg)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_CloseDB(
                    MDM_DB_HANDLE db_handle)
{
    MDM_INT_STATUS      return_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       db_status;
    uint32_t            u32loop;
    SQLITE_DB_HANDLE *  sqlite_db_handle = NULL;
    MDM_DBE_CLIENT_TYPE client_type = MDM_DBE_CLIENT_TYPE_INVALID;

    MDM_DECLARE_FUNCTION("MDM_DBE_CloseDB");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("DB handle: 0x%X", db_handle));

    if(NULL == db_handle)
    {
        MDM_LOG_ERROR(("DB handle is NULL"));
        return_status = MDM_INT_STATUS_INVALID_PARAM;
    }
    else
    {
        /* Copy handle to local structure only for ease of access */
        sqlite_db_handle = (SQLITE_DB_HANDLE *)db_handle;

        /* This can happen if open has failed creating statements */
        if ( (NULL == sqlite_db_handle->db_context) &&
             (NULL == sqlite_db_handle->prep_stmt_handle) )
        {
            MDM_LOG_ERROR(("Db handle is invalid"));
            return_status = MDM_INT_STATUS_NOT_OK;
        }
        else
        {
            if(MDM_INT_STATUS_OK == MDM_DBE_LockDbAccessMutex(sqlite_db_handle->client_type))
            {
                client_type = sqlite_db_handle->client_type;

                MDM_LOG_INFO1(("Total Stmt:%u", sqlite_db_handle->num_of_prep_stmts));
                /* Finilase all prepare statements */
                for(u32loop = 0U; u32loop < sqlite_db_handle->num_of_prep_stmts; u32loop++)
                {
                    if(NULL != sqlite_db_handle->prep_stmt_handle[u32loop])
                    {
                        db_status = DBENGINE_API_Finalize(sqlite_db_handle->prep_stmt_handle[u32loop]);

                        if (DBENGINE_API_STATUS_OK != db_status)
                        {
                            MDM_LOG_ERROR(("DBENGINE_API_Finalize() failed for prep hndl: "
                                            "0x%X index %d with error: 0x%X error message: %s",
                                           sqlite_db_handle->prep_stmt_handle[u32loop],
                                           u32loop,
                                           db_status,
                                           MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));

                            return_status = MDM_INT_STATUS_NOT_OK;

                            break;
                        }
                    }
                }
                /* Check if all finalization went fine than close the db file */
                if ((u32loop == sqlite_db_handle->num_of_prep_stmts) && (sqlite_db_handle->db_context != NULL))
                {
                    db_status = DBENGINE_API_Close(sqlite_db_handle->db_context);
                    if(DBENGINE_API_STATUS_OK != db_status)
                    {
                        MDM_LOG_ERROR(("DBENGINE_API_Close() failed with error: 0x%X "
                                        "for db handle: 0x%X",
                                        db_status,
                                        sqlite_db_handle->db_context));
                        return_status = MDM_INT_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* Check and free memory for prep statements */
                        if (NULL != sqlite_db_handle->prep_stmt_handle)
                        {
                            return_status = MDM_CTRL_FreeMemory(sqlite_db_handle->prep_stmt_handle);
                            if (MDM_INT_STATUS_OK != return_status)
                            {
                                MDM_LOG_WARN(("Failed to free used for prep statement: 0x%X",
                                                sqlite_db_handle->prep_stmt_handle));
                            }
                        }
                        else
                        {
                            MDM_LOG_ERROR(("prep_stmt_handle is NULL"));
                        }

                        /* Reset all variables */
                        sqlite_db_handle->client_type       = MDM_DBE_CLIENT_TYPE_INVALID;
                        sqlite_db_handle->file_type         = MDM_DBE_FILE_TYPE_START;
                        sqlite_db_handle->db_context        = NULL;
                        sqlite_db_handle->db_queries        = NULL;
                        sqlite_db_handle->prep_stmt_handle  = NULL;
                        sqlite_db_handle->num_of_prep_stmts = 0U;
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("db Finalize has problem"));
                }
                
                if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(client_type))
                {
                    MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
                }
            }
            else
            {
                MDM_LOG_ERROR(("Locking the DB Access mutex failed"));
            }
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Execute
 *****************************************************************************/
 /*!
 *  \brief          This function is used to execute the given query statement
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \param[out]     output_data       : record information will be filled in this
 *                                      data structure
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during bind or execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Execute(
                    MDM_DBE_HANDLE     dbe_handle,
                    MDM_DB_HANDLE      db_file_handle,
                    uint16_t            query_statement,
                    void *              output_data)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;
    DBENGINE_API_Stmt*      prep_stmt_handle = NULL;
    MDM_DBE_SQLITE_INFO*    temp_dbe_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_Execute");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == dbe_handle ) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_PARAMS(("DB handle:0x%X Qstmt:%d db_filehdl:0x%x",
                        dbe_handle,query_statement,db_file_handle));

        prep_stmt_handle =  sqlite_db_handle->prep_stmt_handle[query_statement];

        temp_dbe_handle  = (MDM_DBE_SQLITE_INFO *)dbe_handle;

        /* Execute the DBEngine function to Retrival Row info */
        db_status = MDM_DBE_ExecPrepStmt(
                              prep_stmt_handle,
                              (void *)output_data,
                              NULL,
                              (MDM_DB_PrepStmtCallBack)temp_dbe_handle->sql_callback,
                              true);
        if(DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("Execute stmt failed:%d prep_hdle:0x%x",
                                    return_status,
                                    prep_stmt_handle));

            return_status = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
        {
            if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(sqlite_db_handle->client_type))
            {
                MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
            }
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          This function is used to fetch a next record. Some time we need
 *                  to fetch database information record by record. assume, during
 *                  image download, we need to pickup a record and go for download and
 *                  again we need to fetch another record to download. Once all the
 *                  record read is over,this api will take care of reset prepare stmt
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *  \param[in]      query_statement   : specific enum value of query
 *  \param[out]     output_data       : next record information will be filled in this
 *                                      data structure
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK   - a record read is successful.
 *                  MDM_INT_STATUS_DB_READ_OVER - read is over and no more record to read
 *                  MDM_INT_STATUS_NOT_OK - failed to read
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetNextRecord(
                            MDM_DBE_HANDLE      dbe_handle,
                            MDM_DB_HANDLE       db_file_handle,
                            uint16_t            query_statement,
                            void *              output_data)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;
    DBENGINE_API_Stmt*      prep_stmt_handle = NULL;
    MDM_DBE_SQLITE_INFO*    temp_dbe_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_GetNextRecord");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
        ( NULL == dbe_handle ) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_PARAMS(("DB handle:0x%X Qstmt:%d db_filehdl:0x%x",
                        dbe_handle,query_statement,db_file_handle));

        prep_stmt_handle =  sqlite_db_handle->prep_stmt_handle[query_statement];
        temp_dbe_handle  = (MDM_DBE_SQLITE_INFO *)dbe_handle;

        /* Execute the DBEngine function to Retrival Row info */
        db_status = MDM_DBE_ExecPrepStmt(
                                  prep_stmt_handle,
                                  (void *)output_data,
                                  NULL,
                                  (MDM_DB_PrepStmtCallBack)temp_dbe_handle->sql_callback,
                                  false);
        if(DBENGINE_API_STATUS_ROW == db_status)
        {
            return_status = MDM_INT_STATUS_OK;
            MDM_LOG_INFO1(("Record read success"));
        }
        else if(DBENGINE_API_STATUS_DONE == db_status)
        {
            if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
            {
                if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(sqlite_db_handle->client_type))
                {
                    MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
                }
            }
            return_status = MDM_INT_STATUS_DB_READ_OVER;
            MDM_LOG_INFO1(("Record read Over"));
        }
        else
        {
            if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
            {
                if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(sqlite_db_handle->client_type))
                {
                    MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
                }
            }

            MDM_LOG_FATAL(("Execute stmt failed db_status:0x%X prep_hdle:0x%x ",
                            db_status,
                            prep_stmt_handle));

            return_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_ExecBind
 *****************************************************************************/
 /*!
 *  \brief          This function will bind required input data to the given prepare stmt
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      bind_info       : which has the bind value as well no of values to be binded
 *
 *  \param[in]      query_statement : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - if all values are binded successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occurred during binding.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_ExecBind(
                        MDM_DB_HANDLE           db_file_handle,
                        DBE_BIND_INFO*          bind_info,
                        uint16_t                query_statement)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;
    DBENGINE_API_Stmt*      prep_stmt_handle = NULL;
    MDM_DBE_BIND *          binds;
    MDM_DBE_BIND *          curr_bind;
    int32_t                 bind_index;

    MDM_DECLARE_FUNCTION("MDM_DBE_ExecBind");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == bind_info ) ||
         (NULL == sqlite_db_handle) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        if(((MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type) &&
            (MDM_INT_STATUS_OK == MDM_DBE_LockDbAccessMutex(sqlite_db_handle->client_type))) ||
            (MDM_DBE_FILE_TYPE_CFG == sqlite_db_handle->file_type) ||
            (MDM_DBE_FILE_TYPE_VOD == sqlite_db_handle->file_type))
        {
            MDM_LOG_PARAMS(("Qstmt:%d db_filehdl:0x%x",query_statement, db_file_handle));

            prep_stmt_handle =  sqlite_db_handle->prep_stmt_handle[query_statement];

            binds = bind_info->binds;

            for (bind_index = 1; bind_index <= (int32_t)bind_info->num_binds; bind_index++)
            {
                curr_bind = &binds[bind_index - 1];

                switch (curr_bind->type)
                {
                    case MDM_BIND_TYPE_INTEGER:
                    {
                         MDM_LOG_INFO1(("Binding %d : INTEGER (Signed %10d, Unsigned %10u)",
                                            bind_index,
                                            (int)curr_bind->value.integer,
                                            curr_bind->value.integer));

                         db_status = DBENGINE_API_BindInt(
                                         prep_stmt_handle,
                                         bind_index,
                                         (int)curr_bind->value.integer);

                         if(DBENGINE_API_STATUS_OK != db_status)
                         {
                             MDM_LOG_ERROR(("Binding integer failed. "
                                                "status: 0x%X err_msg:%s",
                                                db_status,
                                                MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                             return_status = MDM_INT_STATUS_NOT_OK;
                             break;
                         }
                    }
                    break;

                    case MDM_BIND_TYPE_STRING:
                    {
                        MDM_LOG_INFO1(("Binding %d : STRING (length %u)",
                                        bind_index, curr_bind->length));

                         db_status = DBENGINE_API_BindText(
                                                         prep_stmt_handle,
                                                         bind_index,
                                                         (char *)curr_bind->value.string,
                                                         (int)curr_bind->length);

                         if(DBENGINE_API_STATUS_OK != db_status)
                         {
                             MDM_LOG_ERROR(("Binding string failed. "
                                            "status: 0x%X err_msg:%s",
                                            db_status,
                                            MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                             return_status = MDM_INT_STATUS_NOT_OK;
                             break;
                         }
                    }
                    break;

                    case MDM_BIND_TYPE_BLOB:
                    {
                         MDM_LOG_INFO1(("Binding %d : BLOB (size %u)",
                                            bind_index, curr_bind->length));
                         db_status = DBENGINE_API_BindBlob(
                                         prep_stmt_handle,
                                         bind_index,
                                         (char*)curr_bind->value.blob,
                                         (int)curr_bind->length);

                         if(DBENGINE_API_STATUS_OK != db_status)
                         {
                             MDM_LOG_ERROR(("Binding blob failed. "
                                                "status: 0x%X err_msg:%s",
                                                db_status,
                                                MDM_DBE_DBErrorMsg(sqlite_db_handle->db_context)));
                             return_status = MDM_INT_STATUS_NOT_OK;
                             break;
                         }
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid bind parameter type %d", curr_bind->type));
                        return_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
             }
        }
        else
        {
            if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
            {
                MDM_LOG_ERROR(("Locking the DB Access mutex failed"));
            }
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_ExecPrepStmt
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
SYSTEM_STATUS MDM_DBE_ExecPrepStmt(
                        DBENGINE_API_Stmt*      pPrepStmt,
                        void *                  pArg,
                        void *                  results,
                        MDM_DB_PrepStmtCallBack xCallBack,
                        uint8_t                 is_multiple_read)
{
   /*Caution: this function uses 75 bytes stack for local variables*/
    MDM_INT_STATUS          status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    int32_t                 loop_indx = 0U;
    uint32_t                nCol = 0U;
    int8_t*                 azVals[MAX_COLUMNS_PER_TABLE]   = {0};
    int32_t                 izVals[MAX_COLUMNS_PER_TABLE]   = {0};
    int32_t                 azLen[MAX_COLUMNS_PER_TABLE]    = {0};
    DBENGINE_API_ColType    col_type;
    DBENGINE_API_Stmt*      pStmt = pPrepStmt;
    bool                    flag = true;

    MDM_DECLARE_FUNCTION("MDM_DBE_ExecPrepStmt");
    MDM_LOG_FN_ENTRY();


    if(NULL == pPrepStmt)
    {
        MDM_LOG_ERROR(("Invalid input param"));
    }
    else
    {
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

                        case DBENGINE_API_ColTypeBlob:
                        {
                            (void)DBENGINE_API_ColumnBlob(pStmt, loop_indx,
                                                (DBENGINE_API_Blob*)&azVals[loop_indx]);
                            (void)DBENGINE_API_ColumnBytes(pStmt, loop_indx, (int*)&azLen[loop_indx]);
                        }
                        break;

                        case DBENGINE_API_ColTypeNull:
                        case DBENGINE_API_ColTypeFloat:
                        {
                            MDM_LOG_INFO1(("unused col_type: %d", col_type));
                        }
                        break;

                        default :
                        {
                            MDM_LOG_ERROR(("unknown col_type: %d", col_type));
                        }
                        break;
                    }
                }
                if (xCallBack)
                {
                    status = xCallBack(pArg, (int32_t)nCol, (const char**)azVals,
                                            azLen, izVals, results);

                    if (MDM_INT_STATUS_OK != status)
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
                MDM_LOG_ERROR(("MDM_DBE_ExecPrepStmt failed 0x%08X", db_status));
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
    }

    MDM_LOG_FN_EXIT(db_status);
    return db_status;
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCount
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCount(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_GetRowCount");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == row_count)||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_PARAMS(("DB handle:0x%X Qstmt:%d db_filehdl:0x%x",
                        db_file_handle, query_statement, db_file_handle));

        /* Execute the DBEngine function to Retrival Row info */
        db_status = MDM_DBE_ExecPrepStmt(
                              sqlite_db_handle->prep_stmt_handle[query_statement],
                              row_count,
                              NULL,
                              (MDM_DB_PrepStmtCallBack)MDM_DBE_Row_Count_Callback,
                              true);

        if(DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("Execute stmt failed:%d", db_status));

            return_status = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
        {
            if(MDM_INT_STATUS_OK != MDM_DBE_UnLockDbAccessMutex(sqlite_db_handle->client_type))
            {
                MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
            }
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCountWithoutLock
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement . Before calling this function for caller should have acquired mutex i.e., it can be done by binding.
 *                   Clients are only executing the SQL query and not binding any value since SQL Query is not expecting any value to be bind. 
 *                       Hence we are just increasing mutex count.This will allow multiple take to access the same prepare statement handle which 
 *                      will cause the sqlite crash issue. 
 *                   P.S: This should be used only if it not acquired mutex prior to calling
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCountWithoutLock(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_GetRowCountWithoutLock");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == row_count)||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_PARAMS(("DB handle:0x%X Qstmt:%d db_filehdl:0x%x",
                        db_file_handle, query_statement, db_file_handle));

        /* Execute the DBEngine function to Retrival Row info */
        db_status = MDM_DBE_ExecPrepStmt(
                              sqlite_db_handle->prep_stmt_handle[query_statement],
                              row_count,
                              NULL,
                              (MDM_DB_PrepStmtCallBack)MDM_DBE_Row_Count_Callback,
                              true);

        if(DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("Execute stmt failed:%d", db_status));

            return_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*****************************************************************************
 *  Function Name : MDM_DBE_Row_Count_Callback
 *****************************************************************************/
 /*!
 *  \brief          This Function will be called from sql to fill number of
 *                  records are present
 *
 *  \param[in/out] p_arg    : total row count will be filled
 *
 *  \param[in]     argc     : total number of data
 *  \param[in]     str_val  : which hold the string data
 *  \param[in]     str_len  : which hold the length of corresponding string data
 *  \param[in]     int_val  : which hold integer value
 *  \param[out]    result   : to fill the result element(optional)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - input param is invalid
 *
 *****************************************************************************/
static uint32_t MDM_DBE_Row_Count_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t *              p_row_count = NULL;

    MDM_DECLARE_FUNCTION("mdm_db_row_count_callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    str_val = str_val;
    result = result;
    str_len = str_len;
    argc = argc;

    if(NULL != p_arg)
    {
        p_row_count = (uint32_t *)p_arg;

        /* Read Row count for sql buffer */
        *p_row_count = (uint32_t)int_val[0];

        MDM_LOG_INFO1(("Row cnt:%u",*p_row_count));
    }
    else
    {
        MDM_LOG_FATAL(("One of the Input parameter is NULL"));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_DBE_GetMaxDataLength
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get max length of a field data
 *
 *  \param[in]      db_file_handle    : particular file handle
 *
 *  \param[out]     data_length         : max data length will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetMaxDataLength(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           data_length,
                    uint16_t            query_statement)
{
    MDM_INT_STATUS          return_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           db_status = DBENGINE_API_STATUS_ERROR;
    SQLITE_DB_HANDLE *      sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_GetMaxDataLength");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == data_length)||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_PARAMS(("DB handle:0x%X Qstmt:%d db_filehdl:0x%x",
                        db_file_handle, query_statement, db_file_handle));

        /* Execute the DBEngine function to Retrival Row info */
        db_status = MDM_DBE_ExecPrepStmt(
                              sqlite_db_handle->prep_stmt_handle[query_statement],
                              data_length,
                              NULL,
                              (MDM_DB_PrepStmtCallBack)MDM_DBE_Max_DataLength_Callback,
                              true);

        if(DBENGINE_API_STATUS_DONE != db_status)
        {
            MDM_LOG_ERROR(("Execute stmt failed:%d", db_status));

            return_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_Max_DataLength_Callback
 *****************************************************************************/
 /*!
 *  \brief          This Function will be called from sql to fill max data length
 *
 *  \param[in/out] p_arg    : total row count will be filled
 *
 *  \param[in]     argc     : total number of data
 *  \param[in]     str_val  : which hold the string data
 *  \param[in]     str_len  : which hold the length of corresponding string data
 *  \param[in]     int_val  : which hold integer value
 *  \param[out]    result   : to fill the result element(optional)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - input param is invalid
 *
 *****************************************************************************/
static uint32_t MDM_DBE_Max_DataLength_Callback(
                                    void*          p_arg,
                                    int32_t        argc,
                                    const char**   str_val,
                                    const int32_t* str_len,
                                    const int32_t* int_val,
                                    void*          result)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t *              p_data_length = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_Max_DataLength_Callback");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    str_val = str_val;
    result = result;
    str_len = str_len;
    argc = argc;

    if(NULL != p_arg)
    {
        p_data_length = (uint32_t *)p_arg;

        /* Read Row count for sql buffer */
        *p_data_length = (uint32_t)int_val[0];

        MDM_LOG_INFO1(("max data length :%u",*p_data_length));
    }
    else
    {
        MDM_LOG_FATAL(("One of the Input parameter is NULL"));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_DBE_IsFilePresent
 *****************************************************************************/
 /*!
 *  \brief          This Function check whether given index database file
 *                  present in the file system. caller has to provide
 *                  file name prefix with file system.
 *                  e.g., BFS:// , OFS:// , HDD:// etc.
 *
 *  \param[in]      file_name : database file name which we want to
 *                              check
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - if file present.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - if file is not present.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_IsFilePresent(
                    const uint8_t*   file_name)
{
    MDM_INT_STATUS       mdm_status = MDM_INT_STATUS_OK;
    OBJ_TAG              object_tag = 0;
    STATUS               ofs_status = OK;

    MDM_DECLARE_FUNCTION("MDM_DB_IsFilePresent");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == file_name)
        {
            MDM_LOG_FATAL(("file_name is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        MDM_LOG_PARAMS(("filename: %s", file_name));

        /* Open the given file with ofs as "r" mode */
        ofs_status = APIOfsObjectOpen(
                            (UBYTE *)file_name,
                            (UBYTE *)"r",
                            0, &object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Open Object with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
    } while(false);

    if(object_tag)
    {
        /* Close the file */
        ofs_status = APIOfsObjectClose(object_tag);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                                ofs_status));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*lint -e528 */
/*******************************************************************************
 *  Function Name : MDM_DBE_DBErrorMsg
 ******************************************************************************/
 /*!
 *  @brief          Returns the last error value on corresponding db.
 *
 *  @param[in]      db_handle - handle of the database.
 *
 *  @return         error message
 ******************************************************************************/
static const char* MDM_DBE_DBErrorMsg(DBENGINE_API_DbContext *db_handle)
{
    char *errmsg;

    MDM_DECLARE_FUNCTION("MDM_DBE_DBErrorMsg");
    MDM_LOG_FN_ENTRY();

    (void)DBENGINE_API_Errmsg(db_handle, &errmsg);

    return errmsg;
}

MDM_INT_STATUS MDM_DBE_ResetStmt(MDM_DB_HANDLE db_file_handle,uint16_t query_statement)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    DBENGINE_API_Stmt*  pStmt;
    SQLITE_DB_HANDLE*   sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_ResetStmt");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        pStmt = sqlite_db_handle->prep_stmt_handle[query_statement];
        (void)DBENGINE_API_Reset(pStmt);

        if(MDM_DBE_FILE_TYPE_TOC == sqlite_db_handle->file_type)
        {
            mdm_status = MDM_DBE_UnLockDbAccessMutex(sqlite_db_handle->client_type);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Unlocking the DB Access mutex failed"));
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);

}

MDM_DBE_CLIENT_TYPE MDM_DBE_GetClientType(MDM_DB_HANDLE db_file_handle)
{
    MDM_DBE_CLIENT_TYPE   client_type = MDM_DBE_CLIENT_TYPE_INVALID;
    SQLITE_DB_HANDLE*   sqlite_db_handle = NULL;

    MDM_DECLARE_FUNCTION("MDM_DBE_GetClientType");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == sqlite_db_handle) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
    }
    else
    {
        client_type = sqlite_db_handle->client_type;
    }

    MDM_LOG_FN_EXIT(client_type);
    return (client_type);

}




/*****************************************************************************
 *  Function Name : MDM_DBE_GetChangedLinecountExecute
 *****************************************************************************/
 /*!
 *  \brief          This Function is used to check the Number of Affected Rows as part of SQLite Operation.
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *  \param[in]      query_statement   : specific enum value of query
 *  \param[out]     line_changes       : The Number of Rows that Got affected by the SQLLite statement/operation.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetChangedLinecountExecute(MDM_DB_HANDLE      db_file_handle,
                                                              uint16_t            query_statement,
                                                              uint32_t            *line_changes)
{
    MDM_INT_STATUS       return_status = MDM_INT_STATUS_OK;
    SQLITE_DB_HANDLE*    sqlite_db_handle = NULL;

#if 0	
     /* This is for Future..Not for Now */
     SYSTEM_STATUS			db_status = DBENGINE_API_STATUS_ERROR;	
     DBENGINE_API_Stmt*		prep_stmt_handle = NULL;
#endif

    MDM_DECLARE_FUNCTION("MDM_DBE_Execute");
    MDM_LOG_FN_ENTRY();

    /* Copy handle to local structure only for ease of access */
    sqlite_db_handle = (SQLITE_DB_HANDLE *)db_file_handle;

    /* This can happen if open has failed creating statements */
    if ( (NULL == line_changes) ||
         (NULL == sqlite_db_handle) ||
         (NULL == sqlite_db_handle->db_context) ||
         (NULL == sqlite_db_handle->prep_stmt_handle))
    {
        MDM_LOG_ERROR(("Db handle is invalid"));
        return_status = MDM_INT_STATUS_NOT_OK;		
    }
    else
    {
        MDM_LOG_PARAMS(("Qstmt:%d db_filehdl:0x%x",query_statement,db_file_handle));

        /* No need to initilize the Line changes to 0, since anyway its initliazed by caller.  */
        /* warning: implicit declaration of function 'sqlite3_changes'...This is OK for now...Will be solved later */
        *line_changes = sqlite3_changes(sqlite_db_handle->db_context);		

         MDM_LOG_INFO1(("*(line_changes) :%u",*line_changes));


#if 0
        Below code is for Future. DBENGINE_API_GetLineChanges Arugement mistmatch is coming.
        So this cannot be solved in MNT. this has to be solved in MainLine */
        prep_stmt_handle =  sqlite_db_handle->prep_stmt_handle[query_statement];
        db_status = DBENGINE_API_GetLineChanges(prep_stmt_handle, line_changes);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
          return_status = MDM_INT_STATUS_NOT_OK;
        }
#endif	       
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}


