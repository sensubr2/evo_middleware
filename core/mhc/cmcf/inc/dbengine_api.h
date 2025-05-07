/*****************************************************************************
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
******************************************************************************
*
*  Project Name        : Generic DB Iterface
*  Task/Module Name    : DB Interface
*  File Name           : dbengine_api.h
*  Author              :
*  Creation Date       :
*
*  Description         : This file defines the funtionality required to support
*                        interface between SQLite & calling application
*
******************************************************************************/

#ifndef __DB_INTERFACE_H_INCLUDED__
#define __DB_INTERFACE_H_INCLUDED__

/*!
 * \file dbengine_api.h
 *
 * @brief   Interface API's for doing DB operations.
 *
 *  Consists of various structures and function prototypes
 */

#define DBMGR_DBG_MSG(x)

#define DBENGINE_COMP_ID        (0xDB)

/* ICD RULE - return status per component interface */
/*****************************************************************************/
/** @brief SYSTEM_STATUS - standard return status. Value can be either PCAT_DB_STATUS_OK on success, or other values in case of failure. */

#define DBENGINE_API_MAKE_STATUS(severity, status) (SYSTEM_MAKE_COMPONENT_STATUS(DBENGINE_COMP_ID, 0, severity, status))
#define DBENGINE_API_STATUS_OK           DBENGINE_API_MAKE_STATUS(SEVERITY_NONE,0)      /*!< Successful result */
#define DBENGINE_API_STATUS_ERROR        DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,1)    /*!< SQL error or missing database */
#define DBENGINE_API_STATUS_INTERNAL     DBENGINE_API_MAKE_STATUS(SEVERITY_FATAL,2)     /*!< An internal logic error in database library */
#define DBENGINE_API_STATUS_PERM         DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,3)    /*!< Access permission denied */
#define DBENGINE_API_STATUS_ABORT        DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,4)   /*!< Callback routine requested an abort */
#define DBENGINE_API_STATUS_BUSY         DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,5)   /*!< The database file is locked */
#define DBENGINE_API_STATUS_LOCKED       DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,6)   /*!< A table in the database is locked */
#define DBENGINE_API_STATUS_NOMEM        DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,7)    /*!< A malloc() failed */
#define DBENGINE_API_STATUS_READONLY     DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,8)    /*!< Attempt to write a read-only database */
#define DBENGINE_API_STATUS_INTERRUPT    DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,9)   /*!< Operation terminated by #DBENGINE_API_Interrupt()*/
#define DBENGINE_API_STATUS_IOERR        DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,10)   /*!< Some kind of disk I/O error occurred */
#define DBENGINE_API_STATUS_CORRUPT      DBENGINE_API_MAKE_STATUS(SEVERITY_FATAL,11)    /*!< The database disk image is malformed */
#define DBENGINE_API_STATUS_NOTFOUND     DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,12)  /*!< (Internal Only) Table or record not found */
#define DBENGINE_API_STATUS_FULL         DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,13)   /*!< Insertion failed because database is full */
#define DBENGINE_API_STATUS_CANTOPEN     DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,14)   /*!< Unable to open the database file */
#define DBENGINE_API_STATUS_PROTOCOL     DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,15)   /*!< Database lock protocol error */
#define DBENGINE_API_STATUS_EMPTY        DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,16)  /*!< Database is empty */
#define DBENGINE_API_STATUS_SCHEMA       DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,17)  /*!< The database schema changed */
#define DBENGINE_API_STATUS_TOOBIG       DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,18)   /*!< Too much data for one row of a table */
#define DBENGINE_API_STATUS_CONSTRAINT   DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,19)  /*!< Abort due to constraint violation */
#define DBENGINE_API_STATUS_MISMATCH     DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,20)   /*!< Data type mismatch */
#define DBENGINE_API_STATUS_MISUSE       DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,21)   /*!< Library used incorrectly */
#define DBENGINE_API_STATUS_NOLFS        DBENGINE_API_MAKE_STATUS(SEVERITY_WARNING,22)  /*!< Uses OS features not supported on host */
#define DBENGINE_API_STATUS_AUTH         DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,23)   /*!< Authorization denied */
#define DBENGINE_API_STATUS_FORMAT       DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,24)   /*!< Auxiliary database format error */
#define DBENGINE_API_STATUS_RANGE        DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,25)   /*!< 2nd parameter to DBENGINE_API_Bind out of range */
#define DBENGINE_API_STATUS_NOTADB       DBENGINE_API_MAKE_STATUS(SEVERITY_SEVERE,26)   /*!< File opened that is not a database file */
#define DBENGINE_API_STATUS_ROW          DBENGINE_API_MAKE_STATUS(SEVERITY_NONE,100)    /*!< #DBENGINE_API_Step() has another row ready */
#define DBENGINE_API_STATUS_DONE         DBENGINE_API_MAKE_STATUS(SEVERITY_NONE,101)    /*!< #DBENGINE_API_Step() has finished executing */

/*! @brief DBENGINE_API_DbContext used as database handle */
typedef uint32_t DBENGINE_API_DbContext;

/*! @brief DBENGINE_API_Stmt used as SQL prepared stmt handle */
typedef uint32_t DBENGINE_API_Stmt;

/*! @brief DBENGINE_API_Blob */
typedef uint8_t* DBENGINE_API_Blob;

/** @brief Values are stored in the database in one of the following fundamental
 types.
*/
typedef enum DBENGINE_API_ColTypeTag {
        DBENGINE_API_ColTypeUNDEF = 0,
        DBENGINE_API_ColTypeInteger =  1,
        DBENGINE_API_ColTypeFloat = 2,
        DBENGINE_API_ColTypeText =  3,
        DBENGINE_API_ColTypeBlob = 4,
        DBENGINE_API_ColTypeNull = 5,
        DBENGINE_API_ColTypeLastValue = 6
} DBENGINE_API_ColType ;

/*!
 * @brief          call back function wrapped for sqlite3_callback
 * @param[out]     void* - specifies the input argument given while calling callback function
 * @param[out]     int - represents argc, which is number of columns
 * @param[out]     char** - represents argv[], which is value of each column
 * @param[out]     char** - represents col_name[], which is the column name
 * @return         SYSTEM_STATUS
 */
typedef int (*DBENGINE_API_Callback)(void *pContext,
                        int num_line,
                        char** parameter_array,
                        char** param);

/*!
 * @brief          Function to do Database open
 * @param[in]      db_name - input database file
 * @param[out]     pDbContext - output database handle
 * @return         SYSTEM_STATUS
 */
extern SYSTEM_STATUS DBENGINE_API_Open(
                            const char* db_name,
                            DBENGINE_API_DbContext** pDbContext);

/*!
 * @brief          Function to execute SQL query on database
 * @param[in]      pDbContext - input database handle
 * @param[in]      query_string - input SQL Query
 * @param[in]      callback - callback function to handle results
 * @param[in]      pArg - input argument to callback function
 * @param[out]     pErrMsg - output if any errmsg in string format
 * @return         SYSTEM_STATUS
 */
extern SYSTEM_STATUS DBENGINE_API_Exec(
                            DBENGINE_API_DbContext* pDbContext,
                            const char* query_string,
                            DBENGINE_API_Callback callback,
                            void *pArg,
                            char **pErrMsg);

/*!
 * @brief          Function to prepare an SQL query on database for later execution
 * @param[in]      pDbContext - input database handle
 * @param[in]      in_sql - input SQL Query
 * @param[in]      in_len - length of the SQL string
 * @param[out]     pStmt - output of prepared statement handle
 * @return         SYSTEM_STATUS
 */
extern SYSTEM_STATUS DBENGINE_API_Prepare(
                            DBENGINE_API_DbContext *pDbContext,
                            char *in_sql,
                            int32_t in_len,
                            DBENGINE_API_Stmt **pStmt,
                            const char **pzTail);

extern SYSTEM_STATUS DBENGINE_API_BindInt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            int32_t value);

extern SYSTEM_STATUS DBENGINE_API_BindText(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length);

extern SYSTEM_STATUS DBENGINE_API_BindBlob(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length);

extern SYSTEM_STATUS DBENGINE_API_CountColumns(
                            DBENGINE_API_Stmt* stmt,
                            uint32_t *nCol);

extern SYSTEM_STATUS DBENGINE_API_ColumnType(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_ColType *colType );

extern SYSTEM_STATUS DBENGINE_API_ColumnInt(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int32_t *ivalue);

extern SYSTEM_STATUS DBENGINE_API_ColumnText(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            char **ivalue);

extern SYSTEM_STATUS DBENGINE_API_ColumnBlob(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_Blob *blob);

extern SYSTEM_STATUS DBENGINE_API_ColumnBytes(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int *bytes);

extern SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt);

extern SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt);

extern SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt);

extern SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *pDbContext);

extern SYSTEM_STATUS DBENGINE_API_Errmsg(
                            DBENGINE_API_DbContext* dbContext,
                            char **errmsg);

extern SYSTEM_STATUS DBENGINE_API_Interrupt(DBENGINE_API_DbContext* dbContext);

extern SYSTEM_STATUS DBENGINE_API_GetErrcode(int errcode);

#endif /* __DB_INTERFACE_H_INCLUDED__ */

