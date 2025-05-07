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

        printf("\n amitka: Calling sqlite3_open_v2");
        /* execute SQLite's open command */
        sql_status = sqlite3_open_v2(
            (db_name+vfs_identifier_length),   /* Actual file name */
            (sqlite3**)pDbContext,
            (SQLITE_OPEN_READONLY),
            vfs_name);                      /* File system identifier */
        printf("\n amitka: Retrurn sqlite3_open_v2");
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

     printf("\n amitka: Calling sqlite3_exec");
    /* try executing the given query_string - result will
       be outputed to callback function */
    sql_status = sqlite3_exec((sqlite3*)pDbContext,
                                query_string, callback, pArg, pErrMsg);
    printf("\n amitka: Return sqlite3_exec");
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

    printf("\n amitka: Calling sqlite3_close");
    /* try closing the database */
    sql_status = sqlite3_close((sqlite3*)pDbContext);
    printf("\n amitka: Return sqlite3_close");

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
    printf("\n amitka: Calling sqlite3_prepare_v2");
    sql_status = sqlite3_prepare_v2( (sqlite3*)pDbContext, in_sql, in_len,
                              (sqlite3_stmt**)pStmt, NULL );
    printf("\n amitka: Return sqlite3_prepare_v2");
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

    printf("\n amitka: Calling sqlite3_bind_int");
    sql_status = sqlite3_bind_int((sqlite3_stmt *)pPrepStmt, element, value);
    printf("\n amitka: Returning sqlite3_bind_int");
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
    
    printf("\n amitka: Calling sqlite3_bind_text");
    sql_status = sqlite3_bind_text((sqlite3_stmt *)pPrepStmt,
                            element, instr, length, SQLITE_TRANSIENT);
    printf("\n amitka: Returned sqlite3_bind_text");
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
    
    printf("\n amitka: Calling sqlite3_bind_null");
    sql_status = sqlite3_bind_null((sqlite3_stmt *)stmt, paramIndex);
    printf("\n amitka: Return sqlite3_bind_null");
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

    printf("\n amitka: Calling sqlite3_bind_blob");
    sql_status = sqlite3_bind_blob((sqlite3_stmt *)pPrepStmt,
                        element, instr, length, SQLITE_TRANSIENT);
    printf("\n amitka: Returned sqlite3_bind_blob");
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_CountColumns(
                            DBENGINE_API_Stmt* stmt,
                            uint32_t *nCol)
/******************************************************************************/
{
    printf("\n amitka: Calling sqlite3_column_count");
    *nCol = (uint32_t )sqlite3_column_count((sqlite3_stmt *)stmt);
    printf("\n amitka: Return sqlite3_column_count");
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
    printf("\n amitka: Calling sqlite3_column_type");
    columnType = sqlite3_column_type((sqlite3_stmt *)stmt, iCol);
    printf("\n amitka: Returned sqlite3_column_type");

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
    printf("\n amitka: Calling sqlite3_column_int");
    *ivalue = sqlite3_column_int((sqlite3_stmt *)stmt, iCol);
    printf("\n amitka: Returned sqlite3_column_int");
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnText(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            char **ivalue)
/******************************************************************************/
{
    printf("\n amitka: Calling sqlite3_column_text");
    *ivalue = (char *)sqlite3_column_text((sqlite3_stmt *)stmt, iCol);
    printf("\n amitka: Return sqlite3_column_text");
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnBlob(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_Blob *blob)
/******************************************************************************/
{
    printf("\n amitka: Calling sqlite3_column_blob");
    *blob = (uint8_t *)sqlite3_column_blob((sqlite3_stmt *)stmt, iCol);
    printf("\n amitka: Returned sqlite3_column_blob");
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_ColumnBytes(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int *bytes)
/******************************************************************************/
{
    printf("\n amitka: Calling sqlite3_column_bytes");
    *bytes = sqlite3_column_bytes((sqlite3_stmt *)stmt, iCol);
    printf("\n amitka: Returnf sqlite3_column_bytes");
    return DBENGINE_API_STATUS_OK;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    int sql_status = 0;
    printf("\n amitka: Calling sqlite3_step");
    sql_status = sqlite3_step((sqlite3_stmt *)stmt);
    printf("\n amitka: Return sqlite3_step");
    status = DBENGINE_API_GetErrcode(sql_status);
    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    printf("\n amitka: Calling sqlite3_reset");
    sql_status = sqlite3_reset((sqlite3_stmt *)pPrepStmt);
    printf("\n amitka: Return sqlite3_reset");
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt)
/******************************************************************************/
{
    int sql_status = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    printf("\n amitka: Calling sqlite3_finalize");
    sql_status = sqlite3_finalize((sqlite3_stmt *)pPrepStmt);
    printf("\n amitka: Return sqlite3_finalize");
    status = DBENGINE_API_GetErrcode(sql_status);

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Interrupt(DBENGINE_API_DbContext* dbContext)
/******************************************************************************/
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    printf("\n amitka: Calling sqlite3_interrupt");
    sqlite3_interrupt((sqlite3 *)dbContext);
    printf("\n amitka: Return sqlite3_interrupt");

    status = DBENGINE_API_STATUS_OK;

    return status;
}

/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Errmsg(
                            DBENGINE_API_DbContext* dbContext,
                            char **errmsg)
/******************************************************************************/
{
    printf("\n amitka: Calling sqlite3_errmsg");
    *errmsg = (char *)sqlite3_errmsg((sqlite3*)dbContext);
    printf("\n amitka: Return sqlite3_errmsg");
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
        printf("\n amitka: Calling sqlite3_create_function");
        sqlite_status = sqlite3_create_function((sqlite3 *)pContext,
                                                zFunctionName,
                                                nArg,
                                                (int)enc,
                                                pUserdata,
                                                (FUNC)func,
                                                (FUNC)step,
                                                (FINAL)final);
        printf("\n amitka: Return sqlite3_create_function");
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
         printf("\n amitka: Calling sqlite3_value_text");
        *text = (char *)sqlite3_value_text((sqlite3_value *)value);
         printf("\n amitka: Return sqlite3_value_text");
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
        printf("\n amitka: Calling sqlite3_result_int");
        sqlite3_result_int((sqlite3_context *)context, (int) result);
        printf("\n amitka: Return sqlite3_result_int");
        status = DBENGINE_API_STATUS_OK;
    }
    return status;
}

SYSTEM_STATUS DBENGINE_API_Init(void)
{
    return ( DBENGINE_API_STATUS_OK );
}

SYSTEM_STATUS DBENGINE_API_Terminate(void)
{
    return ( DBENGINE_API_STATUS_OK );
}

