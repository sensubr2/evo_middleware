/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref.c
*  Author              : Vamsi Uppu
*
*  Description         : This file provides the interfaces required to the out side modules
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include "stdlib.h"

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "vws_json.h"
#include "vwss_util.h"

/* LPS includes */
#include "lpsapi_common.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Data Provider includes*/
#include "dp_query.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dpp_service_api.h"
#include "dp_db_util.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#endif


#define NUM_PROPS_EVENT_STATUS_INFO (3)


#include "memcfg.h"


/************************** defines *****************************/

typedef enum _REF_BOOK_INFO_BIND_INDEX_
{
    REF_BOOK_INFO_BIND_INDEX_SHW_ITM = 1,
    REF_BOOK_INFO_BIND_INDEX_DELETD,
    REF_BOOK_INFO_BIND_INDEX_INSTANCE_ID,
    REF_BOOK_INFO_BIND_INDEX_PRG_ID,
    REF_BOOK_INFO_BIND_INDEX_SIGNUP_HANDLE_ID,

    REF_BOOK_INFO_BIND_INDEX_LAST_VALUE
} REF_BOOK_INFO_BIND_INDEX;


/**************************Static functions*****************************/
static SYSTEM_STATUS FillBookingInfo( DPA_JSON_REF_PLANNER_INFO *planner_info,
                                   sqlite3_stmt *prepared_stmt);

static BOOLEAN IsValidInstanceID(ULONG instance_id, DBP_DB_TYPE *db_type);

static int ResultCountClbk(void* pArg, int argc, char** argv, char** azColName);

static SYSTEM_STATUS FillServiceInfoJSONData(
                    VWS_JSON_Context_t *json_resp, sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS FillPlannerInfo(
                    DPA_JSON_REF_PLANNER_INFO *planner_info, sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS FillSignupValidationInfo(
                    DPA_JSON_REF_SIGNUP_INFO *signup_info, sqlite3_stmt *prepared_stmt);

static SYSTEM_STATUS FillReminderInfo(
                    DPA_JSON_REF_PLANNER_INFO *planner_info, sqlite3_stmt *prepared_stmt);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetTranscodeDataFromTranscodeID(ULONG transcode_id, DPA_JSON_REF_TRANSCODE_DATA_FIELD *trans_data);
static int TranscodeDataClbk(void* pArg, int argc, char** argv, char** azColName);
#endif

static int RecStateClbk(void* pArg, int argc, char** argv, char** azColName);

static SYSTEM_STATUS FillReminderBookingInfo( DPA_JSON_REF_PLANNER_INFO *planner_info,
                                   sqlite3_stmt *prepared_stmt);


#ifdef ENABLE_SYNC_AND_GO
/*********************external functions*****************************/
/*****************************************************************************
* Function Name : DPA_JSON_REF_Transcode_Planner_GetInfo()
* Description   :  Gets the transcodebooking schema Info as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Transcode_Planner_GetInfo(DPA_JSON_REF_TRANSCODE_PLANNER_INFO *planner_info)
{
    REF_LIB_JSON_RESPONSE_CB json_cbk = {0};
    REF_LIB_REQUEST_PARAMS req_params = {{0}};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    PVRDB_SQL_HANDLE* sql_handle = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Transcode_Planner_GetInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    json_cbk.ref_lib_req_params = &req_params;
    json_cbk.prgId = planner_info->transcode_id;
    json_cbk.json_response = planner_info->json_resp;

    sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
    if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("pvr db handle is null"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        return status;
    }
    json_cbk.sql_handle = sql_handle;

    status = DPA_JSON_ExecuteRefLibTranscodeBookingDataSQLQuery(&json_cbk, EMD_TRANSCODE_PROP_TRANSCODEID);

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, sql_handle);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetSeriesTranscodeInfo()
* Description   :  Gets the series transcodebooking schema values and list as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetSeriesTranscodeInfo(
                        DPA_JSON_REF_TRANSCODE_PLANNER_INFO *transcode_info)
{
    REF_LIB_JSON_RESPONSE_CB json_cbk = {0};
    REF_LIB_REQUEST_PARAMS req_params = {{0}};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    PVRDB_SQL_HANDLE* sql_handle = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetSeriesTranscodeInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if((transcode_info == NULL) || (transcode_info->json_resp == NULL))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid i/p params "));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        json_cbk.ref_lib_req_params = &req_params;
        json_cbk.prgId = transcode_info->transcode_id;
        json_cbk.json_response = transcode_info->json_resp;

        sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_SIGNUP, DBP_GetCurrentSystemMode());
        if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("trans signup handle is null"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            return status;
        }
        json_cbk.sql_handle = sql_handle;

        status = DPA_JSON_ExecuteRefLibSeriesTranscodeDataQuery(
                        &json_cbk, EMD_TRANS_SIGNUP_PROP_TRANS_ID);

        DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_SIGNUP, sql_handle);
    } while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetTranscodeStateFromTranscodeID()
* Description   :  Gets the transcodebooking status for a transcode booking
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetTranscodeStateFromTranscodeID(ULONG transcode_id, ULONG *transcode_status)
{
    SYSTEM_STATUS status = DP_API_STATUS_SUCCESS_NO_DATA;
    DPA_JSON_REF_TRANSCODE_DATA_FIELD trans_data = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetTranscodeStateFromTranscodeID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (transcode_status == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    status = GetTranscodeDataFromTranscodeID(transcode_id, &trans_data);
    if (status == DP_API_STATUS_OK)
    {
        /*if transcode error is set return booking status illegal otherwise take
         from transcoding state */
        *transcode_status = (trans_data.trans_err)? E_XTRANSCODE_BOOKING_STATUS_ILLEGAL :
            trans_data.trans_state;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetTranscodeProfileFromInstanceID()
* Description   :  Gets the transcodebooking profile for a transcode booking
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetTranscodeProfileFromInstanceID(ULONG transcode_id, ULONG *profile_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_SUCCESS_NO_DATA;
    DPA_JSON_REF_TRANSCODE_DATA_FIELD trans_data = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetTranscodeProfileFromInstanceID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (NULL == profile_id)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    status = GetTranscodeDataFromTranscodeID(transcode_id, &trans_data);
    if (status == DP_API_STATUS_OK)
    {
        *profile_id = trans_data.trans_profile;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
        return status;
    }

static SYSTEM_STATUS GetTranscodeDataFromTranscodeID(ULONG transcode_id, DPA_JSON_REF_TRANSCODE_DATA_FIELD *trans_data)
{
    SYSTEM_STATUS status = DP_API_STATUS_SUCCESS_NO_DATA;
    UBYTE *sql_query = NULL;
    USHORT query_length = 0;
    PVRDB_SQL_HANDLE* sql_handle = NULL;

    DIAG_DECLARE_FUNCTION(("GetTranscodeDataFromTranscodeID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_TRANSCODE, DBP_GetCurrentSystemMode());
    if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("pvr db handle is null"));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    if (NULL == (sql_query = (UBYTE *)DPA_JSON_Malloc(PVR_QUERY_SIZE_256)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("memory allocation for sql_query buffer failed"));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    query_length += sprintf((char *)(sql_query + query_length), "SELECT ");
    query_length += sprintf((char *)(sql_query + query_length), "%s, ", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
    query_length += sprintf((char *)(sql_query + query_length), "%s, ", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE));
    query_length += sprintf((char *)(sql_query + query_length), "%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_PROFILE));
    query_length += sprintf((char *)(sql_query + query_length), " FROM %s", TRANS_TABLE_NAME);
    query_length += sprintf((char *)(sql_query+query_length), " WHERE %s = %ld ", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID), transcode_id);

    if(SQLITE_OK != sqlite3_exec(sql_handle->db_read_handle,
                                    (const char*)sql_query,
                                    (void *)TranscodeDataClbk,
                                    (void *)trans_data,
                                    NULL))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
                    ("sqlite3_exec() Failed. Reason [%s]",
                    sqlite3_errmsg(sql_handle->db_read_handle)));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    if(sql_query != NULL)
    {
        DPA_JSON_Free(sql_query);
        sql_query = NULL;
    }
    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_TRANSCODE, sql_handle);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

static int TranscodeDataClbk(void* pArg, int argc, char** argv, char** azColName)
{
    USHORT column_index = 0;
    DPA_JSON_REF_TRANSCODE_DATA_FIELD *transcode_data = (DPA_JSON_REF_TRANSCODE_DATA_FIELD *)pArg;

    DIAG_DECLARE_FUNCTION(("TranscodeSateClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            switch(column_index)
            {
                case JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANS_ERR:
                    transcode_data->trans_err  = atoi(argv[column_index]);
                    break;
                case JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANSCODE_STATE:
                    transcode_data->trans_state = atoi(argv[column_index]);
                    break;
                case JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANSCODE_PROFILE:
                    transcode_data->trans_profile = atoi(argv[column_index]);
                    break;
                default:
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("Invalid Case COLUMN[%s]\n", azColName[column_index]));
                break;
            }
        }
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,SQLITE_OK);
    return SQLITE_OK;
}

#endif /*ENABLE_SYNC_AND_GO*/

/*****************************************************************************
* Function Name     : DPA_JSON_REF_Planner_GetRecordState()
* Description          : Get record state of a programme
* Returns               : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetRecordState(DPA_JSON_REF_PLANNER_REC_STATE *rec_state)
{
    sqlite3_callback        sqlite_clbk = RecStateClbk;
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    UBYTE                   *sql_query = NULL;
    USHORT                  query_length = 0;
    USHORT                  limit =1;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Planner_GetRecordState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do{

        if ((!rec_state) && (rec_state->prg_id == DBP_INVALID_PROGRAM_ID))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (NULL == (sql_query = (UBYTE *)DPA_JSON_Malloc(PVR_QUERY_SIZE_256)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("memory allocation for sql_query buffer failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        query_length += sprintf((char *)(sql_query + query_length), "SELECT ");
        query_length += sprintf((char *)(sql_query + query_length), "%s ", (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));
        query_length += sprintf((char *)(sql_query + query_length), "FROM %s ", (const char*)PLANNER_TABLE_NAME);
        query_length += sprintf((char *)(sql_query + query_length), "WHERE prgid = %d ", (int)(rec_state->prg_id));
        query_length += sprintf((char *)(sql_query + query_length), "AND ( %s = %d ) ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW), TRUE);
        query_length += sprintf((char *)(sql_query + query_length), (const char*) "LIMIT %d", limit);

        status = DPA_JSON_REF_Planner_ExecuteQuery(sql_query, sqlite_clbk, (void *)rec_state);
    }while(0);

    DPA_JSON_Free(sql_query);
    sql_query = NULL;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;

}

static int RecStateClbk(void* pArg, int argc, char** argv, char** azColName)
{
    DPA_JSON_REF_PLANNER_REC_STATE *rec_state = (DPA_JSON_REF_PLANNER_REC_STATE *)pArg;

    if(argv[0] != NULL)
    {
        rec_state->booking_status = atoi(argv[0]);
    }
    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetInfo()
* Description   :  Gets the Planner Info as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfo(
                                            DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    REF_PVR_SIGNUP_PREP_STMT_HANDLES *ref_pvr_signup_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Planner_GetInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!planner_info) || (!planner_info->json_resp) ||
        ((planner_info->prg_id <= 0) && (!planner_info->instance_id) && (planner_info->signup_handle_id <= 0)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_pvr_signup_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return DP_API_STATUS_NOT_OK;
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        prepared_stmt =
        ref_pvr_signup_prep_stmt_handle[handle_index].
        ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_BOOKING_INFO_FROM_ID];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (planner_info->is_show_item)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                            REF_BOOK_INFO_BIND_INDEX_SHW_ITM, 1))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (planner_info->is_not_deleted)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                REF_BOOK_INFO_BIND_INDEX_DELETD, 0))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (planner_info->instance_id)
        {
            if (SQLITE_OK != sqlite3_bind_text(prepared_stmt,
                            REF_BOOK_INFO_BIND_INDEX_INSTANCE_ID,
                            (const char *)planner_info->instance_id,
                            strnlen_s((const char *)planner_info->instance_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN),
                            SQLITE_TRANSIENT))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in sqlite3_bind_text  "));
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
            }
        }

        if(planner_info->prg_id > 0)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                REF_BOOK_INFO_BIND_INDEX_PRG_ID, planner_info->prg_id))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        /* In case of TBR Recurrance Daily/Weekdays, in order to fill Booking Info Json resp ,get planner info by
        matching SignupId (AutoId) and Signup Handle Id (SgnHdl) in Planner db */
        if(planner_info->signup_handle_id > 0)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                 REF_BOOK_INFO_BIND_INDEX_SIGNUP_HANDLE_ID, (int32_t)planner_info->signup_handle_id))
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        sqlite_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetInfo: Record does not exist in DB"));
                planner_info->content_available = 0;
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                if (DP_API_STATUS_OK != (status = FillBookingInfo(
                    planner_info, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error from FillBookingInfo STATUS[0x%x]", status));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }while(FALSE);

    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_PVR_SIGNUP_DB_HANDLE, handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfo(
                                            DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    REF_REMINDER_PREP_STMT_HANDLES *ref_reminder_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Reminder_GetInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!planner_info) || (!planner_info->json_resp) ||
        ((planner_info->prg_id <= 0) && (!planner_info->instance_id) && (planner_info->signup_handle_id <= 0)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_REMINDER_DB_HANDLE,
                                    (void **)&ref_reminder_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return DP_API_STATUS_NOT_OK;
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" HANDLE_INDEX[%d] is not valid",handle_index));
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("HANDLE_INDEX[%d] stmt:%s",handle_index,
            ref_reminder_prep_stmt_handle[handle_index].
        ref_reminder_prep_stmt_list[REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID]));

        prepared_stmt =
        ref_reminder_prep_stmt_handle[handle_index].
        ref_reminder_prep_stmt_list[REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (planner_info->instance_id)
        {
            if (SQLITE_OK != sqlite3_bind_text(prepared_stmt,1,
                            (const char *)planner_info->instance_id,
                            strnlen_s((const char *)planner_info->instance_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN),
                            SQLITE_TRANSIENT))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in sqlite3_bind_text  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if(planner_info->prg_id > 0)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,
                                ("planner_info->prg_id:%d ",planner_info->prg_id));
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                                              2, planner_info->prg_id))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        sqlite_status = sqlite3_step(prepared_stmt);

        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetInfo: Record does not exist in DB"));
                planner_info->content_available = 0;
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                if (DP_API_STATUS_OK != (status = FillReminderBookingInfo(
                    planner_info, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error from FillBookingInfo STATUS[0x%x]", status));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }while(FALSE);

    if (!REF_IS_HANDLE_NOT_VALID(handle_index) && 
                (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(REF_REMINDER_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetEventCount()
* Description   : Gets the episode count from planner with different input
*                 filter params
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetEventCount(
                            DPA_JSON_REF_GET_COUNT_FILTER_PARAMS *filter_params,
                            USHORT *episode_count)
{
    REF_PVR_SIGNUP_PREP_STMT_HANDLES *ref_pvr_signup_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    USHORT index = 0;
    USHORT bind_idx = 0;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Planner_GetEventCount"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!filter_params || !episode_count)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return status;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_pvr_signup_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return status;
    }
    else if (!REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        prepared_stmt =
        ref_pvr_signup_prep_stmt_handle[handle_index].
        ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_EPISODE_COUNT_FROM_FILTER_PARAMS];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            break;
        }

        /* binding srsid */
        if ((filter_params->srs_id) &&
            (SQLITE_OK != (sqlite_status = sqlite3_bind_int( prepared_stmt,
                DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_SRSID, filter_params->srs_id))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in sqlite3_bind_int for index[%d] --> [%d] status[%d]",
                DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_SRSID, filter_params->srs_id, sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_int( prepared_stmt, DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_FAILED,
                        filter_params->is_failed);
        if (SQLITE_OK != sqlite_status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in sqlite3_bind_int for index[%d] --> [%d] status[%d]",
                DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_FAILED, filter_params->is_failed, sqlite_status));
            break;
        }

        for (index = 0; index < DBP_BOOKING_STATUS_LAST; index++)
        {
            if (filter_params->record_status[index] > DBP_BOOKING_STATUS_ILLEGAL
                && filter_params->record_status[index] < DBP_BOOKING_STATUS_LAST)
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int( prepared_stmt,
                    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_1 + bind_idx,
                    filter_params->record_status[index])))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int for index[%d] --> [%d] status[%d]",
                        (DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_1 + bind_idx),
                        filter_params->record_status[index], sqlite_status));
                    break;
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Successul in sqlite3_bind_int for index[%d] --> [%d] status[%d]",
                        (DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_1 + bind_idx),
                        filter_params->record_status[index], sqlite_status));
                bind_idx++;
            }

        }

        sqlite_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetEpisodeCount: NO RECORDS FOUND"));
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                *episode_count = sqlite3_column_int(prepared_stmt, 0);
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetEpisodeCount: GOT EPISODE COUNT [%d]",
                            *episode_count));
                status = DP_API_STATUS_OK;
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_Planner_GetEpisodeCount : Step Failed "));
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);
    } while(FALSE);

    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    if (!REF_IS_HANDLE_NOT_VALID(handle_index) && 
                 (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(REF_PVR_SIGNUP_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetInfoForValidation()
* Description   : Gets the Planner Info from sql query and returns
*                 in the structure DPA_JSON_REF_PLANNER_INFO

* this function is used for only validations. so dont add any json formation
* in this api if any new fields are required as out put add it in structure
* DPA_JSON_REF_PLANNER_INFO and fill it.
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfoForValidation(
                                        DPA_JSON_REF_PLANNER_INFO *planner_info)
{

    REF_PVR_SIGNUP_PREP_STMT_HANDLES *ref_pvr_signup_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Planner_GetInfoForValidation"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!planner_info) || ((planner_info->prg_id <= 0) && (!planner_info->instance_id)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_pvr_signup_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return DP_API_STATUS_NOT_OK;
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        /* FillPlannerInfo is running in loop for all the results returned by the below query and finally returns the last record.
           This in effect over writes first record by the last one, resulting in unexpected behavior in case of duplicate records in DB.
           Hence, Query index REF_PREP_STMT_IDX_GET_PLANNER_ITEM_FROM_ID is modified to LIMIT the result to 1 record.
           Looping ove the result in FillPlannerInfo is not useful now and need to be removed after proper testing. */
        prepared_stmt =
        ref_pvr_signup_prep_stmt_handle[handle_index].
        ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_ITEM_FROM_ID];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (planner_info->is_show_item)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 1, 1))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
        if (planner_info->is_not_deleted)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 2, 0))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                     ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

         if(planner_info->instance_id)
        {
            if (SQLITE_OK != sqlite3_bind_text(prepared_stmt, 3,
                            (const char *)planner_info->instance_id,
                            strnlen_s((const char *)planner_info->instance_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN),
                            SQLITE_TRANSIENT))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_text  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if(planner_info->prg_id > 0)
        {
             if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 4, planner_info->prg_id))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        sqlite_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetInfoForValidation: Record does not exist in DB"));
                planner_info->content_available = 0;
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                if (DP_API_STATUS_OK != (status = FillPlannerInfo(
                    planner_info, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error from FillPlannerInfo STATUS[0x%x]", status));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }while(FALSE);

    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_PVR_SIGNUP_DB_HANDLE, handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_Signup_GetInfoForValidation()
* Description   : Gets the Planner Info from sql query and returns
*                 in the structure DPA_JSON_REF_PLANNER_INFO

* this function is used for only validations. so dont add any json formation
* in this api if any new fields are required as out put add it in structure
* DPA_JSON_REF_SIGNUP_INFO and fill it.
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Signup_GetInfoForValidation(
                                        DPA_JSON_REF_SIGNUP_INFO *signup_info)
{

    REF_PVR_SIGNUP_PREP_STMT_HANDLES *ref_pvr_signup_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE signup_crid[DPA_TEMP_STRING_LENGTH_256B] = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Signup_GetInfoForValidation"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!signup_info) || ((signup_info->signup_handle <= 0) && (signup_info->series_id <= 0)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_pvr_signup_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return DP_API_STATUS_NOT_OK;
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        prepared_stmt =
        ref_pvr_signup_prep_stmt_handle[handle_index].
        ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_SIGNUP_ITEM_FROM_SIGNUP_ID];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (signup_info->signup_handle)
        {
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 1, signup_info->signup_handle))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                     ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if(signup_info->series_id)
        {
            if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_CreateCridFromGroupId(
                                            (UBYTE *)signup_crid,
                                            (ULONG)signup_info->series_id,
                                            XTV_COLLECTION_TYPE_SERIES)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in creating signup crid "));
                break;
            }
            else if (SQLITE_OK != sqlite3_bind_text(prepared_stmt, 2,
                            (const char *)signup_crid,
                            strnlen_s((const char *)signup_crid, DPA_TEMP_STRING_LENGTH_256B),
                            SQLITE_TRANSIENT))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in text "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        sqlite_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetInfoForValidation: Record does not exist in DB"));
                signup_info->content_available = 0;
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                if (DP_API_STATUS_OK != (status = FillSignupValidationInfo(
                    signup_info, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error from FillSignupValidationInfo STATUS[0x%x]", status));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }while(FALSE);

    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_PVR_SIGNUP_DB_HANDLE, handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*********************static functions*************************/
static SYSTEM_STATUS FillBookingInfo( DPA_JSON_REF_PLANNER_INFO *planner_info,
                                   sqlite3_stmt *prep_stmt)
{
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_128B] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    CU_GROUP_CONTENT_REF  grp_cont_ref = {0};
    unsigned long long column_value_64 = 0;
    unsigned long long date_time = 0;
    VWS_JSON_Context_t *json_resp = planner_info->json_resp;
    DBP_BOOKING_TYPE booking_type = DBP_BOOKING_TYPE_UNDEF;
    const UBYTE *col_txt = NULL;
    ULONG col_int = 0;
    ULONG seriesid = 0;
    ULONG signupid = 0;
    ULONG record_reason = 0;
    BOOLEAN is_download = FALSE;
    BOOLEAN is_record = FALSE;
    BOOLEAN is_failed = FALSE;
    USHORT is_reminder = 0;
    BOOLEAN is_manual_record = FALSE;
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
#endif
    DIAG_DECLARE_FUNCTION(("FillBookingInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* this flag is tell data available with passed filter to fill remaining info
        at caller e.g., links, targetdevices. */
    (planner_info->content_available)++;

    booking_type = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_BOOKING_TYPE);
    seriesid = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_SERIES_ID);
    signupid = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_SIGNUP_HDL_ID);
    is_download = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_IS_DOWNLOAD_EVENT);
    is_reminder = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_STRATEGY_REMIND);
    is_record = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_STRATEGY_RECORD);
    is_failed = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_IS_FAILED);
    is_manual_record =(BOOLEAN)sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_IS_MANUAL_RECORD);

    if ((planner_info->req_type != REF_BOOK_REQUEST_TYPE_CONTENT_INSTANCES) &&
        ((booking_type & DBP_BOOKING_TYPE_SERIES) ||(booking_type & DBP_BOOKING_TYPE_RECURRING)))
    {
        grp_cont_ref.series_id = &seriesid;
        grp_cont_ref.signup_id = &signupid;

        if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                 CU_CONTENT_TYPE_GROUP, &grp_cont_ref,content_identifier,
                 MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
         {
             VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_ID, (const char*)content_identifier);
         }

        if (planner_info->series_identifier)
        {
              sprintf((char *)planner_info->series_identifier, "%s",
                      (char *)content_identifier);
        }
    }

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
        /* content identifier of source item */
    device_content_ref.program_id = (UBYTE*)sqlite3_column_int(prep_stmt,
                                        DB_FIELD_INDEX_PRG_ID);
    device_content_ref.device_id = "me";

    if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                    CU_CONTENT_TYPE_PVR, &device_content_ref, content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
#else
    /* content identifier of source item */
    content_ref.program_id = (UBYTE*)sqlite3_column_int(prep_stmt,
                                        DB_FIELD_INDEX_PRG_ID);

    if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                    CU_CONTENT_TYPE_PVR, &content_ref, content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
#endif
    {
        /* If season booking don't fill with PEL, rather add series and signup ID */
        if((planner_info->req_type == REF_BOOK_REQUEST_TYPE_CONTENT_INSTANCES) ||
            (!(booking_type & DBP_BOOKING_TYPE_SERIES) && (!(booking_type & DBP_BOOKING_TYPE_RECURRING))))
        {
             VWS_Format_String_Property_To_JSON(json_resp,
                   JSON_FIELD_REF_LIB_ID, (const char*)content_identifier);
        }

        if (planner_info->booking_id)
        {
              sprintf((char *)planner_info->booking_id, "%s",
                      (char *)content_identifier);
        }
    }

    if (is_download)
    {
        sprintf((char *)temp_str, "%s", sqlite3_column_text(
            prep_stmt, DB_FIELD_INDEX_INSTANCE_ID));
        }
        else
        {
        column_value_64 = sqlite3_column_int64(prep_stmt, DB_FIELD_INDEX_EVF_REF);
            sprintf((char *)temp_str, "dvb://%x.%x.%x;%x",
                        REF_EXTRACT_EVENT_URI(column_value_64));
        }

        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_CNT_INST_ID, (const char*)temp_str);

        /* required for caller to form links */
        if (planner_info->content_instance_id)
        {
            sprintf((char *)(planner_info->content_instance_id), "%s",
                        (char *)temp_str);
    }

    if ((col_txt = sqlite3_column_text(prep_stmt, DB_FIELD_INDEX_TITLE)))
    {
        VWS_Handle_Conversions(json_resp, JSON_FIELD_REF_LIB_PLANNER_TITLE,
            (const char *)col_txt, CONVERSION_TYPE_DVB_STRING_TO_JSON);
    }

    column_value_64 = sqlite3_column_int64(prep_stmt,
                            DB_FIELD_INDEX_RECORD_BOOKING_START_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_FIELD_REF_LIB_PLANNER_CREATED,
                                           (char *)temp_str);
    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_FIELD_REF_LIB_PLANNER_LAST_MODIFIED,
                                           (char *)temp_str);

    col_int = sqlite3_column_int(prep_stmt, DB_FIELD_INDEX_CONTENT_STATUS);
    if(is_download)
    {
        if (is_failed)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_STATE,
                               DPA_REF_LIB_STATE_FAILED_VALUE);
        }
        else
        {
            DPA_JSON_REF_AddContentStateToJSON(col_int,
                        JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_CNT_STATE, json_resp);
            if ((col_int = sqlite3_column_int(prep_stmt,
                                    DB_FIELD_INDEX_DOWNLOAD_BOOKING_STATUS)))
            {
                DPA_JSON_REF_AddRecordDownloadStateToJSON(col_int,
                            JSON_FIELD_REF_LIB_PLANNER_DOWNLOAD_STATE, json_resp);
            }
        }
        VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                       DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE);
    }
    else if (is_record)
    {
        if (is_failed)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_FIELD_REF_LIB_PLANNER_REC_STATE,
                    DPA_REF_LIB_STATE_FAILED_VALUE);
        }
        else
        {
            DPA_JSON_REF_AddContentStateToJSON(col_int,
                JSON_FIELD_REF_LIB_PLANNER_REC_CNT_STATE, json_resp);
            if ((col_int = sqlite3_column_int(prep_stmt,
                DB_FIELD_INDEX_RECORD_BOOKING_STATUS)))
            {
                DPA_JSON_REF_AddRecordDownloadStateToJSON( col_int,
                            JSON_FIELD_REF_LIB_PLANNER_REC_STATE, json_resp);
            }
        }
        if (is_manual_record)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                      JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                      DPA_REF_LIB_BOOKING_TYPE_MANUAL_VALUE);
        }
        else
        {
            if((planner_info->req_type != REF_BOOK_REQUEST_TYPE_CONTENT_INSTANCES) &&
                (booking_type & DBP_BOOKING_TYPE_SERIES))
            {
                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                    DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE);
            }
            else if(booking_type != DBP_BOOKING_TYPE_UNDEF)
            {
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
                if ((booking_type & DBP_BOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == DBP_BOOKING_TYPE_REMBOOK_OPERATOR_INITIATED)
                {
                    VWS_Format_String_Property_To_JSON(json_resp,
                        JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                        DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR_VALUE);
                }
                else
#endif
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);
            }
         }
    }
    else if (is_reminder)
    {
       VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);

        DPA_JSON_REF_AddReminderStateToJSON(sqlite3_column_int(prep_stmt,
            DB_FIELD_INDEX_REMINDER_SHOWN), json_resp);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Invalid bookingType[%d] or need to support \n", booking_type));
    }


    /* Form Manualbooking schema */

    if (is_manual_record)
    {
        /* Start Object creation*/
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_MANUAL_RECORDING_INFO);
        VWS_JSON_StartObject(json_resp);
        /* start Date time*/
        date_time= (uint64_t)sqlite3_column_int64(prep_stmt, DB_FIELD_INDEX_EVENT_START_TIME);
        DPA_JSON_UTIL_GetTimeStringForJSON(date_time , temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
                                JSON_FIELD_REF_LIB_PLANNER_START_DATE_TIME,
                                (char *)temp_str);

        /* end Date time */
        /* convert duration from millisecs to secs before adding*/
        date_time+=( (uint64_t)sqlite3_column_int64(prep_stmt, DB_FIELD_INDEX_DURATION))/1000;
        DPA_JSON_UTIL_GetTimeStringForJSON(date_time , temp_str);
        VWS_Format_String_Property_To_JSON(json_resp,
                                JSON_FIELD_REF_LIB_PLANNER_END_DATE_TIME,
                                (char *)temp_str);
        /* channel Id */
        column_value_64 = (uint64_t)sqlite3_column_int64(prep_stmt, DB_FIELD_INDEX_EVF_REF);
        sprintf((char *)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(column_value_64));
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_PLANNER_CHANNEL_ID,
                                  (const char *)temp_str);
        VWS_JSON_EndObject(json_resp);

    }

    /*Froming error object incase of failure same object is required for all the
      bookings */
    if (is_failed)
    {
        record_reason = sqlite3_column_int(prep_stmt,DB_FIELD_INDEX_RECORD_REASON);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LIB_PLANNER_REC_STOP_REASON);
        VWS_JSON_StartObject(json_resp);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERROR_ID);
        DPA_JSON_REF_AddRecordStopReasonCode(json_resp,
                record_reason);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERRORS);
        VWS_JSON_StartArray(json_resp);
        DPA_JSON_REF_AddRecordStopReasonCode(json_resp,
                record_reason);
        VWS_JSON_EndArray(json_resp);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_ERROR_DISPLAY_MESSAGE);
        DPA_JSON_REF_AddRecordStopReasonMessage(json_resp,
                record_reason);
        VWS_JSON_EndObject(json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS FillReminderBookingInfo( DPA_JSON_REF_PLANNER_INFO *planner_info,
                                                            sqlite3_stmt *prep_stmt)
{
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    VWS_JSON_Context_t *json_resp = planner_info->json_resp;
    DBP_BOOKING_TYPE booking_type = DBP_BOOKING_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION(("FillReminderBookingInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* this flag is tell data available with passed filter to fill remaining info
        at caller e.g., links, targetdevices. */
    (planner_info->content_available)++;

    booking_type = sqlite3_column_int(prep_stmt, REM_DB_FIELD_INDEX_BOOKING_TYPE);
    sprintf((char *)planner_info->content_instance_id, "%s", sqlite3_column_text(prep_stmt, REM_DB_FIELD_INDEX_INSTANCE_ID));

    /* content identifier of source item */
    content_ref.program_id = (UBYTE*)sqlite3_column_int(prep_stmt,
                                        REM_DB_FIELD_INDEX_PRG_ID);

    if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                    CU_CONTENT_TYPE_PVR, &content_ref, content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        if (planner_info->booking_id)
        {
              sprintf((char *)planner_info->booking_id, "%s",(char *)content_identifier);

             VWS_Format_String_Property_To_JSON(json_resp,
                   JSON_FIELD_REF_LIB_ID, (const char*)planner_info->booking_id);
        }


        if (booking_type == DBP_BOOKING_TYPE_EXPLICIT )
        {
             VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE,
                            DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DPA_JSON_REF_GetDBTypeFromInstanceID(ULONG instance_id, SHORT *db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_SUCCESS_NO_DATA;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetDBTypeFromInstanceID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((instance_id <= 0) || (db_type == NULL))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return status;
    }
    if(instance_id < REF_TRANSCODE_ID_OFFSET)
    {
        *db_type = PVRDB_DB_TYPE_PLANNER;
    }
    else
    {
        *db_type = PVRDB_DB_TYPE_TRANSCODE;
    }
    if(TRUE == IsValidInstanceID(instance_id,(DBP_DB_TYPE *)db_type))
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

static BOOLEAN IsValidInstanceID(ULONG instance_id, DBP_DB_TYPE *db_type)
{
    int sql_status = SQLITE_OK;
    UBYTE *sql_query = NULL;
    USHORT query_length = 0;
    int num_results = 0;
    PVRDB_SQL_HANDLE* sql_handle = NULL;
    BOOLEAN ret_value = FALSE;

    sql_handle = DP_DB_AcquireReadHandle(*db_type, DBP_GetCurrentSystemMode());
    if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
    {
        return ret_value;
    }
    if (NULL == (sql_query = (UBYTE *)DPA_JSON_Malloc(PVR_QUERY_SIZE_256)))
    {
        return ret_value;
    }
    if(*db_type == PVRDB_DB_TYPE_TRANSCODE)
    {
#ifdef ENABLE_SYNC_AND_GO
        query_length += sprintf((char *)(sql_query + query_length), "SELECT ");
        query_length += sprintf((char *)(sql_query + query_length), "%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID));
        query_length += sprintf((char *)(sql_query + query_length), " FROM %s", TRANS_TABLE_NAME);
        sprintf((char *)(sql_query+query_length), " WHERE %s = %ld ", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID), instance_id);
#endif
    }
    else if(*db_type == PVRDB_DB_TYPE_PLANNER)
    {
        query_length += sprintf((char *)(sql_query + query_length), "SELECT ");
        query_length += sprintf((char *)(sql_query + query_length), "%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));
        query_length += sprintf((char *)(sql_query + query_length), " FROM %s", PLANNER_TABLE_NAME);
        query_length += sprintf((char *)(sql_query+query_length), " WHERE %s = %lu ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID), instance_id);
        query_length += sprintf((char *)(sql_query + query_length)," AND ( %s = %d ) ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW), TRUE);
        query_length += sprintf((char *)(sql_query + query_length)," AND ( %s = %d ) ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DELETED), FALSE);
    }
    sql_status = sqlite3_exec(sql_handle->db_read_handle,(char *)sql_query,(void *)ResultCountClbk,&num_results,NULL);
    if((num_results >= 1) && (sql_status == SQLITE_OK))
    {
        ret_value = TRUE;
    }
    if (NULL != sql_query)
    {
        DPA_JSON_Free(sql_query);
    }
    DP_DB_ReleaseReadHandle(*db_type, sql_handle);

    return ret_value;
}
static int ResultCountClbk(void* pArg, int argc, char** argv, char** azColName)
{
    int *num_results = (int *)pArg;
    /* Increment this per callback hence total available results are known */
    (*num_results)++;

    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_ServiceGetInfo()
* Description   : Get service information to form channel object.
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ServiceGetInfo(DPA_JSON_REF_SERVICE_INFO *service_info)
{
#ifdef ENABLE_IBSI_SUPPORT
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handles = NULL;
    sqlite3_stmt **prep_stmt_arr = NULL;
#else
    REF_SERVICE_PREP_STMT_HANDLES *ref_service_prep_stmt_handle = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
#endif
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ServiceGetInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!service_info)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_ServiceGetInfo invalid params"));
        return DP_API_STATUS_NOT_OK;
    }
#ifdef ENABLE_IBSI_SUPPORT
    #ifdef ENABLE_ANDROID_EVOLUTION
    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
    REF_IBSI_HDL_NUM_SER_ONLY, &ser_event_db_handles)))
   {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
             ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle status[0x%x]",
              status));
    }
    #else
    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
        REF_IBSI_HDL_NUM, &ser_event_db_handles)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle status[0x%x]",
            status));
        /* needs to be handled for IBSI */
        status = DP_API_STATUS_NOT_OK;
    }
    #endif
    else if((prep_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
                REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_INFO)))
    {
        prepared_stmt = prep_stmt_arr[0];
    }
#else
    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
            REF_SERVICE_DB_HANDLE, (void **)&ref_service_prep_stmt_handle,
            &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
    }
    if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        prepared_stmt = (sqlite3_stmt *)DPA_JSON_REF_PrepareNewServiceQuery(
            REF_PREP_STMT_IDX_GET_SERVICE_INFO);
    }
    else
    {
        prepared_stmt =
        ref_service_prep_stmt_handle[handle_index].
        ref_serv_prep_stmt_list[REF_PREP_STMT_IDX_GET_SERVICE_INFO];
    }
#endif

    if (!prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt,
        SERVICE_QUERY_BIND_IDX_SERVICETRIPLET, service_info->triplet))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in BindValuesToSQLQuery : %x ",status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt,
        SERVICE_QUERY_BIND_IDX_NON_GENRE, REF_DEFAULT_GENRE_VALUE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in BindValuesToSQLQuery : %x ",status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt,
        SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE, REF_DEFAULT_CHANNELTYPE_VALUE))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in BindValuesToSQLQuery : %x ",status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        sqlite_status = sqlite3_step(prepared_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_ServiceGetInfo: No data Available"));
               status = DP_API_STATUS_NO_DATA;
               break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
               if (DP_API_STATUS_OK != (status = FillServiceInfoJSONData(
                   service_info->json_resp, prepared_stmt)))
               {
                   DIAG_LOG_ERROR(g_dp_diag_segment_id,
                       ("Error from FillServiceInfoJSONData STATUS[0x%x]", status));
               }
            }
            else
            {
               /* Aborted due to other SQLite errors. */
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
               status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
               break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }
#ifdef ENABLE_IBSI_SUPPORT
    if (ser_event_db_handles)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }
#else
    if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_REF_ReleasePreparedQuery(prepared_stmt);
    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                            REF_SERVICE_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
        }
    }
#endif
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : FillPlannerInfo()
* Description   : To get planner event info
* Returns       : DP_API_STATUS_OK
*****************************************************************************/

static SYSTEM_STATUS FillPlannerInfo(
                    DPA_JSON_REF_PLANNER_INFO *planner_info, sqlite3_stmt *prepared_stmt)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE temp[DPA_TEMP_STRING_LENGTH_16B] = {0};
    int bytes = 0;

    planner_info->content_available++;

    sprintf((char *)temp_str, "%d", sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_STRATEGY_REMIND));

    planner_info->strategy_remind = atoi((const char *)temp_str);

    planner_info->is_download = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_IS_DOWNLOAD_EVENT);

    if (planner_info->is_download)
    {
        planner_info->booking_status = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_PDL_DOWNLOAD_STATE);
    }
    else
    {
        planner_info->booking_status = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_RECORD_BOOKING_STATUS);
        planner_info->evt_start_time = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_EVENT_START_TIME);
        planner_info->evt_duration = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_EVENT_DURATION);
        planner_info->is_failed = (sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_FAILED_STATUS) == 0 ? FALSE : TRUE);
    }

    planner_info->signup_handle = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_SIGNUP_HANDLE);
    planner_info->series_id = sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_SERIES_ID);
	planner_info->is_rb_event = (sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_REVIEW_BUFFER) == 0 ? FALSE : TRUE);
	planner_info->is_show_item = (sqlite3_column_int(prepared_stmt, EX_DB_FIELD_INDEX_SHOW_ITEM) == 0 ? FALSE : TRUE);

    if(EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
    {
        bytes = sqlite3_column_bytes(prepared_stmt,EX_DB_FIELD_INDEX_EPG_INFO_BITS);
        if((bytes > 0) && (ERR_IS_OK(memcpy_s(temp,(rsize_t)bytes,sqlite3_column_blob(prepared_stmt, EX_DB_FIELD_INDEX_EPG_INFO_BITS),(rsize_t)bytes))))
        {
            /* For blob datatype, index to extract the value starts from 5th element of array of bytes stored in DB.
               Initial 4 elements will store the size of the blob.This can be confirmed from BindValue() */
            memcpy_s(planner_info->epg_info_bits,MAX_EPG_INFO_BITS_LENGTH,&temp[4],MAX_EPG_INFO_BITS_LENGTH);
        }
    }
    return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : FillReminderInfo()
* Description   : To get reminder event info
* Returns       : DP_API_STATUS_OK
*****************************************************************************/

static SYSTEM_STATUS FillReminderInfo(
                    DPA_JSON_REF_PLANNER_INFO *planner_info, sqlite3_stmt *prepared_stmt)
{
    planner_info->content_available++;

    planner_info->strategy_remind = sqlite3_column_int(prepared_stmt, REM_DB_FIELD_INDEX_STRATEGY_REMIND);

    planner_info->evt_start_time = sqlite3_column_int(prepared_stmt, REM_DB_FIELD_INDEX_EVENT_START_TIME);
    planner_info->evt_duration = sqlite3_column_int(prepared_stmt, REM_DB_FIELD_INDEX_EVENT_DURATION);
    planner_info->is_failed = (sqlite3_column_int(prepared_stmt, REM_DB_FIELD_INDEX_FAILED_STATUS) == 0 ? FALSE : TRUE);

    return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : FillSignupValidationInfo()
* Description   : To get planner event info
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
static SYSTEM_STATUS FillSignupValidationInfo(
                    DPA_JSON_REF_SIGNUP_INFO *signup_info, sqlite3_stmt *prepared_stmt)
{
    DIAG_DECLARE_FUNCTION(("FillSignupValidationInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    signup_info->content_available++;

    DIAG_LOG_INFO(g_dp_diag_segment_id,("FillSignupValidationInfo : found %d ",
        signup_info->content_available));
    return DP_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : FillServiceInfoJSONData()
* Description   : Forms Json response for Channel Object
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
static SYSTEM_STATUS FillServiceInfoJSONData(
                    VWS_JSON_Context_t *json_resp, sqlite3_stmt *prepared_stmt)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE href [VWS_MAX_URI_LEN] = {0};
    unsigned long long triplet = 0;
    UBYTE *buff = NULL;
    USHORT service_type = 0;
    USHORT is_favorite = 0;
    USHORT is_blocked = 0;

    DIAG_DECLARE_FUNCTION(("FillServiceInfoJSONData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL != json_resp)
    {
        /* Add channel field */
        VWS_JSON_AddItem(json_resp, JSON_REF_FLD_CHANNEL);
        VWS_JSON_StartObject(json_resp);

        triplet = sqlite3_column_int64(prepared_stmt, SERVICE_COL_IDX_S_SERVICETRIPLET);
        sprintf((char *)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(triplet));
        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LIB_ID, (const char *)temp_str);

        service_type = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_TYPE);

        /* Add Service Name */
        if ((buff = (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_NAME)))
        {
            VWS_Handle_Conversions(json_resp, JSON_REF_FLD_CHANNEL_NAME, (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
        }
        /* Add Logical Channel Number */
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_128B, 0, DPA_TEMP_STRING_LENGTH_128B);
        sprintf((char *)temp_str, "%d", sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_LCN));
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_CHANNEL_NUMBER, (const char*)temp_str);

        /* Add Video Format */
        memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_128B, 0, DPA_TEMP_STRING_LENGTH_128B);
        DPA_JSON_REF_GetVideoFormat(service_type, 0, temp_str);
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_VIDEO_FORMAT, (const char*)temp_str);

        /* Add Channel Type */
        memset_s((void*)temp_str, DPA_TEMP_STRING_LENGTH_128B, 0, DPA_TEMP_STRING_LENGTH_128B);
        DPA_DB_GetChannelTypeValues(service_type, (char *)temp_str);
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_CHANNEL_TYPE, (const char *)temp_str);

        /* Add Favorite status */
        is_favorite = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_FAVORITE);
        VWS_Format_Bool_Property_To_JSON(json_resp, JSON_REF_FLD_FAVORITE, is_favorite);

        /* Add Blocked status */
        is_blocked = sqlite3_column_int(prepared_stmt, SERVICE_COL_IDX_S_BLOCKED);
        VWS_Format_Bool_Property_To_JSON(json_resp, JSON_REF_FLD_BLOCKED, is_blocked);

        /* Add genre information */
        buff = NULL;
        if((buff = (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_GENRE)))
        {
            DPA_JSON_REF_AddGenreToJson(json_resp, buff);
        }

        /* Add media information */
        if(NULL != (buff =
        (UBYTE *)sqlite3_column_text(prepared_stmt, SERVICE_COL_IDX_S_MEDIA)))
        {
            VWS_Format_JSON_Property_To_JSON(json_resp, JSON_REF_FLD_MEDIA,
                (const char *)buff);
        }

        /* Add Channel self link */
        VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(json_resp);
        memset_s((void*)temp_str,DPA_TEMP_STRING_LENGTH_128B, 0, DPA_TEMP_STRING_LENGTH_128B);
        sprintf((char *)temp_str, "dvb://%x.%x.%x", REF_EXTRACT_CHANNEL_URI(triplet));
        memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)temp_str,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
        {
            FORM_CHANNEL_ID_URL (href, encoded_str);
            VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
                             (const char*) href, (const char *)HTTP_REQ_GET, false);

            if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetPlaySessionURL(temp_str,
                (UBYTE*)JSON_REF_FLD_CHANNEL_ID,(UBYTE*)encoded_str)))
            {
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_LINK_PLAY_SESSION_URL,
                    (const char*) temp_str, HTTP_REQ_POST, false);
            }

            FORM_FAVORITE_URL(href, 0, encoded_str);
            if (is_favorite)
            {
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_LINK_FAVORITES_REMOVE,
                    (const char*) href, (const char *)HTTP_REQ_DELETE, false);
            }
            else
            {
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_LINK_FAVORITES_ADD,
                    (const char*) href, (const char *)HTTP_REQ_POST, false);
            }

            FORM_LOCKED_URL(href, 0, encoded_str);
            if (is_blocked)
            {
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_LINK_UNLOCK,
                    (const char*) href, (const char *)HTTP_REQ_DELETE, false);
            }
            else
            {
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_LINK_LOCK,
                    (const char*) href, (const char *)HTTP_REQ_POST, false);
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
        }
        VWS_JSON_EndObject(json_resp); /* End of links formation */

        VWS_JSON_EndObject(json_resp); /* End object JSON_REF_FLD_CHANNEL */
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

#ifdef ENABLE_IBSI_SUPPORT
BOOLEAN DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_FAV_OR_LCK req_type,
    ULONG lcn)
{
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handles = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    sqlite3_stmt **ser_seq_stmt_arr = NULL;
    USHORT sqlite_status = SQLITE_ERROR;
    BOOLEAN is_fav_or_blk = FALSE;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_IBSI_IsFavorite"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((req_type <= JSON_REF_REQ_TYPE_UNDEFINED) ||
        (req_type >= JSON_REF_REQ_TYPE_LAST))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid params..."));
        goto Exit;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_IBSI_LockAndGetDBHandle(
            REF_IBSI_HDL_NUM, &ser_event_db_handles))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_IBSI_LockAndGetDBHandle"));
        goto Exit;
    }

    if (req_type == JSON_REF_REQ_TYPE_IS_FAVORITE)
    {
        ser_seq_stmt_arr =
            REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_IS_FAV);
    }
    else
    {
        ser_seq_stmt_arr =
            REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handles,
            REF_IBSI_HDL_NUM_DB_SER,REF_IBSI_HDL_NUM_DB_SER_QRY_IS_BLK);
    }

    if (!ser_seq_stmt_arr || !(prepared_stmt = ser_seq_stmt_arr[0]))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
        goto Exit;
    }

    if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt,
        SQLITE_BIND_IDX_FLD_1, lcn))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in BindValuesToSQLQuery"));
    }

    sqlite_status = sqlite3_step(prepared_stmt);

    if (sqlite_status == SQLITE_ROW)
    {
        is_fav_or_blk = TRUE;
    }
    else if (sqlite_status == SQLITE_DONE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_IBSI_IsFavorite: No data Available"));
    }
    else
    {
       /* Aborted due to other SQLite errors. */
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_IsFavorite : Step Failed with status[0x%x]",
            sqlite_status));
    }

Exit:
    if (prepared_stmt)
    {
        DP_SQLITE3_RESET(prepared_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
    }

    if (ser_event_db_handles)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("INFO req_type[%d] lcn[%d] is_fav_or_blk[%d]",
                req_type, lcn, is_fav_or_blk));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return is_fav_or_blk;
}

#else

BOOLEAN DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_FAV_OR_LCK req_type,
    ULONG lcn)

{
    REF_SERVICE_PREP_STMT_HANDLES *ref_service_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    REF_SERVICE_PREP_STMT_INDEX query_type = REF_PREP_STMT_MAX_SERVICE_QUERY;
    USHORT sqlite_status = SQLITE_ERROR;
    SHORT handle_index = REF_INVALID_HANDLE;
    BOOLEAN is_fav_or_blk = FALSE;


    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_IsFavorite"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((req_type <= JSON_REF_REQ_TYPE_UNDEFINED) ||
            (req_type >= JSON_REF_REQ_TYPE_LAST))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid params..."));
        return is_fav_or_blk;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
            REF_SERVICE_DB_HANDLE, (void **)&ref_service_prep_stmt_handle,
            &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
    }

    if (req_type == JSON_REF_REQ_TYPE_IS_FAVORITE)
    {
        query_type = REF_PREP_STMT_IDX_GET_FAVORITE_STATUS;
    }
    else
    {
        query_type = REF_PREP_STMT_IDX_GET_BLOCKED_STATUS;
    }

    if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        prepared_stmt = (sqlite3_stmt *)DPA_JSON_REF_PrepareNewServiceQuery(
            query_type);
    }
    else
    {
        prepared_stmt = ref_service_prep_stmt_handle[handle_index].
        ref_serv_prep_stmt_list[query_type];
    }

    if (!prepared_stmt)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt,
             SQLITE_BIND_IDX_FLD_1, lcn))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in BindValuesToSQLQuery"));
    }
    else
    {
        sqlite_status = sqlite3_step(prepared_stmt);

        if (sqlite_status == SQLITE_ROW)
        {
            is_fav_or_blk = TRUE;
        }
        else if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
                          ("DPA_JSON_REF_IsFavorite: No data Available"));
        }
        else
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_IsFavorite : Step Failed with status[0x%x]",
            sqlite_status));
        }

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }

    if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        DPA_JSON_REF_ReleasePreparedQuery(prepared_stmt);
    }
    else
    {
        if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                            REF_SERVICE_DB_HANDLE, handle_index))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("INFO req_type[%d] lcn[%d] is_fav_or_blk[%d]",
                    req_type, lcn, is_fav_or_blk));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return is_fav_or_blk;
}
#endif


/*****************************************************************************
* Function Name : DPA_JSON_REF_Reminder_GetInfoForValidation()
* Description   : Gets the Reminder Info from sql query and returns
*                 in the structure DPA_JSON_REF_PLANNER_INFO

* this function is used for only validations. so dont add any json formation
* in this api if any new fields are required as out put add it in structure
* DPA_JSON_REF_PLANNER_INFO and fill it.
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfoForValidation(
                                        DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    REF_REMINDER_PREP_STMT_HANDLES *ref_reminder_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    SHORT handle_index = REF_INVALID_HANDLE;
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Reminder_GetInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!planner_info) || ((planner_info->prg_id <= 0) && (!planner_info->instance_id)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params."));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_REMINDER_DB_HANDLE,
                                    (void **)&ref_reminder_prep_stmt_handle,
                                    &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            handle_index));
        return DP_API_STATUS_NOT_OK;
    }
    else if (REF_IS_HANDLE_NOT_VALID(handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" HANDLE_INDEX[%d] is not valid",handle_index));
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("HANDLE_INDEX[%d] stmt:%s",handle_index,
            ref_reminder_prep_stmt_handle[handle_index].
        ref_reminder_prep_stmt_list[REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID]));

        prepared_stmt =
        ref_reminder_prep_stmt_handle[handle_index].
        ref_reminder_prep_stmt_list[REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID];
    }

    do
    {
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if(planner_info->instance_id)
        {
            if (SQLITE_OK != sqlite3_bind_text(prepared_stmt, 1,
                            (const char *)planner_info->instance_id,
                            strnlen_s((const char *)planner_info->instance_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN),
                            SQLITE_TRANSIENT))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_text  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if(planner_info->prg_id > 0)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,
                                ("prepared_stmt:%s planner_info->prg_id:%d ",prepared_stmt,planner_info->prg_id));
            if (SQLITE_OK != sqlite3_bind_int(prepared_stmt,
                                              2, planner_info->prg_id))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error in sqlite3_bind_int  "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        sqlite_status = sqlite3_step(prepared_stmt);

        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("DPA_JSON_REF_Planner_GetInfo: Record does not exist in DB"));
                planner_info->content_available = 0;
                status = DP_API_STATUS_OK;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                if (DP_API_STATUS_OK != (status = FillReminderInfo(
                    planner_info, prepared_stmt)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                        ("Error from FillBookingInfo STATUS[0x%x]", status));
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_ServiceGetInfo : Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(prepared_stmt);
        } while (sqlite_status != SQLITE_DONE);

        if (prepared_stmt)
        {
            DP_SQLITE3_RESET(prepared_stmt);
            DP_SQLITE3_CLEAR_BINDINGS(prepared_stmt);
        }
    }while(FALSE);

    if (!REF_IS_HANDLE_NOT_VALID(handle_index) && 
		(DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(REF_REMINDER_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}


