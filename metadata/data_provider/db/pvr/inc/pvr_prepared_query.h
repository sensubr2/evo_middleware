/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : pvr_prepared_query.h
 *       Author       : shrinivask,
 *       Created      : 06/26/2015 02:38:23 PM
 *       Originated   :
 *       Description  : PVRDB internal module for prepared query execution.
 *
 ******************************************************************************/
#ifndef __INC_PVR_PREPARED_QUERY_H__
#define __INC_PVR_PREPARED_QUERY_H__

#include "dp_db_util.h"

#define BIT_OFFSET_8    (8)
#define BIT_OFFSET_16   (16)
#define BIT_OFFSET_24   (24)

#define INDEX_STMT_PROP_INVALID             (-1)

#define DEFAULT_SQL_BIND_OFFSET             (1)                 /* default sqlite prepared statement bind col index, use for GET and INSERT */

typedef LONG (* PVRDB_RESULT_IDX_MAP_t)(ULONG prop);

typedef SYSTEM_STATUS (* PVRDB_PREPARE_STMT_t)(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);

typedef SYSTEM_STATUS (* PVRDB_BIND_STMT_t)(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter);

typedef enum _PVRDB_SQL_STMT_TYPE
{
    PVRDB_SQL_STMT_TYPE_INSERT,         /* SQL Insert */
    PVRDB_SQL_STMT_TYPE_UPDATE,         /* SQL set */
    PVRDB_SQL_STMT_TYPE_GET             /* SQL select */
} PVRDB_SQL_STMT_TYPE;

typedef struct _pvrdb_sql_prepare
{
    PVRDB_PREPARE_STMT_t        pvrdb_prepare_stmt;
    PVRDB_BIND_STMT_t           pvrdb_bind_stmt;
    PVRDB_RESULT_IDX_MAP_t      pvrdb_result_idx_map;
} PVRDB_PREPARE_HELPERS;

typedef struct _pvrdb_sql_prepared_result
{
    PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx;
    PVRDB_SQL_HANDLE               *pvrdb_sql_handle;
} PVRDB_PREPARE_RESULT_HNDL;

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_Execute
******************************************************************************/
/*!
*  \brief         Execute (bind and step) a prepared statement.
*
*  \param[in]     filter - Bind values for prepared query. If a bind property is
*                          missing in the filter then it will be skipped. As per
*                          default sqlite behaviour, unbound parameters default
*                          to NULL.
*  \param[in_out] result - result column / properties from prepared statement
*                          execution.
*                          note: caller should allocate memory for the string props.
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_Execute(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx,
                                DBP_CONTENT_ELEMENT             *filter,
                                DBP_CONTENT_ELEMENT             *result);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_GetHandle
******************************************************************************/
/*!
*  \brief         Getting handle for prepared statement which will be used further
*                 stepping in and getting the result from Planner(SQL) DB.
*
*                 IMPORTANT: For each PVRDB_Prepared_Stmt_GetHandle, caller should call
*                 PVRDB_Prepared_Stmt_DestroyResultHndl.
*
*  \param[in]     stmt_idx  - Refer. #PVRDB_SQL_PREPARE_STMT_IDX
*
*  \param[out]   **res_hndl - Handle to user for further operations(like Step, GetResults)
*                             on that prepared stmt.
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_GetHandle(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx,
                                void                            **res_hndl);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_Bind
******************************************************************************/
/*!
*  \brief         Binding filter values with prepared statement.
*
*                 IMPORTANT: For each PVRDB_Prepared_Stmt_GetHandle, caller should call
*                 PVRDB_Prepared_Stmt_DestroyResultHndl.
*
*  \param[in]     filter    - Bind values for prepared query. If a bind property is
*                             missing in the filter then it will be skipped. As per
*                             default sqlite behaviour, unbound parameters default
*                             to NULL.
*
*  \param[in]     res_hndl  - Result handle which is returned by calling
*                             'PVRDB_Prepared_Stmt_GetHandle'
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_Bind(
                                DBP_DB_TYPE                     db_type,
                                DBP_CONTENT_ELEMENT             *filter,
                                void                            *res_hndl);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_Step
******************************************************************************/
/*!
*  \brief         Doing step in DB to findout the result/record for the given
*                 result handle.
*
*  \param[in]     res_hndl  - Result handle which is returned by calling
*                             'PVRDB_Prepared_Stmt_GetHandle'
*
*  \return        SYSTEM_STATUS- result/record found - DP_API_STATUS_CONTINUE
*                                no more results - DP_API_STATUS_OK, user
*                                                  shouldn't try to get results.
*                                any failures    - DP_API_STATUS_NOT_OK/
*                                                  DP_API_STATUS_INVALID_PARAMETER
*
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_Step(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_GetResult
******************************************************************************/
/*!
*  \brief         Returning results from step operation.
*                 If 'PVRDB_Prepared_Stmt_Step' returns 'DP_API_STATUS_CONTINUE',
*                 user can call this function to get the results
*
*  \param[in]     res_hndl  - Result handle which is returned by calling
*                             'PVRDB_Prepared_Stmt_GetHandle'
*
*  \param[in_out] result    - result column / properties from prepared statement
*                             execution.
*
*                             note: Caller can use cache readable memory of string props
*                             w/o allocating seperate memory till he releases result handle,
*                             otherwise if caller gives memory data will be copied over
*                             there.
*
*  \return        SYSTEM_STATUS.
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_GetResult(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl,
                                DBP_CONTENT_ELEMENT             *res_data);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_Reset
******************************************************************************/
/*!
*  \brief         Resets prepared stmt which helps to re-bind and step
*                 with new filter values with same result handle.
*
*  \param[in]     res_hndl  - Result handle which is returned by calling
*                             'PVRDB_Prepared_Stmt_GetHandle'
*
*  \return        SYSTEM_STATUS.
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_Reset(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl);

/******************************************************************************
*  Function Name : PVRDB_Prepared_Stmt_DestroyResultHndl
******************************************************************************/
/*!
*  \brief         Resets prepared stmt and destroys existing result handle.
*
*  \param[in]     res_hndl  - Result handle which is returned by calling
*                             'PVRDB_Prepared_Stmt_GetHandle'
*
*  \return        SYSTEM_STATUS.
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_Stmt_DestroyResultHndl(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl);

/******************************************************************************
*  Function Name : PVRDB_Prepared_FinalizeStmt
******************************************************************************/
/*!
*  \brief         Finalizes a prepared stmt which may not be used frequently
*
*  \param[in]     stmt_idx  - Refer. #PVRDB_SQL_PREPARE_STMT_IDX
*
*  \return        SYSTEM_STATUS.
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_FinalizeStmt(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx);

/******************************************************************************
*  Function Name : PVRDB_Prepared_FinalizeAll
******************************************************************************/
/*!
*  \brief         Finalize all prepared statements for give sql db handle.
*
*  \param[in]     pvrdb_sql_handle - pvr db read handle.
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRDB_Prepared_FinalizeAll(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_HANDLE                *pvrdb_sql_handle);

/******************************************************************************
*  Function Name : DBP_SetPPVRUpdateFlags
******************************************************************************/
/*!
*  \brief         Prepared update for PVR db.
*
*  \param[in]     filter    - Filter for prepared query. Presently
*                             only program id can be added as filter.
*
*  \param[in]     update_elements - Bind values for prepared query. If a bind
*                                   property is missing in the filter then it
*                                   will be skipped and old values are retailed.
*                                   (achieved by sqlite IFNULL)
*
*  \param[in]     sql_step_status - sql step status which can be used for vaccum
*                             and other reasons
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRPREPAREDQUERY_UpdateProps(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status);

/******************************************************************************
*  Function Name : PVRPREPAREDQUERY_InsertProps
******************************************************************************/
/*!
*  \brief         Prepared insert for PVR db.
*
*  \param[in]     filter    - Filter for prepared query. Presently
*                             only program id can be added as filter.
*
*  \param[in]     update_elements - Bind values for prepared query. If a bind
*                                   property is missing in the filter then it
*                                   will be skipped and old values are retailed.
*                                   (achieved by sqlite IFNULL)
*
*  \param[in]     sql_step_status - sql step status which can be used for vaccum
*                             and other reasons
*
*  \return        SYSTEM_STATUS.
*
******************************************************************************/
SYSTEM_STATUS PVRPREPAREDQUERY_InsertProps(DBP_DB_TYPE           db_type,
                                ULONG                   primary_key,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status);

SYSTEM_STATUS PVRPREPAREDQUERY_PrepareWriteStmt(DBP_DB_TYPE type,
                                DVR_SYSTEM_MODE mode,
                                PVRDB_INDEX db_index,
                                PVRDB_SQL_STMT_TYPE stmt_type);

SYSTEM_STATUS PVRPREPAREDQUERY_GetSeriesPrepareStmt(
                                            DBP_DB_TYPE db_type,
                                            DVR_SYSTEM_MODE mode,
                                            PVRDB_INDEX db_index,
                                            sqlite3_stmt    **prepare_statement);

#endif

