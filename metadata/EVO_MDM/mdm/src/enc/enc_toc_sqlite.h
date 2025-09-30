/*****************************************************************************
*  Copyright (c) 2017       : Cisco (CVTIPL)
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MDM
*  Task/Module Name    : ENC
*  File Name           : sql_toc_sqlite.h
*
*  Description         : This file will handle all MDM Internal header definitions for SQL TOC.
*
******************************************************************************/
#ifndef ENC_TOC_SQLITE_H
#define ENC_TOC_SQLITE_H

/*!
 *  \brief  maximum Bind values for ENC_TOC_QUERY_TYPE_INSERT_ROW in enc_toc.db
 */
#define ENC_TOC_INSERT_MAX_BIND_VALUES              (9)

/*!
 *  \brief  maximum Bind values for ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY in enc_toc.db
 */
#define ENC_TOC_SELECT_MAX_BIND_VALUES              (3)

/*!
 *  \brief  maximum Bind values for ENC_TOC_QUERY_TYPE_DELETE_QUERY in enc_toc.db
 */
#define ENC_TOC_DELETE_MAX_BIND_VALUES              (2)

/*!
 *  \brief  maximum Bind values for ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY in enc_toc.db
 */
#define ENC_TOC_SELECT_BY_STATUS_MAX_BIND_VALUES    (2)

/* ENC TOC database path length */
#define  MAX_ENC_TOC_DB_PATH                 (128)

/*
 * Enum to listing the possible SQL query types for clients.
 * This enumeration currently list the need ones.
 */
typedef enum _ENC_TOC_QUERY_TYPES
{
    ENC_TOC_QUERY_TYPE_INSERT_ROW               = 0,
    ENC_TOC_QUERY_TYPE_SELECT_BY_HASH_QUERY     = 1,
    ENC_TOC_QUERY_TYPE_DELETE_QUERY             = 2,
    ENC_TOC_QUERY_TYPE_SELECT_BY_STATUS_QUERY   = 3,
    ENC_TOC_QUERY_TYPE_SELECT_LAST_ROW          = 4,
#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
    ENC_TOC_QUERY_TYPE_DELETE_BY_HASH_QUERY     = 5,
#endif
    ENC_TOC_QUERY_TYPE_LAST
}ENC_TOC_QUERY_TYPES;

/**
 *  Enumeration values identifying the type of value being bound.
 */
typedef enum
{
    ENC_TOC_BIND_TYPE_UNDEF,
    ENC_TOC_BIND_TYPE_INTEGER,
    ENC_TOC_BIND_TYPE_STRING,
    ENC_TOC_BIND_TYPE_UNSIGNED_INTEGER,
    ENC_TOC_BIND_TYPE_LASTVALUE
} ENC_TOC_BIND_TYPE;

/* Enum  used to fill the resule while getting callback from sql */
typedef enum
{
    ENC_RESULT_ELEMENT_UNDEF  = -1,
    ENC_RESULT_ELEMENT_0      =  0,     /* fill the result element at 0 position */
    ENC_RESULT_ELEMENT_1      =  1,     /* fill the result element at 1 position */
    ENC_RESULT_ELEMENT_2      =  2,     /* fill the result element at 2 position */
    ENC_RESULT_ELEMENT_3      =  3,     /* fill the result element at 3 position */
    ENC_RESULT_ELEMENT_4      =  4,     /* fill the result element at 4 position */
    ENC_RESULT_ELEMENT_5      =  5,     /* fill the result element at 5 position */
    ENC_RESULT_ELEMENT_6      =  6,     /* fill the result element at 6 position */
    ENC_RESULT_ELEMENT_7      =  7,     /* fill the result element at 7 position */
    ENC_RESULT_ELEMENT_8      =  8,     /* fill the result element at 8 position */
    ENC_RESULT_ELEMENT_9      =  9,     /* fill the result element at 9 position */
    ENC_RESULT_ELEMENT_10     = 10,     /* fill the result element at 10 position */

    ENC_RESULT_ELEMENT_LAST   = 32U
}ENC_RESULT_ELEMENT_VALUES;


/*!
 *  @brief Structure containing a value for binding to a prepared statement.
 */
typedef struct
{
    ENC_TOC_BIND_TYPE type;
       /*!< Type of value held in @a value */
    union
    {
        uint32_t integer;
           /*!< Integer value for binding */
        const char *string;
           /*!< String value for binding */
    } value;
    uint32_t length;
        /*!< length bind values - used only for string and blob types */
} ENC_TOC_BIND;

/* Function callback with index record row details.
 * Each client should have it own callback to parse the output result.
 */
typedef MDM_ENC_STATUS (*ENC_TOC_PrepStmtCallBack)(
                                                void *pContext,
                                                int32_t num_line,
                                                const char** strVal,
                                                const int32_t *strLen,
                                                const int32_t *intVal,
                                                void *result);

/*****************************************************************************
 *  Function Declarations
 *****************************************************************************/

/* Function to create an view for ENC TOC Database.
 * Each client to create its own view.
 */
MDM_ENC_STATUS ENC_TOC_OpenDB(DBENGINE_API_DbContext **sqlite_db_context, char *db_name);

/* Function to close an view for Database.
 *
 */
MDM_ENC_STATUS ENC_TOC_CloseDB(DBENGINE_API_DbContext* db_handle);

/* Function to create an table for ENC TOC Database.
 * Only the client with Write access only will use this.
 */
MDM_ENC_STATUS ENC_TOC_CreateTable(DBENGINE_API_DbContext * sqlite_db_context);

/* Function to create the preapre statements for ENC TOC Database.
 * Each client to create its own prepare statements.
 */
MDM_ENC_STATUS ENC_TOC_PrepEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                     DBENGINE_API_Stmt *prep_stmt_handle_list[]);

/* Function to finalise the preapre statements for ENC TOC Database.
 * Each client to finalise its own prepare statements.
 */
MDM_ENC_STATUS ENC_TOC_FinaliseEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                         DBENGINE_API_Stmt *prep_stmt_handle_list[],
                                         uint32_t num_of_prep_stmts);

/* Function to bind the values to the preapre statements for ENC TOC Database.
 *
 */
MDM_ENC_STATUS ENC_TOC_BindValues(DBENGINE_API_DbContext* db_handle,
                                  DBENGINE_API_Stmt* stmt,
                                  int num_binds,
                                  ENC_TOC_BIND *binds);

/* Function to Execute the preapre statements for ENC TOC Database.
 * Each client should have it callback to parse the output result.
 */
SYSTEM_STATUS ENC_TOC_ExecPrepStmt(DBENGINE_API_Stmt*       pPrepStmt,
                                   void *                   pArg,
                                   void *                   results,
                                   ENC_TOC_PrepStmtCallBack xCallBack,
                                   uint8_t                  is_multiple_read);

const char* ENC_TOC_DBErrorMsg(DBENGINE_API_DbContext *db_handle);

/* Function to check the integrity of the Database */
SYSTEM_STATUS ENC_TOC_CheckDBIntegrity(DBENGINE_API_DbContext *db_handle);

/* Function to get the schema version of the Database */
SYSTEM_STATUS ENC_TOC_GetUserVersion(DBENGINE_API_DbContext *db_handle,
                                     int32_t                *user_version);

/* Function to update the schema version of the Database */
SYSTEM_STATUS ENC_TOC_UpdateUserVersion(DBENGINE_API_DbContext *db_handle,
                                        int32_t                user_version);

/* Function to delete all the files/folders present inside the path passed */
SYSTEM_STATUS ENC_TOC_RemoveFiles(char *folder_path, bool delete_folder);
#endif /* ENC_TOC_SQLITE_H */

