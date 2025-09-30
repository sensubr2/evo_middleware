/*****************************************************************************
*  Copyright (c) 2015  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Data Provider Packer PVR
*  File Name           : dpp_pvr_api.c
*  Author              : Vamsi Krishna U
*  Creation Date       : 16-Sep-2015
*
*  Description         : This module is resposible for exposing pvr utility APIs
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>

/* CMCF includes */
#include "system_common.h"

/* API includes */
#include "type.h"
#include "apitype.h"

/* XTV includes */
#include "x37_ctlg.h"
#include "locator.h"

/* LPS includes */
#include "lpsapi_common.h"

/* XTV includes */
#include "xsignup.h"
#include "xtvtypes.h"

/* SafeC includes */
#include "safe_lib.h"

/* Internal includes */
#include "dp_api.h"
#include "dpp_pvr_api.h"
#include "dp_query.h"
#include "dp_log.h"
#include "pvr_db.h"
#include "dp_internal.h"
#include "safe_lib_errno.h"
#include "pvr_internal.h"
#include "dp_db_util.h"

/***************Global Functions Definitions*****************************************/
#define SQL_STMT_RETRIEVE_PLANNER_PROP  "SELECT ShwItm,SyncFlags,SynMD5,ESTime,Dur,RcBoSt,BType,CPSt,RecRsn," \
                                        "RSTime,RecDur,SgnHdl,EvtRef,Downld,ShowId,SrsId from PLANNER WHERE (PrgId=:1)";

#define SQL_STMT_RETRIEVE_PROGRAMID_BY_SHOWID "SELECT PrgId FROM PLANNER WHERE ShowId='%s' AND RcBoSt !=0 AND RcBoSt >= %u AND RcBoSt <= %u LIMIT 1"

#define SQL_STMT_RETRIEVE_PROGRAMID  "SELECT PrgId FROM PLANNER WHERE"

#define SQL_STMT_RETRIEVE_SIGNUP_PROP  "SELECT SynFlg,Crid,ShowId FROM SIGNUP WHERE (AutoID=:1)";

#define DP_CRID_SERIES_START                "CRID:///SERIES/"
#define DP_CRID_SERIES_LENGTH               (15)

typedef struct _DPP_DELETE_TABLE_ITEMS_SQL_CB_
{
    void    *delete_table_items;
    ULONG   max_planner_del_item_size;
    ULONG   filled_item_count;
} DPP_DELETE_TABLE_ITEMS_SQL_CB;

typedef struct _DPP_SIGNUP_DELETE_TABLE_ITEMS_SQL_CB_
{
    DP_PVR_SIGNUP_DELETE_TABLE_PROPS   *signup_del_prop;
    ULONG max_planner_del_item_size;
    ULONG filled_item_count;
} DPP_SIGNUP_DELETE_TABLE_ITEMS_SQL_CB;

static SYSTEM_STATUS RetrieveStringResult(
                        UBYTE* text_field, sqlite3_stmt *sql_prep_stmt, ULONG column_index,ULONG max_text_len, UBYTE* dest_prop);
static SYSTEM_STATUS RetrieveSeriesIDFromCRID(UBYTE* text_field, USHORT  src_str_length, ULONG *series_id);
static int GetPlannerDeleteTableItemsSqlCB(DPP_DELETE_TABLE_ITEMS_SQL_CB *delete_table_info, int argc, char** argv, char** azColName);
static int GetSignupDeleteTableItemsSqlCB(DPP_DELETE_TABLE_ITEMS_SQL_CB *delete_table_info, int argc, char** argv, char** azColName);
static int GetPlannerInfoSqlCB(DP_PVR_PLANNER_QUERY_PARAMS *planner_info, int argc, char** argv, char** azColName);
static DBP_BOOKING_STATUS MapDPPRecordStausToDBPStatus(DP_PVR_RECORDING_STATUS record_status);

/******************************************************************************
 *  Function Name : DPPPVR_API_GetSignUpIDFromGroupID
 *****************************************************************************/
 /*!
 *  \brief          Gets Sign up from groupid id from LPS/XTV
 *
 *  \param[IN]       collection_type, grp_id
 *
 *
 *  \param[OUT]         signup_id
 *
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetSignUpIDFromGroupID(
                                        XTV_COLLECTION_TYPE collection_type,
                                        ULONG grp_id, ULONG *signup_id)
{
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if ((collection_type > XTV_COLLECTION_TYPE_NONE) && signup_id)
    {
        if (XSTATUS_OK == LPSSIGNUP_GetSignupHandleFromGroupId(
            collection_type, grp_id, &signup_handle))
        {
            *signup_id = signup_handle.id;
            status = DP_API_STATUS_OK;
        }
    }

    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetPlannerInfoFromProgramID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve required planner.db entries based on given program_id
 *                  This generic api populate columns present in sql query "SQL_STMT_RETRIEVE_PLANNER_PROP" and
 *                  client can use what are all required
 *
 *  \param[IN]      prog_id - program id which is present in planner.db
 *
 *  \param[OUT]     planner_info - data copied from planner.db which are mentioned in SQL_STMT_RETRIEVE_PLANNER_PROP query
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetPlannerInfoFromProgramID(ULONG program_id, DP_PVR_PLANNER_PROPS_VALUES *planner_info)
{
    const char* sql_stmt =  SQL_STMT_RETRIEVE_PLANNER_PROP;
    const int16_t bind_index = 1;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_prep_stmt = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    UBYTE   *text_field = NULL;
    USHORT  str_length = 0;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetPlannerInfoFromProgramID");
    DP_LOG_FN_ENTRY();

    do
    {
        if((DBP_INVALID_PROGRAM_ID == program_id)|| (NULL == planner_info))
        {
            DP_LOG_ERROR(("invalid params..program_id:0x%x planner_info:0x%x ",program_id, planner_info));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* acquire read handle */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PVR DB Read handle is unavailable pvrdb_sql_handle:0x%x", pvrdb_sql_handle));
            break;
        }

        if(SQLITE_OK != DP_SQLITE3_PREPARE_V2(pvrdb_sql_handle->db_read_handle, sql_stmt,-1,&sql_prep_stmt, NULL))
        {
            DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n sql_stmt[%s]",
                                             sqlite3_errmsg(pvrdb_sql_handle),sql_stmt));
            break;
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_prep_stmt, bind_index, program_id)))
        {
            DP_LOG_ERROR(("sqlite3_bind_int(stmt handle: 0x%08X failed with 0x%08X program_id:%lu",
                                                                        sql_prep_stmt,
                                                                        sqlite_status,
                                                                        program_id));
            break;
        }

        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
        {
            DP_LOG_INFO1(("step successful for program_id:%lu to get planner properties",program_id));

            planner_info->is_show = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_IS_SHOW);

            planner_info->sync_flags = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_SYNC_FLAGS);

            planner_info->event_start_time = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_EVENT_START_TIME);

            planner_info->event_duration = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_EVENT_DURATION);

            planner_info->booking_status = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_RECORD_BOOKING_STATUS);

            planner_info->booking_type = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_BOOKING_TYPE);

            planner_info->content_status = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_CONTENT_STATUS);

            planner_info->rec_reason = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_RECORD_REASON);

            planner_info->rec_start_time = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_RECORDING_START_TIME);

            planner_info->rec_duration = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_RECORD_DURATION);

            planner_info->signup_hdl = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_SIGNUP_HDL_ID);

            planner_info->series_id = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_SERIES_ID);

            planner_info->is_download_event = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_IS_DOWNLOAD_EVENT);

            sqlite3_int64 event_triplet = sqlite3_column_int64(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_EVENT_REF);
            DP_GET_EVENT_REF(event_triplet, (&planner_info->event_ref));

            DP_LOG_INFO1((" event ref ONID:0x%X TSID:0x%X SID:0x%X",
                                                        planner_info->event_ref.original_network_id,
                                                        planner_info->event_ref.transport_stream_id,
                                                        planner_info->event_ref.service_id));

            /* retrieve show id from db */
            text_field = (UBYTE *)sqlite3_column_text(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_SHOW_ID);
            (void)RetrieveStringResult(text_field, sql_prep_stmt,
                                    DP_PVR_SELECT_PLANNER_PROP_SHOW_ID,DP_PVR_PLANNER_SHOW_ID_LEN,planner_info->show_id);

            /* retrieve MD5 from db */
            text_field = (UBYTE *)sqlite3_column_text(sql_prep_stmt, DP_PVR_SELECT_PLANNER_PROP_SYNC_MD5);
            (void)RetrieveStringResult(text_field, sql_prep_stmt,
                                    DP_PVR_SELECT_PLANNER_PROP_SYNC_MD5,DP_PVR_PLANNER_BOOKING_MD5DIGEST_LEN,planner_info->md5_digest);

            DP_LOG_INFO1(("Planner Result is_show:%lu sync_flags:%lu event_start_time:%lu event_duration:%lu booking_status:%lu booking_type:%lu "
                           "content_status:%lu rec_reason:%lu rec_start_time:%lu rec_duration:%lu signup_hdl:%lu is_download_event:%u "
                           "show_id:%s seriesid:%d md5_digest:%s",
                            planner_info->is_show,
                            planner_info->sync_flags,
                            planner_info->event_start_time,
                            planner_info->event_duration,
                            planner_info->booking_status,
                            planner_info->booking_type,
                            planner_info->content_status,
                            planner_info->rec_reason,
                            planner_info->rec_start_time,
                            planner_info->rec_duration,
                            planner_info->signup_hdl,
                            planner_info->is_download_event,
                            planner_info->show_id,
                            planner_info->series_id,
                            planner_info->md5_digest));

            status = DP_API_STATUS_OK;
        }
        else if (SQLITE_DONE == sqlite_status)
        {
            /* PLANNER table is empty or we are trying with invalid program id.*/
            status = DP_API_STATUS_NO_DATA;
            DP_LOG_WARN(("planner details not found for program id:%lu",program_id));
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DP_LOG_ERROR(("ExecSQL: Exec failed with status:%d err_msg:[%s]",sqlite_status,sqlite3_errmsg(pvrdb_sql_handle)));
            status = DP_API_STATUS_NOT_OK;
        }

    }while(false);

    if (sql_prep_stmt != NULL)
    {
       /* finalize the sql statement to avoid resource leaks issue */
       sqlite_status = sqlite3_finalize(sql_prep_stmt);
       sql_prep_stmt = NULL;
    }

    if(pvrdb_sql_handle)
    {
        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER,pvrdb_sql_handle);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetProgramIDFromShowID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve program id using show id and record status
 *
 *  \param[IN]      show_id - show id given to get program id which is present in planner.db
 *
 *  \param[IN]      rec_status_min_value - this is the minmum value of record status (see #DBP_BOOKING_STATUS enum)
 *
 *  \param[IN]      rec_status_max_value - this is the maximum value of record status refer (see #DBP_BOOKING_STATUS enum)
 *
 *  \param[OUT]     program_id - program id which is present in planner.db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetProgramIDFromShowID( UBYTE *show_id, USHORT rec_status_min_value, USHORT rec_status_max_value, ULONG *program_id)
{
    UBYTE sql_stmt[PVR_QUERY_SIZE_256] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_prep_stmt = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    USHORT  query_length = 0;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetProgramIDFromShowID");
    DP_LOG_FN_ENTRY();

    do
    {
        if((NULL == program_id)|| (NULL == show_id))
        {
            DP_LOG_ERROR(("invalid params..program_id:0x%x show_id:0x%x ",program_id, show_id));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(EOK != memset_s(sql_stmt, PVR_QUERY_SIZE_256, 0x00, PVR_QUERY_SIZE_256))
        {
            DP_LOG_ERROR(("failed to do memest size:%u",PVR_QUERY_SIZE_256));
            break;
        }

        query_length += sprintf((char *)(sql_stmt + query_length), SQL_STMT_RETRIEVE_PROGRAMID_BY_SHOWID,show_id, rec_status_min_value, rec_status_max_value);

        DP_LOG_INFO1(("select pgm sql_query:%s query_length:%u", sql_stmt, query_length));

        /* acquire read handle */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PVR DB Read handle is unavailable pvrdb_sql_handle:0x%x", pvrdb_sql_handle));
            break;
        }

        if(SQLITE_OK != DP_SQLITE3_PREPARE_V2(pvrdb_sql_handle->db_read_handle, sql_stmt,-1,&sql_prep_stmt, NULL))
        {
            DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n sql_stmt[%s]",
                                             sqlite3_errmsg(pvrdb_sql_handle),sql_stmt));
            break;
        }

        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
        {
            DP_LOG_INFO1(("step successful to get program id by show id:%s",show_id));

            *program_id = sqlite3_column_int(sql_prep_stmt, 0);

            DP_LOG_INFO1(("Planner Result pgm id:%u",*program_id));

            status = DP_API_STATUS_OK;
        }
        else if (SQLITE_DONE == sqlite_status)
        {
            /* PLANNER table is empty or we are trying with invalid program id.*/
            status = DP_API_STATUS_NO_DATA;
            DP_LOG_WARN(("program id is not found for show id:%s",show_id));
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DP_LOG_ERROR(("ExecSQL: Exec failed with status:%d err_msg:[%s]",sqlite_status,sqlite3_errmsg(pvrdb_sql_handle)));
            status = DP_API_STATUS_NOT_OK;
        }

    }while(false);

    if (sql_prep_stmt != NULL)
    {
       /* finalize the sql statement to avoid resource leaks issue */
       sqlite_status = sqlite3_finalize(sql_prep_stmt);
       sql_prep_stmt = NULL;
    }

    if(pvrdb_sql_handle)
    {
        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER,pvrdb_sql_handle);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_UpdateShowID
 *****************************************************************************/
 /*!
 *  \brief          This api used to update given show id in planner/signup db for the respective given program/signup id
 *
 *  \param[IN]      dpp_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table show id needs to be inserted
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *  \param[IN]      prog_id - program id/signup id which is present in planner/signup db
 *
 *  \param[IN]      show_id - which is to be updated in planner/signup db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_UpdateShowID(DP_PVR_DB_TYPE dpp_table_type, ULONG program_id, uint8_t* show_id)
{
    UBYTE sql_query[PVR_QUERY_SIZE_256] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT  query_length = 0;
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_PLANNER;

    DP_DECLARE_FUNCTION("DPPPVR_API_UpdateShowID");
    DP_LOG_FN_ENTRY();

    if( ((dpp_table_type == DP_PVR_DB_TYPE_PLANNER) &&(DBP_INVALID_PROGRAM_ID == program_id)) ||
        ((dpp_table_type == DP_PVR_DB_TYPE_SIGNUP) && (DBP_INVALID_SIGNUP_ID == program_id)) ||
        (NULL == show_id))
    {
        DP_LOG_ERROR(("invalid params..program_id:0x%x show_id:0x%x",program_id, show_id));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if((DP_PVR_DB_TYPE_PLANNER != dpp_table_type) && (DP_PVR_DB_TYPE_SIGNUP != dpp_table_type))
    {
        DP_LOG_ERROR(("invalid delete_table_type passed value:0x%x",dpp_table_type));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memset_s(sql_query, PVR_QUERY_SIZE_256, 0x00, PVR_QUERY_SIZE_256);

        if(DP_PVR_DB_TYPE_PLANNER == dpp_table_type)
        {
            query_length += sprintf((char *)(sql_query + query_length),
                                            "UPDATE PLANNER SET ShowId='%s' WHERE PrgId =%lu ", show_id, program_id);
        }
        else
        {
            db_type = PVRDB_DB_TYPE_SIGNUP;
            query_length += sprintf((char *)(sql_query + query_length),
                                            "UPDATE SIGNUP SET ShowId='%s' WHERE AutoID =%lu ", show_id, program_id);
        }
        DP_LOG_INFO1(("update sql_query:%s", sql_query));

        status = DP_DB_UpdateDBProperties(db_type, sql_query);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_InsertIntoDeletedTable
 *****************************************************************************/
 /*!
 *  \brief          This api used to insert given data( mentioned in delete_table_prop)
 *
 *  \param[IN]      delete_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table data needs to be inserted into deleted table
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *
 *  \param[IN]      delete_table_prop- properties will be inserted into DELETED TABLE based on DBP_DB_TYPE
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_InsertIntoDeletedTable(DP_PVR_DB_TYPE delete_table_type, void *delete_table_prop)
{
    UBYTE sql_query[PVR_QUERY_SIZE_256] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DP_PVR_PLANNER_DELETE_TABLE_PROPS   *planner_del_prop = NULL;
    DP_PVR_SIGNUP_DELETE_TABLE_PROPS    *signup_del_prop = NULL;
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_PLANNER;
    USHORT  query_length = 0;

    DP_DECLARE_FUNCTION("DPPPVR_API_InsertIntoDeletedTable");
    DP_LOG_FN_ENTRY();

    do
    {
        if(NULL == delete_table_prop)
        {
            DP_LOG_ERROR(("invalid params..delete_table_prop:0x%x", delete_table_prop));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if((DP_PVR_DB_TYPE_PLANNER != delete_table_type) && (DP_PVR_DB_TYPE_SIGNUP != delete_table_type))
        {
            DP_LOG_ERROR(("invalid delete_table_type passed value:0x%x", delete_table_type));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        memset_s(sql_query, PVR_QUERY_SIZE_256, 0x00, PVR_QUERY_SIZE_256);

        if(DP_PVR_DB_TYPE_PLANNER == delete_table_type)
        {
            planner_del_prop = (DP_PVR_PLANNER_DELETE_TABLE_PROPS *)delete_table_prop;

            if(DBP_INVALID_PROGRAM_ID == planner_del_prop->program_id)
            {
                DP_LOG_ERROR(("invalid pgm id passed db_type:0x%x",delete_table_type));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            query_length += sprintf((char *)(sql_query + query_length),
                                                "INSERT INTO DELETED (PrgId) VALUES (%lu)", planner_del_prop->program_id);
        }
        else
        {
            signup_del_prop = (DP_PVR_SIGNUP_DELETE_TABLE_PROPS *)delete_table_prop;

            if(DBP_INVALID_SIGNUP_ID == signup_del_prop->signup_hdl)
            {
                DP_LOG_ERROR(("invalid signup hdl passed db_type:0x%x",delete_table_type));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            query_length += sprintf((char *)(sql_query + query_length),
                                                "INSERT INTO DELETED (SgnHdl,SrsId,ShowId) VALUES (%lu,%lu,'%s')",
                                                signup_del_prop->signup_hdl,
                                                signup_del_prop->series_id,
                                                signup_del_prop->show_id);
            db_type = PVRDB_DB_TYPE_SIGNUP;
        }

        DP_LOG_INFO1(("insert deleted table db_type:%u query:%s", db_type, sql_query));
        status = DP_DB_UpdateDeleteTableProp(db_type, sql_query);

    }while(false);

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetAllDeleteTableItems
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve all deleted table content from planner/signup db
 *                  This generic api populate deleted table content into delete_table_array.
 *
 *  \param[IN]      delete_table_type - on which table we need deleted table content
 *
 *  \param[IN]      delete_table_array - deleted table content will be filled in this.
 *
 *  \param[IN]      max_array_items - max buffer size of delete_table_array
 *
 *  \param[OUT]     filled_items_count - valid data filled in delete_table_array
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetAllDeleteTableItems(
                            DP_PVR_DB_TYPE delete_table_type, void *delete_table_array, ULONG max_array_items, ULONG *filled_items_count)
{
    UBYTE sql_query[PVR_QUERY_SIZE_256] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_PLANNER;
    USHORT  query_length = 0;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    DPP_DELETE_TABLE_ITEMS_SQL_CB deleted_item_sql_cb = {0};
    int sqlite_status_err = 0 ;
    sqlite3_callback sqlite_clbk = NULL;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetAllDeleteTableItems");
    DP_LOG_FN_ENTRY();

    do
    {
        if( (NULL == delete_table_array) || (max_array_items <= 0 ) || (NULL == filled_items_count))
        {
            DP_LOG_ERROR(("invalid params..delete_table_prop:0x%x max_array_items:%u filled_items_count:0x%x",
                                                            delete_table_array, max_array_items, filled_items_count));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if((DP_PVR_DB_TYPE_PLANNER != delete_table_type) && (DP_PVR_DB_TYPE_SIGNUP != delete_table_type))
        {
            DP_LOG_ERROR(("invalid delete_table_type passed value:0x%x", delete_table_type));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        *filled_items_count = 0U;

        if(DP_PVR_DB_TYPE_PLANNER == delete_table_type)
        {
            deleted_item_sql_cb.delete_table_items = (DP_PVR_PLANNER_DELETE_TABLE_PROPS *)delete_table_array;
            deleted_item_sql_cb.max_planner_del_item_size = max_array_items;
            query_length += sprintf((char *)(sql_query + query_length),"SELECT PrgId from DELETED");
            sqlite_clbk = GetPlannerDeleteTableItemsSqlCB;
        }
        else
        {
            deleted_item_sql_cb.delete_table_items = (DP_PVR_SIGNUP_DELETE_TABLE_PROPS *)delete_table_array;
            deleted_item_sql_cb.max_planner_del_item_size = max_array_items;

            query_length += sprintf((char *)(sql_query + query_length),"SELECT * from DELETED");
            db_type = PVRDB_DB_TYPE_SIGNUP;
            sqlite_clbk = GetSignupDeleteTableItemsSqlCB;
        }

        /* acquire read handle */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(db_type, DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PVR DB Read handle is unavailable pvrdb_sql_handle:0x%x", pvrdb_sql_handle));
            break;
        }

        sqlite_status_err = sqlite3_exec(
                                    pvrdb_sql_handle->db_read_handle,
                                    sql_query,
                                    sqlite_clbk,
                                    &deleted_item_sql_cb,
                                    NULL);

        DP_LOG_INFO1(("deleted table db_type:%u query:%s sqlite_status_err:%u", db_type, sql_query, sqlite_status_err));

        if(SQLITE_OK != sqlite_status_err)
        {
            DP_LOG_ERROR(("failed to retrieve deleted table items db_type:%u query:%s, sqlite_status_err:%d",
                                                                            db_type, sql_query, sqlite_status_err));
            status = DP_API_STATUS_NO_DATA;
        }
        else
        {
            status = DP_API_STATUS_OK;
            /* fill the result count to caller */
            *filled_items_count = deleted_item_sql_cb.filled_item_count;
        }

    }while(false);

    if(pvrdb_sql_handle)
    {
        DP_DB_ReleaseReadHandle(db_type, pvrdb_sql_handle);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetSignupInfoFromSignupID
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve required signup.db entries based on given signup ID
 *                  This generic api populate columns present in sql query "SQL_STMT_RETRIEVE_SIGNUP_PROP" and
 *                  client can use what are all required and client can add also
 *
 *  \param[IN]      signup_id - program id which is present in signup.db. Based on this, details will be extraced
 *
 *  \param[OUT]     signup_info - data copied from signup.db which are mentioned in SQL_STMT_RETRIEVE_SIGNUP_PROP query
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetSignupInfoFromSignupID(ULONG signup_id, DP_PVR_SIGNUP_PROPS_VALUES *signup_info)
{
    const char* sql_stmt =  SQL_STMT_RETRIEVE_SIGNUP_PROP;
    const int16_t bind_index = 1;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *sql_prep_stmt = NULL;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    UBYTE   *text_field = NULL;
    USHORT  src_str_length = 0;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetSignupInfoFromSignupID");
    DP_LOG_FN_ENTRY();

    do
    {
        if((DBP_INVALID_SIGNUP_ID == signup_id)|| (NULL == signup_info))
        {
            DP_LOG_ERROR(("invalid params..program_id:0x%x signup_info:0x%x ",signup_id, signup_info));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* acquire read handle */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_SIGNUP, DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PVR DB Read handle is unavailable pvrdb_sql_handle:0x%x", pvrdb_sql_handle));
            break;
        }

        if(SQLITE_OK != DP_SQLITE3_PREPARE_V2(pvrdb_sql_handle->db_read_handle, sql_stmt,-1,&sql_prep_stmt, NULL))
        {
            DP_LOG_ERROR(("Error while preparing query :ERROR[%s]\n sql_stmt[%s]",
                                             sqlite3_errmsg(pvrdb_sql_handle),sql_stmt));
            break;
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_prep_stmt, bind_index, signup_id)))
        {
            DP_LOG_ERROR(("sqlite3_bind_int(stmt handle: 0x%08X failed with 0x%08X signup_id:%lu",
                                                                        sql_prep_stmt,
                                                                        sqlite_status,
                                                                        signup_id));
            break;
        }

        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_prep_stmt)))
        {
            DP_LOG_INFO1(("step successful for signup_id:%u to get signup properties",signup_id));

            signup_info->sync_flags = sqlite3_column_int(sql_prep_stmt, DP_PVR_SELECT_SIGNUP_PROP_SYNC_FLAGS);

            signup_info->series_id = 0;

            src_str_length = sqlite3_column_bytes(sql_prep_stmt, DP_PVR_SELECT_SIGNUP_PROP_CRID);

            /* retrieve crid from db */
            text_field = (UBYTE *)sqlite3_column_text(sql_prep_stmt, DP_PVR_SELECT_SIGNUP_PROP_CRID);
            RetrieveSeriesIDFromCRID(text_field, src_str_length, &(signup_info->series_id));

            /* retrieve show id from db */
            text_field = (UBYTE *)sqlite3_column_text(sql_prep_stmt, DP_PVR_SELECT_SIGNUP_PROP_SHOW_ID);
            (void)RetrieveStringResult(text_field, sql_prep_stmt,
                                    DP_PVR_SELECT_SIGNUP_PROP_SHOW_ID, DP_PVR_PLANNER_SHOW_ID_LEN, signup_info->show_id);

            DP_LOG_INFO1(("signup Result sync_flags:%lu show_id:%s series_id:%u",
                                            signup_info->sync_flags,
                                            signup_info->show_id,
                                            signup_info->series_id));

            status = DP_API_STATUS_OK;
        }
        else if (SQLITE_DONE == sqlite_status)
        {
            /* SIGNUP table is empty or we are trying with invalid signup id.*/
            status = DP_API_STATUS_NO_DATA;
            DP_LOG_WARN(("signup details not found for signup id:%lu",signup_id));
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DP_LOG_ERROR(("ExecSQL: Exec failed with status:%d err_msg:[%s]",sqlite_status,sqlite3_errmsg(pvrdb_sql_handle)));
            status = DP_API_STATUS_NOT_OK;
        }

    }while(false);

    if (sql_prep_stmt != NULL)
    {
       /* finalize the sql statement to avoid resource leaks issue */
       sqlite_status = sqlite3_finalize(sql_prep_stmt);
       sql_prep_stmt = NULL;
    }

    if(pvrdb_sql_handle)
    {
        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_SIGNUP,pvrdb_sql_handle);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPPVR_API_GetLocatedProgramInfo(DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, ULONG prog_id)
{
    return DP_API_STATUS_OK;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_DeleteFromDeletedTable
 *****************************************************************************/
 /*!
 *  \brief          This api used to delete given entries from  mentioned in table (delete_table_type)
 *
 *  \param[IN]      delete_table_type - DP_PVR_DB_TYPE -  Table Selection, on which table data needs to be inserted into deleted table
 *                                                  ( whether DP_PVR_DB_TYPE_PLANNER or DP_PVR_DB_TYPE_SIGNUP)
 *
 *  \param[IN]      delete_table_prop- properties will be deleted from DELETED TABLE based on DBP_DB_TYPE
 *
 *  \param[IN]      no_of_items- no of items to be deleted from DELETED table of planner/signup db
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_DeleteFromDeletedTable(DP_PVR_DB_TYPE delete_table_type, void *delete_table_prop, ULONG no_of_items)
{
    UBYTE sql_query[PVR_QUERY_SIZE_256] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBP_DB_TYPE db_type = PVRDB_DB_TYPE_PLANNER;
    USHORT  query_length = 0;

    DP_DECLARE_FUNCTION("DPPPVR_API_DeleteFromDeletedTable");
    DP_LOG_FN_ENTRY();

    do
    {
        if(NULL == delete_table_prop)
        {
            DP_LOG_ERROR(("invalid params..delete_table_prop:0x%x", delete_table_prop));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if((DP_PVR_DB_TYPE_PLANNER != delete_table_type) && (DP_PVR_DB_TYPE_SIGNUP != delete_table_type))
        {
            DP_LOG_ERROR(("invalid delete_table_type passed value:0x%x", delete_table_type));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length),"DELETE from DELETED");

        if(DP_PVR_DB_TYPE_SIGNUP == delete_table_type)
        {
            db_type = PVRDB_DB_TYPE_SIGNUP;
        }

        DP_LOG_INFO1(("Delete deleted table db_type:%u query:%s", db_type, sql_query));
        status = DP_DB_UpdateDeleteTableProp(db_type, sql_query);

    }while(false);

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPPPVR_API_GetPlannerInfoByRecordingStatus
 *****************************************************************************/
 /*!
 *  \brief          This api used to retrieve list of program id using given list of filters present in planner_params
 *
 *  \param[IN/OUT]  planner_params - structure contains list of query filters and also output buffer
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPPPVR_API_GetPlannerInfoByRecordingStatus(DP_PVR_PLANNER_QUERY_PARAMS *planner_params)
{
    UBYTE sql_stmt[PVR_QUERY_SIZE_512] = {'\0'};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int32_t sqlite_status = SQLITE_ERROR;
    PVRDB_SQL_HANDLE* pvrdb_sql_handle = NULL;
    DBP_BOOKING_STATUS dbp_booking_status = DBP_BOOKING_STATUS_ILLEGAL;
    NDS_TIME    evt_time    = {0};
    ULONG   total_events_end_time = 0;
    USHORT  query_length = 0;
    USHORT  loop_index = 0;
    BOOLEAN is_valid_record_query_added = FALSE;

    DP_DECLARE_FUNCTION("DPPPVR_API_GetPlannerInfoByRecordingStatus");
    DP_LOG_FN_ENTRY();

    do
    {
        if((NULL == planner_params)|| (NULL == planner_params->planner_pgm_list) || (planner_params->max_planner_items <= 0))
        {
            DP_LOG_ERROR(("invalid params..planner_pgm_list:0x%x planner_pgm_list:0x%x max_array_items:%u",
                                            planner_params,
                                            planner_params->planner_pgm_list,
                                            planner_params->max_planner_items));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        query_length += sprintf((char *)(sql_stmt + query_length), SQL_STMT_RETRIEVE_PROGRAMID);

        for(loop_index = 0; loop_index < planner_params->no_of_record_status; ++loop_index)
        {
            if( (dbp_booking_status = MapDPPRecordStausToDBPStatus(planner_params->record_status_list[loop_index])) &&
                (dbp_booking_status != DBP_BOOKING_STATUS_ILLEGAL))
            {
                /* start with '(' as user might have given many recording booking status as filter */
                if(!is_valid_record_query_added)
                {
                    query_length += sprintf((char *)(sql_stmt + query_length), " (" );
                }
                /* add sql statement "AND" if there is mulitple valid filters are present */
                if(is_valid_record_query_added)
                {
                    /* we need program ids where its recording status is BOOKED/STARTING/RECORDING/ENDING.
                     * So, we are keeping 'OR' here */
                    query_length += sprintf((char *)(sql_stmt + query_length), " OR" );
                }

                query_length += sprintf((char *)(sql_stmt + query_length), " RcBoSt = %u", dbp_booking_status);
                is_valid_record_query_added = TRUE;
            }
        }

        /* ends recording booking filters with ')' */
        if(is_valid_record_query_added)
        {
            query_length += sprintf((char *)(sql_stmt + query_length), " )" );
        }

        if(planner_params->sync_flag_mask != 0U)
        {
            /* add sql statement "AND" if there is mulitple valid filters are present */
            if(is_valid_record_query_added)
            {
                query_length += sprintf((char *)(sql_stmt + query_length), " AND" );
            }
            query_length += sprintf((char *)(sql_stmt + query_length), " SyncFlags = %u", planner_params->sync_flag_mask);
            is_valid_record_query_added = TRUE;
        }

        /* event start time can be negative also to get event status from current time to past */
        if(planner_params->query_all_events_time_from_cur_time != 0U)
        {
            /* get current time */
            (void)APIGetUtcNdsCurrentTime(&evt_time);

            (void)APINdsTimeToAnsiTimeType(&evt_time, &total_events_end_time);
            DP_LOG_INFO1(("Current time :%u", total_events_end_time));

            /* add user configured time with current time */
            (void)APIAddSecondsToNdsTime(&evt_time, (planner_params->query_all_events_time_from_cur_time * 60 ));

            (void)APINdsTimeToAnsiTimeType(&evt_time, &total_events_end_time);

            DP_LOG_INFO1(("After adding configure time :%u", total_events_end_time));

            /* add sql statement "AND" if there is mulitple valid filters are present */
            if(is_valid_record_query_added)
            {
                query_length += sprintf((char *)(sql_stmt + query_length), " AND" );
            }
            /* getting events from positive side from current time */
            if( planner_params->query_all_events_time_from_cur_time > 0)
            {
                query_length += sprintf((char *)(sql_stmt + query_length), " (ESTime <= %u ) ", total_events_end_time);
            }
            else
            {
                /* getting events from negative side from current time */
                query_length += sprintf((char *)(sql_stmt + query_length), " (ESTime >= %u ) ", total_events_end_time);
            }
        }

        /* use limit query based on given max_planner_items in buffer for fast fetching purpose */
        if(planner_params->max_planner_items != 0U)
        {
            query_length += sprintf((char *)(sql_stmt + query_length), " limit %u ", planner_params->max_planner_items);
        }

        DP_LOG_INFO1(("select planner pgm sql_query:%s query_length:%u", sql_stmt, query_length));

        /* acquire read handle */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
        if (NULL == pvrdb_sql_handle || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PVR DB Read handle is unavailable pvrdb_sql_handle:0x%x", pvrdb_sql_handle));
            break;
        }

        planner_params->filled_items_count = 0;

        sqlite_status = sqlite3_exec(
                                    pvrdb_sql_handle->db_read_handle,
                                    sql_stmt,
                                    GetPlannerInfoSqlCB,
                                    planner_params,
                                    NULL);

        DP_LOG_INFO1(("planner table query:%s sqlite_status:%u", sql_stmt, sqlite_status));

        if(SQLITE_OK != sqlite_status)
        {
            DP_LOG_ERROR(("failed to retrieve planner table items query:%s, sqlite_status:%d",
                                                                                        sql_stmt, sqlite_status));
            status = DP_API_STATUS_NOT_OK;
        }
        else if(planner_params->filled_items_count == 0)
        {
            DP_LOG_ERROR(("No data in planner db query:%s, sqlite_status:%d", sql_stmt, sqlite_status));
            status = DP_API_STATUS_NO_DATA;
        }
        else
        {
            status = DP_API_STATUS_OK;
        }

    }while(false);

    if(pvrdb_sql_handle)
    {
        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvrdb_sql_handle);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS RetrieveStringResult(
                        UBYTE* text_field, sqlite3_stmt *sql_prep_stmt, ULONG column_index,ULONG max_text_len, UBYTE* dest_prop)
{
    USHORT  str_length = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("RetrieveStringResult");
    DP_LOG_FN_ENTRY();

    if (NULL != text_field)
    {
        DP_LOG_INFO1(("text_field[%s] column_index:%u",text_field, column_index));

        str_length = sqlite3_column_bytes(sql_prep_stmt, column_index);
        str_length = (str_length >= max_text_len) ? (max_text_len - 1) : str_length;

        if(EOK == memcpy_s(dest_prop, max_text_len,text_field, str_length))
        {
            dest_prop[str_length] = '\0';
            DP_LOG_INFO1(("Result: dest_prop[%s] length[%d]", dest_prop, str_length));
            status = DP_API_STATUS_OK;
        }
        else
        {
            DP_LOG_ERROR(("memcpy failed max_text_len:%u str_length:%u",max_text_len,str_length));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        DP_LOG_ERROR(("sqlite3_column_text returns NULL"));
        status = DP_API_STATUS_NOT_OK;
    }

    DP_LOG_FN_EXIT(status);
    return(status);
}

static int GetPlannerDeleteTableItemsSqlCB(DPP_DELETE_TABLE_ITEMS_SQL_CB *delete_table_info, int argc, char** argv, char** azColName)
{
    DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_del_prop = delete_table_info->delete_table_items;

    DP_DECLARE_FUNCTION("GetPlannerDeleteTableItemsSqlCB");
    DP_LOG_FN_ENTRY();

    if ( (delete_table_info->filled_item_count < delete_table_info->max_planner_del_item_size) &&
         ( NULL != planner_del_prop))
    {
        planner_del_prop[delete_table_info->filled_item_count].program_id = (ULONG)(DB_UTIL_Atoi((argv[0])));

        DP_LOG_INFO1(("Deleted planner pgm:%u", planner_del_prop[delete_table_info->filled_item_count].program_id));

        ++delete_table_info->filled_item_count;
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static int GetSignupDeleteTableItemsSqlCB(DPP_DELETE_TABLE_ITEMS_SQL_CB *delete_table_info, int argc, char** argv, char** azColName)
{
    DP_PVR_SIGNUP_DELETE_TABLE_PROPS *signup_del_prop = delete_table_info->delete_table_items;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("GetSignupDeleteTableItemsSqlCB");
    DP_LOG_FN_ENTRY();

    if( (delete_table_info->filled_item_count < delete_table_info->max_planner_del_item_size) &&
        ( NULL != signup_del_prop))
    {
        signup_del_prop[delete_table_info->filled_item_count].signup_hdl= (ULONG)(DB_UTIL_Atoi((argv[0])));
        signup_del_prop[delete_table_info->filled_item_count].series_id = (ULONG)(DB_UTIL_Atoi((argv[1])));

        if(argv[2] != NULL )
        {
            if(EOK == memcpy_s(signup_del_prop[delete_table_info->filled_item_count].show_id,
                               DP_PVR_PLANNER_SHOW_ID_LEN,
                               argv[2],
                               DP_PVR_PLANNER_SHOW_ID_LEN))
            {
                ++delete_table_info->filled_item_count;
                status = DP_API_STATUS_OK;
            }
        }

        DP_LOG_INFO1(("Deleted signup hdl:%u series id:%u  showid:%s",
                        signup_del_prop[delete_table_info->filled_item_count].signup_hdl,
                        signup_del_prop[delete_table_info->filled_item_count].series_id,
                        signup_del_prop[delete_table_info->filled_item_count].show_id));
    }

    DP_LOG_FN_EXIT(status);
    return 0;
}

static SYSTEM_STATUS RetrieveSeriesIDFromCRID(UBYTE* text_field, USHORT  src_str_length, ULONG *series_id)
{
    USHORT  str_length = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int compare_res = 0;

    DP_DECLARE_FUNCTION("RetrieveSeriesIDFromCRID");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("RetrieveSeriesIDFromCRID text_field:%s", text_field));

    if(NULL != text_field)
    {
        DP_LOG_INFO1(("RetrieveSeriesIDFromCRID text_field:%s src_str_length:%u", text_field, src_str_length));

        if( (EOK == strncmp_s(text_field, src_str_length, DP_CRID_SERIES_START, DP_CRID_SERIES_LENGTH, &compare_res)) &&
            (0 == compare_res))
        {
            sscanf( (text_field + DP_CRID_SERIES_LENGTH),"%lu", series_id);
            status = DP_API_STATUS_OK;
            DP_LOG_INFO1(("RetrieveSeriesIDFromCRID series_id:%u", *series_id));
        }
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static DBP_BOOKING_STATUS MapDPPRecordStausToDBPStatus(DP_PVR_RECORDING_STATUS record_status)
{
    DBP_BOOKING_STATUS dbp_booking_status = DBP_BOOKING_STATUS_ILLEGAL;

    DP_DECLARE_FUNCTION("MapDPPRecordStausToDBPStatus");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("MapDPPRecordStausToDBPStatus record_status:%u", record_status));

    switch(record_status)
    {
        case DP_PVR_RECORDING_STATUS_BOOKED :
            dbp_booking_status = DBP_BOOKING_STATUS_BOOKED;
            break;

        case DP_PVR_RECORDING_STATUS_STARTING :
            dbp_booking_status = DBP_BOOKING_STATUS_STARTING;
            break;

        case DP_PVR_RECORDING_STATUS_IN_PROGRESS :
            dbp_booking_status = DBP_BOOKING_STATUS_IN_PROGRESS;
            break;

        case DP_PVR_RECORDING_STATUS_ENDING :
            dbp_booking_status = DBP_BOOKING_STATUS_ENDING;
            break;

        case DP_PVR_RECORDING_STATUS_ENDED :
            dbp_booking_status = DBP_BOOKING_STATUS_ENDED;
            break;

        default:
            DP_LOG_ERROR(("invalid record_status passed:%u", record_status));
            break;
    }

    DP_LOG_FN_EXIT(dbp_booking_status);
    return dbp_booking_status;
}

static int GetPlannerInfoSqlCB(DP_PVR_PLANNER_QUERY_PARAMS *planner_info, int argc, char** argv, char** azColName)
{
    DP_DECLARE_FUNCTION("GetPlannerInfoSqlCB");
    DP_LOG_FN_ENTRY();

    if(planner_info->filled_items_count < planner_info->max_planner_items)
    {
        planner_info->planner_pgm_list[planner_info->filled_items_count].program_id = (ULONG)(DB_UTIL_Atoi((argv[0])));

        DP_LOG_INFO1(("planner pgm id:%u",
                        planner_info->planner_pgm_list[planner_info->filled_items_count].program_id));

        ++planner_info->filled_items_count;
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}


