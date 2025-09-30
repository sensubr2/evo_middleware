/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Data Provider interface for SQLite Module           *
*  File Name           :  dp_sql.h                                            *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for SQLite Module.                       *
*                      :                                                      *
******************************************************************************/
#ifndef _DP_SQL_HEADER_
#define _DP_SQL_HEADER_

/* Enum to list column index for various fields in CONTENT table */
typedef enum CONTENT_COLUMN_INDEX_
{
    CONTENT_COLUMN_INDEX_CONTENT_INSTANCE_ID,
    CONTENT_COLUMN_INDEX_CONTENT_ID,
    CONTENT_COLUMN_INDEX_TITLE,
    CONTENT_COLUMN_INDEX_RESULT_SRC_TYPE,
    CONTENT_COLUMN_INDEX_GROUP_TYPE,
    CONTENT_COLUMN_INDEX_IMAGE_URL,
    CONTENT_COLUMN_INDEX_PARENTAL_RATING,
    CONTENT_COLUMN_INDEX_PRICE,
    CONTENT_COLUMN_INDEX_CURRENCY,
    CONTENT_COLUMN_INDEX_DURATION,
    CONTENT_COLUMN_INDEX_ROW_ID,
    CONTENT_COLUMN_INDEX_NODE_ID,
    CONTENT_COLUMN_INDEX_PARENT_ID,
    CONTENT_SOURCE_INDEX_LAST_VALUE
} CONTENT_COLUMN_INDEX;


/********************* Functions exposed *****************************/

/*****************************************************************************
*
* Function Name :   DPSQL_ExecuteStatement
* Description   :   Function to bind the filter date with prepared statements 
*                   and execute to fetch the db results.
*
* Parameters    :   GLOBAL_SEARCH_FILTER *gs_filter - globalsearch filter data.
*                   DP_STMT_TYPE stmt_type - statement type to fetch statement.
*                   sqlite3_stmt *dbe_count_stmt - prepared statement.
*                   USHORT *result_count - count of record fetched from stmt.
*
* Returns       :   GS_STATUS_OK, if fetching the count of record is successful
*                   GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
GS_STATUS DPSQL_ExecuteStatement(_in_ GLOBAL_SEARCH_FILTER *gs_filter, 
                                 _in_ DP_STMT_TYPE stmt_type,
                                 _in_ sqlite3_stmt *dbe_count_stmt, 
                                 _out_ USHORT *result_count);

/*****************************************************************************
*
* Function Name :   DPSQL_StepResultGSFilterData
* Description   :   Function to execute with prepared statements and iterate 
*                   through the DB record and update the result in GS session.
*
* Parameters    :   GLOBAL_SEARCH_SESSION_INFO *search_session_info - GS session.
*                   sqlite3_stmt *dbe_result_stmt - prepared statement.
*                   ULONG * limit - page size.
*                   BOOLEAN is_multi_req - is multi fetch from DB required.
*
* Returns       :   GS_STATUS_OK, if fetching the count of record is successful
*                   GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
GS_STATUS DPSQL_StepResultGSFilterData(_in_out_ GLOBAL_SEARCH_SESSION_INFO *search_session_info,
                                       _in_ sqlite3_stmt *dbe_result_stmt, 
                                       _in_out_ ULONG * limit, 
                                       _in_ BOOLEAN is_multi_req);

/*****************************************************************************
*
* Function Name :   DPSQL_BindResultGSFilterData
* Description   :   Function to bind the filter date with prepared statements 
*
* Parameters    :   GLOBAL_SEARCH_FILTER *gs_filter - globalsearch filter data.
*                   DP_STMT_TYPE stmt_type - statement type to fetch statement.
*                   sqlite3_stmt *dbe_count_stmt - prepared statement.
*                   DP_RETRIEVAL_BIND_INFO *bind_info - bind info consiste of 
*                   info like page size, skip value and rowid to fetch.
*
* Returns       :   GS_STATUS_OK, if fetching the count of record is successful
*                   GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
GS_STATUS DPSQL_BindResultGSFilterData(_in_ GLOBAL_SEARCH_FILTER *gs_filter, 
                                       _in_ DP_STMT_TYPE stmt_type,
                                       _in_ sqlite3_stmt *dbe_result_stmt, 
                                       _in_ DP_RETRIEVAL_BIND_INFO *bind_info);

#endif
