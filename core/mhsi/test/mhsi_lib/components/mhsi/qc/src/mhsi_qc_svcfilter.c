/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Service filter
*  File Name                   : mhsi_qc_svcfilter.c
*  Author                      : Vijeta Hegde
*  Originated                  : 17/11/2010
*
*  Description                 : This source file contains the implemention
*                                w.r.t service filter.
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <string.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

#include "apimhsi.h"
#include "dbengine_api.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_memman.h"

/*!
 *  @brief  Macro to get the state of the given element.
 */
#define MHSI_QC_GET_STATE_SERVICE_DB(state, element)  \
            (((state) & (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))?true:false)

/*!
 *  @brief  Macro to set the state of the given element.
 */
#define MHSI_QC_SET_STATE_SERVICE_DB(state, element)  \
            ((state) |= (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))

/*!
 *  @brief  Macro to reset the state of the given element.
 */
#define MHSI_QC_RESET_STATE_SERVICE_DB(state, element) \
            ((state) ^= (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))

/*!
 *  @brief  Maximum length for the path to the service DB including filename.
 */
#define MHSI_QC_SVCFLTR_MAX_PATH_LEN    (MHSI_MAX_FILE_PATH_LENGTH)

/*!
 *  @brief  Type of queries that will be performed on ServiceDB.
 */
typedef enum mhsi_qc_svc_table_query_type
{
    MHSI_QC_SVC_TABLE_QUERY_TYPE_UNDEF,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_DESTROY_SVC_TABLE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_CLEAR_SVC_TABLE,
    MHSI_QC_SVC_TABLE_QUERY_TYPE_LASTVALUE
}MHSI_QC_SVC_TABLE_QUERY_TYPE;

/*!
 *  @brief  structure containing members related to service database.
 */
typedef struct mhsi_qc_service_db_mgmt
{
    DBENGINE_API_DbContext *db_handle;
    uint32_t db_stmt_state;
    DBENGINE_API_Stmt *prep_stat_insert_service;
    DBENGINE_API_Stmt *prep_stat_update_service;
    DBENGINE_API_Stmt *prep_stat_delete_service;
}MHSI_QC_SERVICE_DB_MGMT;

/*!
 *  @brief  structure storing SQL queries corresponding to ServiceDB.
 */
static MHSI_QC_QUERY f_svc_table_queries[] = {
    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_UNDEF,
        NULL
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE,
        "CREATE TABLE IF NOT EXISTS ServiceList(s_handle INTEGER PRIMARY KEY, s_flag INTEGER, lcn INTEGER, s_genre INTEGER);"
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE,
        "INSERT OR REPLACE INTO ServiceList(s_handle, s_flag, lcn, s_genre) VALUES (:s_handle, :s_flag, :lcn, :s_genre);"
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE,
        "UPDATE ServiceList SET s_flag=:s_flag, lcn=:lcn, s_genre=:s_genre WHERE s_handle=:s_handle;"
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE,
        "DELETE FROM ServiceList WHERE s_handle=:s_handle;"
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_DESTROY_SVC_TABLE,
        "DROP TABLE ServiceList;"
    },

    {
        (uint32_t)MHSI_QC_SVC_TABLE_QUERY_TYPE_CLEAR_SVC_TABLE,
        "DELETE FROM ServiceList;"
    }
};

/*!
 *  @brief  Intermediate Service Database Name
 */
static const char *f_service_db_name = "in_service.db";
static char f_service_db_path[MHSI_QC_SVCFLTR_MAX_PATH_LEN] = {0};

static MHSI_QC_SERVICE_DB_MGMT g_service_db_mgr_obj;
MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;
extern MHSI_QC_SERVICE_CACHE_ELEM* g_mhsi_qc_slt_cache;
extern bool g_mhsi_initialized;
extern bool g_mhsi_qc_service_cache_populated;

static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBUpdate(
                            uint32_t s_handle,
                            const MHSI_INT_SERVICE_PROPERTIES *service_prop);

static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBDelete(uint32_t s_handle);

static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBClear(void);

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_CreatePrepStats
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to create the prepared
 *                      statements on intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SVCFLTR_CreatePrepStats(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_CreatePrepStats");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /* prepare insert statement */
        if (false == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE))
        {
            db_status = DBENGINE_API_Prepare(g_service_db_mgr_obj.db_handle,
                                             f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE].query_string,
                                             -1,
                                             &g_service_db_mgr_obj.prep_stat_insert_service,
                                             NULL);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_SET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE);
        }

        /* prepare update statement */
        if (false == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE))
        {
            db_status = DBENGINE_API_Prepare(g_service_db_mgr_obj.db_handle,
                                             f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE].query_string,
                                             -1,
                                             &g_service_db_mgr_obj.prep_stat_update_service,
                                             NULL);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_SET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE);
        }

        /* prepare delete statement */
        if (false == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE))
        {
            db_status = DBENGINE_API_Prepare(g_service_db_mgr_obj.db_handle,
                                             f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE].query_string,
                                             -1,
                                             &g_service_db_mgr_obj.prep_stat_delete_service,
                                             NULL);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_SET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE);
        }

        status = MHSI_INT_STATUS_OK;

    }while(flag);

    MHSI_QC_LOG_FN_EXIT (status);

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_FinalisePrepStats
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to finalise the prepared
 *                      statements created on intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SVCFLTR_FinalisePrepStats(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_FinalisePrepStats");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /* prepare insert statement */
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE))
        {
            db_status = DBENGINE_API_Finalize(g_service_db_mgr_obj.prep_stat_insert_service);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE);
        }

        /* prepare update statement */
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE))
        {
            db_status = DBENGINE_API_Finalize(g_service_db_mgr_obj.prep_stat_update_service);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE);
        }

        /* prepare delete statement */
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE))
        {
            db_status = DBENGINE_API_Finalize(g_service_db_mgr_obj.prep_stat_delete_service);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE);
        }

        status = MHSI_INT_STATUS_OK;

    }while(flag);

    MHSI_QC_LOG_FN_EXIT (status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_FetchServiceDBName
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to retrieve the intermediate
 *                      service database name. The DB shall then be used to
 *                      ATTACH with the source database to perform sorting and
 *                      filter on services.
 *
 *  @param[out]         db_name - output parameter that will point to service
 *                                DB name.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_SVCFLTR_FetchServiceDBName(const char **db_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_FetchServiceDBName");
    MHSI_QC_LOG_FN_ENTRY();

    if (g_mhsi_qc_service_cache_populated)
    {
        *db_name = &f_service_db_path[0];
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBCreate
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to create the intermediate
 *                      service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBCreate(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    char svc_db_path[MHSI_QC_SVCFLTR_MAX_PATH_LEN];
    bool is_inter_db_open = false;
    bool is_inter_prep_stats_done = false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBCreate");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        MHSI_CFG_RetrieveIntermediateServDBPathInfo((char *)&svc_db_path[0]);

        /* Create the path with filename */
        (void)snprintf(&f_service_db_path[0],
                       MHSI_QC_SVCFLTR_MAX_PATH_LEN - 1U,
                       "%s%s",
                       svc_db_path,
                       &f_service_db_name[0]);

        db_status = DBENGINE_API_Open(&f_service_db_path[0],
                                      &g_service_db_mgr_obj.db_handle);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("%s open failed",
                               &f_service_db_path[0]));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        is_inter_db_open = true;

        MHSI_QC_LOG_INFO1(("Int Service DB created at \"%s\"",
                        &f_service_db_path[0]));

        /*
         * SET PRAGMA journal_mode to OFF so that journal file shall not be
         * created.
         */
        db_status = DBENGINE_API_Exec(
                        g_service_db_mgr_obj.db_handle,
                        (char*)"PRAGMA journal_mode=OFF;",
                        NULL,
                        NULL,
                        NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA journal_mode failed."
                              " status: %d err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(g_service_db_mgr_obj.db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * SET PRAGMA cache_size to '-1' so that SQLite shall reserve the memory
         * to hold only one page, and any insertion operation to database shall
         * be flushed immediately to file system once a page is complete.
         */
        db_status = DBENGINE_API_Exec(
                        g_service_db_mgr_obj.db_handle,
                        (char*)"PRAGMA cache_size=-1;",
                        NULL,
                        NULL,
                        NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA cache_size failed."
                              " status: %d err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(g_service_db_mgr_obj.db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Exec(g_service_db_mgr_obj.db_handle,
                                      f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE].query_string,
                                      NULL,
                                      NULL,
                                      NULL);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE failed"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        /* set the state to know that table is created successfully */
        MHSI_QC_SET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE);

        /* Try creating prepared statements to operate on intermediate database */
        status = MHSI_QC_SVCFLTR_CreatePrepStats();
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_SVCFLTR_CreatePrepStats Failed"));
            break;
        }
        is_inter_prep_stats_done = true;

    }while(flag);

    if (MHSI_INT_STATUS_OK != status)
    {
        /* some of the prepared statements might have failed */
        if (!is_inter_prep_stats_done)
        {
            (void)MHSI_QC_SVCFLTR_FinalisePrepStats();
        }
        /* close the intermediate service database if any error occurs */
        if (is_inter_db_open)
        {
            db_status = DBENGINE_API_Close(g_service_db_mgr_obj.db_handle);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("%s close failed", &f_service_db_path[0]));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            /* reset the create table state */
            MHSI_QC_RESET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE);
        }
    }

    MHSI_QC_LOG_FN_EXIT (status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBDestroy
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to destroy the intermediate
 *                      service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBDestroy(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBDestroy");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /* finalise all the prepared statements before destroying the
           intermediate service table. */
        status = MHSI_QC_SVCFLTR_FinalisePrepStats();
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_SVCFLTR_FinalisePrepStats Failed"));
            break;
        }

        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                            g_service_db_mgr_obj.db_stmt_state,
                            MHSI_QC_SVC_TABLE_QUERY_TYPE_CREATE_SVC_TABLE))
        {
            db_status = DBENGINE_API_Exec(g_service_db_mgr_obj.db_handle,
                                          f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_DESTROY_SVC_TABLE].query_string,
                                          NULL,
                                          NULL,
                                          NULL);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_SVC_TABLE_QUERY_TYPE_DESTROY_SVC_TABLE failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            status = MHSI_INT_STATUS_OK;
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT (status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBInsert
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to insert contents into the
 *                      intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBInsert(
                            uint32_t s_handle,
                            const MHSI_INT_SERVICE_PROPERTIES *service_prop)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND binds[4];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBInsert");

    do
    {
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_INSERT_SERVICE))
        {
            binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[0].value.integer = s_handle;

            binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[1].value.integer = service_prop->service_flag;

            binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[2].value.integer = service_prop->lcn;

            binds[3].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[3].value.integer = service_prop->service_genre;

            status = MHSI_QC_BindValues(
                                g_service_db_mgr_obj.db_handle,
                                g_service_db_mgr_obj.prep_stat_insert_service,
                                4,
                                &binds[0]);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                 g_service_db_mgr_obj.prep_stat_insert_service,
                                 NULL,
                                 NULL,
                                 NULL);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Inserted service into DB : svc_id %u, ts_id %u, net_id %u",
                                service_prop->service_reference.service_id,
                                service_prop->service_reference.ts_id,
                                service_prop->service_reference.network_id));
            }
        }
    }while(flag);

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBUpdate
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to update contents in the
 *                      intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBUpdate(
                            uint32_t s_handle,
                            const MHSI_INT_SERVICE_PROPERTIES *service_prop)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BIND binds[4];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBUpdate");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_UPDATE_SERVICE))
        {
            binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[0].value.integer = service_prop->service_flag;

            binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[1].value.integer = service_prop->lcn;

            binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[2].value.integer = service_prop->service_genre;

            binds[3].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[3].value.integer = s_handle;

            status = MHSI_QC_BindValues(
                                g_service_db_mgr_obj.db_handle,
                                g_service_db_mgr_obj.prep_stat_update_service,
                                4,
                                &binds[0]);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                 g_service_db_mgr_obj.prep_stat_update_service,
                                 NULL,
                                 NULL,
                                 NULL);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT (status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBDelete
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to delete contents from the
 *                      intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBDelete(uint32_t s_handle)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBDelete");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (true == MHSI_QC_GET_STATE_SERVICE_DB(
                                g_service_db_mgr_obj.db_stmt_state,
                                MHSI_QC_SVC_TABLE_QUERY_TYPE_DELETE_SERVICE))
        {
            db_status = DBENGINE_API_BindInt(g_service_db_mgr_obj.prep_stat_delete_service,
                                             (int)MHSI_QC_BIND_ELEMENT_1,
                                             (int)s_handle);
            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Bind failed. status: %d err_msg:%s",
                                   db_status,
                                   MHSI_QC_DBErrorMsg(g_service_db_mgr_obj.db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_QC_DB_ExecPrepStmt(
                                 g_service_db_mgr_obj.prep_stat_delete_service,
                                 NULL,
                                 NULL,
                                 NULL);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT (status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SVCFLTR_ServiceDBClear
 ******************************************************************************/
 /*!
 *  @brief              This function shall be used to clear contents from the
 *                      intermediate service database.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SVCFLTR_ServiceDBClear(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SVCFLTR_ServiceDBClear");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (g_service_db_mgr_obj.db_handle)
        {
            db_status = DBENGINE_API_Exec(g_service_db_mgr_obj.db_handle,
                                          f_svc_table_queries[MHSI_QC_SVC_TABLE_QUERY_TYPE_CLEAR_SVC_TABLE].query_string,
                                          NULL,
                                          NULL,
                                          NULL);
            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("DBENGINE_API_Exec failed. status: %d err_msg:%s",
                                   db_status,
                                   MHSI_QC_DBErrorMsg(g_service_db_mgr_obj.db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
        status = MHSI_INT_STATUS_OK;

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_API_ServiceLineUpTransaction
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to perform begin & end
 *                      transaction before adding services into service
 *                      list.
 *
 *  @param[in]          action - specifies a particular action like BEGIN, END.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface to start the service line up.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION action)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceLineUpTransaction");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!g_mhsi_initialized)
        {
            status = MHSI_API_STATUS_UNINTIALIZED;
            MHSI_QC_LOG_FATAL(("MHSI is not Initialized"));
            break;
        }
        switch(action)
        {
            case MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN:
                /* Do Nothing */
                g_mhsi_svcfilter_prop.svcfilter_trans_begin = true;
                MHSI_QC_LOG_INFO1(("Service FIlter Transaction has Begun"));
            break;

            case MHSI_API_SERVICE_LINE_UP_ACTION_END:

                /* Check if the service.db is already acquired */
                if (g_mhsi_qc_service_cache_populated &&
                    g_mhsi_svcfilter_prop.svcfilter_trans_begin)
                {
                    /*
                     * Initially two buffer was there.one was used to keep the BAT services and
                     * another one was keeping service.db services. Due to two buffer,some time
                     * SI not seen for some of the services even though the information is present
                     * in the database. Now, we removed one buffer.
                     * Dynamically services will be added to BAT. In this, we have to call
                     * populate cache to make the newly added service is_valid flag as true.
                     */
                    MHSI_QC_PopulateServiceCache( );
                }

                g_mhsi_svcfilter_prop.svcfilter_trans_begin = false;

            break;

            default:
                /* Invalid Action*/
                MHSI_QC_LOG_ERROR(("Invalid Transaction Action"));
                status = MHSI_API_STATUS_NOT_OK;
            break;
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_API_AddToServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to set the list of
 *                      services and each service includes a number of service-
 *                      related properties that are used for filtering/sorting
 *                      of search results.
 *                      The API has the ability to intake one or more service/s,
 *                      Transaction is necessary for every add operation.
 *                      If search/group operation is performed before doing
 *                      addition to service lineup, search/group operation shall
 *                      return with a status of #MHSI_API_STATUS_UNINTIALIZED.
 *                      If search/group operation is performed when partial
 *                      addition is made, i.e., without using BEGIN & END, the
 *                      results will be composed from partial service list.
 *
 *  @note               This service filter shall not be applied on query API's
 *                      where ServiceReference is directly used as parameter.
 *
 *  @param[in]          service_properties - various properties of a service.
 *
 *  @param[in]          num_of_services - 'n' number of services that will
 *                      be added. The API can be called in a loop with fixed
 *                      'n' services and finalize with END transaction to notify
 *                      that addition is complete.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *                      MHSI_API_ServiceLineUpTransaction BEGIN shall be called
 *                      before performing ADD operation.
 *
 *  @post               MH SI interface start the MHSI activity.
 *                      MHSI_API_ServiceLineUpTransaction END shall be called
 *                      once all/group of services has been added to list.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_AddToServiceLineUp(
                        uint16_t                            num_of_services,
                        const MHSI_API_SERVICE_PROPERTIES  *service_properties)
{

    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    uint32_t serv_index = 0U;
    uint32_t svc_index = 0U;
    uint32_t max_num_services = 0U;
    MHSI_CFG_ALL_INFO* information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_AddToServiceLineUp");

    MHSI_CFG_RetrieveAllInfo(&information);

    max_num_services = information->max_services;

    /* Copy the service list provided by middleware*/

    for(serv_index = 0U; serv_index < num_of_services; serv_index++ )
    {
        while(svc_index < max_num_services)
        {
            if (g_mhsi_qc_slt_cache[svc_index].slot == MHSI_QC_SVC_SLOT_NOT_IN_USE)
            {
                g_mhsi_qc_slt_cache[svc_index].service_prop.lcn = service_properties[serv_index].lcn;
                g_mhsi_qc_slt_cache[svc_index].service_prop.service_genre = service_properties[serv_index].service_genre;

                g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.network_id = service_properties[serv_index].service_reference.network_id;
                g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id = service_properties[serv_index].service_reference.service_id;
                g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.ts_id = service_properties[serv_index].service_reference.ts_id;

                if((service_properties[serv_index].props.num_params > 0U) &&
                    (service_properties[serv_index].props.params != NULL) &&
                    (service_properties[serv_index].props.params->type == MHSI_API_SERVICE_PARAM_TYPE_FLAGS))
                {
                    g_mhsi_qc_slt_cache[svc_index].service_prop.mask = service_properties[serv_index].props.params->service_param.service_flags.mask;
                    g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag = service_properties[serv_index].props.params->service_param.service_flags.value;
                }
                else
                {
                    g_mhsi_qc_slt_cache[svc_index].service_prop.mask = MHSI_QC_DEFAULT_MASK;
                    g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag = 0U;
                }

                g_mhsi_qc_slt_cache[svc_index].slot = MHSI_QC_SVC_SLOT_IN_USE;

                MHSI_QC_LOG_INFO1(("New Serv Added %u Index %u\n",
                    g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id,
                    svc_index));
                status = MHSI_API_STATUS_OK;
                if(svc_index > g_mhsi_svcfilter_prop.svcfilter_last_valid_index)
                {
                    g_mhsi_svcfilter_prop.svcfilter_last_valid_index = svc_index;
                }

                break;
            }
            svc_index++;
        }
    }

    if(svc_index == max_num_services)
    {
        MHSI_QC_LOG_ERROR(("No more services can be added"));
        status = MHSI_API_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_API_DeleteFromServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to delete 'n' services
 *                      that are in the service list.
 *                      MHSI_API_ServiceLineUpTransaction is not mandatory for
 *                      performing deletion of service/s.
 *
 *  @param[in]          service_reference - list of service references.
 *
 *  @param[in]          num_of_services - 'n' number of services in the list.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                      possible values are
 *                        MHSI_API_STATUS_OK - Request executed successfully.
 *                        MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                        MHSI_API_STATUS_INFO_NOT_FOUND - given service info
 *                          not found in the service list.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_DeleteFromServiceLineUp(
                        uint16_t                         num_of_services,
                        const MHSI_API_SERVICE_REF      *service_references)
{


    uint32_t serv_index = 0U;
    uint32_t svc_index = 0U;
    bool flag = false;
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_DeleteFromServiceLineUp");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!g_mhsi_initialized)
        {
            status = MHSI_API_STATUS_UNINTIALIZED;
            MHSI_QC_LOG_FATAL(("MHSI is not Initialized"));
            break;
        }
        for ( serv_index = 0U; serv_index < num_of_services; serv_index ++)
        {
            for(svc_index = 0U; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
            {
                if ((g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id ==
                ((service_references + serv_index)->service_id)) &&
                    (g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.network_id ==
                ((service_references + serv_index)->network_id)) &&
                    (g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.ts_id ==
                ((service_references + serv_index)->ts_id )) &&
                    (g_mhsi_qc_slt_cache[svc_index].slot == MHSI_QC_SVC_SLOT_IN_USE))
                {
                    if(!(g_mhsi_svcfilter_prop.svcfilter_trans_begin))/* If m/w has not begun the transaction for delete */
                    {
                                MHSI_QC_LOG_INFO1(("Service removed from SLT %u ",
                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id));

                        g_mhsi_qc_slt_cache[svc_index].is_valid = false;

                                /*
                                 * Intermediate service database is required only if Relative Search is
                                 * enabled. Please refer config file to configure appropriately.
                                 */
                                if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
                                {
                                    (void)MHSI_QC_SVCFLTR_ServiceDBDelete(
                                g_mhsi_qc_slt_cache[svc_index].s_handle);
                            }
                            }
                    g_mhsi_qc_slt_cache[svc_index].slot = MHSI_QC_SVC_SLOT_NOT_IN_USE;
                    break;
                }
            }
            if(svc_index > g_mhsi_svcfilter_prop.svcfilter_last_valid_index )
            {
                status = MHSI_API_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Service Not found in SLT"));
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_API_UpdateServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to update the property
 *                      of already added service/s.
 *                      MHSI_API_ServiceLineUpTransaction is not to be done for
 *                      performing updation of service/s.
 *                      if only one service needs updation it really doesn't
 *                      make sense to have transaction, and this action will be
 *                      instant. If group of services needs updation, MHSI will
 *                      wait until END transaction is made to apply changes,
 *                      until this time if any query is performed the results
 *                      shall be given from the previous service list. Ideally
 *                      from the design perspective MHSI shall have two
 *                      service_list_cache to act upon.
 *
 *  @param[in]          service_properties - various properties of a service.
 *
 *  @param[in]          num_of_services - 'n' number of services in the list.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                      possible values are
 *                        MHSI_API_STATUS_OK - Request executed successfully.
 *                        MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                        MHSI_API_STATUS_INFO_NOT_FOUND - given service info
 *                          not found in the service list.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UpdateServiceLineUp(
                        uint16_t                            num_of_services,
                        const MHSI_API_SERVICE_PROPERTIES  *service_properties)
{
    uint32_t serv_index = 0U;
    uint32_t svc_index= 0U;
    bool flag = false;
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    uint32_t old_svc_flags = 0U;
    uint32_t new_svc_flags = 0U;
    uint32_t service_flags_mask = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_UpdateServiceLineUp");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!g_mhsi_initialized)
        {
            status = MHSI_API_STATUS_UNINTIALIZED;
            MHSI_QC_LOG_FATAL(("MHSI is not Initialized"));
            break;
        }
        for ( serv_index = 0U; serv_index < num_of_services; serv_index ++)
        {
            if(!g_mhsi_svcfilter_prop.svcfilter_trans_begin)/* If m/w has not begun the transaction for delete */
            {
                for ( svc_index = 0U; svc_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; svc_index++)
                {
                    if ( (g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id ==
                    ((service_properties + serv_index)->service_reference.service_id)) &&
                    (g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.network_id ==
                    ((service_properties + serv_index)->service_reference.network_id)) &&
                    (g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.ts_id ==
                    ((service_properties + serv_index)->service_reference.ts_id )))
                    {
                        /* Store old flags */
                        old_svc_flags = g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag;

                        g_mhsi_qc_slt_cache[svc_index].service_prop.lcn = service_properties[serv_index].lcn;
                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_genre = service_properties[serv_index].service_genre;

                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.network_id = service_properties[serv_index].service_reference.network_id;
                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.service_id = service_properties[serv_index].service_reference.service_id;
                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_reference.ts_id = service_properties[serv_index].service_reference.ts_id;

                        if((service_properties[serv_index].props.num_params > 0U) &&
                            (service_properties[serv_index].props.params != NULL) &&
                            (service_properties[serv_index].props.params->type == MHSI_API_SERVICE_PARAM_TYPE_FLAGS))
                        {
                            g_mhsi_qc_slt_cache[svc_index].service_prop.mask = service_properties[serv_index].props.params->service_param.service_flags.mask;
                            g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag = service_properties[serv_index].props.params->service_param.service_flags.value;
                        }
                        else
                        {
                            g_mhsi_qc_slt_cache[svc_index].service_prop.mask = 0U;
                            g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag = 0U;
                        }

                        /* Get new flags */
                        new_svc_flags = g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag;

                        /* Get the mask */
                        service_flags_mask = g_mhsi_qc_slt_cache[svc_index].service_prop.mask;

                        /* Map old and new flags */
                        new_svc_flags = MHSI_QC_MapSvcFlagsSchemaToAPI(0U,
                                                                       new_svc_flags,
                                                                       old_svc_flags,
                                                                       service_flags_mask);

                        g_mhsi_qc_slt_cache[svc_index].service_prop.service_flag = new_svc_flags;

                        /*
                         * Intermediate service database is required only if Relative Search is
                         * enabled. Please refer config file to configure appropriately.
                         */
                        if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
                        {
                            (void)MHSI_QC_SVCFLTR_ServiceDBUpdate(
                                            g_mhsi_qc_slt_cache[svc_index].s_handle,
                                            &g_mhsi_qc_slt_cache[svc_index].service_prop);
                        }

                        old_svc_flags = 0U;
                        break;
                    }
            }
            if ( svc_index > g_mhsi_svcfilter_prop.svcfilter_last_valid_index)
            {
                 MHSI_QC_LOG_ERROR(("Service Not found in SVC list"));
                 status = MHSI_API_STATUS_NOT_OK;
            }
        }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_API_ClearServiceLineUp
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to clear 'all' services
 *                      that are added in the service list.
 *                      The API is to indicate that cleanup the entire
 *                      service_list_cache. So MHSI_API_ServiceLineUpTransaction
 *                      not required
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ClearServiceLineUp(void)
{
    uint32_t svc_index = 0U;
    MHSI_CFG_ALL_INFO* information;
    uint32_t max_num_services = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ClearServiceLineUp");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    max_num_services = information->max_services;

    while(svc_index < max_num_services)
    {
        g_mhsi_qc_slt_cache[svc_index].slot = MHSI_QC_SVC_SLOT_NOT_IN_USE;
        g_mhsi_qc_slt_cache[svc_index].is_valid = false;
        svc_index++;
    }
    g_mhsi_svcfilter_prop.svcfilter_trans_begin = false;
    g_mhsi_svcfilter_prop.svcfilter_trans_complete = false;
    g_mhsi_svcfilter_prop.svcfilter_last_valid_index = 0U;

    /*
     * Intermediate service database is required only if Relative Search is
     * enabled. Please refer config file to configure appropriately.
     */
    if ((true == MHSI_CFG_RetrieveIntermediateServDBInfo()) &&
        (true == g_mhsi_qc_service_cache_populated))
    {
        (void)MHSI_QC_SVCFLTR_ServiceDBClear();
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_API_STATUS_OK);
    return (MHSI_API_STATUS_OK);
}

MHSI_INT_STATUS MHSI_QC_InitServiceLineUp(void)
{
    uint32_t svc_index = 0U;
    MHSI_CFG_ALL_INFO* information;
    uint32_t max_num_services = 0U;
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitServiceLineUp");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    g_mhsi_qc_slt_cache = NULL;

    max_num_services = information->max_services;

    g_mhsi_qc_slt_cache = (MHSI_QC_SERVICE_CACHE_ELEM*)MHSI_QC_MALLOC(max_num_services * sizeof(MHSI_QC_SERVICE_CACHE_ELEM));

    if(!g_mhsi_qc_slt_cache)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed for service cache."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        memset(g_mhsi_qc_slt_cache, 0U, (max_num_services * sizeof(MHSI_QC_SERVICE_CACHE_ELEM)));

        while(svc_index < max_num_services)
        {
            g_mhsi_qc_slt_cache[svc_index].slot = MHSI_QC_SVC_SLOT_NOT_IN_USE;
            g_mhsi_qc_slt_cache[svc_index].is_valid = false;
            svc_index++;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

MHSI_INT_STATUS MHSI_QC_RemoveServiceLineUp(void)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RemoveServiceLineUp");
    MHSI_QC_LOG_FN_ENTRY();

    (void)MHSI_API_ClearServiceLineUp();

    if(NULL != g_mhsi_qc_slt_cache)
    {
        MHSI_MemFree(g_mhsi_qc_slt_cache);
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_API_STATUS_OK);
    return (MHSI_API_STATUS_OK);
}

