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
 *       Project Name : EVO DB
 *       File Name    : pvr_prepared_query.c
 *       Author       : shrinivask,
 *       Created      : 06/26/2015 01:10:16 PM
 *       Originated   :
 *       Description  : Prepared query execution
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

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#endif

#include "dp_api.h"
#include "dp_internal.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrquery.h"
#include "pvrqueryutil.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_prepared_query.h"
#include "pvr_log.h"
#include "db_util.h"
#include "db_client_api.h"
#include "pvr_access.h"
#include "dp_db_util.h"


#define UPDATE_SERIES_EPISODE_SQL_QUERY "UPDATE PLANNER SET ShwItm=0 WHERE (RcBoSt>= :A AND RcBoSt <= :B) AND  SrsId = :C"
/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT                          */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentProperties_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static SYSTEM_STATUS GetContentProperties_Bind(
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT     *filter);

static LONG GetContentProperties_ResultIdxMap(
                                ULONG        prop);

static LONG GetResultIdxMap(
                                ULONG prop_to_search,
                                const ULONG *prop_list,
                                ULONG prop_list_size);
/*----------------------------------------------------------------------------*/
/* GetCDSProp  - PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID                */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetCDSProp_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static LONG GetCDSProp_ResultIdxMap(
                                ULONG        prop);

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID         */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static LONG GetContentByValidProgId_ResultIdxMap(
                                ULONG        prop);

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG             */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByTempProp_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static SYSTEM_STATUS GetContentByTempProp_Bind(
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT     *filter);

static LONG GetContentByTempProp_ResultIdxMap(
                                ULONG        prop);

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME  */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByEvtRefStartTime_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static SYSTEM_STATUS GetContentByEvtRefStartTime_Bind(
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT     *filter);

static LONG GetContentByEvtRefStartTime_ResultIdxMap(ULONG prop);

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_NO_MEDIA_INFO_STORED  */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByNoMediaInfoStored_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);
static SYSTEM_STATUS GetContentByNoMediaInfoStored_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter);

static LONG GetContentByNoMediaInfoStored_ResultIdxMap(ULONG prop);

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_STRATERGY_REMINDER  */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByStratergyReminder_Prepare(
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

static SYSTEM_STATUS GetContentByStratergyReminder_Bind(
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT     *filter);

static LONG GetContentByStratergyReminder_ResultIdxMap(ULONG prop);

/*----------------------------------------------------------------------------*/
/* PPVR UPDATE PROPERTIES  - This is DB update cas & is not implemented inline */
/*                            with other prepared queries.                    */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PlannerInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type);

static SYSTEM_STATUS PlannerUpdateSeriesEpisodePrepareStmt(
                                        sqlite3                  *db_handle,
                                        PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt);

/*----------------------------------------------------------------------------*/
/* UTILS                                                                      */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS Prepared_Stmt_Reset(
                                sqlite3_stmt            *stmt);

static SYSTEM_STATUS StepStatement(
                                sqlite3_stmt            *stmt,
                                int                     *sql_step_status);

static SYSTEM_STATUS GetStatementResult(
                                DBP_DB_TYPE             db_type,
                                sqlite3_stmt            *stmt,
                                PVRDB_RESULT_IDX_MAP_t  result_idx_map,
                                DBP_CONTENT_ELEMENT     *result);

static void ResetStatement(sqlite3_stmt *stmt);

static SYSTEM_STATUS BindValue(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_PROPERTY    *content_prop,
                                ULONG                   bind_indx,
                                sqlite3_stmt            *stmt);

static SYSTEM_STATUS BindStatement(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                ULONG                   *prop_list,
                                ULONG                   prop_list_sz,
                                ULONG                   bind_offset,
                                sqlite3_stmt            *stmt);

static SYSTEM_STATUS BindInsertStatement(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                ULONG                   *prop_list,
                                ULONG                   prop_list_sz,
                                ULONG                   bind_offset,
                                sqlite3_stmt            *stmt);

static ULONG DBSelectPropertyListToString(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *select_props,
                                ULONG                   select_props_count,
                                char                    *stmt,
                                char                    *delimiter);

static ULONG DBFilterPropertyListToString(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *filter_props,
                                ULONG                   filter_props_count,
                                char                    *stmt,
                                char                    *delimiter);

static ULONG FormatReadQuery(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *select_props,
                                ULONG                   select_props_count,
                                DBP_CONTENT_REQ_PROP    *filter_props,
                                UBYTE                   *filter_str,
                                char                    *stmt,
                                char                    *delimiter);

static ULONG FormatUpdateQuery(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *update_props,
                                ULONG                   update_props_count,
                                DBP_CONTENT_REQ_PROP    *filter_props,
                                char                    *stmt);

static ULONG FormatInsertQuery(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *insert_props,
                                ULONG                   insert_props_count,
                                char                    *stmt);

static ULONG Prepare(
                                DBP_DB_TYPE             db_type,
                                PVRDB_SQL_STMT_TYPE     pvrdb_sql_stmt_type,
                                PVRDB_SQL_HANDLE        *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                DBP_CONTENT_REQ_PROP    *required_props,
                                DBP_CONTENT_REQ_PROP    *filter_props,
                                UBYTE                   *filter_str,
                                char                    *delimiter);

static void ResetPropSync(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *update_element,
                                sqlite3_stmt            *sql_prepare_statement);

/* @brief : create sql update string given pvr property list */
static ULONG DBUpdatePropertyListToString(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *pvr_prop_list,
                                ULONG                   no_of_properties,
                                char                    *stmt,
                                char                    *delimiter);

/* @brief : create sql insert string given pvr property list */
static ULONG DBInsertPropertyListToString(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *pvr_prop_list,
                                ULONG                   no_of_properties,
                                char                    *stmt);

static PVRDB_PREPARE_HELPERS *GetDbPrepareHelpers(
                                DBP_DB_TYPE             db_type);

static ULONG GetSqlPrepareMaxStmtIdx(DBP_DB_TYPE db_type);

#ifdef ENABLE_SYNC_AND_GO
/*----------------------------------------------------------------------------*/
/* GET TRANS CONTENT  - TRANSDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID         */
/*----------------------------------------------------------------------------*/

static SYSTEM_STATUS GetTransItemstByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);
static LONG GetTransItemsByValidProgId_ResultIdxMap(ULONG prop_to_search);

#endif

#ifdef PPVR_SERIES_SUPPORTED
static SYSTEM_STATUS SignupInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type);
static SYSTEM_STATUS GetAllSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);
static LONG GetAllSignupContent_ResultIdxMap(ULONG prop_to_search);
static SYSTEM_STATUS GetNonSynchronizedSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);
static SYSTEM_STATUS GetNonSynchronizedSignupContent_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter);
static SYSTEM_STATUS GetSignupContent_Bind(
                                    PVRDB_SQL_PREPARE_STMT     *pvrdb_sql_stmnt,
                                    DBP_CONTENT_ELEMENT        *filter);
static SYSTEM_STATUS GetSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static SYSTEM_STATUS GetTransSignupItemstByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt);

static SYSTEM_STATUS GetTransSignupItemstByValidProgId_Bind(
                                PVRDB_SQL_PREPARE_STMT     *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT        *filter);

static LONG GetTransSignupItemsByValidProgId_ResultIdxMap(
                                ULONG prop_to_search);

static SYSTEM_STATUS TransSignupInsertUpdateProps_Prepare(
                                sqlite3                        *db_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE            stmt_type);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif

static SYSTEM_STATUS PosterTblInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type);

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
static SYSTEM_STATUS DeletedTblInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type);
#endif /*RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC*/

/* List of all prepared queries (should have entry in PVRDB_SQL_PREPARE_STMT) */
const PVRDB_PREPARE_HELPERS f_pvrdb_prepare_helpers[PVRDB_SQL_PREPARE_STMT_SIZE] = {
    {GetContentProperties_Prepare,
        GetContentProperties_Bind,
        GetContentProperties_ResultIdxMap},             /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT   */

    {GetCDSProp_Prepare,
        GetContentProperties_Bind,
        GetCDSProp_ResultIdxMap  },                     /* PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID   */

    {GetContentByValidProgId_Prepare,
        NULL,
        GetContentByValidProgId_ResultIdxMap},          /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID */

    {GetContentByTempProp_Prepare,
        GetContentByTempProp_Bind,
        GetContentByTempProp_ResultIdxMap},             /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG   */

    {GetContentByEvtRefStartTime_Prepare,
        GetContentByEvtRefStartTime_Bind,
        GetContentByEvtRefStartTime_ResultIdxMap},       /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME   */

    {GetContentByNoMediaInfoStored_Prepare,
        GetContentByNoMediaInfoStored_Bind,
        GetContentByNoMediaInfoStored_ResultIdxMap},          /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_NO_MEDIA_INFO_STORED */

    {GetContentByStratergyReminder_Prepare,
        GetContentByStratergyReminder_Bind,
        GetContentByStratergyReminder_ResultIdxMap},          /* PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_STRATERGY_REMINDER */
};

#ifdef ENABLE_SYNC_AND_GO
const PVRDB_PREPARE_HELPERS f_transdb_prepare_helpers[TRANSDB_SQL_PREPARE_STMT_SIZE] = {

    {GetTransItemstByValidProgId_Prepare,
        NULL,
        GetTransItemsByValidProgId_ResultIdxMap}          /* TRANSDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID */
};
#endif

#ifdef PPVR_SERIES_SUPPORTED
/* List of all prepared queries (should have entry in PVRDB_SQL_PREPARE_STMT) */
const PVRDB_PREPARE_HELPERS f_signupdb_prepare_helpers[SIGNUPDB_SQL_PREPARE_STMT_SIZE] = {
    {GetAllSignupContent_Prepare,
     NULL,
     GetAllSignupContent_ResultIdxMap},             /* SINGUPDB_SQL_PREPARE_STMT_GET_ALL_SIGNUP_CONTENT */

    {GetNonSynchronizedSignupContent_Prepare,
     GetNonSynchronizedSignupContent_Bind,
     GetAllSignupContent_ResultIdxMap}, /* SINGUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_TO_SYNC */

    {GetSignupContent_Prepare,
     GetSignupContent_Bind,
     GetAllSignupContent_ResultIdxMap}  /* SINGUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_BY_AUTO_ID */
};
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
const PVRDB_PREPARE_HELPERS f_trans_signupdb_prepare_helpers[TRANS_SIGNUPDB_SQL_PREPARE_STMT_SIZE] = {

    {GetTransSignupItemstByValidProgId_Prepare,
    GetTransSignupItemstByValidProgId_Bind,
    GetTransSignupItemsByValidProgId_ResultIdxMap}          /* TRANS_SIGNUPDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID */
};
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif

static const EMD_PLANNER_PROP f_prep_col_cds_props[] = {
                                                    EMD_PLANNER_PROP_TITLE,
                                                    EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                    EMD_PLANNER_PROP_SYNOPSIS,
                                                    EMD_PLANNER_PROP_EXTENDED_INFO,
                                                    EMD_PLANNER_PROP_CHANNEL_NAME,  //extra
                                                    EMD_PLANNER_PROP_SERVICE_TYPE,
                                                    EMD_PLANNER_PROP_EVENT_REF,
                                                    EMD_PLANNER_PROP_EVENT_START_TIME,
                                                    EMD_PLANNER_PROP_DURATION,
                                                    EMD_PLANNER_PROP_PARENTAL_RATING,
                                                    EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                                    EMD_PLANNER_PROP_GENRE,
                                                    EMD_PLANNER_PROP_SUBGENRE,      //extra
                                                    EMD_PLANNER_PROP_BOOKING_TYPE,
                                                    EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                                    EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                    EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                                    EMD_PLANNER_PROP_BOOKING_START_TIME,
                                                    EMD_PLANNER_PROP_KEEP_FLAG,
                                                    EMD_PLANNER_PROP_XTV_EVENT_STATUS,
                                                    EMD_PLANNER_PROP_CONTENT_FLAG,
                                                    EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                                    EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                                    EMD_PLANNER_PROP_DISK_QUOTA_ID,
                                                    EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                                    EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS,
                                                    EMD_PLANNER_PROP_IS_VIEWED,
                                                    EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                                                    EMD_PLANNER_PROP_FULLY_VIEWED_FLAG,
                                                    EMD_PLANNER_PROP_CONTENT_SRC_URL,
                                                    EMD_PLANNER_PROP_GROUP_PROGRAMME_ID,
                                                    EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                                    EMD_PLANNER_PROP_MSP_LIST_POSITION,
                                                    EMD_PLANNER_PROP_MSP_SESSION_RESUME_ORDER,
                                                    EMD_PLANNER_PROP_MSP_SESSION_STATE,
                                                    EMD_PLANNER_PROP_SUSPENDED_REASON_CODE,
                                                    EMD_PLANNER_PROP_CATALOGUE_ID,
                                                    EMD_PLANNER_PROP_PRICE,
                                                    EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
                                                    EMD_PLANNER_PROP_PROGRAM_DOWNLOAD_SIZE_BYTES,
                                                    EMD_PLANNER_PROP_IP_PROGRAM_ID,
                                                    EMD_PLANNER_PROP_LAST_PLAYED_POSITION,
                                                    EMD_PLANNER_PROP_PLAYING_FLAG,
                                                    EMD_PLANNER_PROP_IS_TRAILER,
                                                    EMD_PLANNER_PROP_IS_MARKETING_VIDEO,
                                                    EMD_PLANNER_PROP_IS_HELP_VIDEO,
                                                    EMD_PLANNER_PROP_DOWNLOAD_END_TIME,
                                                    EMD_PLANNER_PROP_IS_PLAYBACK_RECOMMENDED,
                                                    EMD_PLANNER_PROP_UTC_OFFSET_AT_START_TIME,
                                                    EMD_PLANNER_PROP_EVENT_BLOCKED_FLAG,
                                                    EMD_PLANNER_PROP_FILE_NAME,
                                                    EMD_PLANNER_PROP_PROGRAM_SIZE_KB,
                                                    EMD_PLANNER_PROP_RECORD_DURATION,
                                                    EMD_PLANNER_PROP_IS_FAILED,
                                                    EMD_PLANNER_PROP_MSP_SESSION_STATE,
                                                    EMD_PLANNER_PROP_MED,
                                                    EMD_PLANNER_PROP_EXPIRATION_TIME,
                                                    EMD_PLANNER_PROP_OFFER_ID,
                                                    EMD_PLANNER_PROP_FECM_ID,
#if IS_DVRLITE_OR_PVR
                                                    EMD_PLANNER_PROP_SERIES_ID,
                                                    EMD_PLANNER_PROP_SIGNUP_HDL_ID,
                                                    EMD_PLANNER_PROP_RECORDING_START_TIME,
                                                    EMD_PLANNER_PROP_CONTENT_STATUS,
                                                    EMD_PLANNER_PROP_RECORD_REASON,
                                                    EMD_PLANNER_PROP_CRID,
                                                    EMD_PLANNER_PROP_FLAGS_IS_LINKED,
                                                    EMD_PLANNER_PROP_EXTENSION_START_DURATION

#endif
                                                };

static const EMD_PLANNER_PROP f_prep_col_content_properties[] = {
                                                    EMD_PLANNER_PROP_PROGRAMID,
                                                    EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                    EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                    EMD_PLANNER_PROP_KEEP_FLAG,
                                                    EMD_PLANNER_PROP_TEMP_BOOKED,
                                                    EMD_PLANNER_PROP_IS_REMINDER_SHOWN,
                                                    EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                                    EMD_PLANNER_PROP_IS_CANCELLED,
                                                    EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                    EMD_PLANNER_PROP_IS_DISAPPEARED,
                                                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                                    EMD_PLANNER_PROP_IS_FAILED,
                                                    EMD_PLANNER_PROP_IS_SHOW,
                                                    EMD_PLANNER_PROP_IS_DELETED,
                                                    EMD_PLANNER_PROP_TITLE,
                                                    EMD_PLANNER_PROP_SYNOPSIS,
                                                    EMD_PLANNER_PROP_BOOKING_TYPE,
                                                    EMD_PLANNER_PROP_EXTENDED_INFO,
                                                    EMD_PLANNER_PROP_XTV_EVENT_STATUS,
                                                    EMD_PLANNER_PROP_EVENT_START_TIME,
                                                    EMD_PLANNER_PROP_DURATION,
                                                    EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE,
                                                    EMD_PLANNER_PROP_CONTENT_STATUS,
                                                    EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                                    EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                                    EMD_PLANNER_PROP_PARENTAL_RATING,
                                                    EMD_PLANNER_PROP_GENRE,
                                                    EMD_PLANNER_PROP_CONTENT_FLAG,
                                                    EMD_PLANNER_PROP_EVENT_REF,

                                                    /* PVR use case */
#if IS_DVRLITE_OR_PVR
                                                    EMD_PLANNER_PROP_IS_VIEWED,
                                                    EMD_PLANNER_PROP_EVENT_BLOCKED_FLAG,
                                                    EMD_PLANNER_PROP_CATCHUP_AVAILABILITY,
                                                    EMD_PLANNER_PROP_COPY_STATUS,
                                                    EMD_PLANNER_PROP_COPIED_STATUS,
                                                    EMD_PLANNER_PROP_CONTENT_AVAILABILITY_EHDD,
                                                    EMD_PLANNER_PROP_FULLY_VIEWED_FLAG,
                                                    EMD_PLANNER_PROP_PLAYING_FLAG,
                                                    EMD_PLANNER_PROP_IS_HEP_PURCHASED,
                                                    EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV,
                                                    EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV,
                                                    EMD_PLANNER_PROP_CONTENT_DRM_IS_MPPV,
                                                    EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID,
                                                    EMD_PLANNER_PROP_RADIO_SERVICE_TYPE,
                                                    EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED,
                                                    EMD_PLANNER_PROP_IS_DELETE_ON_BOOTUP,
                                                    EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE,
                                                    EMD_PLANNER_PROP_RECORD_RESUME,
                                                    EMD_PLANNER_PROP_IS_REVIEW_BUFFER,
                                                    EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED,
                                                    EMD_PLANNER_PROP_SAVE_FROM_RB,
                                                    EMD_PLANNER_PROP_IS_MARKETING_VIDEO,
                                                    EMD_PLANNER_PROP_IS_TRAILER,
                                                    EMD_PLANNER_PROP_IS_HELP_VIDEO,
                                                    EMD_PLANNER_PROP_STRATEGY_CIMP,
                                                    EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_RESUMED,
                                                    EMD_PLANNER_PROP_MSP_IS_SESSION_TO_BE_STARTED,
                                                    EMD_PLANNER_PROP_IS_QUOTA_RESERVED,
                                                    EMD_PLANNER_PROP_IS_CA_VIEWED,
                                                    EMD_PLANNER_PROP_SERIES_ID,


                                                    EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS,
                                                    EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY,
                                                    EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE,
                                                    EMD_PLANNER_PROP_EXPIRATION_TIME,
                                                    EMD_PLANNER_PROP_BOOKING_START_TIME,
                                                    EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                                                    EMD_PLANNER_PROP_SERVICE_TYPE,
                                                    EMD_PLANNER_PROP_LAST_PLAYED_POSITION,
                                                    EMD_PLANNER_PROP_RECORD_REASON,
                                                    EMD_PLANNER_PROP_PROGRAM_SIZE_KB,
                                                    EMD_PLANNER_PROP_PROGRAM_DOWNLOAD_SIZE_BYTES,
                                                    EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                                    EMD_PLANNER_PROP_DISK_QUOTA_ID,
                                                    EMD_PLANNER_PROP_CLIENT_BITS,
                                                    EMD_PLANNER_PROP_UTC_OFFSET_AT_START_TIME,
                                                    EMD_PLANNER_PROP_CONTENT_SRC_URL,
                                                    EMD_PLANNER_PROP_CATCHUP_EVT_START_TIME,
                                                    EMD_PLANNER_PROP_CATALOGUE_ID,
                                                    EMD_PLANNER_PROP_IP_PROGRAM_ID,
                                                    EMD_PLANNER_PROP_GROUP_PROGRAMME_ID,
                                                    EMD_PLANNER_PROP_RECORD_REPLAY_DESC,
                                                    EMD_PLANNER_PROP_EIT_START_OFFSET,
                                                    EMD_PLANNER_PROP_EIT_END_OFFSET,
                                                    EMD_PLANNER_PROP_SIGNUP_HDL_ID,
                                                    EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,
                                                    EMD_PLANNER_PROP_ENCRYPTION_TYPE,
                                                    EMD_PLANNER_PROP_IS_EST_CONTENT,
                                                    EMD_PLANNER_PROP_OFFER_ID
#endif
};

static EMD_PLANNER_PROP f_prep_col_content_evtref_starttime_props[] = {
                                                     EMD_PLANNER_PROP_BOOKING_TYPE,
                                                     EMD_PLANNER_PROP_STRATEGY_REMIND,
                                                     EMD_PLANNER_PROP_STRATEGY_RECORD,
                                                     EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                                     EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
                                                     EMD_PLANNER_PROP_IS_AUTO_TUNE,
                                                     EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                                     EMD_PLANNER_PROP_CONTENT_STATUS,
                                                     EMD_PLANNER_PROP_XTV_EVENT_STATUS,
                                                     EMD_PLANNER_PROP_PROGRAMID
                                                 };

static EMD_PLANNER_PROP f_prep_col_content_by_reminder[] = {
                                                        EMD_PLANNER_PROP_PROGRAMID,
                                                        EMD_PLANNER_PROP_CHANNEL_NUMBER,
                                                        EMD_PLANNER_PROP_EVENT_REF
                                                    };

static const EMD_PLANNER_PROP f_prep_col_content_no_media_info_stored[] = {
                                                    EMD_PLANNER_PROP_PROGRAMID,
                                                    EMD_PLANNER_PROP_EVENT_START_TIME,
                                                    EMD_PLANNER_PROP_DURATION,
                                                    EMD_PLANNER_PROP_EVENT_MEDIA,
                                                    EMD_PLANNER_PROP_SERVICE_MEDIA
};

static EMD_PLANNER_PROP *f_prep_col_ppvr_update_properties;
static ULONG            f_prep_col_ppvr_update_properties_cnt;
static EMD_SIGNUP_PROP  *f_prep_col_signup_update_properties;
static ULONG            f_prep_col_signup_update_properties_cnt;

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static EMD_TRANS_SIGNUP_PROP  *f_prep_col_trans_signup_update_properties;
static ULONG            f_prep_col_trans_signup_update_properties_cnt;
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

static EMD_POSTER_PROP  *f_prep_col_poster_tbl_update_properties;
static ULONG            f_prep_col_poster_tbl_update_properties_cnt;

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
static EMD_DELETED_PROP  *f_prep_col_deleted_tbl_update_properties;
static ULONG            f_prep_col_deleted_tbl_update_properties_cnt;
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */

/* @brief : Execute (bind and step) a prepared statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_Execute(
                                DBP_DB_TYPE                 db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX  stmt_idx,
                                DBP_CONTENT_ELEMENT         *filter,
                                DBP_CONTENT_ELEMENT         *result)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    void            *res_hndl = NULL;
    ULONG           max_idx = GetSqlPrepareMaxStmtIdx(db_type);
    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_Execute");

    do
    {
        if (stmt_idx >= max_idx)
        {
            PVR_LOG_ERROR(("Param validation failed, stmt_idx[%d]", stmt_idx));
            break;
        }

        if ((NULL == filter) || (NULL == result))
        {
            PVR_LOG_ERROR(("Param validation failed, [NULL] filter or result"));
            break;
        }

        /* 1. Getting handle for the query session */
        if (DP_API_STATUS_OK != (sstatus = PVRDB_Prepared_Stmt_GetHandle(
                                            db_type, stmt_idx, &res_hndl)))
        {
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetHandle failed, sstatus[0x%x]",
                sstatus));
        }
        /* 2. Binding the filter value */
        else if (DP_API_STATUS_OK != (sstatus = PVRDB_Prepared_Stmt_Bind(
                                            db_type, filter, res_hndl)))
        {
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_Bind failed, sstatus[0x%x]",
                sstatus));
        }
        /* 3. Stepping to prepared statement */
        else if (DP_API_STATUS_CONTINUE != (sstatus = PVRDB_Prepared_Stmt_Step(
                                            db_type, res_hndl)))
        {
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_Step failed, sstatus[0x%x]", sstatus));
        }
        /* 4. Getting result from stepped statement */
        else if (DP_API_STATUS_OK != (sstatus = PVRDB_Prepared_Stmt_GetResult(
                                            db_type, res_hndl, result)))
        {
            PVR_LOG_ERROR(("PVRDB_Prepared_Stmt_GetResult failed, sstatus[0x%x]",
                sstatus));
        }
        else
        {
            sstatus = DP_API_STATUS_OK;
        }
    } while (FALSE);

    if (NULL != res_hndl)
    {
        /* 5. Resetting to use the statement */
        PVRDB_Prepared_Stmt_Reset(db_type, res_hndl);
        /* 6. Destroying result handle */
        PVRDB_Prepared_Stmt_DestroyResultHndl(db_type, res_hndl);
    }

    PVR_LOG_INFO1(("stmt_idx[%d], sstatus[0x%x]", stmt_idx, sstatus));
    return (sstatus);
}

/* @brief : Bind a prepared statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_GetHandle(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx,
                                void                            **res_hndl)
{
    PVRDB_SQL_PREPARE_STMT      *stmt = NULL;
    PVRDB_SQL_HANDLE            *pvrdb_sql_handle = NULL;
    PVRDB_PREPARE_RESULT_HNDL   *p_result_hndl = NULL;
    PVRDB_PREPARE_HELPERS       *pvrdb_prepare_helpers = NULL;
    SYSTEM_STATUS               sstatus = DP_API_STATUS_NOT_OK;
    ULONG                       max_idx = GetSqlPrepareMaxStmtIdx(db_type);

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_GetHandle");

    do
    {
        if (stmt_idx >= max_idx)
        {
            PVR_LOG_ERROR(("Param validation failed, stmt_idx[%d]", stmt_idx));
            break;
        }

        /* Allocating memory for result handle which will be given to user */
        p_result_hndl = (PVRDB_PREPARE_RESULT_HNDL *)DP_Malloc(sizeof(PVRDB_PREPARE_RESULT_HNDL));

        if (NULL == p_result_hndl)
        {
            PVR_LOG_ERROR(("Malloc Failed!"));
            break;
        }

        /* 1. Acquire db handle and use the associated prepare statement. */
        /* This handle will be released in PVRDB_Prepared_Stmt_DestroyResultHndl */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(db_type, DBP_GetCurrentSystemMode());

        if ((NULL == pvrdb_sql_handle) || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            PVR_LOG_ERROR(("Invalid SQL DB handle"));
            break;
        }

        stmt = &(pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx]);
        p_result_hndl->stmt_idx = stmt_idx;
        p_result_hndl->pvrdb_sql_handle = pvrdb_sql_handle;

        /* 2. In case query statement is not already prepared, prepare statement */
        if (NULL == stmt->prepare_statement)
        {
            PVR_LOG_INFO1(("Preparing query for stmt_idx[%d]", stmt_idx));

            pvrdb_prepare_helpers = GetDbPrepareHelpers(db_type);
            sstatus =
                pvrdb_prepare_helpers[stmt_idx].pvrdb_prepare_stmt(pvrdb_sql_handle, stmt);

             if (DP_API_STATUS_OK != sstatus)
            {
                PVR_LOG_ERROR(("Failed to prepare query for stmt_idx[%d]",
                               stmt_idx));
                stmt->prepare_statement = NULL;
                break;
            }
        }
        else
        {
            sstatus = DP_API_STATUS_OK;
        }
    } while (FALSE);

    /* 3. Returning result handle to user if success else freeing up resources */
    if (DP_API_STATUS_OK != sstatus)
    {
        if (NULL != pvrdb_sql_handle)
        {
            DP_DB_ReleaseReadHandle(db_type, pvrdb_sql_handle);
        }

        if (NULL != p_result_hndl)
        {
            DP_Free(p_result_hndl);
            p_result_hndl = NULL;
        }
    }
    else if (NULL != res_hndl)
    {
        *res_hndl = p_result_hndl;
    }

    PVR_LOG_INFO1(("stmt_idx[%d], sstatus[0x%x]", stmt_idx, sstatus));
    return (sstatus);
}

/* @brief : Bind a prepared statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_Bind(
                                DBP_DB_TYPE                     db_type,
                                DBP_CONTENT_ELEMENT             *filter,
                                void                            *res_hndl)
{
    PVRDB_SQL_PREPARE_STMT      *stmt = NULL;
    PVRDB_SQL_HANDLE            *pvrdb_sql_handle = NULL;
    PVRDB_PREPARE_RESULT_HNDL   *p_result_hndl = res_hndl;
    PVRDB_PREPARE_HELPERS       *pvrdb_prepare_helpers = NULL;
    SYSTEM_STATUS               sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_Bind");

    /* To avoid warning, since all PVRDB_Prep... interfaces are needing this
        info, let this argument be here, in future it may be useful */
    db_type = db_type;

    do
    {
        if ((NULL == filter) || (NULL == p_result_hndl) ||
            (NULL == p_result_hndl->pvrdb_sql_handle))
        {
            PVR_LOG_ERROR(("Param validation failed, [NULL] filter Or [NULL] result Handle"));
            break;
        }

        pvrdb_sql_handle = p_result_hndl->pvrdb_sql_handle;
        /* Getting prepared statement from SQL handle */
        stmt = &(pvrdb_sql_handle->pvrdb_sql_stmnt[p_result_hndl->stmt_idx]);

        if (NULL == stmt)
        {
            PVR_LOG_ERROR(("Prepare statement before bind "));
            break;
        }

        /* Clearing already binded values - needs to check */
        //sqlite3_clear_bindings(stmt->prepare_statement);
        /* 1. Bind prepared statement */
        pvrdb_prepare_helpers = GetDbPrepareHelpers(db_type);
        sstatus =
            pvrdb_prepare_helpers[p_result_hndl->stmt_idx].pvrdb_bind_stmt(stmt, filter);
    }while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/* @brief : Step to a prepared statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_Step(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_INVALID_PARAMETER;
    PVRDB_SQL_PREPARE_STMT      *stmt = NULL;
    PVRDB_SQL_PREPARE_STMT_IDX  stmt_idx = GetSqlPrepareMaxStmtIdx(db_type);
    PVRDB_PREPARE_RESULT_HNDL   *p_res_hndl = res_hndl;
    PVRDB_SQL_HANDLE            *pvrdb_sql_handle = NULL;
    int                         sql_step_status = SQLITE_OK;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_Step");

    /* To avoid warning, since all PVRDB_Prep... interfaces are needing this
        info, let this argument be here, in future it may be useful */
    db_type = db_type;

    do
    {
        if ((NULL == p_res_hndl)
            || (NULL == p_res_hndl->pvrdb_sql_handle))
        {
            PVR_LOG_ERROR(("Invalid params"));
            break;
        }

        pvrdb_sql_handle = p_res_hndl->pvrdb_sql_handle;
        stmt_idx = p_res_hndl->stmt_idx;

        stmt = &(pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx]);

        /* 'Step' operation status is retuned to caller as 'DP_API_STATUS_CONTINUE'
         * to iterate the results further
         */
        sstatus =
            StepStatement(stmt->prepare_statement, &sql_step_status);
    } while (FALSE);

    PVR_LOG_INFO1(("stmt_idx[%d], sstatus[0x%x]", stmt_idx, sstatus));
    return (sstatus);
}

/* @brief : get result of a stepped statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_GetResult(
                                DBP_DB_TYPE                 db_type,
                                void                        *res_hndl,
                                DBP_CONTENT_ELEMENT         *res_data)
{
    SYSTEM_STATUS               sstatus = DP_API_STATUS_INVALID_PARAMETER;
    PVRDB_SQL_PREPARE_STMT      *stmt = NULL;
    PVRDB_SQL_PREPARE_STMT_IDX  stmt_idx = GetSqlPrepareMaxStmtIdx(db_type);
    PVRDB_PREPARE_RESULT_HNDL   *p_res_hndl = res_hndl;
    PVRDB_RESULT_IDX_MAP_t      res_mapper = NULL;
    PVRDB_SQL_HANDLE            *pvrdb_sql_handle = NULL;
    PVRDB_PREPARE_HELPERS       *pvrdb_prepare_helpers = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_GetResult");

    do
    {
        if ((NULL == p_res_hndl) || (NULL == res_data)
            || (NULL == p_res_hndl->pvrdb_sql_handle))
        {
            PVR_LOG_ERROR(("Invalid params"));
            break;
        }

        pvrdb_sql_handle = p_res_hndl->pvrdb_sql_handle;
        stmt_idx = p_res_hndl->stmt_idx;

        /* Getting prepared statement from SQL handle */
        stmt = &(pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx]);

        /* Getting Result ID mapper */
        pvrdb_prepare_helpers = GetDbPrepareHelpers(db_type);
        res_mapper =
            pvrdb_prepare_helpers[stmt_idx].pvrdb_result_idx_map;

        sstatus = GetStatementResult(db_type, stmt->prepare_statement, res_mapper, res_data);
    }while(FALSE);

    PVR_LOG_INFO1(("stmt_idx[%d], sstatus[0x%x]", stmt_idx, sstatus));
    return (sstatus);
}

/* @brief : Reset prepared statement */
SYSTEM_STATUS PVRDB_Prepared_Stmt_Reset(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl)
{
    PVRDB_PREPARE_RESULT_HNDL   *p_res_hndl         = res_hndl;
    PVRDB_SQL_HANDLE            *pvrdb_sql_handle    = NULL;
    SYSTEM_STATUS               sstatus     = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_Reset");

    do
    {
        if ((NULL == p_res_hndl) || (NULL == p_res_hndl->pvrdb_sql_handle))
        {
            PVR_LOG_ERROR(("Invalid res_hndl"));
            sstatus = SYSTEM_STATUS_INVALID_PARAMETER;
            break;
        }

        pvrdb_sql_handle = p_res_hndl->pvrdb_sql_handle;

        if (p_res_hndl->stmt_idx < GetSqlPrepareMaxStmtIdx(db_type))
        {
            ResetStatement(
                pvrdb_sql_handle->pvrdb_sql_stmnt[p_res_hndl->stmt_idx].prepare_statement);
        }
        sstatus = DP_API_STATUS_OK;
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/* @brief : Destroys result handle */
SYSTEM_STATUS PVRDB_Prepared_Stmt_DestroyResultHndl(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl)
{
    PVRDB_PREPARE_RESULT_HNDL   *p_res_hndl         = res_hndl;
    PVRDB_SQL_HANDLE           *pvrdb_sql_handle    = NULL;

    SYSTEM_STATUS               sstatus     = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_Stmt_DestroyResultHndl");

    do
    {
        if ((NULL == p_res_hndl) || (NULL == p_res_hndl->pvrdb_sql_handle))
        {
            PVR_LOG_ERROR(("Invalid res_hndl"));
            sstatus = SYSTEM_STATUS_INVALID_PARAMETER;
            break;
        }

        pvrdb_sql_handle = p_res_hndl->pvrdb_sql_handle;

        if (p_res_hndl->stmt_idx < GetSqlPrepareMaxStmtIdx(db_type))
        {
            ResetStatement(
                pvrdb_sql_handle->pvrdb_sql_stmnt[p_res_hndl->stmt_idx].prepare_statement);
        }

        DP_DB_ReleaseReadHandle(db_type, pvrdb_sql_handle);

        DP_Free(p_res_hndl);
        sstatus = DP_API_STATUS_OK;
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/* @brief : Finalize all statements in f_pvrdb_prepare_helpers */
SYSTEM_STATUS PVRDB_Prepared_FinalizeAll(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_HANDLE                *pvrdb_sql_handle)
{
    ULONG                   l_indx = 0;
    SYSTEM_STATUS           sstatus = SYSTEM_STATUS_OK;
    int32_t                 sql_status = SQLITE_ERROR;
    ULONG                   max_idx = GetSqlPrepareMaxStmtIdx(db_type);
    PVRDB_SQL_PREPARE_STMT  *stmt = NULL;
    PVR_DECLARE_FUNCTION("PVRDB_Prepared_FinalizeAll");

    if ((NULL == pvrdb_sql_handle) || (NULL == pvrdb_sql_handle->db_read_handle))
    {
        PVR_LOG_ERROR(("Invalid sql db handle"));
        return (SYSTEM_STATUS_NOT_OK);
    }

    stmt = pvrdb_sql_handle->pvrdb_sql_stmnt;

    for (l_indx = 0; l_indx < max_idx; l_indx++)
    {
        if (NULL == stmt[l_indx].prepare_statement)
        {
            PVR_LOG_INFO1(("Uninitialized sql stmt at indx[%d]", l_indx));
            continue;
        }

        if(SQLITE_OK !=
           (sql_status = DP_SQLITE3_FINALIZE(stmt[l_indx].prepare_statement)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize failed with 0x%08X", sql_status));
            sstatus |= SYSTEM_STATUS_NOT_OK;
        }
        stmt[l_indx].prepare_statement = NULL;
    }

    PVR_LOG_INFO1(("sql_status[0x%x], sstatus[0x%x]", sql_status, sstatus));
    return (sstatus);
}

/* @brief : Finalize the statement in f_pvrdb_prepare_helpers */
SYSTEM_STATUS PVRDB_Prepared_FinalizeStmt(
                                        DBP_DB_TYPE                 db_type,
                                        PVRDB_SQL_PREPARE_STMT_IDX  stmt_idx)
{
    PVRDB_SQL_HANDLE        *pvrdb_sql_handle       = NULL;
    ULONG                   max_idx = GetSqlPrepareMaxStmtIdx(db_type);

    SYSTEM_STATUS   sstatus         = SYSTEM_STATUS_OK;
    int32_t         sql_status      = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("PVRDB_Prepared_FinalizeStmt");

    do
    {
        if (max_idx <= stmt_idx)
        {
            PVR_LOG_ERROR(("Invalid prepared stmt idx"));
            sstatus = SYSTEM_STATUS_NOT_OK;
            break;
        }

        /* 1. Acquire db handle and use the associated prepare statement. */
        pvrdb_sql_handle = DP_DB_AcquireReadHandle(db_type,
                                                DBP_GetCurrentSystemMode());
        if ((NULL == pvrdb_sql_handle) || (NULL == pvrdb_sql_handle->db_read_handle))
        {
            PVR_LOG_ERROR(("Invalid SQL DB handle"));
            break;
        }

        /* 2. Finalize the prepared statement if it is valid */
        if (NULL != pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx].prepare_statement)
        {
            if(SQLITE_OK !=
               (sql_status = DP_SQLITE3_FINALIZE(pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx].prepare_statement)))
            {
                PVR_LOG_ERROR(("sqlite3_finalize failed with 0x%08X", sql_status));
                sstatus |= SYSTEM_STATUS_NOT_OK;
            }
            pvrdb_sql_handle->pvrdb_sql_stmnt[stmt_idx].prepare_statement = NULL;
        }

        DP_DB_ReleaseReadHandle(db_type, pvrdb_sql_handle);
    } while (0);

    PVR_LOG_INFO1(("sql_status[0x%x], sstatus[0x%x]", sql_status, sstatus));
    return (sstatus);
}

SYSTEM_STATUS PVRPREPAREDQUERY_PrepareWriteStmt(DBP_DB_TYPE db_type,
                                DVR_SYSTEM_MODE mode,
                                PVRDB_INDEX db_index,
                                PVRDB_SQL_STMT_TYPE stmt_type)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    DP_DB_INFO      *db_info = NULL;
    PVRDB_SQL_PREPARE_STMT  *prepare_stmt = NULL;

    PVR_DECLARE_FUNCTION("PVRPREPAREDQUERY_PrepareWriteStmt");
    PVR_LOG_INFO1(("db_type[%d] mode[%d] db_index[%d] stmt_type[%d]",
                                db_type,
                                mode,
                                db_index,
                                stmt_type));

    do
    {
        if (((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_INDEX_BACKUP == db_index))
            || ((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_DB_TYPE_SIGNUP == db_type)))
        {
            /* For Live mode backup DB prepares are not required */
            break;
        }

        if (db_index >= PVRDB_INDEX_MAX)
        {
            PVR_LOG_FATAL(("Invalid db_index[%d]", db_index));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

        db_info = DP_DB_GetDataBaseInfo(db_type, mode);
        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            sstatus = DP_API_STATUS_NOT_OK;
            break;
        }

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
        {
            if (PVRDB_SQL_STMT_TYPE_INSERT == stmt_type)
            {
                prepare_stmt = &(db_info->trans_insert_stmt[db_index]);
            }
            else
            {
                prepare_stmt = &(db_info->trans_update_stmt[db_index]);
            }
        }
        else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        if (PVRDB_DB_TYPE_DELETED == db_type)
        {
            if (PVRDB_SQL_STMT_TYPE_INSERT == stmt_type)
            {
                prepare_stmt = &(db_info->deleted_tbl_insert_stmt[db_index]);
            }
            else
            {
                prepare_stmt = &(db_info->deleted_tbl_update_stmt[db_index]);
            }
        }
        else
#endif /*RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC*/
        if (PVRDB_DB_TYPE_POSTER == db_type)
        {
            if (PVRDB_SQL_STMT_TYPE_INSERT == stmt_type)
            {
                prepare_stmt = &(db_info->poster_tbl_insert_stmt[db_index]);
            }
            else
            {
                prepare_stmt = &(db_info->poster_tbl_update_stmt[db_index]);
            }
        }
        else
        {
            if (PVRDB_SQL_STMT_TYPE_INSERT == stmt_type)
            {
                prepare_stmt = &(db_info->insert_stmt[db_index]);
            }
            else
            {
                prepare_stmt = &(db_info->update_stmt[db_index]);
            }
        }

        if (NULL == prepare_stmt->prepare_statement)
        {
            if (PVRDB_DB_TYPE_PLANNER == db_type)
            {
                sstatus = PlannerInsertUpdateProps_Prepare(db_info->db_handle[db_index],
                                prepare_stmt,
                                stmt_type);

                if(PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
                {
                    if(DP_API_STATUS_OK != PlannerUpdateSeriesEpisodePrepareStmt(
                                                db_info->db_handle[db_index],
                                                &(db_info->update_series_episode_stmt[db_index])))
                    {
                        PVR_LOG_ERROR(("FAILED to create Series Episode update sql stmt"));
                    }
                    else
                    {
                        PVR_LOG_INFO1(("Series Episode update sql stmt create success"));
                    }
                }
            }
#ifdef PPVR_SERIES_SUPPORTED
            else if (PVRDB_DB_TYPE_SIGNUP == db_type)
            {
                sstatus = SignupInsertUpdateProps_Prepare(db_info->db_handle[db_index],
                                prepare_stmt,
                                stmt_type);
            }
#endif /* PPVR_SERIES_SUPPORTED */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
            {
                sstatus = TransSignupInsertUpdateProps_Prepare(db_info->db_handle[db_index],
                                prepare_stmt,
                                stmt_type);
            }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
            else if (PVRDB_DB_TYPE_DELETED == db_type)
            {
                sstatus = DeletedTblInsertUpdateProps_Prepare(db_info->db_handle[db_index],
                                prepare_stmt,
                                stmt_type);
            }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
            else if (PVRDB_DB_TYPE_POSTER == db_type)
            {
                sstatus = PosterTblInsertUpdateProps_Prepare(db_info->db_handle[db_index],
                                prepare_stmt,
                                stmt_type);
            }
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
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/*------------------------------------------------------------------------------*/
/* PPVR INSERT PROPERTIES  - This is DB update case & is not implemented inline */
/*                           with other prepared queries.                       */
/*------------------------------------------------------------------------------*/
SYSTEM_STATUS PVRPREPAREDQUERY_InsertProps(
                                DBP_DB_TYPE             db_type,
                                ULONG                   primary_key,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status)
{
    SYSTEM_STATUS           sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO              *db_info = NULL;
    DBP_CONTENT_ELEMENT     primary_key_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG                   cnt = 0;
    ULONG                   *update_properties_bind_indx = NULL;
    ULONG                   update_properties_bind_indx_cnt = 0;
    sqlite3_stmt            *prepare_stmt = NULL;

    PVR_DECLARE_FUNCTION("PVRPREPAREDQUERY_InsertProps");

    do
    {
        db_info = DP_DB_GetDataBaseInfo(db_type, DBP_GetCurrentSystemMode());
        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_ppvr_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_ppvr_update_properties_cnt;
            content_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            content_property.property_value.integer_value = primary_key;
        }
#ifdef PPVR_SERIES_SUPPORTED
        else if (PVRDB_DB_TYPE_SIGNUP == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_signup_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_signup_update_properties_cnt;
            content_property.pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
            content_property.property_value.integer_value = primary_key;
        }
#endif /* PPVR_SERIES_SUPPORTED */
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_trans_signup_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_trans_signup_update_properties_cnt;
            content_property.pvr_property_id  = (ULONG)EMD_TRANS_SIGNUP_PROP_TRANS_ID;
            content_property.property_value.integer_value = primary_key;
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        else if (PVRDB_DB_TYPE_DELETED == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_deleted_tbl_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_deleted_tbl_update_properties_cnt;
            content_property.pvr_property_id  = (ULONG)EMD_DELETED_PROP_PROGRAMID;
            content_property.property_value.integer_value = primary_key;
        }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
        else if (PVRDB_DB_TYPE_POSTER == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_poster_tbl_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_poster_tbl_update_properties_cnt;
            content_property.pvr_property_id  = (ULONG)EMD_POSTER_PROP_PROGRAMID;
            content_property.property_value.integer_value = primary_key;
        }
        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {

            if ((PVRDB_DB_TYPE_PLANNER == db_type) || (PVRDB_DB_TYPE_SIGNUP == db_type))
            {
                prepare_stmt = db_info->insert_stmt[cnt].prepare_statement;
            }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
            {
                prepare_stmt = db_info->trans_insert_stmt[cnt].prepare_statement;
            }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
            else if (PVRDB_DB_TYPE_DELETED == db_type)
            {
                prepare_stmt = db_info->deleted_tbl_insert_stmt[cnt].prepare_statement;
            }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
            else if (PVRDB_DB_TYPE_POSTER == db_type)
            {
                prepare_stmt = db_info->poster_tbl_insert_stmt[cnt].prepare_statement;
            }
            if(prepare_stmt == NULL)
            {
                PVR_LOG_FATAL(("Invalid prepare_stmt"));
                break;
            }

            PVR_LOG_INFO1(("db_index[%d]", cnt));
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            DP_SQLITE3_CLEAR_BINDINGS(prepare_stmt);
            ResetStatement(prepare_stmt);

            /* Bind update values */
            sstatus = BindInsertStatement(db_type,
                                        update_elements,
                                        update_properties_bind_indx,
                                        update_properties_bind_indx_cnt,
                                        DEFAULT_SQL_BIND_OFFSET,
                                        prepare_stmt);

            PVR_LOG_INFO1(("insert props bind sstatus[0x%x]", sstatus));
            /* Bind Program ID value whether or not it was already part of update_elements */
            primary_key_element.num_of_properties = 1;
            primary_key_element.content_property = &content_property;

            sstatus |=
                BindStatement(db_type,
                                &primary_key_element,
                                update_properties_bind_indx,
                                update_properties_bind_indx_cnt,
                                DEFAULT_SQL_BIND_OFFSET,
                                prepare_stmt);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Bind Failed"));
                break;
            }

            /* sql step */
            sstatus = StepStatement(prepare_stmt, sql_step_status);
            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Step Failed"));
                break;
            }
        }
    } while (FALSE);

    PVR_LOG_INFO1(("PVRPREPAREDQUERY_InsertProps EXIT: db_type = %d, sstatus[0x%x] sql_step_status[%d]", db_type, sstatus, sql_step_status));

    PVR_LOG_FN_EXIT(sstatus);
    return (sstatus);
}

/*------------------------------------------------------------------------------*/
/* PPVR UPDATE PROPERTIES  - This is DB update case & is not implemented inline */
/*                           with other prepared queries.                       */
/*------------------------------------------------------------------------------*/
SYSTEM_STATUS PVRPREPAREDQUERY_UpdateProps(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status)
{
    SYSTEM_STATUS       sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO          *db_info = NULL;
    BOOLEAN             db_access = FALSE;
    ULONG               filt_prop_list;
    ULONG               cnt = 0;
    ULONG               *update_properties_bind_indx = NULL;
    ULONG               update_properties_bind_indx_cnt = 0;
    sqlite3_stmt        *prepare_stmt = NULL;

    PVR_DECLARE_FUNCTION("PVRPREPAREDQUERY_UpdateProps");

    do
    {
        if (DP_API_STATUS_OK != DP_DB_AcquireDBAccess(db_type, DBC_DB_ACCESS_TYPE_UPDATE))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }

        db_access = TRUE;
        db_info = DP_DB_GetDataBaseInfo(db_type, DBP_GetCurrentSystemMode());
        if (PVRDB_DB_TYPE_PLANNER == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_ppvr_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_ppvr_update_properties_cnt;
            filt_prop_list = (ULONG)EMD_PLANNER_PROP_PROGRAMID;
        }
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
        else if (PVRDB_DB_TYPE_DELETED == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_deleted_tbl_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_deleted_tbl_update_properties_cnt;
            filt_prop_list = (ULONG)EMD_DELETED_PROP_PROGRAMID;
        }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
        else if (PVRDB_DB_TYPE_POSTER == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_poster_tbl_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_poster_tbl_update_properties_cnt;
            filt_prop_list = (ULONG)EMD_DELETED_PROP_PROGRAMID;
        }
#ifdef PPVR_SERIES_SUPPORTED
        else if (PVRDB_DB_TYPE_SIGNUP == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_signup_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_signup_update_properties_cnt;
            filt_prop_list = (ULONG)EMD_SIGNUP_PROP_AUTO_ID;
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
        {
            update_properties_bind_indx = (ULONG *)f_prep_col_trans_signup_update_properties;
            update_properties_bind_indx_cnt = f_prep_col_trans_signup_update_properties_cnt;
            filt_prop_list = (ULONG)EMD_TRANS_SIGNUP_PROP_TRANS_ID;
        }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif /* PPVR_SERIES_SUPPORTED */

        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        for (cnt = 0; cnt < PVRDB_INDEX_MAX; cnt++)
        {
            if ((PVRDB_DB_TYPE_PLANNER == db_type)||(PVRDB_DB_TYPE_SIGNUP == db_type))
            {
                prepare_stmt = db_info->update_stmt[cnt].prepare_statement;
            }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
            {
                prepare_stmt = db_info->trans_update_stmt[cnt].prepare_statement;
            }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
            else if (PVRDB_DB_TYPE_DELETED == db_type)
            {
                prepare_stmt = db_info->deleted_tbl_update_stmt[cnt].prepare_statement;
            }
#endif /* RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC */
           else if (PVRDB_DB_TYPE_POSTER == db_type)
            {
                prepare_stmt = db_info->poster_tbl_update_stmt[cnt].prepare_statement;
            }

            if(prepare_stmt == NULL)
            {
                PVR_LOG_FATAL(("Invalid prepare_stmt"));
                break;
            }
            PVR_LOG_INFO1(("db_index[%d]", cnt));
            if ((DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
                && (PVRDB_INDEX_BACKUP == cnt))
            {
                PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
                break;
            }

            DP_SQLITE3_CLEAR_BINDINGS(prepare_stmt);
            ResetStatement(prepare_stmt);

            /* Bind update values */
            sstatus =
                BindStatement(db_type,
                                update_elements,
                                update_properties_bind_indx,
                                update_properties_bind_indx_cnt,
                                DEFAULT_SQL_BIND_OFFSET,
                                prepare_stmt);

            PVR_LOG_INFO1(("update props bind sstatus[0x%x]", sstatus));

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            /* As Trans Signup and deleted doesnt have catalog entry so no need to sync */
            if (PVRDB_DB_TYPE_TRANS_SIGNUP != db_type)
            {
                /* Updating 'synchronisation with XDB' flag as 'FALSE' if the property going to set with XDB.
                 * Once all the properties written to XDB then XTV will set it to 'TRUE'.
                 */
                ResetPropSync(db_type, update_elements, prepare_stmt);
            }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

            /* Bind Where clause */
            sstatus |=
                BindStatement(db_type,
                                filter,
                                &filt_prop_list,
                                sizeof(filt_prop_list)/sizeof(ULONG),
                                update_properties_bind_indx_cnt + DEFAULT_SQL_BIND_OFFSET,
                                prepare_stmt);

            if (!SYSTEM_STATUS_IS_OK(sstatus))
            {
                PVR_LOG_ERROR(("Bind Failed"));
                break;
            }

            /* sql step */
            sstatus = StepStatement(prepare_stmt,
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
        DP_DB_ReleaseDBAccess(db_type, DBC_DB_ACCESS_TYPE_UPDATE);
    }

    PVR_LOG_FN_EXIT(sstatus);
    return (sstatus);
}

SYSTEM_STATUS PVRPREPAREDQUERY_GetSeriesPrepareStmt(
                                            DBP_DB_TYPE db_type,
                                            DVR_SYSTEM_MODE mode,
                                            PVRDB_INDEX db_index,
                                            sqlite3_stmt    **prepare_statement)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *db_info = NULL;

    PVR_DECLARE_FUNCTION("PVRPREPAREDQUERY_GetSeriesPrepareStmt");

    PVR_LOG_INFO1(("db_type[%d] mode[%d] db_index[%d] prepare_statement[0x%x]",
                                db_type,
                                mode,
                                db_index,
                                prepare_statement));
    do
    {
        if (((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_INDEX_BACKUP == db_index))
            || ((DVR_SYSTEM_MODE_LIVE == mode) && (PVRDB_DB_TYPE_SIGNUP == db_type)))
        {
            PVR_LOG_INFO1(("in LIVE mode backup db is ignored"));
            /* For Live mode backup DB prepares are not required */
            break;
        }

        if (db_index >= PVRDB_INDEX_MAX)
        {
            PVR_LOG_ERROR(("Invalid db_index[%d]", db_index));
            break;
        }

        if(NULL == prepare_statement)
        {
            PVR_LOG_ERROR(("NULL prepare stmt passed "));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        *prepare_statement = NULL;

        db_info = DP_DB_GetDataBaseInfo(db_type, mode);
        if ((NULL == db_info) || (NULL == db_info->db_handle[PVRDB_INDEX_PRIMARY]))
        {
            PVR_LOG_FATAL(("Corrupt DB handle"));
            break;
        }

        PVR_LOG_INFO1(("series episode prepare statment hdl:0x%x db_index:%u",
                    db_info->update_series_episode_stmt[db_index].prepare_statement,
                    db_index));

        if(db_info->update_series_episode_stmt[db_index].prepare_statement != NULL)
        {
            *prepare_statement = db_info->update_series_episode_stmt[db_index].prepare_statement;
            status = DP_API_STATUS_OK;
        }
        else
        {
            PVR_LOG_ERROR(("update series episode prepare_statement is NULL.It should be prepare during boot up"));
        }

    } while(FALSE);

    PVR_LOG_INFO1(("status[0x%x]", status));
    return (status);
}

/*----------------------------------------------------------------------------*/
/* UTILS                                                                      */
/*----------------------------------------------------------------------------*/
/* @brief : Reset a prepared statement */
static SYSTEM_STATUS Prepared_Stmt_Reset(
                                sqlite3_stmt                   *stmt)
{
    int32_t sql_status = SQLITE_ERROR;
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_OK;

    PVR_DECLARE_FUNCTION("Prepared_Stmt_Reset");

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

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/* Stepping to get results for the prepared statement */
static SYSTEM_STATUS StepStatement(
                                sqlite3_stmt    *stmt,
                                int             *sql_step_status)
{
    SYSTEM_STATUS           sstatus     = DP_API_STATUS_NOT_OK;
    int                     sql_status  = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION("StepStatement");

    /*step*/
    *sql_step_status = sql_status = sqlite3_step(stmt);

    /* Considering step is over and no more results */
    if (SQLITE_DONE == sql_status)
    {
        sstatus = DP_API_STATUS_OK;
    }
    /* Result found and user can get the results by calling 'GetStatementResult' */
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

    PVR_LOG_INFO3(("sstatus[0x%x] sql_step_status[%d]", sstatus, *sql_step_status));
    return sstatus;
}

/* Bind a content's program_id with prepared statement and step to get results for that content */
static SYSTEM_STATUS GetStatementResult(
                                DBP_DB_TYPE                 db_type,
                                sqlite3_stmt                *stmt,
                                PVRDB_RESULT_IDX_MAP_t      result_idx_map,
                                DBP_CONTENT_ELEMENT         *result)
{
    SYSTEM_STATUS           sstatus     = DP_API_STATUS_NOT_OK;
    ULONG                   prop        = EMD_PLANNER_PROP_MAX;
    PVRDB_SQL_DATATYPE      prop_type   = SQL_DATATYPE_NONE;
    UBYTE                   *string_value = NULL;
    LONG                    value_index = 0;
    int                     integer_value = 0;
    int                     string_length = 0;
    int                     cnt = 0;

    PVR_DECLARE_FUNCTION("GetStatementResult");

    if(NULL != result)
    {
        for(cnt = 0; cnt < result->num_of_properties; cnt++)
        {
            prop = result->content_property[cnt].pvr_property_id;
            prop_type = DP_DB_GetSQLDataType(db_type, prop);
            value_index = result_idx_map(prop);
            PVR_LOG_INFO3(("Stmt value_index [%ld]", value_index));
            if (INDEX_STMT_PROP_INVALID == value_index)
            {
                PVR_LOG_INFO1(("this expected prop[%d] is not part of prepared query", prop));
                continue;
            }

            switch(prop_type)
            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:          /* Integer and Boolean both handled here */
                    {
                        integer_value = sqlite3_column_int(stmt, value_index);
                        result->content_property[cnt].property_value.integer_value = integer_value;
                        PVR_LOG_INFO3(("db_type[%d] prop[%d] int/bool value [%ld]",
                                       db_type, prop, result->content_property[cnt].property_value.integer_value));
                        sstatus = DP_API_STATUS_OK;
                    }
                    break;

                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_VARCHAR:
                    {
                        string_value = (UBYTE*)sqlite3_column_text(stmt,value_index);
                        string_length = sqlite3_column_bytes(stmt,value_index);

                        if ((NULL != string_value) && (NULL !=
                            (char*)result->content_property[cnt].property_value.char_value.char_value))
                        {
                            if (string_length > result->content_property[cnt].property_value.char_value.length)
                            {
                                string_length = result->content_property[cnt].property_value.char_value.length;
                            }

                            memcpy((char*)result->content_property[cnt].property_value.char_value.char_value,
                                (const char *)string_value, string_length);

                            result->content_property[cnt].property_value.char_value.char_value[string_length] = '\0';

                            PVR_LOG_INFO3(("db_type[%d] prop[%d] char_value [%s] length[%d]",
                                           db_type, prop, result->content_property[cnt].property_value.char_value.char_value,
                                           string_length));
                        }
                        else if (NULL != string_value)
                        {
                            result->content_property[cnt].property_value.char_value.char_value = string_value;
                            result->content_property[cnt].property_value.char_value.length = string_length;
                            PVR_LOG_INFO3(("db_type[%d] prop[%d] char_value [%s] length[%d]",
                                           db_type, prop, result->content_property[cnt].property_value.char_value.char_value,
                                           string_length));
                        }
                        sstatus = DP_API_STATUS_OK;
                    }
                    break;

                case SQL_DATATYPE_BLOB:
                    {
                        string_value = (UBYTE *)sqlite3_column_blob(stmt, value_index);
                        string_length = sqlite3_column_bytes(stmt, value_index);

                        if ((NULL != string_value) && (NULL != result->content_property[cnt].property_value.priv_value.priv_value))
                        {
                            string_length -= sizeof (ULONG); /* subtracting the length field which we have stored part of blob */
                            if (string_length > result->content_property[cnt].property_value.priv_value.size)
                            {
                                string_length = result->content_property[cnt].property_value.priv_value.size;
                            }

                            memcpy(result->content_property[cnt].property_value.priv_value.priv_value,
                                        (char *)&string_value[sizeof(ULONG)], string_length);
                            result->content_property[cnt].property_value.priv_value.size = string_length;
                            PVR_LOG_INFO3(("SQL_DATATYPE_BLOB prop[%d] length[%d]",
                                           prop, string_length));
                        }
                        else if (NULL != string_value)
                        {
                            if (string_length > sizeof(ULONG))
                            {
                                result->content_property[cnt].property_value.priv_value.priv_value =
                                    &string_value[sizeof(ULONG)];
                                /* While storing BLOB, its size is stored in first 4 bytes of BLOB,
                                    thus reduce that size of ULONG from the column bytes size */
                                result->content_property[cnt].property_value.priv_value.size =
                                    string_length - sizeof(ULONG);
                            }

                            PVR_LOG_INFO3(("SQL_DATATYPE_BLOB prop[%d] length[%d]",
                                           prop, string_length));
                        }
                        sstatus = DP_API_STATUS_OK;
                    }
                    break;

                case SQL_DATATYPE_INT64:
                    {
                        sqlite3_int64 val = 0;
                        val = sqlite3_column_int64(stmt,value_index);
                        if ((PVRDB_DB_TYPE_PLANNER == db_type)
                            && (prop == EMD_PLANNER_PROP_EVENT_REF))
                        {
                            if (NULL != result->content_property[cnt].property_value.priv_value.priv_value)
                            {
                                DVB_EVENT_REF *event_ref = (DVB_EVENT_REF *)
                                    result->content_property[cnt].property_value.priv_value.priv_value;

                                DP_GET_EVENT_REF(val, event_ref);
                            }
                        }
                        else
                        {
#ifdef ENABLE_LP64_SUPPORT
                            result->content_property[cnt].property_value.dbp_xi64.val[0] =
                                (int)(val & 0x00000000FFFFFFFFLL);
                            result->content_property[cnt].property_value.dbp_xi64.val[1] =
                                (int)((val & 0xFFFFFFFF00000000LL) >> 32L);
#else
                            result->content_property[cnt].property_value.dbp_xi64.val[0] =
                                                                    (ULONG)(val & 0x00000000FFFFFFFFLL);
                            result->content_property[cnt].property_value.dbp_xi64.val[1] =
                                                                    (ULONG)((val & 0xFFFFFFFF00000000LL) >> 32);

#endif
                            PVR_LOG_INFO3(("prop[%d] high val[%ld] low val[%ld]",
                                prop, result->content_property[cnt].property_value.dbp_xi64.val[1],
                                result->content_property[cnt].property_value.dbp_xi64.val[0]));
                        }
                        sstatus = DP_API_STATUS_OK;
                    }
                    break;

                case SQL_DATATYPE_BOOLEAN:
                default:
                    PVR_LOG_FATAL(("Invalid datatype. Cant fetch data from table %d ",db_type));
                    break;
            }
        }
    }
    else
    {
        PVR_LOG_ERROR(("NULL pointer [result]"));
        sstatus = DP_API_STATUS_NOT_OK;
    }
    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return sstatus;
}

/* Resetting the Statement for executing again from begining of Table */
static void ResetStatement(sqlite3_stmt *stmt)
{
    int sql_status = SQLITE_ERROR;
    PVR_DECLARE_FUNCTION("ResetStatement");
    /* Try resetting & ignore any errors */
    if ((NULL != stmt) && (SQLITE_OK != (sql_status = DP_SQLITE3_RESET(stmt))))
    {
        PVR_LOG_WARN(("ResetStatement: sqlite3_reset(sqlite_statement: 0x%p) return 0x%08X" \
            " !!!! Ignoring error [0x%08X] !!!", stmt, sql_status, sql_status));

        /* This is required to avoid empty if block in release build */
        sql_status = sql_status;
    }
}

/* @brief : Bind content_prop value to prepared statement at bind index */
static SYSTEM_STATUS BindValue(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_PROPERTY    *content_prop,
                                ULONG                   bind_indx,
                                sqlite3_stmt            *stmt)
{
    PVRDB_SQL_DATATYPE      prop_type   = SQL_DATATYPE_NONE;
    int32_t                 sql_status  = SQLITE_ERROR;
    sqlite3_int64           sql_i64     = 0ULL;
    SYSTEM_STATUS           sstatus     = SYSTEM_STATUS_NOT_OK;
    DVB_EVENT_REF           *event_ref  = NULL;
    USHORT                  actual_string_len = 0;
    USHORT                  max_string_len = 0;
    UBYTE                   *string = NULL;
    UBYTE                   *local_string = NULL;

    PVR_DECLARE_FUNCTION("BindValue");

    prop_type = DP_DB_GetSQLDataType(db_type, content_prop->pvr_property_id);
    switch (prop_type)
    {
        case SQL_DATATYPE_CHAR:
        case SQL_DATATYPE_INTEGER:
        case SQL_DATATYPE_INT:
            sql_status = sqlite3_bind_int(stmt, bind_indx, content_prop->property_value.integer_value);
            PVR_LOG_INFO3(("Bind INT db_type[%d] prop[%d], val[%ld], bind_indx[%d], sql_status[%d]",db_type,
                    content_prop->pvr_property_id,
                    content_prop->property_value.integer_value, bind_indx,
                    sql_status));
        break;

        case SQL_DATATYPE_VARCHAR:
        {
            string = content_prop->property_value.char_value.char_value;
            max_string_len = content_prop->property_value.char_value.length;
            actual_string_len = max_string_len;

            if (string != NULL)
            {
                if (((PVRDB_DB_TYPE_PLANNER == db_type) && ((content_prop->pvr_property_id == EMD_PLANNER_PROP_TITLE)
                    || (content_prop->pvr_property_id == EMD_PLANNER_PROP_SYNOPSIS)
                    || (content_prop->pvr_property_id == EMD_PLANNER_PROP_CHANNEL_NAME)
                    || (content_prop->pvr_property_id == EMD_PLANNER_PROP_GRP_TITLE)
                    || (content_prop->pvr_property_id == EMD_PLANNER_PROP_DEFAULT_TITLE_NAME)
                    || (content_prop->pvr_property_id == EMD_PLANNER_PROP_EXTENDED_INFO)))
#ifdef PPVR_SERIES_SUPPORTED
                    || ((PVRDB_DB_TYPE_SIGNUP == db_type) && ((content_prop->pvr_property_id == EMD_SIGNUP_PROP_SHORT_NAME)
                    || (content_prop->pvr_property_id == EMD_SIGNUP_PROP_LONG_NAME)))
#endif
                  )
                {
#ifndef FEATURE_VWS_SUPPORT
                    /* Additional byte has been allocated for adding string format
                    * and NULL terminator.
                    */
                    max_string_len += 2;
                    local_string = (UBYTE*)DP_Malloc(max_string_len);
                    if (local_string != NULL)
                    {
                        memset(local_string, 0x00, max_string_len);
                        DPUTIL_ConvertToDVBString(string,
                                        local_string,
                                        &actual_string_len,
                                        max_string_len);

                        sql_status = sqlite3_bind_text(stmt, bind_indx,
                                        (char *)local_string,
                                        actual_string_len,
                                        SQLITE_TRANSIENT);
                        PVR_LOG_INFO3(("Bind CHAR db_type[%d] prop[%d], val[%s], len[%ld], bind_indx[%d] sql_status[%d]",db_type,
                                        content_prop->pvr_property_id,
                                        (char *)local_string,
                                        actual_string_len, bind_indx,
                                        sql_status));
                        DP_FREE(local_string);
                    }
#else
                    if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                    {
                        if (TRUE == APPBASE_FindUTF8StringPresent(string, &actual_string_len))
                        {
                            sql_status = sqlite3_bind_text(stmt, bind_indx,
                                    (char *)string,
                                    actual_string_len,
                                    SQLITE_TRANSIENT);
                        }
                        else if (OK == ENGAPICmcUtilGetUtf8StringFromDvbString(string,
                                       &local_string, &max_string_len))
                        {
                            sql_status = sqlite3_bind_text(stmt, bind_indx,
                                        (char *)local_string,
                                        max_string_len,
                                        SQLITE_TRANSIENT);
                             APIFree(local_string);
                        }
                        else
                        {
                            PVR_LOG_ERROR(("invalid string not in utf8/dvb Bind CHAR db_type[%d] prop[%d], \
                                            val[%s], len[%ld], bind_indx[%d] sql_status[%d]",db_type,
                                            content_prop->pvr_property_id,
                                            (char *)string,
                                            actual_string_len, bind_indx,
                                            sql_status));
                        }
                    }
                    else  if (DP_API_STRING_FORMAT_ASCII == g_dp_configurations.db_string_format)
                    {
                        if (OK == ENGAPICmcUtilGetAsciiStringFromDvbString(string,
                                    &local_string, &max_string_len))
                        {
                            sql_status = sqlite3_bind_text(stmt, bind_indx,
                                    (char *)local_string,
                                    max_string_len,
                                    SQLITE_TRANSIENT);
                            APIFree(local_string);
                        }
                        else
                        {
                            PVR_LOG_ERROR(("invalid string/not able to convert to ascii Bind CHAR \
                                        db_type[%d] prop[%d], val[%s], len[%ld], bind_indx[%d] sql_status[%d]",
                                        db_type, content_prop->pvr_property_id, (char *)string,
                                        actual_string_len, bind_indx, sql_status));
                        }
                    }
                    else
                    {
                            sql_status = sqlite3_bind_text(stmt, bind_indx,
                                    (char *)string,
                                    max_string_len,
                                    SQLITE_TRANSIENT);
                    }
#endif
                }
                else
                {
                    sql_status = sqlite3_bind_text(stmt, bind_indx,
                                        (char *)string,
                                        max_string_len,
                                        SQLITE_TRANSIENT);

                    PVR_LOG_INFO3(("Bind CHAR db_type[%d] prop[%d], val[%s], len[%ld], bind_indx[%d] sql_status[%d]",db_type,
                                        content_prop->pvr_property_id,
                                        (char *)content_prop->property_value.char_value.char_value,
                                        content_prop->property_value.char_value.length, bind_indx,
                                        sql_status));
                }
            }
        }
        break;

        case SQL_DATATYPE_INT64:
        {
            /* dbp_xi64.val[1] ==> ms 32 bits */
            /* dbp_xi64.val[0] ==> ls 32 bits */

            if ((PVRDB_DB_TYPE_PLANNER == db_type)
                    && (EMD_PLANNER_PROP_EVENT_REF == content_prop->pvr_property_id))
            {
                event_ref = (DVB_EVENT_REF *)content_prop->property_value.priv_value.priv_value;

                sql_i64 = DP_CREATE_EVENT_LOCATOR( event_ref->original_network_id, \
                                event_ref->transport_stream_id, \
                                event_ref->service_id, \
                                event_ref->event_id );

                PVR_LOG_INFO3(( "Bind : event_ref[%u,%u,%u,%u] event ref val[%lld]",
                                event_ref->event_id,
                                event_ref->service_id,
                                event_ref->transport_stream_id,
                                event_ref->original_network_id, sql_i64) );
            }
            else
            {
                sql_i64 = content_prop->property_value.dbp_xi64.val[1];
#ifdef ENABLE_LP64_SUPPORT
                sql_i64 <<= 32L;
#else
                sql_i64 <<= 32;
#endif
                sql_i64 |= content_prop->property_value.dbp_xi64.val[0];

                PVR_LOG_INFO3(("Bind INT64 sql_status[%d]", sql_status));
                PVR_LOG_INFO3(("Bind INT prop[%d], val[0x%lx 0x%lx], sql_status[%d]",
                                content_prop->pvr_property_id,
                                content_prop->property_value.dbp_xi64.val[1],
                                content_prop->property_value.dbp_xi64.val[0],
                                sql_status));
            }

            sql_status = sqlite3_bind_int64(stmt, bind_indx, sql_i64);
        }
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
    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/* @brief : bind filter values (subset) to prepared stmt as per order mentioned
            in prop_list (superset)
            bind_offset : offset for binding, for GET (select) & INSERT use default.
                             For UPDATE
                                - use default for binding update props
                                - use (update props count + 1) for binding filter */
static SYSTEM_STATUS BindStatement(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                ULONG                   *prop_list,
                                ULONG                   prop_list_sz,
                                ULONG                   bind_offset,
                                sqlite3_stmt            *stmt)
{
    ULONG           indx = 0;
    ULONG           bind_indx = 0;
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;
    bool            found = FALSE;

    PVR_DECLARE_FUNCTION("BindStatement");

    PVR_LOG_INFO3(("prop_list_sz[%d], filter num_of_properties[%ld]",
                   prop_list_sz, filter->num_of_properties));

    while (bind_indx < prop_list_sz)
    {
        found = FALSE;
        for (indx = 0; indx < filter->num_of_properties; indx++)
        {
            if (prop_list[bind_indx] == (ULONG)filter->content_property[indx].pvr_property_id)
            {
                sstatus =
                    BindValue(db_type, &filter->content_property[indx],
                                       bind_indx + bind_offset, stmt);
                found = TRUE;

                PVR_LOG_INFO3(("bind_indx[%d], emd_prop_id = [%d], sstatus[0x%x]",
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

    PVR_LOG_INFO1(("sstatus[0x%x] db_type[%d]", sstatus,db_type));
    PVR_LOG_FN_EXIT(sstatus);
    return (sstatus);
}

/* @brief : bind filter values (subset) to prepared stmt as per order mentioned
            in prop_list (superset). For properties which are not found in the list
            will be set with default values.
            bind_offset : offset for binding, for GET (select) & INSERT use default.
                             For UPDATE
                                - use default for binding update props
                                - use (update props count + 1) for binding filter */
static SYSTEM_STATUS BindInsertStatement(
                                DBP_DB_TYPE         db_type,
                                DBP_CONTENT_ELEMENT *filter,
                                ULONG               *prop_list,
                                ULONG               prop_list_sz,
                                ULONG               bind_offset,
                                sqlite3_stmt        *stmt)
{
    ULONG                   indx = 0;
    ULONG                   bind_indx = 0;
    SYSTEM_STATUS           sstatus = SYSTEM_STATUS_NOT_OK;
    BOOLEAN                 found = FALSE;
    DBP_CONTENT_PROPERTY    content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    BOOLEAN                 is_def_filled = FALSE;
    DP_DB_SCHEMA_PROP       *db_schema_prop = NULL;

    PVR_DECLARE_FUNCTION("BindInsertStatement");

    PVR_LOG_INFO1(("prop_list_sz[%d], filter num_of_properties[%ld]",
                   prop_list_sz, filter->num_of_properties));

    db_schema_prop = DP_DB_GetSchemaProp(db_type);
    while (bind_indx < prop_list_sz)
    {
        found = FALSE;
        for (indx = 0; indx < filter->num_of_properties; indx++)
        {
            if (prop_list[bind_indx] == (ULONG)filter->content_property[indx].pvr_property_id)
            {
                sstatus =
                    BindValue(db_type, &filter->content_property[indx],
                                       bind_indx + bind_offset, stmt);
                found = TRUE;

                PVR_LOG_INFO1(("bind_indx[%d], emd_prop_id = [%d], sstatus[0x%x]",
                               (bind_indx + bind_offset), prop_list[bind_indx], sstatus));
                break;
            }
        }

        if ((FALSE == found) && (TRUE == db_schema_prop[bind_indx].has_def_value))
        {
            is_def_filled = TRUE;
            content_property.pvr_property_id = bind_indx;
            switch(db_schema_prop[bind_indx].sql_datatype)

            {
                case SQL_DATATYPE_INTEGER:
                case SQL_DATATYPE_INT:
                case SQL_DATATYPE_CHAR:
                case SQL_DATATYPE_BOOLEAN:
                {
                    content_property.property_value.integer_value = (LONG)db_schema_prop[bind_indx].constraint;
                }
                break;

                case SQL_DATATYPE_INT64:
                case SQL_DATATYPE_BIGINT:
                {
#ifdef ENABLE_LP64_SUPPORT
                    content_property.property_value.dbp_xi64.val[0] = (int)db_schema_prop[bind_indx].constraint;
#else
                    content_property.property_value.dbp_xi64.val[0] = (LONG)db_schema_prop[bind_indx].constraint;
#endif
                    content_property.property_value.dbp_xi64.val[1] = 0;
                }
                break;

                case SQL_DATATYPE_VARCHAR:
                {
                    content_property.property_value.char_value.char_value = (UBYTE *)db_schema_prop[bind_indx].constraint;
                    content_property.property_value.char_value.length = (ULONG)strlen(db_schema_prop[bind_indx].constraint);
                }
                break;

                case SQL_DATATYPE_BLOB:
                default:
                    is_def_filled = FALSE;
                break;
            }

            if (TRUE == is_def_filled)
            {
                sstatus = BindValue(db_type, &content_property, bind_indx + bind_offset, stmt);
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

    PVR_LOG_INFO1(("sstatus[0x%x] db_type[%d]", sstatus,db_type));
    PVR_LOG_FN_EXIT(sstatus);
    return (sstatus);
}

/* @brief : create select string given pvr property list */
static ULONG DBSelectPropertyListToString(
                                DBP_DB_TYPE db_type,
                                ULONG       *pvr_prop_list,
                                ULONG       no_of_properties,
                                char        *stmt,
                                char        *delimiter)
{
    ULONG   indx = 0;
    ULONG   query_length = 0;
    char    *columnName = NULL;

    PVR_DECLARE_FUNCTION("DBSelectPropertyListToString");

    for (indx = 0; indx < no_of_properties; indx++)
    {
        columnName = (char *)DP_DB_GetPropertyName(db_type, pvr_prop_list[indx]);
        if (NULL != columnName)
        {
            query_length +=
                sprintf((char *)(stmt + query_length), "%s", columnName);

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


/* @brief : create sql update string given pvr property list */
static ULONG DBUpdatePropertyListToString(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *pvr_prop_list,
                                ULONG                   no_of_properties,
                                char                    *stmt,
                                char                    *delimiter)
{
    ULONG   indx = 0;
    ULONG   query_length = 0;
    char    *columnName = NULL;

    PVR_DECLARE_FUNCTION("DBUpdatePropertyListToString");

    for (indx = 0; indx < no_of_properties; indx++)
    {
        columnName = (char *)DP_DB_GetPropertyName(db_type, pvr_prop_list[indx]);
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

/* @brief : create sql insert string given pvr property list */
static ULONG DBInsertPropertyListToString(
                                DBP_DB_TYPE db_type,
                                ULONG       *pvr_prop_list,
                                ULONG       no_of_properties,
                                char        *stmt)
{
    ULONG   indx            = 0;
    ULONG   query_length    = 0;
    char    *columnName     = NULL;

    PVR_DECLARE_FUNCTION("DBInsertPropertyListToString");

    if (no_of_properties > 0)
    {
        for (indx = 0; indx < no_of_properties; indx++)
        {
            columnName = (char *)DP_DB_GetPropertyName(db_type, pvr_prop_list[indx]);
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

/* @brief : create filter / where string given pvr property list */
static ULONG DBFilterPropertyListToString(
                                DBP_DB_TYPE db_type,
                                ULONG       *pvr_prop_list,
                                ULONG       no_of_properties,
                                char        *stmt,
                                char        *delimiter)
{
    ULONG   indx            = 0;
    ULONG   query_length    = 0;
    char    *columnName      = NULL;

    PVR_DECLARE_FUNCTION("DBFilterPropertyListToString");

    for (indx = 0; indx < no_of_properties; indx++)
    {
        columnName = (char *)DP_DB_GetPropertyName(db_type, pvr_prop_list[indx]);
        if (NULL != columnName)
        {
            query_length += sprintf((char *)(stmt + query_length), "%s=? ", columnName);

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

static ULONG FormatReadQuery(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *select_props,
                                ULONG                   select_props_count,
                                DBP_CONTENT_REQ_PROP    *filter_props,
                                UBYTE                   *filter_str,
                                char                    *stmt,
                                char                    *delimiter)
{
    ULONG   query_length    = 0;

    query_length += sprintf((char *)(stmt + query_length), SQL_SELECT);

    /* select properties */
    query_length +=
        DBSelectPropertyListToString(db_type, select_props, select_props_count,
                                              (char *)(stmt + query_length), ",");

    query_length += sprintf((char *)(stmt + query_length), SQL_FROM "%s",
                        DP_DB_GetTableName(db_type));

    if (NULL != filter_props)
    {
        query_length += sprintf((char *)(stmt + query_length), SQL_WHERE);
        /* where condition */
        query_length +=
            DBFilterPropertyListToString(db_type, filter_props->prop_id_list,
                                        filter_props->num_props,
                                        (char *)(stmt + query_length), delimiter);
    }
    else if (NULL != filter_str)
    {
        query_length += sprintf((char *)(stmt + query_length), SQL_WHERE);
        /* where condition */
        query_length += sprintf((char *)(stmt + query_length), "%s", filter_str);
    }

    /* qyery terminator */
    query_length += sprintf((char *)(stmt + query_length), ";");

    return (query_length);
}

static ULONG FormatUpdateQuery(
                                DBP_DB_TYPE             db_type,
                                ULONG                   *update_props,
                                ULONG                   update_props_count,
                                DBP_CONTENT_REQ_PROP    *filter_props,
                                char                    *stmt)
{
    ULONG   query_length    = 0;

    query_length += sprintf((char *)(stmt + query_length), SQL_UPDATE "%s" SQL_SET,
        DP_DB_GetTableName(db_type));

    /* update properties */
    query_length +=
        DBUpdatePropertyListToString(db_type, update_props, update_props_count,
                                           (char *)(stmt + query_length), ",");

    query_length += sprintf((char *)(stmt + query_length), SQL_WHERE);

    /* where condition */
    query_length +=
        DBFilterPropertyListToString(db_type, filter_props->prop_id_list, filter_props->num_props,
                                              (char *)(stmt + query_length), SQL_AND);

    /* qyery terminator */
    query_length += sprintf((char *)(stmt + query_length), ";");

    return (query_length);
}

static ULONG FormatInsertQuery(
                                DBP_DB_TYPE         db_type,
                                ULONG               *insert_props,
                                ULONG               insert_props_count,
                                char                *stmt)
{
    ULONG   query_length    = 0;
    ULONG   loop_idx        = 0;
    UBYTE   *column_name    = NULL;

    query_length += sprintf((char *)(stmt + query_length), SQL_INSERT_INTO "%s",
                        DP_DB_GetTableName(db_type));
    query_length += sprintf((char *)(stmt + query_length), SQL_OPEN_PARENTHESIS);

    /* update properties */
    query_length +=
        DBInsertPropertyListToString(db_type, insert_props, insert_props_count,
                                           (char *)(stmt + query_length));

    query_length += sprintf((char *)(stmt + query_length), SQL_CLOSE_PARENTHESIS " VALUES ");
    query_length += sprintf((char *)(stmt + query_length), SQL_OPEN_PARENTHESIS);

    for (loop_idx = 0; loop_idx < insert_props_count; loop_idx++)
    {
        column_name = DP_DB_GetPropertyName(db_type, insert_props[loop_idx]);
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

static ULONG Prepare(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_STMT_TYPE             pvrdb_sql_stmt_type,
                                PVRDB_SQL_HANDLE                *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT          *pvrdb_sql_stmnt,
                                DBP_CONTENT_REQ_PROP            *required_props,
                                DBP_CONTENT_REQ_PROP            *filter_props,
                                UBYTE                           *filter_str,
                                char                            *delimiter)
{
    SYSTEM_STATUS       sstatus = SYSTEM_STATUS_NOT_OK;
    int32_t             sql_status = SQLITE_ERROR;
    char                *stmt = NULL;
    const char          *tail = NULL;
    USHORT              query_length = 0;
    USHORT              query_max_length = PVR_QUERY_SIZE;

    PVR_DECLARE_FUNCTION("Prepare");

    do {
        if (NULL == pvrdb_sql_handle->db_read_handle)
        {
            PVR_LOG_FATAL(("DB handle is invalid"));
            break;
        }

        if (NULL != pvrdb_sql_stmnt->prepare_statement)
        {
            /* For now this condition will never be executed */
            Prepared_Stmt_Reset(pvrdb_sql_stmnt->prepare_statement);
            PVR_LOG_WARN(("resetting, finalizing and assigning NULL for prepare_statement[0x%x]",
                pvrdb_sql_stmnt->prepare_statement));
            pvrdb_sql_stmnt->prepare_statement = NULL;
        }

        /* only GET query requires small query size else use default */
        query_max_length =
            (PVRDB_SQL_STMT_TYPE_GET == pvrdb_sql_stmt_type) ? query_max_length : PVR_QUERY_SIZE_6K;

        stmt = (char *)DP_Malloc(query_max_length);
        if(NULL == stmt)
        {
            PVR_LOG_FATAL(("DP_Malloc failed for size %d for stmt", query_max_length));
            break;
        }

        memset(stmt, 0x00, query_max_length);
        switch (pvrdb_sql_stmt_type)
        {
            case PVRDB_SQL_STMT_TYPE_GET:
                query_length =
                    FormatReadQuery(db_type,
                                            required_props->prop_id_list,
                                            required_props->num_props,
                                            filter_props,
                                            filter_str,
                                            stmt,
                                            delimiter);
                PVR_LOG_INFO1(("FormatReadQuery sql_query[%s] query_length[%d]",
                               stmt, query_length));
                break;
            case PVRDB_SQL_STMT_TYPE_UPDATE:
                query_length =
                    FormatUpdateQuery(db_type,
                                            required_props->prop_id_list,
                                            required_props->num_props,
                                            filter_props,
                                            stmt);

                PVR_LOG_INFO1(("FormatUpdateQuery sql_query[%s] query_length[%d]",
                               stmt, query_length));
                break;
            case PVRDB_SQL_STMT_TYPE_INSERT:
                query_length =
                    FormatInsertQuery(db_type,
                                            required_props->prop_id_list,
                                            required_props->num_props,
                                            stmt);
                PVR_LOG_INFO1(("FormatInsertQuery sql_query[%s] query_length[%d]",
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
    return (sstatus);
}

static LONG GetResultIdxMap(
                                ULONG prop_to_search,
                                const ULONG *prop_list,
                                ULONG prop_list_size)
{
    LONG value_idx = (LONG)INDEX_STMT_PROP_INVALID;
    LONG   cnt = 0;

    if ((NULL != prop_list) && (0 < prop_list_size))
    {
        for (cnt = 0; cnt < prop_list_size; cnt++)
        {
            if (prop_list[cnt] == prop_to_search)
            {
                value_idx = cnt;
                break;
            }
        }
    }

    return value_idx;
}
/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT                          */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentProperties_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP    required_props = {0};
    DBP_CONTENT_REQ_PROP    filter_content = {0};
    SYSTEM_STATUS           sstatus = SYSTEM_STATUS_NOT_OK;
    EMD_PLANNER_PROP        filter_props[] = {
                                                EMD_PLANNER_PROP_PROGRAMID
                                             };

    PVR_DECLARE_FUNCTION("GetContentProperties_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_content_properties;
    required_props.num_props        = (sizeof(f_prep_col_content_properties)/sizeof(EMD_PLANNER_PROP));
    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_PLANNER_PROP);

    sstatus =
        Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS GetContentProperties_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP        pvr_prop_list[]     = {
                                                    EMD_PLANNER_PROP_PROGRAMID
                                                  };
    USHORT                  no_of_properties = sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP);

    PVR_DECLARE_FUNCTION("GetContentProperties_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_PLANNER,
                            filter,
                            (ULONG *)pvr_prop_list,
                            no_of_properties,
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentProperties_ResultIdxMap(ULONG prop_to_search)
{
    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_content_properties,
        (sizeof(f_prep_col_content_properties)/sizeof(EMD_PLANNER_PROP)));
}

/*----------------------------------------------------------------------------*/
/* GetCDSProp  - PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID                          */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetCDSProp_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props          = {0};
    DBP_CONTENT_REQ_PROP        filter_content          = {0};

    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;

    EMD_PLANNER_PROP        filter_props[] = {
                                                EMD_PLANNER_PROP_PROGRAMID
                                             };

    PVR_DECLARE_FUNCTION("GetCDSProp_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_cds_props;
    required_props.num_props        = (sizeof(f_prep_col_cds_props)/sizeof(EMD_PLANNER_PROP));
    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_PLANNER_PROP);

    sstatus =
        Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetCDSProp_ResultIdxMap(ULONG prop_to_search)
{
    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_cds_props,
        (sizeof(f_prep_col_cds_props)/sizeof(EMD_PLANNER_PROP)));
}

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID         */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP    required_props  = {0};
    SYSTEM_STATUS           sstatus         = SYSTEM_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("GetContentByValidProgId_Prepare");

    required_props.num_props = PVRDB_GetCommonXDBProperties(
                            (EMD_PLANNER_PROP **)&required_props.prop_id_list);
    if (0 < required_props.num_props)
    {
        sstatus = Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                                pvrdb_sql_stmnt, &required_props, NULL, NULL, NULL);
    }

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentByValidProgId_ResultIdxMap(ULONG prop_to_search)
{
    EMD_PLANNER_PROP *prop_list = NULL;
    ULONG list_size = 0;

    list_size = PVRDB_GetCommonXDBProperties(&prop_list);

    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)prop_list,list_size);
}

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG             */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByTempProp_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props      = {0};
    DBP_CONTENT_REQ_PROP        filter_content      = {0};
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;

    EMD_PLANNER_PROP            res_prop_list[]     = {
                                                        EMD_PLANNER_PROP_PROGRAMID
                                                      };
    EMD_PLANNER_PROP        filter_props[] = {
                                                EMD_PLANNER_PROP_IS_DELETED,
                                                EMD_PLANNER_PROP_TEMP_BOOKED
                                             };

    PVR_DECLARE_FUNCTION("GetContentByTempProp_Prepare");

    required_props.num_props        = 1;
    required_props.prop_id_list     = (ULONG *)&res_prop_list[0];

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_PLANNER_PROP);


        sstatus =
        Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_OR);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS GetContentByTempProp_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP        filter_props[]      = {
                                                        EMD_PLANNER_PROP_IS_DELETED,
                                                        EMD_PLANNER_PROP_TEMP_BOOKED
                                                  };

    PVR_DECLARE_FUNCTION("GetContentByTempProp_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_PLANNER,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_PLANNER_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentByTempProp_ResultIdxMap(ULONG prop_to_search)
{
    EMD_PLANNER_PROP        res_prop_list[]     = {
                                                        EMD_PLANNER_PROP_PROGRAMID
                                                  };

    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)res_prop_list,
        (sizeof(res_prop_list)/sizeof(EMD_PLANNER_PROP)));
}

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME  */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByEvtRefStartTime_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props      = {0};
    DBP_CONTENT_REQ_PROP        filter_content      = {0};
    SYSTEM_STATUS               sstatus = SYSTEM_STATUS_NOT_OK;
    EMD_PLANNER_PROP            filter_props[] = {
                                                    EMD_PLANNER_PROP_EVENT_REF,
                                                    EMD_PLANNER_PROP_EVENT_START_TIME,
                                                    EMD_PLANNER_PROP_TEMP_BOOKED,
                                                    EMD_PLANNER_PROP_IS_SHOW,
                                                    EMD_PLANNER_PROP_IS_DELETED
                                                 };

    PVR_DECLARE_FUNCTION("GetContentByEvtRefStartTime_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_content_evtref_starttime_props;
    required_props.num_props        = (sizeof(f_prep_col_content_evtref_starttime_props)/sizeof(EMD_PLANNER_PROP));

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_PLANNER_PROP);

    if (0 < required_props.num_props)
    {
        sstatus =
            Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);
    }

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS GetContentByEvtRefStartTime_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP        filter_props[] = {
                                                 EMD_PLANNER_PROP_EVENT_REF,
                                                 EMD_PLANNER_PROP_EVENT_START_TIME,
                                                 EMD_PLANNER_PROP_TEMP_BOOKED,
                                                 EMD_PLANNER_PROP_IS_SHOW,
                                                 EMD_PLANNER_PROP_IS_DELETED
                                              };


    PVR_DECLARE_FUNCTION("GetContentByEvtRefStartTime_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_PLANNER,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_PLANNER_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentByEvtRefStartTime_ResultIdxMap(ULONG prop_to_search)
{
    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_content_evtref_starttime_props,
        (sizeof(f_prep_col_content_evtref_starttime_props)/sizeof(EMD_PLANNER_PROP)));
}

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_STRATERGY_REMINDER  */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByStratergyReminder_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props      = {0};
    DBP_CONTENT_REQ_PROP        filter_content      = {0};
    SYSTEM_STATUS               sstatus = SYSTEM_STATUS_NOT_OK;
    EMD_PLANNER_PROP            filter_props[] = {
                                                    EMD_PLANNER_PROP_STRATEGY_REMIND
                                                 };

    PVR_DECLARE_FUNCTION("GetContentByStratergyReminder_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_content_by_reminder;
    required_props.num_props        = (sizeof(f_prep_col_content_by_reminder)/sizeof(EMD_PLANNER_PROP));

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_PLANNER_PROP);

    if (0 < required_props.num_props)
    {
        sstatus =
            Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);
    }

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS GetContentByStratergyReminder_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP        filter_props[] = {
                                                EMD_PLANNER_PROP_STRATEGY_REMIND
                                             };

    PVR_DECLARE_FUNCTION("GetContentByStratergyReminder_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_PLANNER,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_PLANNER_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentByStratergyReminder_ResultIdxMap(ULONG prop_to_search)
{
    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_content_by_reminder,
        (sizeof(f_prep_col_content_by_reminder)/sizeof(EMD_PLANNER_PROP)));
}

/*----------------------------------------------------------------------------*/
/* GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_CONTENT                          */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetContentByNoMediaInfoStored_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP    required_props = {0};
    SYSTEM_STATUS           sstatus = SYSTEM_STATUS_NOT_OK;
    UBYTE* sql_query = NULL;
    uint32_t start_date_time = 0;
    uint32_t end_date_time = 0;

    PVR_DECLARE_FUNCTION("GetContentByNoMediaInfoStored_Prepare");

    do {
        sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE_256);

        if(NULL == sql_query)
        {
            PVR_LOG_FATAL(("DP_Malloc failed to allocate memory for query buffer "));
            break;
        }

        /*sql_query = [TmpBkd=0 AND Deletd=0 AND Cancld=0 AND Downld=0 AND Disprd=0 AND StgRec=1 AND (RcBoSt=1 OR RcBoSt=2 OR RcBoSt=3 OR RcBoSt=4) AND (EvtMed is null OR SerMed is null)]*/
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_CANCELLED, FALSE, SQL_AND);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);

        /* RECORD_BOOKING_STATUS = IN_PROGRESS || ENDING */
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_BOOKED, SQL_OR);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_STARTING, SQL_OR);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_IN_PROGRESS, SQL_OR);

        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDING, SQL_OR);
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
        sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED, SQL_AND);
        sstatus |= sprintf ((char *)(sql_query + strlen((const char *)sql_query)), "(%s >=:ST)",
        (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME));
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
        sstatus |= sprintf ((char *)(sql_query + strlen((const char *)sql_query)), "(%s is null)",
            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_MEDIA));
#ifdef CHANNEL_LOGO_IN_PVRDB
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OR);
        sstatus |= sprintf ((char *)(sql_query + strlen((const char *)sql_query)), "(%s is null)",
            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERVICE_MEDIA));
#endif
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

        sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                SQL_ORDER_BY"%s",
                PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));

        required_props.prop_id_list     = (ULONG *)f_prep_col_content_no_media_info_stored;
        required_props.num_props        = (sizeof(f_prep_col_content_no_media_info_stored)/sizeof(EMD_PLANNER_PROP));

        sstatus =
            Prepare(PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &required_props, NULL, sql_query, SQL_AND);
    }while(FALSE);

    if(NULL != sql_query)
    {
        DP_Free(sql_query);
    }

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}
static SYSTEM_STATUS GetContentByNoMediaInfoStored_Bind(
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP        filter_props[]      = {EMD_PLANNER_PROP_EVENT_START_TIME};

    PVR_DECLARE_FUNCTION("GetContentByNoMediaInfoStored_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_PLANNER,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_PLANNER_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);
        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetContentByNoMediaInfoStored_ResultIdxMap(ULONG prop_to_search)
{
    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_content_no_media_info_stored,
        (sizeof(f_prep_col_content_no_media_info_stored)/sizeof(EMD_PLANNER_PROP)));
}

static SYSTEM_STATUS PlannerInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP    update_props        = {0};
    DBP_CONTENT_REQ_PROP    filter_content      = {0};
    PVRDB_SQL_HANDLE        pvrdb_sql_handle    = { 0 };
    ULONG                   cnt                 = 0;
    EMD_PLANNER_PROP        filt_prop_list[]    = {
                                                        EMD_PLANNER_PROP_PROGRAMID
                                                  };

    PVR_DECLARE_FUNCTION("PlannerInsertUpdateProps_Prepare");

    do
    {
        if (NULL == f_prep_col_ppvr_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_ppvr_update_properties_cnt = PVRDB_GetPlannerDBPropCount();
            f_prep_col_ppvr_update_properties = (EMD_PLANNER_PROP *)DP_Malloc(
                        f_prep_col_ppvr_update_properties_cnt * sizeof(EMD_PLANNER_PROP));
        }

        if (NULL == f_prep_col_ppvr_update_properties)
        {
            f_prep_col_ppvr_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = (ULONG *)f_prep_col_ppvr_update_properties;
        update_props.num_props = f_prep_col_ppvr_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_ppvr_update_properties[cnt] = (EMD_PLANNER_PROP) cnt;
        }

        if (PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = (ULONG *)filt_prop_list;
            filter_content.num_props = (sizeof(filt_prop_list)/sizeof(EMD_PLANNER_PROP));
        }

        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = Prepare(PVRDB_DB_TYPE_PLANNER, stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, NULL, SQL_AND);
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS PosterTblInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP    update_props        = {0};
    DBP_CONTENT_REQ_PROP    filter_content      = {0};
    PVRDB_SQL_HANDLE        pvrdb_sql_handle    = { 0 };
    ULONG                   cnt                 = 0;
    EMD_POSTER_PROP         filt_prop_list[]    = {EMD_POSTER_PROP_PROGRAMID};

    PVR_DECLARE_FUNCTION("PosterTblInsertUpdateProps_Prepare");

    do
    {
        if (NULL == f_prep_col_poster_tbl_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_poster_tbl_update_properties_cnt = PVRDB_GetPosterTblDBPropCount();
            f_prep_col_poster_tbl_update_properties = (EMD_POSTER_PROP *)DP_Malloc(
                        f_prep_col_poster_tbl_update_properties_cnt * sizeof(EMD_POSTER_PROP));
        }

        if (NULL == f_prep_col_poster_tbl_update_properties)
        {
            f_prep_col_poster_tbl_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = (ULONG *)f_prep_col_poster_tbl_update_properties;
        update_props.num_props = f_prep_col_poster_tbl_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_poster_tbl_update_properties[cnt] = (EMD_POSTER_PROP) cnt;
        }

        if (PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = (ULONG *)filt_prop_list;
            filter_content.num_props = sizeof(filt_prop_list)/sizeof(filt_prop_list[0]);
        }
        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = Prepare(PVRDB_DB_TYPE_POSTER, stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, NULL, SQL_AND);
    } while (FALSE);

    return (sstatus);
}

#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
static SYSTEM_STATUS DeletedTblInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP    update_props        = {0};
    DBP_CONTENT_REQ_PROP    filter_content      = {0};
    PVRDB_SQL_HANDLE        pvrdb_sql_handle    = { 0 };
    ULONG                   cnt                 = 0;
    EMD_DELETED_PROP         filt_prop_list[]    = {EMD_DELETED_PROP_PROGRAMID};

    PVR_DECLARE_FUNCTION("DeletedTblInsertUpdateProps_Prepare");

    do
    {
        if (NULL == f_prep_col_deleted_tbl_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_deleted_tbl_update_properties_cnt = PVRDB_GetDeletedTblDBPropCount();
            f_prep_col_deleted_tbl_update_properties = (EMD_DELETED_PROP *)DP_Malloc(
                        f_prep_col_deleted_tbl_update_properties_cnt * sizeof(EMD_DELETED_PROP));
        }

        if (NULL == f_prep_col_deleted_tbl_update_properties)
        {
            f_prep_col_deleted_tbl_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = (ULONG *)f_prep_col_deleted_tbl_update_properties;
        update_props.num_props = f_prep_col_deleted_tbl_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_deleted_tbl_update_properties[cnt] = (EMD_DELETED_PROP) cnt;
        }

        if (PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = (ULONG *)filt_prop_list;
            filter_content.num_props = sizeof(filt_prop_list)/sizeof(filt_prop_list[0]);
        }
        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = Prepare(PVRDB_DB_TYPE_DELETED, stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, NULL, SQL_AND);
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}
#endif /*RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC*/

#ifdef PPVR_SERIES_SUPPORTED
/*
 * GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_ALL_SIGNUP_CONTENT
 * Description :
 *      Prepare statement to get all signup content without applying filter. So
 *      there won't be any bind() method for this prepared statement.
 */
static SYSTEM_STATUS GetAllSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    SYSTEM_STATUS         sstatus = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP  required_props = {0};

    PVR_DECLARE_FUNCTION("GetAllSignupContent_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_signup_update_properties;
    required_props.num_props        = f_prep_col_signup_update_properties_cnt;

    sstatus =
        Prepare(PVRDB_DB_TYPE_SIGNUP, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, NULL, NULL, NULL);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/*
 * Description :
 * Get result index map for the given property.
 */
static LONG GetAllSignupContent_ResultIdxMap(ULONG prop_to_search)
{
    LONG  return_val = (LONG)INDEX_STMT_PROP_INVALID;
    return_val= GetResultIdxMap((ULONG)prop_to_search, (ULONG *)f_prep_col_signup_update_properties,
                        f_prep_col_signup_update_properties_cnt);
    return return_val;
}

/*----------------------------------------------------------------------------*/
/*                */
/*----------------------------------------------------------------------------*/

/*
 * GET CONTENT  - PVRDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_TO_SYNC
 * Description :
 *      Prepare statement to get all valid signup content to synchronize(SYNC_WITH_XDB == FALSE).
 */

static SYSTEM_STATUS GetNonSynchronizedSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props      = {0};
    DBP_CONTENT_REQ_PROP        filter_content      = {0};
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;

    EMD_PLANNER_PROP        filter_props[] = {EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB};

    PVR_DECLARE_FUNCTION("GetNonSynchronizedSignupContent_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_signup_update_properties;
    required_props.num_props        = f_prep_col_signup_update_properties_cnt;

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP);
    sstatus =Prepare(PVRDB_DB_TYPE_SIGNUP, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}
/*
 * Description :
 *      Binding the property value as (SYNC_WITH_XDB == FALSE) to
 * filter all valid signup content to synchronize with XSignup.
 */
static SYSTEM_STATUS GetNonSynchronizedSignupContent_Bind(
                                    PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt,
                                    DBP_CONTENT_ELEMENT            *filter)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
#ifdef ENABLE_LP64_SUPPORT
    ULONG filter_props[]= {EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB};
#else
    EMD_SIGNUP_PROP filter_props[]= {EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB};
#endif

    PVR_DECLARE_FUNCTION("GetNonSynchronizedSignupContent_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_SIGNUP,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/*
 * Description :
 * Get the result index map for the given property.
 */
static SYSTEM_STATUS GetSignupContent_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP        required_props      = {0};
    DBP_CONTENT_REQ_PROP        filter_content      = {0};
    SYSTEM_STATUS   sstatus = SYSTEM_STATUS_NOT_OK;

    EMD_PLANNER_PROP        filter_props[] = {EMD_SIGNUP_PROP_AUTO_ID};

    PVR_DECLARE_FUNCTION("GetSignupContent_Prepare");

    required_props.prop_id_list     = (ULONG *)f_prep_col_signup_update_properties;
    required_props.num_props        = f_prep_col_signup_update_properties_cnt;

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP);
    sstatus = Prepare(PVRDB_DB_TYPE_SIGNUP, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                         pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

/*
 * Description :
 *      Binding the property value as (SYNC_WITH_XDB == FALSE) to
 * filter all valid signup content to synchronize with XSignup.
 */
static SYSTEM_STATUS GetSignupContent_Bind(
                                    PVRDB_SQL_PREPARE_STMT     *pvrdb_sql_stmnt,
                                    DBP_CONTENT_ELEMENT        *filter)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    EMD_SIGNUP_PROP filter_props[]= {EMD_SIGNUP_PROP_AUTO_ID};

    PVR_DECLARE_FUNCTION("GetSignupContent_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_SIGNUP,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS SignupInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP    update_props        = {0};
    DBP_CONTENT_REQ_PROP    filter_content      = {0};
    PVRDB_SQL_HANDLE        pvrdb_sql_handle    = { 0 };
    ULONG                   cnt                 = 0;
    EMD_SIGNUP_PROP         filt_prop_list[]    = {EMD_SIGNUP_PROP_AUTO_ID};

    PVR_DECLARE_FUNCTION("SignupInsertUpdateProps_Prepare");

    do
    {
        if (NULL == f_prep_col_signup_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_signup_update_properties_cnt = SIGNUPDB_GetSignupDBPropCount();
            f_prep_col_signup_update_properties = (EMD_SIGNUP_PROP *)DP_Malloc(
                        f_prep_col_signup_update_properties_cnt * sizeof(EMD_SIGNUP_PROP));
        }

        if (NULL == f_prep_col_signup_update_properties)
        {
            f_prep_col_signup_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = (ULONG *)f_prep_col_signup_update_properties;
        update_props.num_props = f_prep_col_signup_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_signup_update_properties[cnt] = (EMD_SIGNUP_PROP) cnt;
        }

        if (PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = (ULONG *)filt_prop_list;
            filter_content.num_props = (sizeof(filt_prop_list)/sizeof(EMD_SIGNUP_PROP));
        }

        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = Prepare(PVRDB_DB_TYPE_SIGNUP, stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, NULL, SQL_AND);
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
ULONG SIGNUPDB_GetCommonTransSignupProperties(EMD_TRANS_SIGNUP_PROP **prop_list)
{
    if (NULL != prop_list)
    {
        *prop_list = f_prep_col_trans_signup_update_properties;
    }

    return f_prep_col_trans_signup_update_properties_cnt;
}

static SYSTEM_STATUS TransSignupInsertUpdateProps_Prepare(
                                sqlite3                 *db_handle,
                                PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt,
                                PVRDB_SQL_STMT_TYPE     stmt_type)
{
    SYSTEM_STATUS           sstatus             = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQ_PROP    update_props        = {0};
    DBP_CONTENT_REQ_PROP    filter_content      = {0};
    PVRDB_SQL_HANDLE        pvrdb_sql_handle    = { 0 };
    ULONG                   cnt                 = 0;
    EMD_SIGNUP_PROP         filt_prop_list[]    = {EMD_TRANS_SIGNUP_PROP_TRANS_ID};

    PVR_DECLARE_FUNCTION("TransSignupInsertUpdateProps_Prepare");

    do
    {
        if (NULL == f_prep_col_trans_signup_update_properties)
        {
            /* No need to free this memory as it is needed for any mode of box */
            f_prep_col_trans_signup_update_properties_cnt = SIGNUPDB_GetTransSignupDBPropCount();
            f_prep_col_trans_signup_update_properties = (EMD_TRANS_SIGNUP_PROP *)DP_Malloc(
                        f_prep_col_trans_signup_update_properties_cnt * sizeof(EMD_TRANS_SIGNUP_PROP));
        }

        if (NULL == f_prep_col_trans_signup_update_properties)
        {
            f_prep_col_trans_signup_update_properties_cnt = 0;
            PVR_LOG_FATAL(("DP_Malloc failed for prop_id_list"));
            break;
        }

        update_props.prop_id_list = (ULONG *)f_prep_col_trans_signup_update_properties;
        update_props.num_props = f_prep_col_trans_signup_update_properties_cnt;
        for (cnt = 0; cnt < update_props.num_props; cnt++)
        {
            f_prep_col_trans_signup_update_properties[cnt] = (EMD_TRANS_SIGNUP_PROP) cnt;
        }

        if (PVRDB_SQL_STMT_TYPE_UPDATE == stmt_type)
        {
            filter_content.prop_id_list = (ULONG *)filt_prop_list;
            filter_content.num_props = sizeof(filt_prop_list)/sizeof(filt_prop_list[0]);
        }

        /* Though it is named as read handle, it is not here. Since, initial framework
            design had it in this name and in future it can be changed */
        pvrdb_sql_handle.db_read_handle = db_handle;
        sstatus = Prepare(PVRDB_DB_TYPE_TRANS_SIGNUP, stmt_type, &pvrdb_sql_handle,
                             pvrdb_sql_stmnt, &update_props, &filter_content, NULL, SQL_AND);
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif

static void ResetPropSync(
                                DBP_DB_TYPE         db_type,
                                DBP_CONTENT_ELEMENT *update_element,
                                sqlite3_stmt        *sql_prepare_statement)
{
    DBP_CONTENT_PROPERTY    content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    ULONG                   indx = 0;
    ULONG                   sync_prop_id = 0;
    ULONG                   *update_properties_bind_indx = NULL;
    ULONG                   update_properties_bind_indx_cnt = 0;

    PVR_DECLARE_FUNCTION("ResetPropSync");

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        sync_prop_id = EMD_PLANNER_PROP_IS_SYNC_WITH_XDB;
        update_properties_bind_indx = (ULONG *)f_prep_col_ppvr_update_properties;
        update_properties_bind_indx_cnt = f_prep_col_ppvr_update_properties_cnt;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        sync_prop_id = EMD_SIGNUP_PROP_IS_SYNC_WITH_XDB;
        update_properties_bind_indx = (ULONG *)f_prep_col_signup_update_properties;
        update_properties_bind_indx_cnt = f_prep_col_signup_update_properties_cnt;
    }
#endif

    /* Add property strings */
    for (indx = 0; indx < update_element->num_of_properties; indx++)
    {
        if (DP_DB_IsXTVProperty(db_type,
                update_element->content_property[indx].pvr_property_id))
        {
            /* Updating 'synchronisation with XDB' flag as 'FALSE' if the property going to set with XDB.
             * Once all the properties written to disk then XTV will set it to 'TRUE'.
             *
             * This property should not be mapped with any of the XTV property at any case.
             */
            /* Link the properties */
            content_element.content_property = &content_property[0];
            DBP_UPDATE_INT_CONTENT_PROP(content_property, sync_prop_id, FALSE,
                content_element.num_of_properties);

            /* Bind Sync flag values */
            BindStatement(db_type,
                            &content_element,
                            (ULONG *)update_properties_bind_indx,
                            update_properties_bind_indx_cnt,
                            DEFAULT_SQL_BIND_OFFSET,
                            sql_prepare_statement);
            break;
        }
    }

    return;
}

static PVRDB_PREPARE_HELPERS *GetDbPrepareHelpers(
                                DBP_DB_TYPE             db_type)
{
    PVRDB_PREPARE_HELPERS   *pvrdb_prepare_helpers = NULL;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        pvrdb_prepare_helpers = (PVRDB_PREPARE_HELPERS *)f_pvrdb_prepare_helpers;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if(PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        pvrdb_prepare_helpers = (PVRDB_PREPARE_HELPERS *)f_transdb_prepare_helpers;
    }
#endif
#ifdef PPVR_SERIES_SUPPORTED
    else if(PVRDB_DB_TYPE_SIGNUP== db_type)
    {
        pvrdb_prepare_helpers = (PVRDB_PREPARE_HELPERS *)f_signupdb_prepare_helpers;
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if(PVRDB_DB_TYPE_TRANS_SIGNUP== db_type)
    {
        pvrdb_prepare_helpers = (PVRDB_PREPARE_HELPERS *)f_trans_signupdb_prepare_helpers;
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif /* PPVR_SERIES_SUPPORTED */

    return pvrdb_prepare_helpers;
}

static ULONG GetSqlPrepareMaxStmtIdx(DBP_DB_TYPE db_type)
{
    ULONG   max_idx = 0;

    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        max_idx = PVRDB_SQL_PREPARE_STMT_SIZE;
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (PVRDB_DB_TYPE_TRANSCODE == db_type)
    {
        max_idx = TRANSDB_SQL_PREPARE_STMT_SIZE;
    }
#endif
#ifdef PPVR_SERIES_SUPPORTED
    else if (PVRDB_DB_TYPE_SIGNUP == db_type)
    {
        max_idx = SIGNUPDB_SQL_PREPARE_STMT_SIZE;
    }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    else if (PVRDB_DB_TYPE_TRANS_SIGNUP == db_type)
    {
        max_idx = TRANS_SIGNUPDB_SQL_PREPARE_STMT_SIZE;
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
#endif

    return max_idx;
}

#ifdef ENABLE_SYNC_AND_GO
/*----------------------------------------------------------------------------*/
/* GET CONTENT  - TRANSDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID         */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetTransItemstByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP    required_props  = {0};
    SYSTEM_STATUS           sstatus         = SYSTEM_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("GetTransItemstByValidProgId_Prepare");

    required_props.num_props = TRANSDB_GetCommonTransProperties(
                            (EMD_TRANSCODE_PROP **)&required_props.prop_id_list);
    if (0 < required_props.num_props)
    {
        sstatus = Prepare(PVRDB_DB_TYPE_TRANSCODE, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                                pvrdb_sql_stmnt, &required_props, NULL, NULL, NULL);
    }

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetTransItemsByValidProgId_ResultIdxMap(ULONG prop_to_search)
{
    EMD_TRANSCODE_PROP *prop_list = NULL;
    ULONG list_size = 0;

    list_size = TRANSDB_GetCommonTransProperties(&prop_list);

    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)prop_list,list_size);
}
#endif

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
/*----------------------------------------------------------------------------*/
/* GET CONTENT - TRANS_SIGNUPDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID */
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS GetTransSignupItemstByValidProgId_Prepare(
                                PVRDB_SQL_HANDLE               *pvrdb_sql_handle,
                                PVRDB_SQL_PREPARE_STMT         *pvrdb_sql_stmnt)
{
    DBP_CONTENT_REQ_PROP    required_props  = {0};
    DBP_CONTENT_REQ_PROP    filter_content  = {0};
    SYSTEM_STATUS           sstatus         = SYSTEM_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("GetTransSignupItemstByValidProgId_Prepare");

    required_props.num_props = SIGNUPDB_GetCommonTransSignupProperties(
                            (EMD_TRANS_SIGNUP_PROP **)&required_props.prop_id_list);

    EMD_PLANNER_PROP        filter_props[] = {EMD_TRANS_SIGNUP_PROP_TRANS_ID};

    filter_content.prop_id_list     = (ULONG *)&filter_props[0];
    filter_content.num_props        = sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP);
    sstatus = Prepare(PVRDB_DB_TYPE_TRANS_SIGNUP, PVRDB_SQL_STMT_TYPE_GET, pvrdb_sql_handle,
                            pvrdb_sql_stmnt, &required_props, &filter_content, NULL, SQL_AND);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static SYSTEM_STATUS GetTransSignupItemstByValidProgId_Bind(
                                    PVRDB_SQL_PREPARE_STMT     *pvrdb_sql_stmnt,
                                    DBP_CONTENT_ELEMENT        *filter)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    EMD_SIGNUP_PROP filter_props[]= {EMD_TRANS_SIGNUP_PROP_TRANS_ID};

    PVR_DECLARE_FUNCTION("GetTransSignupItemstByValidProgId_Bind");

    do
    {
        if ((NULL == filter) || (NULL == pvrdb_sql_stmnt))
        {
            PVR_LOG_ERROR(("Validation : NULL Input Parameter"));
            break;
        }

        if (NULL == pvrdb_sql_stmnt->prepare_statement)
        {
            PVR_LOG_ERROR(("Failed [NULL] prepared statement"));
            break;
        }

        /* bind the parameters */
        sstatus =
            BindStatement(PVRDB_DB_TYPE_TRANS_SIGNUP,
                            filter,
                            (ULONG *)filter_props,
                            sizeof(filter_props)/sizeof(EMD_SIGNUP_PROP),
                            DEFAULT_SQL_BIND_OFFSET,
                            pvrdb_sql_stmnt->prepare_statement);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            PVR_LOG_ERROR(("Failed to bind statement"));
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO1(("sstatus[0x%x]", sstatus));
    return (sstatus);
}

static LONG GetTransSignupItemsByValidProgId_ResultIdxMap(ULONG prop_to_search)
{
    EMD_TRANS_SIGNUP_PROP *prop_list = NULL;
    ULONG list_size = 0;

    list_size = SIGNUPDB_GetCommonTransSignupProperties(&prop_list);

    return GetResultIdxMap((ULONG)prop_to_search, (ULONG *)prop_list,list_size);
}

#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

static SYSTEM_STATUS PlannerUpdateSeriesEpisodePrepareStmt(
                                        sqlite3                  *db_handle,
                                        PVRDB_SQL_PREPARE_STMT  *pvrdb_sql_stmnt)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int             sql_status = SQLITE_OK;
    UBYTE           sql_query[PVR_QUERY_SIZE_128] = UPDATE_SERIES_EPISODE_SQL_QUERY;
    char            *sqlite_status_message = NULL;

    PVR_DECLARE_FUNCTION("PlannerUpdateSeriesEpisodePrepareStmt");

    PVR_LOG_INFO1(("db_handle[0x%x] pvrdb_sql_stmnt[0x%x]",
                                db_handle,
                                pvrdb_sql_stmnt));
    do
    {
        if( (NULL == pvrdb_sql_stmnt) || (NULL == db_handle))
        {
            PVR_LOG_ERROR(("NULL arg passed pvrdb_sql_stmnt:0x%x db_handle:0x%x", pvrdb_sql_stmnt, db_handle));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(pvrdb_sql_stmnt->prepare_statement == NULL)
        {
            PVR_LOG_INFO1(("update series episode prepare_statement is NULL.prepare sql query:%s", sql_query));

            if (SQLITE_OK !=
                (sql_status = DP_SQLITE3_PREPARE_V2(db_handle,
                                                 sql_query, strnlen_s(sql_query, PVR_QUERY_SIZE_128),
                                                 &(pvrdb_sql_stmnt->prepare_statement),
                                                 &sqlite_status_message)))
            {
                PVR_LOG_ERROR(("series episode sqlite3_prepare_v2 failed with 0x%08X, err [%s] msg:%s query:%s",
                               sql_status, sqlite3_errmsg(db_handle), sqlite_status_message, sql_query));
            }
            else
            {
                PVR_LOG_INFO1(("series episode prepare statment is success", sql_query));
            }
            status = SQL_STATUS_TO_SYSTEM_STATUS(sql_status);
        }

    } while(FALSE);

    PVR_LOG_INFO1(("status[0x%x]", status));
    return (status);
}

