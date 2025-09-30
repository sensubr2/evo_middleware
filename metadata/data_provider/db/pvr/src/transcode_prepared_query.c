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
 *       Project Name	: EVO DB
 *       File Name		: transcode_prepared_query.c
 *       Author			: Vamsi U,
 *       Created		: 30/10/2015 06:06:06 PM
 *       Originated   	:
 *       Description  	: Prepared query execution
 *
 ******************************************************************************/

/* Std includes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* General Includes */
#include "type.h"
/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "sqlite3.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvr_log.h"
#include "db_util.h"
#include "db_client_api.h"
#include "pvr_access.h"
#include "transcode_prepared_query.h"

typedef enum _PVRDB_SQL_STMT_TYPE
{
    TRANSDB_SQL_STMT_TYPE_INSERT,         /* SQL Insert */
    TRANSDB_SQL_STMT_TYPE_UPDATE,         /* SQL set */
    TRANSDB_SQL_STMT_TYPE_GET             /* SQL select */
} PVRDB_SQL_STMT_TYPE;

/***************Static Constants***************************************/
static EMD_TRANSCODE_PROP *f_prep_col_trans_update_properties;
static ULONG              f_prep_col_trans_update_properties_cnt;

/***************Static functions Declarations*****************************/
static SYSTEM_STATUS TranscodeInsertUpdatePropsPrepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type);

static uint32_t PrepareTranscodeStmts(
                                PVRDB_SQL_STMT_TYPE              pvrdb_sql_stmt_type,
                                PVRDB_SQL_HANDLE                *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT          *pvrdb_sql_stmnt,
                                DBP_CONTENT_REQ_PROP      *required_props,
                                DBP_CONTENT_REQ_PROP      *filter_props,
                                char                            *delimiter);

static uint32_t FormatTransInsertQuery(
                                EMD_TRANSCODE_PROP    *insert_props,
                                uint32_t            insert_props_count,
                                char                *stmt);

static uint32_t FormatTransUpdateQuery(
                                EMD_TRANSCODE_PROP              *update_props,
                                uint32_t                        update_props_count,
                                EMD_TRANSCODE_PROP              *filter_props,
                                uint32_t                        filter_props_count,
                                char                           *stmt);

static SYSTEM_STATUS BindStatement(
                                DBP_CONTENT_ELEMENT            *filter,
                                EMD_TRANSCODE_PROP             *prop_list,
                                uint32_t                        prop_list_sz,
                                uint32_t                        bind_offset,
                                sqlite3_stmt                   *stmt);

static SYSTEM_STATUS BindValue(
                                DBP_CONTENT_PROPERTY           *content_prop,
                                uint32_t                        bind_indx,
                                sqlite3_stmt                   *stmt);

static uint32_t FilterTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                       no_of_properties,
                                char                           *stmt,
                                char                           *delimiter);

static SYSTEM_STATUS BindInsertStatement(
                                DBP_CONTENT_ELEMENT            *filter,
                                EMD_TRANSCODE_PROP               *prop_list,
                                uint32_t                        prop_list_sz,
                                uint32_t                        bind_offset,
                                sqlite3_stmt                   *stmt);

static uint32_t InsertTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                        no_of_properties,
                                char                           *stmt);

static uint32_t UpdateTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                       no_of_properties,
                                char                           *stmt,
                                char                           *delimiter);

static SYSTEM_STATUS PreparedStmtReset(
                                sqlite3_stmt                    *stmt);

static SYSTEM_STATUS StepStatement(
                                sqlite3_stmt                    *stmt,
                                int                             *sql_step_status);

static void ResetStatement(sqlite3_stmt *stmt);

static void ResetTransPropSync(DBP_CONTENT_ELEMENT *update_element,
                                sqlite3_stmt        *sql_prepare_statement);

/***************Global Functions Definitions*****************************************/

SYSTEM_STATUS TRANSPREPAREDQUERY_PrepareInsertStmt(
                                        DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS           sstatus     = DP_API_STATUS_NOT_OK;
    DP_DB_INFO              *pvrdb_info = NULL;
    PVRDB_SQL_PREPARE_STMT  *prepare_stmt = NULL;
    /* !! static for caching !! */
    static DVR_SYSTEM_MODE   fn_mode[PVRDB_INDEX_MAX] = {DVR_SYSTEM_MODE_NONE, DVR_SYSTEM_MODE_NONE};

    PVR_DECLARE_FUNCTION("TRANSPREPAREDQUERY_PrepareInsertStmt");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_INDEX_BACKUP == db_index))
        {
            /* For Live mode backup DB prepares are not required */
            break;
        }

        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
        if ((NULL == pvrdb_info) || (NULL == pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        prepare_stmt = &(pvrdb_info->trans_insert_stmt[db_index]);
        PVR_LOG_INFO1(("db_index[%d] prepare_stmt[0x%x]",
            db_index, prepare_stmt));
        /* 1. Prepare statement if not already prepared or if there is a mode change */
        if (NULL != prepare_stmt)
        {
            if (fn_mode[db_index] != mode)
            {
                PVR_LOG_INFO1(("mode changed, db_index[%d] fn_mode[%d] current mode[%d]",
                    db_index, fn_mode[db_index], mode));
                if (NULL != prepare_stmt->prepare_statement)
                {
                    PVR_LOG_INFO1(("finalizing old prepare_statement[0x%x]",
                        prepare_stmt->prepare_statement));
                    DP_SQLITE3_FINALIZE(prepare_stmt->prepare_statement);
                    prepare_stmt->prepare_statement = NULL;
                }
            }

            if (NULL == prepare_stmt->prepare_statement)
            {
                sstatus = TranscodeInsertUpdatePropsPrepare(pvrdb_info->db_handle[db_index],
                                prepare_stmt,
                                TRANSDB_SQL_STMT_TYPE_INSERT);
                if (!SYSTEM_STATUS_IS_OK(sstatus))
                {
                    break;
                }

                PVR_LOG_INFO1(("prepare_statement[0x%x]", prepare_stmt->prepare_statement));
            }
            else
            {
                sstatus = DP_API_STATUS_OK;
                PVR_LOG_INFO1(("WARNING!!!old statement stands good still prepare_statement[0x%x]",
                    prepare_stmt->prepare_statement));
            }

            fn_mode[db_index] = mode;
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

SYSTEM_STATUS TRANSPREPAREDQUERY_PrepareUpdateStmt(
                                        DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index)
{
    SYSTEM_STATUS               sstatus     = DP_API_STATUS_NOT_OK;
    DP_DB_INFO                  *pvrdb_info = NULL;
    PVRDB_SQL_PREPARE_STMT      *prepare_stmt = NULL;
    /* !! static for caching !! */
    static DVR_SYSTEM_MODE      fn_mode[PVRDB_INDEX_MAX] = {DVR_SYSTEM_MODE_NONE, DVR_SYSTEM_MODE_NONE};

    PVR_DECLARE_FUNCTION("TRANSPREPAREDQUERY_PrepareUpdateStmt");
    PVR_LOG_FN_ENTRY();

    do
    {
        if ((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_INDEX_BACKUP == db_index))
        {
            /* For Live mode backup DB prepares are not required */
            break;
        }

        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, mode);
        if ((NULL == pvrdb_info) || (NULL == pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        prepare_stmt = &(pvrdb_info->trans_update_stmt[db_index]);
        /* 1. Prepare statement if not already prepared or if there is a mode change */
        if (NULL != prepare_stmt)
        {
            if (fn_mode[db_index] != mode)
            {
                PVR_LOG_INFO1(("mode changed, db_index[%d] fn_mode[%d] current mode[%d]",
                    db_index, fn_mode[db_index], mode));
                if (NULL != prepare_stmt->prepare_statement)
                {
                    PVR_LOG_INFO1(("finalizing old prepare_statement[0x%x]",
                        prepare_stmt->prepare_statement));
                    DP_SQLITE3_FINALIZE(prepare_stmt->prepare_statement);
                    prepare_stmt->prepare_statement = NULL;
                }
            }

            if (NULL == prepare_stmt->prepare_statement)
            {
                sstatus = TranscodeInsertUpdatePropsPrepare(pvrdb_info->db_handle[db_index],
                                prepare_stmt,
                                TRANSDB_SQL_STMT_TYPE_UPDATE);
                if (!SYSTEM_STATUS_IS_OK(sstatus))
                {
                    break;
                }

                PVR_LOG_INFO1(("prepare_statement[0x%x]", prepare_stmt->prepare_statement));
            }
            else
            {
                sstatus = DP_API_STATUS_OK;
                PVR_LOG_INFO1(("WARNING!!!old statement stands good still prepare_statement[0x%x]",
                    prepare_stmt->prepare_statement));
            }

            fn_mode[db_index] = mode;
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

SYSTEM_STATUS TRANSPREPAREDQUERY_InsertProps(
                                ULONG                   prog_id,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status)
{
    SYSTEM_STATUS           sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO              *pvrdb_info = NULL;
    DBP_CONTENT_ELEMENT     prog_id_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG                   cnt = 0;

    PVR_DECLARE_FUNCTION("TRANSPREPAREDQUERY_InsertProps");
    PVR_LOG_FN_ENTRY();

    do
    {
        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());

        if ((NULL == pvrdb_info) || (NULL == pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            PVR_LOG_INFO1(("db_index[%d]", cnt));
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            DP_SQLITE3_CLEAR_BINDINGS(pvrdb_info->trans_insert_stmt[cnt].prepare_statement);
            ResetStatement(pvrdb_info->trans_insert_stmt[cnt].prepare_statement);

            /* Bind update values */
            sstatus = BindInsertStatement(update_elements, f_prep_col_trans_update_properties,
                                       f_prep_col_trans_update_properties_cnt,
                                       DEFAULT_SQL_BIND_OFFSET,
                                       pvrdb_info->trans_insert_stmt[cnt].prepare_statement);

            PVR_LOG_INFO1(("insert props bind sstatus[0x%x]", sstatus));

            /* Bind Program ID value whether or not it was already part of update_elements */
            prog_id_element.num_of_properties = 1;
            prog_id_element.content_property = &content_property;
            content_property.pvr_property_id = EMD_TRANSCODE_PROP_TRANSCODEID;
            content_property.property_value.integer_value = prog_id;

            sstatus |=
                BindStatement(&prog_id_element, f_prep_col_trans_update_properties,
                                        f_prep_col_trans_update_properties_cnt,
                                        DEFAULT_SQL_BIND_OFFSET,
                                        pvrdb_info->trans_insert_stmt[cnt].prepare_statement);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Bind Failed"));
                break;
            }

            /* sql step */
            sstatus = StepStatement(pvrdb_info->trans_insert_stmt[cnt].prepare_statement,
                            sql_step_status);
            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Step Failed"));
                break;
            }
        }
    } while (FALSE);

    PVR_LOG_INFO1(("EXIT: sstatus[0x%x] sql_step_status[0x%x]", sstatus, sql_step_status));
    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

SYSTEM_STATUS TRANSPREPAREDQUERY_UpdateProps(
                                DBP_CONTENT_ELEMENT             *filter,
                                DBP_CONTENT_ELEMENT             *update_elements,
                                int                             *sql_step_status)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO          *pvrdb_info = NULL;
    BOOLEAN             db_access = FALSE;
    EMD_TRANSCODE_PROP    filt_prop_list[] = {EMD_TRANSCODE_PROP_TRANSCODEID};
    ULONG               cnt = 0;

    PVR_DECLARE_FUNCTION("TRANSPREPAREDQUERY_UpdateProps");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_UPDATE))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }

        db_access = TRUE;
        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());

        if ((NULL == pvrdb_info) || (NULL == pvrdb_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            PVR_LOG_INFO1(("db_index[%d]", cnt));
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            DP_SQLITE3_CLEAR_BINDINGS(pvrdb_info->trans_update_stmt[cnt].prepare_statement);
            ResetStatement(pvrdb_info->trans_update_stmt[cnt].prepare_statement);

            /* Bind update values */
            sstatus =
                BindStatement(update_elements, f_prep_col_trans_update_properties,
                                       f_prep_col_trans_update_properties_cnt,
                                       DEFAULT_SQL_BIND_OFFSET,
                                       pvrdb_info->trans_update_stmt[cnt].prepare_statement);

            PVR_LOG_INFO1(("update props bind sstatus[0x%x]", sstatus));

            /* Updating 'synchronisation with XDB' flag as 'FALSE' if the property going to set with XDB.
             * Once all the properties written to XDB then XTV will set it to 'TRUE'.
             */
            ResetTransPropSync(update_elements, pvrdb_info->trans_update_stmt[cnt].prepare_statement);

            /* Bind Where clause */
            sstatus |=
                BindStatement(filter, filt_prop_list, sizeof(filt_prop_list)/sizeof(EMD_TRANSCODE_PROP),
                                       f_prep_col_trans_update_properties_cnt + DEFAULT_SQL_BIND_OFFSET,
                                       pvrdb_info->trans_update_stmt[cnt].prepare_statement);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Bind Failed"));
                break;
            }

            /* sql step */
            sstatus = StepStatement(pvrdb_info->trans_update_stmt[cnt].prepare_statement,
                            sql_step_status);
            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Step Failed"));
                break;
            }
        }
    } while (FALSE);

    if (db_access)
    {
        PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

/* Returns common properties between Transcode XDB and Transcode Table in Planner */
ULONG TRANSDB_GetCommonTransProperties(EMD_TRANSCODE_PROP **prop_list)
{
    if (NULL != prop_list)
    {
        *prop_list = f_prep_col_trans_update_properties;
    }

    return f_prep_col_trans_update_properties_cnt;
}

static void ResetTransPropSync(DBP_CONTENT_ELEMENT *update_element,
                                sqlite3_stmt        *sql_prepare_statement)
{
    DBP_CONTENT_PROPERTY    content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG                   indx = 0;
    ULONG                   *update_properties_bind_indx = NULL;
    ULONG                   update_properties_bind_indx_cnt = 0;

    PVR_DECLARE_FUNCTION("ResetTransPropSync");

    update_properties_bind_indx = (ULONG *)f_prep_col_trans_update_properties;
    update_properties_bind_indx_cnt = f_prep_col_trans_update_properties_cnt;

    /* Add property strings */
    for (indx = 0; indx < update_element->num_of_properties; indx++)
    {
        if (DP_DB_IsXTVProperty(PVRDB_DB_TYPE_TRANSCODE,
                update_element->content_property[indx].pvr_property_id))
        {
            /* Updating 'synchronisation with XDB' flag as 'FALSE' if the property going to set with XDB.
             * Once all the properties written to disk then XTV will set it to 'TRUE'.
             *
             * This property should not be mapped with any of the XTV property at any case.
             */
            /* Link the properties */
            content_element.content_property = &content_property[0];
            DBP_UPDATE_INT_CONTENT_PROP(content_property, EMD_TRANSCODE_PROP_IS_SYNC_WITH_XDB, FALSE,
                content_element.num_of_properties);

            /* Bind Sync flag values */
            BindStatement(&content_element,
                            (ULONG *)update_properties_bind_indx,
                            update_properties_bind_indx_cnt,
                            DEFAULT_SQL_BIND_OFFSET,
                            sql_prepare_statement);
            break;
        }
    }

    PVR_LOG_FN_EXIT (DP_API_STATUS_OK);
    return;
}

static SYSTEM_STATUS TranscodeInsertUpdatePropsPrepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS              sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP       update_props        = {0};
    DBP_CONTENT_REQ_PROP       filter_content      = {0};
    PVRDB_SQL_HANDLE           pvrdb_sql_handle    = { 0 };
    ULONG                      cnt                 = 0;
    EMD_TRANSCODE_PROP         filt_prop_list[]    = { EMD_TRANSCODE_PROP_TRANSCODEID };

    PVR_DECLARE_FUNCTION("TranscodeInsertUpdatePropsPrepare");
    PVR_LOG_FN_ENTRY();

    do
    {
        if (NULL == f_prep_col_trans_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_trans_update_properties_cnt = PVRDB_GetTranscodeDBPropCount();
            f_prep_col_trans_update_properties = (EMD_TRANSCODE_PROP *)DP_Malloc(
                        f_prep_col_trans_update_properties_cnt * sizeof(EMD_TRANSCODE_PROP));
        }

        if (NULL == f_prep_col_trans_update_properties)
        {
            f_prep_col_trans_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = f_prep_col_trans_update_properties;
        update_props.num_props = f_prep_col_trans_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_trans_update_properties[cnt] = (EMD_TRANSCODE_PROP) cnt;
        }

        if (TRANSDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = filt_prop_list;
            filter_content.num_props = (sizeof(filt_prop_list)/sizeof(EMD_TRANSCODE_PROP));
        }

        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = PrepareTranscodeStmts(stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, SQL_AND);
    } while (FALSE);

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

static uint32_t PrepareTranscodeStmts(
                                PVRDB_SQL_STMT_TYPE              pvrdb_sql_stmt_type,
                                PVRDB_SQL_HANDLE                *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT          *pvrdb_sql_stmnt,
                                DBP_CONTENT_REQ_PROP            *required_props,
                                DBP_CONTENT_REQ_PROP            *filter_props,
                                char                            *delimiter)
{
    SYSTEM_STATUS       sstatus = SYSTEM_STATUS_NOT_OK;
    int32_t             sql_status = SQLITE_ERROR;
    char                *stmt = NULL;
    const char          *tail = NULL;
    USHORT              query_length = 0;
    USHORT              query_max_length = PVR_QUERY_SIZE;

    PVR_DECLARE_FUNCTION("PrepareTranscodeStmts");
    PVR_LOG_FN_ENTRY();

    do {
        if (NULL == pvrdb_sql_handle->db_read_handle)
        {
            PVR_LOG_FATAL(("DB handle is invalid"));
            break;
        }

        if (NULL != pvrdb_sql_stmnt->prepare_statement)
        {
            /* For now this condition will never be executed */
            PreparedStmtReset(pvrdb_sql_stmnt->prepare_statement);
            DP_SQLITE3_FINALIZE(pvrdb_sql_stmnt->prepare_statement);
            PVR_LOG_WARN(("resetting, finalizing and assigning NULL for prepare_statement[0x%x]",
                pvrdb_sql_stmnt->prepare_statement));
            pvrdb_sql_stmnt->prepare_statement = NULL;
        }

        /* only GET query requires small query size else use default */
        query_max_length =
            (TRANSDB_SQL_STMT_TYPE_GET == pvrdb_sql_stmt_type) ? query_max_length : PVR_QUERY_SIZE_6K;

        stmt = (char *)DP_Malloc(query_max_length);
        if(NULL == stmt)
        {
            PVR_LOG_FATAL(("DP_Malloc failed for size %d for stmt", query_max_length));
            break;
        }

        memset(stmt, 0x00, query_max_length);
        switch (pvrdb_sql_stmt_type)
        {
            case TRANSDB_SQL_STMT_TYPE_UPDATE:
                query_length =
                    FormatTransUpdateQuery(required_props->prop_id_list,
                                            required_props->num_props,
                                            filter_props->prop_id_list,
                                            filter_props->num_props,
                                            stmt);
                PVR_LOG_INFO1(("DBT_UTIL_FormatUpdateQuery : sql_query[%s] query_length[%d]",
                               stmt, query_length));
                break;
            case TRANSDB_SQL_STMT_TYPE_INSERT:
                query_length =
                    FormatTransInsertQuery(required_props->prop_id_list,
                                            required_props->num_props,
                                            stmt);
                PVR_LOG_INFO1(("FormatTransInsertQuery : sql_query[%s] query_length[%d]",
                               stmt, query_length));
                break;
            default:
                break;
        }

        if (SQLITE_OK !=
            (sql_status = DP_SQLITE3_PREPARE_V2(pvrdb_sql_handle->db_read_handle,
                                             stmt, strnlen(stmt, query_max_length),
                                             &(pvrdb_sql_stmnt->prepare_statement),
                                             &tail)))
        {
            PVR_LOG_FATAL(("sqlite3_prepare_v2 failed with 0x%08X, err [%s]",
                           sql_status, sqlite3_errmsg(pvrdb_sql_handle->db_read_handle)));
        }

        sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
    } while (FALSE);

    if (NULL != stmt)
    {
        DP_Free(stmt);
    }

    PVR_LOG_INFO1(("sql_status[0x%x], sstatus[0x%x]", sql_status, sstatus));
    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

static uint32_t FormatTransInsertQuery(
                                EMD_TRANSCODE_PROP    *insert_props,
                                uint32_t            insert_props_count,
                                char                *stmt)
{
    uint32_t    query_length    = 0;
    ULONG       loop_idx        = 0;
    UBYTE       *column_name    = NULL;

    PVR_DECLARE_FUNCTION("FormatTransInsertQuery");
    PVR_LOG_FN_ENTRY();

    query_length += sprintf((char *)(stmt + query_length), SQL_INSERT_INTO TABLE_TRANSCODE);
    query_length += sprintf((char *)(stmt + query_length), SQL_OPEN_PARENTHESIS);

    /* update properties */
    query_length +=
        InsertTransPropertyListToString(insert_props, insert_props_count,
                                           (char *)(stmt + query_length));

    query_length += sprintf((char *)(stmt + query_length), SQL_CLOSE_PARENTHESIS " VALUES ");
    query_length += sprintf((char *)(stmt + query_length), SQL_OPEN_PARENTHESIS);

    for (loop_idx = 0; loop_idx < insert_props_count; loop_idx++)
    {
        column_name = DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANSCODE, insert_props[loop_idx]);
        if( NULL != column_name )
        {
            query_length += sprintf((char *)(stmt + query_length), "?,");
        }
    }

    /* To remove the last comma */
    query_length--;
    query_length += sprintf((char *)(stmt + query_length), SQL_CLOSE_PARENTHESIS);
    stmt[query_length] = '\0';

    /* qyery terminator */
    query_length += sprintf((char *)(stmt + query_length), ";");
    return (query_length);
}

static uint32_t FormatTransUpdateQuery(
                                EMD_TRANSCODE_PROP              *update_props,
                                uint32_t                        update_props_count,
                                EMD_TRANSCODE_PROP              *filter_props,
                                uint32_t                        filter_props_count,
                                char                           *stmt)
{
    uint32_t                query_length    = 0;

    PVR_DECLARE_FUNCTION("FormatTransUpdateQuery");
    PVR_LOG_FN_ENTRY();

    query_length += sprintf((char *)(stmt + query_length), SQL_UPDATE TABLE_TRANSCODE SQL_SET);

    /* update properties */
    query_length +=
        UpdateTransPropertyListToString(update_props, update_props_count,
                                           (char *)(stmt + query_length), ",");

    query_length += sprintf((char *)(stmt + query_length), SQL_WHERE);

    /* where condition */
    query_length +=
        FilterTransPropertyListToString(filter_props, filter_props_count,
                                              (char *)(stmt + query_length), SQL_AND);

    /* qyery terminator */
    query_length += sprintf((char *)(stmt + query_length), ";");

    return (query_length);
}

/* @brief : create sql insert string given pvr property list */
static uint32_t InsertTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                        no_of_properties,
                                char                           *stmt)
{
    uint32_t    indx            = 0;
    uint32_t    query_length    = 0;
    char        *columnName     = NULL;

    PVR_DECLARE_FUNCTION("InsertTransPropertyListToString");
    PVR_LOG_FN_ENTRY();

    if (no_of_properties > 0)
    {
        for (indx = 0; indx < no_of_properties; indx++)
        {
            columnName = (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANSCODE,trans_prop_list[indx]);
            if (NULL != columnName)
            {
                query_length +=
                    sprintf((char *)(stmt + query_length), "%s,", columnName);
            }
        }

        /* To remove the last comma */
        query_length--;
        stmt[query_length] = '\0';
    }

    PVR_LOG_INFO1(("statement = [%s]", stmt));
    return (query_length);
}

/* @brief : create sql update string given pvr property list */
uint32_t UpdateTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                       no_of_properties,
                                char                           *stmt,
                                char                           *delimiter)
{
    uint32_t                indx            = 0;
    uint32_t                query_length    = 0;
    char                   *columnName      = NULL;

    PVR_DECLARE_FUNCTION("UpdateTransPropertyListToString");
    PVR_LOG_FN_ENTRY();

    for (indx = 0; indx < no_of_properties; indx++)
    {
        columnName = (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANSCODE,trans_prop_list[indx]);
        if (NULL != columnName)
        {
            query_length +=
                sprintf((char *)(stmt + query_length), "%s=IFNULL(?,%s)", columnName, columnName);

            /* delimiter is not required for last element in prop list*/
            if (indx + 1 < no_of_properties)
            {
                query_length +=
                    sprintf((char *)(stmt + query_length), "%s ", (char *)delimiter);
            }
        }
    }

    PVR_LOG_INFO1(("statement = [%s]", stmt));
    return (query_length);
}

/* @brief : create filter / where string given pvr property list */
static uint32_t FilterTransPropertyListToString(
                                EMD_TRANSCODE_PROP             *trans_prop_list,
                                uint32_t                       no_of_properties,
                                char                           *stmt,
                                char                           *delimiter)
{
    uint32_t                indx            = 0;
    uint32_t                query_length    = 0;
    char                   *columnName      = NULL;

    PVR_DECLARE_FUNCTION("FilterTransPropertyListToString");
    PVR_LOG_FN_ENTRY();

    for (indx = 0; indx < no_of_properties; indx++)
    {
        columnName = (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_TRANSCODE,trans_prop_list[indx]);
        if (NULL != columnName)
        {
            query_length +=
                sprintf((char *)(stmt + query_length), "%s=? ", columnName);

            /* delimiter is not required for last element in prop list*/
            if (indx + 1 < no_of_properties)
            {
                query_length +=
                    sprintf((char *)(stmt + query_length), "%s", delimiter);
            }
        }
    }

    PVR_LOG_INFO1(("statement = [%s]", stmt));
    return (query_length);
}

static SYSTEM_STATUS BindStatement(
                                DBP_CONTENT_ELEMENT            *filter,
                                EMD_TRANSCODE_PROP             *prop_list,
                                uint32_t                        prop_list_sz,
                                uint32_t                        bind_offset,
                                sqlite3_stmt                   *stmt)
{
    uint32_t                indx        = 0;
    uint32_t                bind_indx   = 0;
    SYSTEM_STATUS           sstatus     = SYSTEM_STATUS_NOT_OK;
    bool                    found       = FALSE;

    PVR_DECLARE_FUNCTION("BindStatement");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("prop_list_sz[%d], filter num_of_properties[%ld]",
                   prop_list_sz, filter->num_of_properties));

    while (bind_indx < prop_list_sz)
    {
        found = FALSE;
        for (indx = 0; indx < filter->num_of_properties; indx++)
        {
            if (prop_list[bind_indx] == filter->content_property[indx].pvr_property_id)
            {
                sstatus =
                    BindValue(&filter->content_property[indx],
                                       bind_indx + bind_offset, stmt);
                found = TRUE;

                PVR_LOG_INFO1(("bind_indx[%d], emd_prop_id = [%d], sstatus[0x%x]",
                               (bind_indx + bind_offset), prop_list[bind_indx], sstatus));
                break;
            }
        }

        if ((found == TRUE) && !SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Bind Failed at bind_indx[%d] emd_prop_id = [%d]",
                           bind_indx, prop_list[bind_indx]));
            break;
        }
        bind_indx++;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

static SYSTEM_STATUS BindValue(
                                DBP_CONTENT_PROPERTY           *content_prop,
                                uint32_t                        bind_indx,
                                sqlite3_stmt                   *stmt)
{
    PVRDB_SQL_DATATYPE      prop_type   = SQL_DATATYPE_NONE;
    int32_t                 sql_status  = SQLITE_ERROR;
    sqlite3_int64           sql_i64     = 0ULL;
    SYSTEM_STATUS           sstatus     = SYSTEM_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("BindValue");
    PVR_LOG_FN_ENTRY();

    prop_type = DP_DB_GetSQLDataType(PVRDB_DB_TYPE_TRANSCODE, content_prop->pvr_property_id);

    switch (prop_type)
    {
     case SQL_DATATYPE_CHAR:
     case SQL_DATATYPE_INTEGER:
     case SQL_DATATYPE_INT:
          /* previosuly => sql_status = sqlite3_bind_int(stmt, bind_indx, content_prop->property_value.integer_value);
             Above was causing conversion of content_prop->property_value.integer_value from ULONG to INT.
             And internally sqlite3_bind_int() calls sqlite3_bind_int64() casting again from INT to ULONG resulting in sign extension,
             subsequently incorrect results from sqlite queries.
             Changed the call from sqlite3_bind_int() to sqlite3_bind_int64() to avoid above conversions.
             2nd arguement of sqlite3_bind_int64() is changed to int as per prototype to avoid warnings -Wtraditional-conversion
             and -Wsign-conversion
          */
         sql_status =
             sqlite3_bind_int64(stmt, (int)bind_indx, (sqlite3_int64)content_prop->property_value.integer_value);
         PVR_LOG_INFO1(("Bind INT  prop[%d], val[%ld], bind_indx[%d], sql_status[%d]",
                        content_prop->pvr_property_id,
                        content_prop->property_value.integer_value, bind_indx,
                        sql_status));
         break;

     case SQL_DATATYPE_VARCHAR:
         sql_status =
             sqlite3_bind_text(stmt, bind_indx,
                               (char *)content_prop->property_value.char_value.char_value,
                               content_prop->property_value.char_value.length,
                               SQLITE_TRANSIENT);

         PVR_LOG_INFO1(("Bind CHAR prop[%d], val[%s], len[%ld], bind_indx[%d] sql_status[%d]",
                        content_prop->pvr_property_id,
                       (char *)content_prop->property_value.char_value.char_value,
                       content_prop->property_value.char_value.length, bind_indx,
                       sql_status));
         break;

     case SQL_DATATYPE_INT64:
         /* dbp_xi64.val[1] ==> ms 32 bits */
         /* dbp_xi64.val[0] ==> ls 32 bits */
          sql_i64 = content_prop->property_value.dbp_xi64.val[1];
#ifdef ENABLE_LP64_SUPPORT
          sql_i64 <<= 32L;
#else
          sql_i64 <<= 32;
#endif
          sql_i64 |= content_prop->property_value.dbp_xi64.val[0];

          PVR_LOG_INFO1(("Bind INT64 sql_status[%d]", sql_status));
          PVR_LOG_INFO1(("Bind INT prop[%d], val[0x%lx 0x%lx], sql_status[%d]",
                         content_prop->pvr_property_id,
                         content_prop->property_value.dbp_xi64.val[1],
                         content_prop->property_value.dbp_xi64.val[0],
                         sql_status));
         sql_status =
             sqlite3_bind_int64(stmt, bind_indx, sql_i64);
         break;

     case SQL_DATATYPE_BLOB:
     {
         UBYTE   *data = (UBYTE *)content_prop->property_value.priv_value.priv_value;
         ULONG   size = content_prop->property_value.priv_value.size;
         ULONG   full_size = 0;
         char    *temp_str = NULL;

         full_size = size + sizeof(ULONG); /* 4 bytes for length field*/
         temp_str = (char *)DP_Malloc(full_size);
         if (NULL != temp_str)
         {
             temp_str[0] = (UBYTE)((size & 0x000000FF));
             temp_str[1] = (UBYTE)((size & 0x0000FF00) >> BIT_OFFSET_8);
             temp_str[2] = (UBYTE)((size & 0x00FF0000) >> BIT_OFFSET_16);
             temp_str[3] = (UBYTE)((size & 0xFF000000) >> BIT_OFFSET_24);
             memcpy(&temp_str[4], data, size);
             if(SQLITE_OK != (sql_status = sqlite3_bind_blob(stmt,
                                               bind_indx,
                                               (char *)temp_str,
                                               full_size,
                                               SQLITE_TRANSIENT)))
             {
                 PVR_LOG_FATAL(("Bind blob Failed"));
                 sstatus = DP_API_STATUS_NOT_OK;
             }

             DP_Free(temp_str);
         }
     }
     break;

     case SQL_DATATYPE_BOOLEAN:
     default:
         PVR_LOG_FATAL(("Invalid datatype. Can't bind values"));
         break;
    }

    sstatus = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

static SYSTEM_STATUS BindInsertStatement(
                                DBP_CONTENT_ELEMENT            *filter,
                                EMD_TRANSCODE_PROP               *prop_list,
                                uint32_t                        prop_list_sz,
                                uint32_t                        bind_offset,
                                sqlite3_stmt                   *stmt)
{
    ULONG                   indx                = 0;
    ULONG                   bind_indx           = 0;
    SYSTEM_STATUS           sstatus             = SYSTEM_STATUS_NOT_OK;
    BOOLEAN                 found               = FALSE;
    DBP_CONTENT_PROPERTY    content_property    = INITIALIZE_DBP_CONTENT_PROPERTY;
    BOOLEAN                 is_def_filled       = FALSE;

    PVR_DECLARE_FUNCTION("BindInsertStatement");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("prop_list_sz[%d], filter num_of_properties[%ld]",
                   prop_list_sz, filter->num_of_properties));

    while (bind_indx < prop_list_sz)
    {
        found = FALSE;
        for (indx = 0; indx < filter->num_of_properties; indx++)
        {
            if (prop_list[bind_indx] == filter->content_property[indx].pvr_property_id)
            {
                sstatus =
                    BindValue(&filter->content_property[indx],
                                       bind_indx + bind_offset, stmt);
                found = TRUE;

                PVR_LOG_INFO1(("bind_indx[%d], emd_prop_id = [%d], sstatus[0x%x]",
                               (bind_indx + bind_offset), prop_list[bind_indx], sstatus));
                break;
            }
        }

        if ((FALSE == found) && (TRUE == g_trans_db_schema_prop[bind_indx].has_def_value))
        {
            is_def_filled = TRUE;
            content_property.pvr_property_id = bind_indx;
            switch(g_trans_db_schema_prop[bind_indx].sql_datatype)

            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:
                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_BOOLEAN:
                {
                    content_property.property_value.integer_value = (LONG)g_trans_db_schema_prop[bind_indx].constraint;
                }
                break;

                case SQL_DATATYPE_INT64:
                case SQL_DATATYPE_BIGINT:
                {
#ifdef ENABLE_LP64_SUPPORT
                    content_property.property_value.dbp_xi64.val[0] = (int)g_trans_db_schema_prop[bind_indx].constraint;
#else
                    content_property.property_value.dbp_xi64.val[0] = (LONG)g_trans_db_schema_prop[bind_indx].constraint;
#endif
                    content_property.property_value.dbp_xi64.val[1] = 0;
                }
                break;

                case SQL_DATATYPE_VARCHAR:
                {
                    content_property.property_value.char_value.char_value = (UBYTE *)g_trans_db_schema_prop[bind_indx].constraint;
                    content_property.property_value.char_value.length = (ULONG)strlen(g_trans_db_schema_prop[bind_indx].constraint);
                }
                break;

                case SQL_DATATYPE_BLOB:
                default:
                    is_def_filled = FALSE;
                break;
            }

            if (TRUE == is_def_filled)
            {
                sstatus = BindValue(&content_property, bind_indx + bind_offset, stmt);
            }
        }
        else if ((TRUE == found) && (!SYSTEM_STATUS_IS_OK(sstatus)))
        {
            PVR_LOG_ERROR(("Bind Failed at bind_indx[%d] emd_prop_id = [%d]",
                           bind_indx, prop_list[bind_indx]));
            break;
        }

        bind_indx++;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

/* @brief : Reset a prepared statement */
static SYSTEM_STATUS PreparedStmtReset(
                                sqlite3_stmt                   *stmt)
{
    int32_t sql_status = SQLITE_ERROR;
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_OK;

    PVR_DECLARE_FUNCTION("PreparedStmtReset");
    PVR_LOG_FN_ENTRY();

    if ((SQLITE_OK != (sql_status = DP_SQLITE3_RESET(stmt))))
    {
        PVR_LOG_ERROR(("sqlite3_reset(return 0x%x)", sql_status));
        sstatus = SYSTEM_STATUS_NOT_OK;
    }

    if(SQLITE_OK != (sql_status = DP_SQLITE3_FINALIZE(stmt)))
    {
        PVR_LOG_ERROR(("sqlite3_finalize failed with 0x%08X",
                       sql_status));
        sstatus = SYSTEM_STATUS_NOT_OK;
    }

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

/* Stepping to get results for the prepared statement */
static SYSTEM_STATUS StepStatement(
                                sqlite3_stmt                    *stmt,
                                int                             *sql_step_status)
{
    SYSTEM_STATUS           sstatus     = DP_API_STATUS_NOT_OK;
    int                     sql_status  = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("StepStatement");
    PVR_LOG_FN_ENTRY();

    /*step*/
    *sql_step_status = sql_status = sqlite3_step(stmt);

    /* Considering step is over and no more results */
    if (SQLITE_DONE == sql_status)
    {
        sstatus = DP_API_STATUS_OK;
    }
    /* Result found and user can get the results by calling 'DBT_UTIL_GetStatementResult' */
    else if (SQLITE_ROW == sql_status)
    {
        sstatus = DP_API_STATUS_CONTINUE;
    }
    else if (SQLITE_CONSTRAINT == sql_status)
    {
        PVR_LOG_WARN(("StepStatement: sqlite3_step(stmt handle: 0x%p) return 'SQLITE_CONSTRAINT'", stmt));
        sstatus = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        PVR_LOG_FATAL(("StepStatement: sqlite3_step(stmt handle: 0x%p) failed with 0x%08X", stmt, sql_status));
        /* This statement is to avoid empty block in case of release mode */
        sstatus = DP_API_STATUS_NOT_OK;
    }

    PVR_LOG_INFO1(("sstatus[0x%x] sql_step_status[%d]", sstatus, *sql_step_status));
    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

/* Resetting the Statement for executing again from begining of Table */
static void ResetStatement(sqlite3_stmt *stmt)
{
    int sql_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("DBP_UTIL_ResetStatement");
    PVR_LOG_FN_ENTRY();

    /* Try resetting & ignore any errors */
    if ((NULL != stmt) && (SQLITE_OK != (sql_status = DP_SQLITE3_RESET(stmt))))
    {
        PVR_LOG_WARN(("ResetStatement: sqlite3_reset(sqlite_statement: 0x%p) return 0x%08X" \
            " !!!! Ignoring error [0x%08X] !!!", stmt, sql_status, sql_status));

        /* This is required to avoid empty if block in release build */
        sql_status = sql_status;
    }
}

