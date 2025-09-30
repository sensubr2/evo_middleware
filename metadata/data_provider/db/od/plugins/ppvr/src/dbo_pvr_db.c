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
*  Project Name         :
*  Task/Module Name     :   PVR OD Plugin
*  File Name            :   dbo_pvr_db.c
*  Author               :   Mahind PG
*  Originated           :   10-Dec-13
*
*  Description          :   This file handles all sqlite related queries.
*
******************************************************************************/
/* Std includes */
#include "type.h"
#include "stdint.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "sqlite3.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemlocator.h"
#include "diag_log.h"

/* API includes */
#include "pcdbif.h"
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"

#include "system_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_pvr_db.h"
#include "pvr_log.h"


/*============================================================================*/
/*=================     Global Variables     =================================*/
/*============================================================================*/



/*============================================================================*/
/*=================   Function Definitions   =================================*/
/*============================================================================*/


/******************************************************************************
 *  Function Name : DBO_PVR_DB_OpenDB
 *****************************************************************************/
 /*!
 * @Brief
 *
 * @Params:        None.
 *
 * @return:
 *          DP_API_STATUS_OK
 *          DP_API_STATUS_NOT_OK
 *
 *****************************************************************************/
SYSTEM_STATUS DBO_PVR_DB_OpenDB(
            DP_DBContext ** db_context,
            UBYTE *         db_name)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    const char *    err_msg = NULL;

    PVR_DECLARE_FUNCTION("DBO_PVR_DB_OpenDB");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO2(("Open File %s", db_name));

    if(SQLITE_OK != DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_name,
                                    (sqlite3**)db_context,
                                    SQLITE_OPEN_READONLY,
                                    DBO_PVR_DB_FS_IDENTIFIER))
    {
        err_msg = sqlite3_errmsg((sqlite3*)db_context);
        PVR_LOG_FATAL(("Failed to Open File db_name %s: %s", db_name, err_msg));
    }
    else
    {
        PVR_LOG_INFO1(("File Opened Successfully %s", db_name));
        ret_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : DBO_PVR_DB_ExecPrepStmt
 *****************************************************************************/
 /*!
 * @Brief
 *
 * @Params:        None.
 *
 * @return:
 *          DP_API_STATUS_OK
 *          DP_API_STATUS_NOT_OK
 *
 *****************************************************************************/
SYSTEM_STATUS DBO_PVR_DB_ExecPrepStmt(
                void *                  arg,
                DBO_PVR_DB_StepCallback calback,
                DP_PrepStmt *           stmt,
                int *                   results)
{
    int             col_cnt = 0;
    int             sql_status = SQLITE_BUSY;
    int             indx = 0;
    int             column_type;
    int             int_val[DBO_PVR_DB_MAX_COLUMNS];
    unsigned char * text_val[DBO_PVR_DB_MAX_COLUMNS];
    SYSTEM_STATUS   ret_status = DP_API_STATUS_OK;
    bool            flag = true;

    PVR_DECLARE_FUNCTION("DBO_PVR_DB_ExecPrepStmt");
    PVR_LOG_FN_ENTRY();

    col_cnt = sqlite3_column_count((sqlite3_stmt *)stmt);

    do
    {
        sql_status = sqlite3_step((sqlite3_stmt *)stmt);
        switch(sql_status)
        {
            case SQLITE_ROW:
            {
                PVR_LOG_INFO1(("Got ROW"));
                for(indx = 0; indx < col_cnt; indx++)
                {
                    column_type = sqlite3_column_type((sqlite3_stmt *)stmt, indx);
                    switch(column_type)
                    {
                        case SQLITE_INTEGER:
                        {
                            int_val[indx] = sqlite3_column_int((sqlite3_stmt *)stmt, indx);
                        }
                        break;

                        case SQLITE_TEXT:
                        {
                            text_val[indx] = (unsigned char *)sqlite3_column_text((sqlite3_stmt *)stmt, indx);
                            int_val[indx] = sqlite3_column_bytes((sqlite3_stmt *)stmt, indx);
                        }
                        break;

                        default:
                        break;
                    }

                }
                ret_status = calback(arg, col_cnt, int_val, (char **)text_val, results);
                if(DP_API_STATUS_OK != ret_status)
                {
                    flag = false;
                }

            }
            break;

            case SQLITE_DONE:
            {
                PVR_LOG_INFO1(("Got DONE"));
                flag = false;
                sql_status = DP_SQLITE3_RESET((sqlite3_stmt *)stmt);
            }
            break;

            default:
            {
                PVR_LOG_INFO1(("Got Default %u", sql_status));
                flag = false;
                sql_status = DP_SQLITE3_RESET((sqlite3_stmt *)stmt);
            }
            break;
        }
    }while(flag);

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : DBO_PVR_DB_BindValues
 *****************************************************************************/
 /*!
 * @Brief
 *
 * @Params:        None.
 *
 * @return:
 *          DP_API_STATUS_OK
 *          DP_API_STATUS_NOT_OK
 *
 *****************************************************************************/
SYSTEM_STATUS DBO_PVR_DB_BindValues(
                DP_DBContext*       db_handle,
                DP_PrepStmt*        stmt,
                int                 num_binds,
                DBO_PVR_DB_BIND *   binds)
{
    int                 db_status = SQLITE_BUSY;
    SYSTEM_STATUS       ret_status = DP_API_STATUS_OK;
    DBO_PVR_DB_BIND *   curr_bind;
    int                 bind_index;

    PVR_DECLARE_FUNCTION("DBO_PVR_DB_BindValues");
    PVR_LOG_FN_ENTRY();

    db_handle = db_handle;

    for (bind_index = 1; bind_index <= num_binds; bind_index++)
    {
        curr_bind = &binds[bind_index - 1];

        switch (curr_bind->type)
        {
            case DBO_PVR_DB_BIND_TYPE_NULL:
            {
                PVR_LOG_INFO1(("Binding %d : NULL ", bind_index));
                db_status = sqlite3_bind_null(
                                (sqlite3_stmt *)stmt,
                                bind_index);
                if(SQLITE_OK != db_status)
                {
                    PVR_LOG_ERROR(("Binding NULL at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       sqlite3_errmsg(db_handle)));
                    ret_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case DBO_PVR_DB_BIND_TYPE_INTEGER:
            {
                PVR_LOG_INFO1(("Binding %d : INTEGER (Signed %10d, Unsigned %10u)",
                                   curr_bind->bind_value,
                                   (int)curr_bind->value.integer,
                                   curr_bind->value.integer));
                db_status = sqlite3_bind_int(
                                (sqlite3_stmt *)stmt,
                                curr_bind->bind_value,
                                (int)curr_bind->value.integer);
                if(SQLITE_OK != db_status)
                {
                    PVR_LOG_ERROR(("Binding integer %u at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       curr_bind->value.integer,
                                       curr_bind->bind_value,
                                       db_status,
                                       sqlite3_errmsg(db_handle)));
                    ret_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case DBO_PVR_DB_BIND_TYPE_STRING:
            {
                PVR_LOG_INFO1(("Binding %d : STRING (length %u) string(%s)",
                                   curr_bind->bind_value, curr_bind->length,curr_bind->value.string));
                db_status = sqlite3_bind_text(
                                (sqlite3_stmt *)stmt,
                                curr_bind->bind_value,
                                (char *)curr_bind->value.string,
                                (int)curr_bind->length,
                                SQLITE_TRANSIENT);
                if(SQLITE_OK != db_status)
                {
                    PVR_LOG_ERROR(("Binding string at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       bind_index,
                                       db_status,
                                       sqlite3_errmsg(db_handle)));
                    ret_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            case DBO_PVR_DB_BIND_TYPE_BLOB:
            {
                PVR_LOG_INFO1(("Binding %d : BLOB (size %u)",
                                   curr_bind->bind_value, curr_bind->length));
                db_status = sqlite3_bind_blob(
                                (sqlite3_stmt *)stmt,
                                curr_bind->bind_value,
                                (void*)curr_bind->value.blob,
                                (int)curr_bind->length,
                                SQLITE_TRANSIENT);
                if(SQLITE_OK != db_status)
                {
                    PVR_LOG_ERROR(("Binding blob at index %d failed. "
                                       "status: 0x%08X\n err_msg:%s",
                                       curr_bind->bind_value,
                                       db_status,
                                       sqlite3_errmsg(db_handle)));
                    ret_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }
            break;

            default:
            {
                PVR_LOG_ERROR(("Invalid bind parameter type %d", curr_bind->type));
            }
            break;
        }
    }

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}


