/*******************************************************************************
* Copyright (c) NDS Limited 2005-2008
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name        : Generic DB Iterface
*  Task/Module Name    : DB Interface
*  File Name           : dbengine_api.c
*  Author              :
*  Creation Date       :
*
*  Description         : This file defines the funtionality required to support
*                        interface for SQLite
*
*******************************************************************************/

#include <stdio.h>
#include <string.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"

#include "sqlite3.h"
#include "dbengine_api.h"

struct DBENGINE_API_ValueTag
{
    sqlite_int64 i;              /* Integer value. Or FuncDef* when flags==MEM_Agg */
    double r;           /* Real value */
    sqlite3 *db;
    char *z;            /* String or BLOB value */
    int n;              /* Number of characters in string value, including '\0' */
    unsigned short flags;          /* Some combination of MEM_Null, MEM_Str, MEM_Dyn, etc. */
    unsigned char type;           /* One of MEM_Null, MEM_Str, etc. */
    unsigned char enc;            /* TEXT_Utf8, TEXT_Utf16le, or TEXT_Utf16be */
    void (*xDel)(void *);    /* If not null, call this function to delete Mem.z */
    char *zMalloc;   /* Space for short strings */
};

typedef void (* FUNC)(sqlite3_context* ctx ,int e, sqlite3_value **val);
typedef void (* FINAL)(sqlite3_context* ctx);

#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
static bool containsQueryParameter(const char *name);
#endif

/*===================================FORWARD FUNCTION DEFINITIONS==================================*/

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Open(
                            const char* db_name,
                            DBENGINE_API_DbContext** pDbContext)
/******************************************************************************/
{
    int sql_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    char fs_name[FS_NAME_LENGTH_MAX] = {0};
    char *vfs_name = NULL;
    char *filename_start = NULL;
    int vfs_identifier_length = 0;
    int db_open_flags = 0;

    do
    {
        /* Null check */
        if(NULL == db_name)
        {
            /* Error : Pointer to File name is NULL */
            DBMGR_DBG_MSG(("Pointer to File name is NULL\n"));
            status = DBENGINE_API_STATUS_ERROR;
            break;
        }

        /* First few characters of file name specifies the file system to be used.
           For BFS file system name will start with bfs://<filename>, eg bfs://day1.
           Incase of invalid db_name, file system will be sent as NULL. */
        filename_start = (char *)strstr(db_name, FS_IDENTIFIER);
        if(filename_start)
        {
            /* File system identifier is available in db_name*/
            filename_start += strlen(FS_IDENTIFIER);

            /* Find the length of the file system identifier */
            vfs_identifier_length = filename_start - db_name;

            /* Check whether file system identifier length is more than expected or file name is invalid*/
            if((vfs_identifier_length <= FS_NAME_LENGTH_MAX) && (vfs_identifier_length < (int)strlen(db_name)))
            {
                vfs_name = fs_name;
                strncpy(vfs_name,db_name,vfs_identifier_length);
            }
            else
            {
                /* Error : File system identifier length is more than expected or file name is invalid */
                DBMGR_DBG_MSG(("File system identifier length is more than expected or file name is invalid\n"));
                vfs_identifier_length = 0;
            }
        }
        else
        {
            /* Error : File name does not have file system identifier */
            DBMGR_DBG_MSG(("File name does not have file system identifier\n"));
        }

        db_open_flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
        if(true == containsQueryParameter(db_name))
        {
            db_open_flags |= SQLITE_OPEN_URI;
        }
#endif        /* execute SQLite's open command */
        sql_status = sqlite3_open_v2(
            (db_name+vfs_identifier_length),   /* Actual file name */
            (sqlite3**)pDbContext,
            db_open_flags,
            vfs_name);                      /* File system identifier */

        status = DBENGINE_API_GetErrcode(sql_status);
        if (status)
        {
            DBMGR_DBG_MSG(("Error Opening DB; Status = %d", status));
        }
    }
    while(0);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Exec(
                            DBENGINE_API_DbContext* pDbContext,
                            const char* query_string,
                            DBENGINE_API_Callback callback,
                            void *pArg,
                            char **pErrMsg)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    /* try executing the given query_string - result will
       be outputed to callback function */
    sql_status = sqlite3_exec((sqlite3*)pDbContext,
                                query_string, callback, pArg, pErrMsg);
    status = DBENGINE_API_GetErrcode(sql_status);
    if (status)
    {
        DBMGR_DBG_MSG(("Error executing query; Status = %d", status));
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *pDbContext)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    /* try closing the database */
    sql_status = sqlite3_close((sqlite3*)pDbContext);
    status = DBENGINE_API_GetErrcode(sql_status);
    if (status)
    {
        DBMGR_DBG_MSG(("Error Closing DB; Status = %d", status));
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Prepare(
                            DBENGINE_API_DbContext *pDbContext,
                            char *in_sql,
                            int32_t  in_len,
                            DBENGINE_API_Stmt **pStmt,
                            const char **pzTail)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    int sql_status = 0;

    sql_status = sqlite3_prepare_v2( (sqlite3*)pDbContext, in_sql, in_len,
                              (sqlite3_stmt**)pStmt, NULL );
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_BindInt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            int32_t value)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_bind_int((sqlite3_stmt *)pPrepStmt, element, value);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_BindInt64(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            int64_t value)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_bind_int64((sqlite3_stmt *)pPrepStmt, element, (sqlite3_int64)value);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_BindText(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_bind_text((sqlite3_stmt *)pPrepStmt,
                            element, instr, length, SQLITE_TRANSIENT);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_BindNull(
                           DBENGINE_API_Stmt* stmt,
                           int32_t paramIndex)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    sql_status = sqlite3_bind_null((sqlite3_stmt *)stmt, paramIndex);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_BindBlob(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_bind_blob((sqlite3_stmt *)pPrepStmt,
                        element, instr, length, SQLITE_TRANSIENT);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_CountColumns(
                            DBENGINE_API_Stmt* stmt,
                            uint32_t *nCol)
/******************************************************************************/
{
    *nCol = (uint32_t )sqlite3_column_count((sqlite3_stmt *)stmt);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnType(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_ColType *colType )
/******************************************************************************/
{
    int columnType = 0;
    columnType = sqlite3_column_type((sqlite3_stmt *)stmt, iCol);
    switch( columnType )
    {
    case SQLITE_BLOB:
        *colType = DBENGINE_API_ColTypeBlob;
        break;
    case SQLITE_INTEGER:
        *colType = DBENGINE_API_ColTypeInteger;
        break;
    case SQLITE_TEXT:
        *colType = DBENGINE_API_ColTypeText;
        break;
    case SQLITE_FLOAT:
        *colType = DBENGINE_API_ColTypeFloat;
        break;
    case SQLITE_NULL:
        *colType = DBENGINE_API_ColTypeNull;
        break;
    }
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnInt(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int32_t *ivalue)
/******************************************************************************/
{
    *ivalue = sqlite3_column_int((sqlite3_stmt *)stmt, iCol);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnText(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            char **ivalue)
/******************************************************************************/
{
    *ivalue = (char *)sqlite3_column_text((sqlite3_stmt *)stmt, iCol);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnBlob(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_Blob *blob)
/******************************************************************************/
{
    *blob = (uint8_t *)sqlite3_column_blob((sqlite3_stmt *)stmt, iCol);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnBytes(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int *bytes)
/******************************************************************************/
{
    *bytes = sqlite3_column_bytes((sqlite3_stmt *)stmt, iCol);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_GetLineChanges(DBENGINE_API_Stmt* stmt, uint32_t *line_changes)
/******************************************************************************/
{

    *line_changes = (uint32_t) sqlite3_changes((sqlite3 *)stmt);

    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    int sql_status = 0;

    sql_status = sqlite3_step((sqlite3_stmt *)stmt);
    status = DBENGINE_API_GetErrcode(sql_status);
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_reset((sqlite3_stmt *)pPrepStmt);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sql_status = sqlite3_finalize((sqlite3_stmt *)pPrepStmt);
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Interrupt(DBENGINE_API_DbContext* dbContext)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    sqlite3_interrupt((sqlite3 *)dbContext);
    status = DBENGINE_API_STATUS_OK;

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Errmsg(
                            DBENGINE_API_DbContext* dbContext,
                            char **errmsg)
/******************************************************************************/
{
    *errmsg = (char *)sqlite3_errmsg((sqlite3*)dbContext);
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_GetErrcode(int errcode)
/******************************************************************************/
{
    SYSTEM_STATUS status= DBENGINE_API_STATUS_ERROR;

    switch (errcode)
    {
        case SQLITE_OK:
        case SQLITE_ROW:
        case SQLITE_DONE:
            status = DBENGINE_API_MAKE_STATUS(SEVERITY_NONE,errcode);
            break;
        case SQLITE_ERROR:
        case SQLITE_NOMEM:
        case SQLITE_READONLY:
        case SQLITE_IOERR:
        case SQLITE_FULL:
        case SQLITE_CANTOPEN:
        case SQLITE_PROTOCOL:
        case SQLITE_TOOBIG:
        case SQLITE_MISMATCH:
        case SQLITE_AUTH:
        case SQLITE_FORMAT:
        case SQLITE_NOTADB:
        case SQLITE_MISUSE:
            status = DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,errcode);
            break;
        case SQLITE_INTERNAL:
        case SQLITE_CORRUPT:
            status = DBENGINE_API_MAKE_STATUS(SEVERITY_FATAL,errcode);
            break;
        case SQLITE_ABORT:
        case SQLITE_BUSY:
        case SQLITE_LOCKED:
        case SQLITE_INTERRUPT:
        case SQLITE_NOTFOUND:
        case SQLITE_EMPTY:
        case SQLITE_SCHEMA:
        case SQLITE_CONSTRAINT:
        case SQLITE_NOLFS:
            status = DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,errcode);
            break;
        default:
            break;
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Free(char *errmsg)
/******************************************************************************/
{
    /* Dummy function to satisy a unknown behaviour in Fusion */
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Create_Function(	DBENGINE_API_DbContext* pContext,
                                                    const char *zFunctionName,
                                                    int nArg,
                                                    DBENGINE_API_ENCODING enc,
                                                    void *pUserdata,
                                                    DBENGINE_API_Function func,
                                                    DBENGINE_API_Function step,
                                                    DBENGINE_API_Final final)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    int sqlite_status;

    if((pContext != NULL) && (zFunctionName != NULL))
    {
        sqlite_status = sqlite3_create_function((sqlite3 *)pContext,
                                                zFunctionName,
                                                nArg,
                                                (int)enc,
                                                pUserdata,
                                                (FUNC)func,
                                                (FUNC)step,
                                                (FINAL)final);
        status = DBENGINE_API_GetErrcode(sqlite_status);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DBMGR_DBG_MSG(("DBENGINE_API_Create_Function:execution error: status =0x%x\n", status));
        }
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_GetTextValue(DBENGINE_API_Value  *value, char **text)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    if((value != NULL) && (text != NULL))
    {
        *text = (char *)sqlite3_value_text((sqlite3_value *)value);
        status = DBENGINE_API_STATUS_OK;
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_SetIntResult( DBENGINE_API_DbContext *context, uint32_t result)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    if(context != NULL)
    {
        sqlite3_result_int((sqlite3_context *)context, (int) result);
        status = DBENGINE_API_STATUS_OK;
    }
    return status;
}

#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
/* Add another VFS name as "unix://" for maintaining backward compatiblity */
static void Add_Unix_VFS(void)
{
    static sqlite3_vfs unix_vfs_old_version = {0};

    /* Register only once */
    if (NULL == unix_vfs_old_version.zName)
    {
        sqlite3_vfs *unix_vfs = sqlite3_vfs_find("unix");
        memcpy(&unix_vfs_old_version,unix_vfs,sizeof(unix_vfs_old_version));
        unix_vfs_old_version.zName= "unix://";
        unix_vfs_old_version.pNext = NULL;

        sqlite3_vfs_register(&unix_vfs_old_version, 0);
    }
}
#endif

SYSTEM_STATUS DBENGINE_API_Init(void)
{
#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
    #ifdef SQLITE_OS_OFS
    sqlite3_os_ofs_init();
    #endif

    #ifdef SQLITE_OS_BFS 
     sqlite3_os_bfs_init();
    #endif

    Add_Unix_VFS();
#endif
    return ( DBENGINE_API_STATUS_OK );
}

SYSTEM_STATUS DBENGINE_API_Terminate(void)
{
    return ( DBENGINE_API_STATUS_OK );
}

SYSTEM_STATUS DBENGINE_API_GetIntValue(DBENGINE_API_Value  * value, int32_t *pInt)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    if((NULL != value) && (NULL != pInt))
    {
        *pInt = (int32_t) sqlite3_value_int((sqlite3_value *) value);
        status = DBENGINE_API_STATUS_OK;
    }
    return status;
}

#ifdef ENABLE_CORE_NEW_SQLITE_VERSION
static bool containsQueryParameter(const char *name)
{
    bool returnValue = false;
    char *query_start = NULL;
    
    query_start = (char *)strstr(name, "?");
    if(query_start)
    {
        returnValue = true;
    }
    return returnValue;
}
#endif

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_CopyDatabase(DBENGINE_API_DbContext *db_copy_from,
                                        DBENGINE_API_DbContext *db_copy_to)
/******************************************************************************/
{
    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    sqlite3_backup  *bkp = NULL;

    if ((NULL != db_copy_from) && (NULL != db_copy_to))
    {
        bkp = sqlite3_backup_init(db_copy_to, "main", db_copy_from, "main");
        if (NULL != bkp)
        {
            (void) sqlite3_backup_step(bkp, -1);
            (void) sqlite3_backup_finish(bkp);
        }

        if (sqlite3_errcode(db_copy_to) || sqlite3_errcode(db_copy_from))
        {
            status = DBENGINE_API_STATUS_ERROR;
        }
    }
    else
    {
        status = DBENGINE_API_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DBMGR_DBG_MSG(("execution error: status =0x%x\n",status));
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_GetChanges(DBENGINE_API_DbContext *dbContext, int *num_rows)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;

    if (NULL != num_rows)
    {
        *num_rows = sqlite3_changes((sqlite3*)dbContext);
        status = DBENGINE_API_STATUS_OK;
    }
    return status;
}

