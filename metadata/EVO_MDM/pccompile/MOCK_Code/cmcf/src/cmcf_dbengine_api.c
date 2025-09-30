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
#include <stdlib.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"

#include "sqlite3.h"
#include "dbengine_api.h"


/******************************************************************************/
SYSTEM_STATUS DBENGINE_API_Open(
                            const char* db_name,
                            DBENGINE_API_DbContext** pDbContext)
/******************************************************************************/
{
    int             sql_status = 0;
    SYSTEM_STATUS   status = DBENGINE_API_STATUS_ERROR;
    int             str_len = 0;
    char *          sq_filename = NULL;

    if(!strncmp((const char *)db_name,(const char *)"ofs://",6))
    {
        /* remove ofs://hdd://MDMTN\ string */
        db_name += 18;
        str_len = strlen(db_name);
        sq_filename = (char *)malloc(str_len+1+6); /* 18 for "./HDD/" string */

        sprintf(sq_filename,"./HDD/%s", db_name);

        printf("sq_filename:%s\n",sq_filename);

        /* execute SQLite's open command */
        sql_status = sqlite3_open(sq_filename, (sqlite3**)pDbContext);
    }
    else
    {
        /* remove b: string */
        db_name += 2;

        /* execute SQLite's open command */
        sql_status = sqlite3_open(db_name, (sqlite3**)pDbContext);
    }

    status = DBENGINE_API_GetErrcode(sql_status);
    if (status)
    {
        DBMGR_DBG_MSG(("Error Opening DB; Status = %d", status));
    }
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

    sql_status = sqlite3_prepare( (sqlite3*)pDbContext, in_sql, in_len,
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

