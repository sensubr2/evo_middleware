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
/** \defgroup DBENGINE

*/
/** \addtogroup DBENGINE
* \{
*/

/** \defgroup DBENGINE_API DBENGINE_API

*/

/** \addtogroup DBENGINE_API
* \{
*/

#ifndef __DB_INTERFACE_H_INCLUDED__
#define __DB_INTERFACE_H_INCLUDED__

/*!
 * \file dbengine_api.h
 *
 * @brief   Interface API's for doing DB operations.
 *
 *  Consists of various structures and function prototypes
 */

#define FS_NAME_LENGTH_MAX      16          /* This includes the FS_IDENTIFIER also */
#define FS_BFS_NAME             "bfs://"
#define FS_IDENTIFIER           "://"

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

/** @brief
** These are the allowed values for the encoding argument to
** DBENGINE_API_Create_Function and DBENGINE_API_Create_Collation.
*/
typedef enum  DBENGINE_API_ENCODING {

	DBENGINE_API_ENCODING_UNDEF = 0,
	DBENGINE_API_ENCODING_UTF8 ,			/* UTF-8 encoding. */
	DBENGINE_API_ENCODING_UTF16LE ,			/* UTF-16 little-endian */
	DBENGINE_API_ENCODING_UTF16BE  ,		/* UTF-16 big-endian */
	DBENGINE_API_ENCODING_UTF16 ,			/* Use native byte order */
	DBENGINE_API_ENCODING_ANY     ,			/* DBENGINE_API_Create_Function only; encoding does not matter */
	DBENGINE_API_ENCODING_LAST
} DBENGINE_API_ENCODING ;

typedef struct DBENGINE_API_ValueTag DBENGINE_API_Value;

/*! @brief  Callback function used by DBENGINE_API_Create_Function
*@param[in] pContext	The dataBase handle
*@param[in] narg The number of arguments passed to the function
*@param[in] pValue The array of value argument
*
*/
typedef void (*DBENGINE_API_Function ) (DBENGINE_API_DbContext* pContext,int narg ,DBENGINE_API_Value ** pValue) ;

/*! @brief  Aggregate function used by DBENGINE_API_Create_Function
*@param[in] pContext  The database handle.
*/
typedef void (*DBENGINE_API_Final) (DBENGINE_API_DbContext* pContext) ;

SYSTEM_STATUS DBENGINE_API_GetLineChanges(DBENGINE_API_Stmt* stmt, uint32_t *line_changes);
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
SYSTEM_STATUS DBENGINE_API_Open(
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
SYSTEM_STATUS DBENGINE_API_Exec(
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
SYSTEM_STATUS DBENGINE_API_Prepare(
                            DBENGINE_API_DbContext *pDbContext,
                            char *in_sql,
                            int32_t in_len,
                            DBENGINE_API_Stmt **pStmt,
                            const char **pzTail);

/*!
 * @brief Bind integer to i-th parameter of a  prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] paramIndex Position of parameter place holder in prepared statement
 * @param[in] ivalue Integer (32bit) value to bind
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_BindInt(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            int32_t value);

/*!
 * @brief Bind 64-bit integer to i-th parameter of a prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] paramIndex Position of parameter place holder in prepared statement
 * @param[in] ivalue Integer (64bit) value to bind
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_BindInt64(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            int64_t value);

/*!
 * @brief Bind string to i-th parameter of a prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] paramIndex Position of parameter place holder in prepared statement
 * @param[in] string Pointer to text string to bind
 * @param[in] stringLen Length of text string to bind
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_BindText(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length);
/*!
 * @brief Bind Null to i-th parameter of a prepared statement
 * @param[in] stmt  Prepared statement.
 * @param[in] paramIndex Position of parameter place holder in prepared statement.
 * @return returns DBENGINE_API_STATUS_OK
 */
 SYSTEM_STATUS DBENGINE_API_BindNull(
                            DBENGINE_API_Stmt* stmt,
                            int32_t paramIndex);
/*!
 * @brief Bind BLOB to i-th parameter of a prepared statement.
 * @param[in] stmt  Prepared statement
 * @param[in] paramIndex Position of parameter place holder in prepared statement
 * @param[in] binary	Pointer to binary data for binding to blob datatype
 * @param[in] binaryLen Length of binary data in bytes
 * @retval #DBENGINE_API_STATUS_OK
 */
 SYSTEM_STATUS DBENGINE_API_BindBlob(
                            DBENGINE_API_Stmt *pPrepStmt,
                            int32_t element,
                            char *instr,
                            int32_t length);
/*!@brief Retrieve number of column of the prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[out] nCol Number of column
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_CountColumns(
                            DBENGINE_API_Stmt* stmt,
                            uint32_t *nCol);
/*!
 * @brief Retrieve SQL_DB_ColumnType of i-th column retrieved by the prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] iCol Position of column
 * @param[out] colType Column type #DBENGINE_API_ColumnType retrieved
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_ColumnType(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_ColType *colType );
/*!
 * @brief Retrieve integer value from i-th column retrieved by the  prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] iCol Position of column in returned values
 * @param[out] ivalue Double value retrieved
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_ColumnInt(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int32_t *ivalue);
/*!
 * @brief Retrieve null-terminated string from i-th column retrieved by the prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] iCol Position of column in returned values
 * @param[out] text String value retrieved
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_ColumnText(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            char **ivalue);
/*!
 * @brief Retrieve BLOB from i-th column retrieved by the prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] iCol Position of column in returned values
 * @param[out] blob 	Pointer to binary data retrieved
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_ColumnBlob(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            DBENGINE_API_Blob *blob);
/*!
 * @brief Retrieve length in bytes of i-th column retrieved by the prepared statement.
 *
 * @param[in] stmt  Prepared statement
 * @param[in] iCol Position of column in returned values
 * @param[out] bytes 	Pointer to size in bytes
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_ColumnBytes(
                            DBENGINE_API_Stmt* stmt,
                            int iCol,
                            int *bytes);
/*!
 * @brief Function actually executing the SQL query.
 * @param[in] stmt The prepared stmt
 * @return returns #DBENGINE_API_STATUS_DONE when query completed
 */
SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt);

/*!
 * @brief DBENGINE_API_Reset() function is called to reset a compiled SQL
 *      statement obtained by a previous call to #DBENGINE_API_Prepare()
 *      back to its initial state, ready to be re-executed.
 *      Any SQL statement variables that had values bound to them using
 *      the DBENGINE_API_Bind* API retain their values.
 *
 * @param[in] pStmt  Prepared statement
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt);

/*!
 * @brief DBENGINE_API_Finalize() function is called to delete a compiled
 *      SQL statement.
 * @param[in] pStmt  Prepared statement
 * @retval #DBENGINE_API_STATUS_OK
 *
 */
SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt);

/*!
 * @brief A function to close the database.
 * @param[in] dbContext  Database context to be relinquished.
 * @retval #DBENGINE_API_STATUS_OK
 */
 SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *pDbContext);

/*!
 * @brief Return the error message for the most recent DBENGINE_API_* API call associated
 *     with the database context handle.
 * @param[in] dbContext  Database context.
 * @param[out] errmsg Last error message generated in dbContext.
 * @retval #DBENGINE_API_STATUS_OK
 *
 */
SYSTEM_STATUS DBENGINE_API_Errmsg(
                            DBENGINE_API_DbContext* dbContext,
                            char **errmsg);

/*!
 * @brief This function causes any pending database operations to abort and returns
 * at its earliest opportunity.
 * @param[in] dbContext  Database context.
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_Interrupt(DBENGINE_API_DbContext* dbContext);

/*!
 * @brief Return the DBENGINE error code for the most recent DBENGINE_API_* API call associated
 *      with the database context handle.
 * @param[in] errcode  The error code
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_GetErrcode(int errcode);

/*!
 * @brief - A function to free the errmsg allocated by DBENGINE.
 *
 * @param[in] errmsg  Error message to free.
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_Free(char *errmsg);

/*!
 * @brief          DBENGINE_API_Create_Function() allows the registration of dataBase user function.
 * @param[in]      pContext The database handle
 * @param[in]      zFunctionName The function name in SQL
 * @param[in]      nArg The number of arguments of the function . -1 = unlimited
 * @param[in]      enc the SQLITE_UTF* values indicating the encoding that the function is most likely to handle values in
 * @param[in]      pUserData  application data, passed to callback
 * @param[in]      func pointers to user implemented C functions
 * @param[in]      step pointers to user implemented C functions
 * @param[in]      final pointers to user implemented C functions
 * @return           DBENGINE_API_STATUS_OK if completed successfully or DBENGINE_API_STATUS_ERROR if an error occurred
 */
SYSTEM_STATUS DBENGINE_API_Create_Function( DBENGINE_API_DbContext* pContext,
                                            const char *zFunctionName,
                                            int nArg,
                                            DBENGINE_API_ENCODING enc,
                                            void *pUserdata,
                                            DBENGINE_API_Function func,
                                            DBENGINE_API_Function step,
                                            DBENGINE_API_Final final);
/*!
 * @brief - DBENGINE_API_GetTextValue() returns the values of text properties in a user-defined function.
 * @param[in] value The argument value
 * @param[in] text The text value
 * @retval DBENGINE_API_STATUS_OK if completed successfully or DBENGINE_API_STATUS_ERROR if an error occurred
 */
SYSTEM_STATUS DBENGINE_API_GetTextValue(DBENGINE_API_Value  * value, char ** text);

/*!
 * @brief - DBENGINE_API_SetIntResult() User-defined functions invoke these routines in order to set their return value.
 * @param[in] context The database handle
 * @param[in] result The return value of the function
 * @retval DBENGINE_API_STATUS_OK if completed successfully or DBENGINE_API_STATUS_ERROR if an error occurred
 */
SYSTEM_STATUS DBENGINE_API_SetIntResult( DBENGINE_API_DbContext * context, uint32_t result);

/*!
 * @brief - DBENGINE_API_Init() - This is a stub function in Evolution
 * @retval #DBENGINE_API_STATUS_OK always.
 */

SYSTEM_STATUS DBENGINE_API_Init(void);

/*!
 * @brief - DBENGINE_API_Terminate() - This is a stub function in Evolution
 * @retval #DBENGINE_API_STATUS_OK always
 */

SYSTEM_STATUS DBENGINE_API_Terminate(void);

/** @brief DBENGINE_API_GetIntValue() returns the value of integer properties in a user-defined function.
User functions use this routine to access the integer parameters.
These routines take a single sqlite3_value* pointer.

@param[in] pValue           The argument value
@param[out] pInt            The int result
@retval #DBENGINE_API_STATUS_OK if completed successfully
@retval #DBENGINE_API_STATUS_ERROR if an error occurred
*/

SYSTEM_STATUS DBENGINE_API_GetIntValue(DBENGINE_API_Value  * value, int32_t *pInt);

/*!
 * @brief          Function to copy from one database to another database
 * @param[in]      db_copy_from - input database handle
 * @param[in]      db_copy_to   - output database handle
 * @return         SYSTEM_STATUS
 */
SYSTEM_STATUS DBENGINE_API_CopyDatabase(DBENGINE_API_DbContext *db_copy_from,
                                        DBENGINE_API_DbContext *db_copy_to);

/*!
 * @brief Return the number of rows modified, inserted or deleted by the most recently completed INSERT,
 *      UPDATE or DELETE statement with the database context handle.
 * @param[in] num_rows  number of rows modified.
 * @retval #DBENGINE_API_STATUS_OK
 */
SYSTEM_STATUS DBENGINE_API_GetChanges(DBENGINE_API_DbContext *dbContext, int *num_rows);

/**
* \}
*/
/**
* \}
*/


#endif /* __DB_INTERFACE_H_INCLUDED__ */

