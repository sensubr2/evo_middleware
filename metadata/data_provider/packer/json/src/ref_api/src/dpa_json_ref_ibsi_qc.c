/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF_API
*  Task/Module Name    : DB functionalities
*  File Name           : dpa_json_ref_ibsi_qc.c
*  Author              : REF Users, REFrees teams
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* includes */
#ifdef ENABLE_IBSI_SUPPORT
#include <semaphore.h>
#include <unistd.h>

#include "system_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "vwss_api.h"
#include "dp_api.h"
#include "type.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "vws_json.h"

/* LPS includes */
#include "lpsapi_common.h"

#include "dp_internal.h"
#include "pvr_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"

#include "dpa_json_util.h"
#include "dpa_json_pps.h"

#include "dpa_json_ref_common.h"
#include "dpa_json_ref_internal.h"


#include "db_client_api.h"
#include "db_dir_cache.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"
#include "service_db_cfg.h"
#include "dp_db_util.h"
#include "dpa_json_ref_ibsi_qc.h"
/* Threadpool Includes */
#include "threadpool_api.h"

/************************internal variables**********************************/

enum _REF_IBSI_HDL_DBC_MASK_
{
    REF_IBSI_HDL_NUM_DB_SER_DBC_MASK        = DBC_IBSI_SOURCE_DB_SERVICE,
    REF_IBSI_HDL_NUM_DB_SSQ_DBC_MASK        = DBC_IBSI_SOURCE_DB_SERVICE_SEQ,
    REF_IBSI_HDL_NUM_DB_EVE_DBC_MASK        = DBC_IBSI_SOURCE_DB_EVENT,
    REF_IBSI_HDL_NUM_DB_RMD_DBC_MASK        = DBC_IBSI_SOURCE_DB_RICH_METADATA,
    REF_IBSI_HDL_STR_DB_EVE_DBC_MASK        = DBC_IBSI_SOURCE_DB_EVENT_STRING,
    REF_IBSI_HDL_STR_DB_RMD_DBC_MASK        = DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING,

    REF_IBSI_HDL_NUM_DB_ENC_DBC_MASK        = DBC_IBSI_SOURCE_DB_ENC,
};

enum _REF_IBSI_HDL_DIR_MASK_
{
    REF_IBSI_HDL_NUM_DB_SSQ_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_SERVICE_SEQ,
    REF_IBSI_HDL_NUM_DB_EVE_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_EVENT_DB,
    REF_IBSI_HDL_NUM_DB_RMD_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_RMD_DB,
    REF_IBSI_HDL_STR_DB_EVE_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB,
    REF_IBSI_HDL_STR_DB_RMD_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB,

    REF_IBSI_HDL_NUM_DB_ENC_DIR_MASK        = DIRECTORY_DB_USAGE_TYPE_ENC,
};

enum _REF_IBSI_DB_OPEN_MASK_
{
    REF_IBSI_HDL_NUM_SER_ONLY_DB_OPEN_MASK    =  DBC_IBSI_SOURCE_DB_SERVICE,
    REF_IBSI_HDL_NUM_DB_OPEN_MASK             = (DBC_IBSI_SOURCE_DB_SERVICE |
                                                DBC_IBSI_SOURCE_DB_SERVICE_SEQ |
                                                DBC_IBSI_SOURCE_DB_EVENT),

    REF_IBSI_HDL_STR_DB_OPEN_MASK             = (DBC_IBSI_SOURCE_DB_EVENT_STRING),

    REF_IBSI_HDL_RMD_NUM_DB_OPEN_MASK         = (DBC_IBSI_SOURCE_DB_RICH_METADATA),

    REF_IBSI_HDL_RMD_STR_DB_OPEN_MASK         = (DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING)

};

#define GET_REF_IBSI_MAX_DB_COUNT(handle_type) handle_type##_DB_MAX
#define GET_REF_IBSI_DB_MAX_QRY(db_type) db_type##_QRY_MAX
#define GET_REF_IBSI_DBC_MASK(db_type) db_type##_DBC_MASK
#define GET_REF_IBSI_DIR_MASK(db_type) db_type##_DIR_MASK
#define GET_REF_IBSI_DB_OPEN_MASK(handle_type) handle_type##_DB_OPEN_MASK

#define EXIT_IF_NOT_OK(status, new_status, log_msg) \
        if (status != DP_API_STATUS_OK) \
        {   \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, log_msg); \
            status = new_status;\
            goto Exit;  \
        }

#define EXIT_IF_NOT_OK_OR_NO_DATA(status, new_status, log_msg) \
        if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NO_DATA) \
        {   \
            DIAG_LOG_ERROR(g_dp_diag_segment_id, log_msg); \
            status = new_status;\
            goto Exit;  \
        }

#define LOCK_IBSI_SEMAPHORE()   sem_wait(&f_db_ibsi_semaphore)
#define UNLOCK_IBSI_SEMAPHORE() sem_post(&f_db_ibsi_semaphore)

typedef struct _REF_IBSI_DB_INFO_
{
    BOOLEAN new_basic_db_acquired;
    BOOLEAN new_rmd_db_acquired;
    SHORT   active_basic_db;
    SHORT   active_rmd_db;
    char    new_basic_file_name[IBSI_MAX_FILE_NAME_LENGTH];
    char    new_rmd_file_name[IBSI_MAX_FILE_NAME_LENGTH];
    char    active_basic_file_name[IBSI_MAX_FILE_NAME_LENGTH];
    char    active_rmd_file_name[IBSI_MAX_FILE_NAME_LENGTH];

} REF_IBSI_DB_INFO;

const char *f_ref_ibsi_service_queries[] =
{
    /* SQL Query for Channels count */
        "SELECT count(*) FROM \
        (SELECT * FROM SERVICE \
            LEFT JOIN GENRE ON SERVICE.S_LCN = GENRE.S_LCN \
            LEFT JOIN BLOCKED ON SERVICE.S_LCN = BLOCKED.S_LCN \
            LEFT JOIN FAVORITE ON SERVICE.S_LCN = FAVORITE.S_LCN \
                and FAVORITE.S_USERID = IFNULL(:1,FAVORITE.S_USERID) \
        WHERE (s_SystemFlags & \
        ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
         "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
         S_SERVICETRIPLET = IFNULL(:2, S_SERVICETRIPLET) AND \
     (CASE :3 WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:4, 0), IFNULL(:5, 0), IFNULL(:6, 0), \
        IFNULL(:7, 0), IFNULL(:8, 0), IFNULL(:9, 0), IFNULL(:10, 0), \
        IFNULL(:11, 0), IFNULL(:12, 0), IFNULL(:13, 0)) END) \
      AND \
     (CASE :14 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
           ELSE S_TYPE IN ( IFNULL(:15, 0), IFNULL(:16, 0), IFNULL(:17, 0), \
        IFNULL(:18, 0), IFNULL(:19, 0), IFNULL(:20, 0)) END) GROUP BY SERVICE.S_LCN )",
    /* SQL Query for Channels info */
        "SELECT S_SERVICETRIPLET, S_TYPE, S_NAME, SERVICE.S_LCN, \
        GROUP_CONCAT(S_GENRE), s_SystemFlags, \
        case WHEN BLOCKED.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
        case WHEN FAVORITE.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
        S_MEDIA FROM SERVICE \
            LEFT JOIN GENRE ON SERVICE.S_LCN = GENRE.S_LCN \
            LEFT JOIN BLOCKED ON SERVICE.S_LCN = BLOCKED.S_LCN \
            LEFT JOIN FAVORITE ON SERVICE.S_LCN = FAVORITE.S_LCN \
                and FAVORITE.S_USERID = IFNULL(:1,FAVORITE.S_USERID) \
        WHERE (s_SystemFlags & \
        ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
         "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
         S_SERVICETRIPLET = IFNULL(:2, S_SERVICETRIPLET)  AND \
     (CASE :3 WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:4, 0), IFNULL(:5, 0), IFNULL(:6, 0), \
        IFNULL(:7, 0), IFNULL(:8, 0), IFNULL(:9, 0), IFNULL(:10, 0), \
        IFNULL(:11, 0), IFNULL(:12, 0), IFNULL(:13, 0)) END) \
      AND \
     (CASE :14 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
        ELSE S_TYPE IN ( IFNULL(:15, 0), IFNULL(:16, 0), IFNULL(:17, 0), \
        IFNULL(:18, 0), IFNULL(:19, 0), IFNULL(:20, 0)) END) GROUP BY SERVICE.S_LCN \
         LIMIT IFNULL(:21,0),\
             IFNULL(:22,"GET_STRING_FROM_INTEGER(REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE)") ",
    "SELECT s_LCN FROM BLOCKED WHERE s_LCN = IFNULL(:1,0)",
    "SELECT s_LCN FROM FAVORITE WHERE s_LCN = IFNULL(:1,0)",
    /* SQL Query to get channels count for middleware/channels */
    "SELECT count(*) FROM \
        (SELECT S_SERVICETRIPLET FROM SERVICE WHERE \
            (CASE :1 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
                ELSE S_TYPE IN ( IFNULL(:2, 0), IFNULL(:3, 0), IFNULL(:4, 0), \
                IFNULL(:5, 0), IFNULL(:6, 0), IFNULL(:7, 0)) END) AND \
                S_LCN < IFNULL(:8, S_LCN) AND \
            (CASE :9 WHEN 65535 THEN S_SYSTEMFLAGS_2 = S_SYSTEMFLAGS_2 OR S_SYSTEMFLAGS_2 IS NULL \
                ELSE (S_SYSTEMFLAGS_2 & ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING")) \
                = ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING") END))",
    /* SQL Query to get channel offset for given LCN for middleware/channels */
    "SELECT count(*) FROM \
        (SELECT S_LCN FROM SERVICE WHERE \
            (CASE :1 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
                ELSE S_TYPE IN ( IFNULL(:2, 0), IFNULL(:3, 0), IFNULL(:4, 0), \
                IFNULL(:5, 0), IFNULL(:6, 0), IFNULL(:7, 0)) END) AND \
            S_LCN < IFNULL(:8, S_LCN) AND \
            (CASE :9 WHEN 65535 THEN S_SYSTEMFLAGS_2 = S_SYSTEMFLAGS_2 OR S_SYSTEMFLAGS_2 IS NULL \
                ELSE (S_SYSTEMFLAGS_2 & ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING")) \
                = ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING") END) AND \
            S_LCN <= IFNULL(:10, S_LCN))",
    /* SQL Query to get channel items for middleware/channels */
    "SELECT S_SERVICETRIPLET, S_TYPE, S_NAME, S_APPINFO, S_LCN, \
         S_MEDIA FROM SERVICE WHERE \
         (CASE :1 WHEN 65535 THEN S_TYPE = S_TYPE OR S_TYPE IS NULL \
             ELSE S_TYPE IN ( IFNULL(:2, 0), IFNULL(:3, 0), IFNULL(:4, 0), \
             IFNULL(:5, 0), IFNULL(:6, 0), IFNULL(:7, 0)) END) AND \
         S_LCN < IFNULL(:8, S_LCN) AND \
         (CASE :9 WHEN 65535 THEN S_SYSTEMFLAGS_2 = S_SYSTEMFLAGS_2 OR S_SYSTEMFLAGS_2 IS NULL \
             ELSE (S_SYSTEMFLAGS_2 & ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING")) \
             = ("SERVICE_IN_ACTIVE_PROFILE_MASK_STRING") END) ORDER BY S_LCN \
         LIMIT IFNULL(:10,0),IFNULL(:11,0)",
     /* SQL Query to get service triplet and type for given LCN */
    "SELECT S_SERVICETRIPLET, S_TYPE, S_NAME, S_APPINFO FROM SERVICE WHERE \
         S_LCN = IFNULL(:1,0)"
};

const char *f_ref_ibsi_ser_seq_queries[] =
{
    "SELECT s_handle FROM %s%sService WHERE s_network_id=(:1) AND s_ts_id=(:2) AND "
    "s_service_id=(:3)",

    "SELECT s_handle, s_network_id ,s_ts_id ,s_service_id FROM %s%sService WHERE s_handle = (:1)"
};


const char *f_ref_ibsi_event_queries[] =
{
    "SELECT "CONTENT_FIELDS" FROM %s%sEvent WHERE e_row_id >= (:1) AND e_row_id <= (:2) "
    "AND e_event_id = IFNULL(:3,e_event_id)",

    "SELECT "CONTENT_FIELDS" FROM %s%sEvent "
    "where (e_row_id > :1) AND (e_row_id <= :2) AND ((e_row_id - event.e_duration) < :3)",

    "SELECT "CONTENT_FIELDS" FROM %s%sEvent WHERE e_row_id = (:1)",

    "SELECT "CONTENT_FIELDS" FROM %s%sEvent WHERE e_row_id >= (:1) AND e_row_id <= (:2) LIMIT 1"
};

const char *f_ref_ibsi_rmd_queries[] =
{
    "SELECT e_production_year,e_season_number, e_episode_number, e_audio_languages, "
    "e_subtitle_languages FROM %s%sRICH_META_DATA WHERE e_content_id = IFNULL(:1, 0)"
};


const char *f_ref_ibsi_string_evt_queries[] =
{
    "SELECT e_row_id,e_string_handle_for_name,e_string_handle_for_synopsis from "
    "%s%sString_Index where e_row_id=(:1)",

    "SELECT e_string FROM %s%sString WHERE e_string_handle = (:1)",

    "SELECT e_string_handle FROM %s%sString WHERE e_string_type = (:1) AND e_string LIKE (:2)",

    "SELECT e_row_id FROM %s%sString_Index WHERE e_string_handle_for_name= (:1)"
};

const char *f_ref_ibsi_string_rmd_queries[] =
{
    "SELECT DISTINCT E_STRING_HANDLE FROM %s%sRICH_META_DATA_STRING_INDEX \
    WHERE E_CONTENT_ID = IFNULL(:1, 0)",

/* 7. getting string and string type from rmd string db */
    "SELECT E_STRING, E_STRING_TYPE FROM %s%sRICH_META_DATA_STRING "
    "WHERE E_STRING_HANDLE = IFNULL(:1, 0)"
};

/***************** static ********************/

static REF_IBSI_PREP_STMTS_HANDLE f_ref_prep_stmt_handles[2][REF_IBSI_HDL_MAX][REF_MAX_PREPARE_STATEMENT_SETS];

static REF_IBSI_DB_INFO f_ref_db_info;
static sem_t f_db_ibsi_semaphore  = {{0}};
static BOOLEAN f_db_ibsi_semaphore_initialized = FALSE;

/************************************/

/******************* static functions declarations ***************************/

static SYSTEM_STATUS PrepareQueries(REF_IBSI_HDL handle_type,
                                       REF_IBSI_PREP_STMTS_HANDLE *stmt_handle);

static SYSTEM_STATUS PrepareIBSIQuery(DBC_IBSI_SOURCE_DB_MASK open_db_mask,
                                         USHORT db_type,
                                         DBC_IBSI_SOURCE_DB_MASK db_mask,
                                         USHORT queries_count,
                                         USHORT db_usage_type,
                                         const char **stmts,
                                         REF_IBSI_PREP_STMTS_HANDLE *stmt_handle);

static SYSTEM_STATUS PrepareStmt(sqlite3 *db_handle,
                                   sqlite3_stmt **stmnt,
                                   const char *sql_stmnt,
                                   UBYTE *db_alias,
                                   UBYTE *db_table_seperator);

static SYSTEM_STATUS GetSegmentCount(USHORT db_mask,
                                          USHORT *count,
                                          USHORT db_usage_type);

static SYSTEM_STATUS GetSegmentAliasName( DBC_IBSI_SOURCE_DB_MASK source_db,
                                                USHORT db_index,
                                                UBYTE *db_alias_name,
                                                UBYTE *db_alias_sep);

static SYSTEM_STATUS FinalizePreparedIBSIQueries(REF_IBSI_PREP_STMTS_HANDLE *handle, USHORT db_idx);

static SYSTEM_STATUS UpdateDBInfo(ULONG notification_type, DBC_IBSI_INFO *ibsi_info);

static SYSTEM_STATUS ReleasePreparedStatements(DBC_IBSI_INFO *ibsi_info);

static BOOLEAN CompareFiles(char *file_1, char *file_2);

static BOOLEAN CopyFile(char *dest, char *src);

/******************* External functions declarations ***************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_Init()
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT hdl_count = 0U, stmt_count = 0U, db_type_idx = 0U;
    REF_IBSI_PREP_STMTS_HANDLE *handle = NULL;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_Init");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(f_db_ibsi_semaphore_initialized)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("REF IBSI DB handles already initialized."));
    }
    else if(0 != sem_init(&f_db_ibsi_semaphore, 0, 1))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("sem_init(f_db_ibsi_semaphore) failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        f_db_ibsi_semaphore_initialized = TRUE;
        f_ref_db_info.active_basic_db = -1;
        f_ref_db_info.active_rmd_db = -1;
        f_ref_db_info.new_basic_db_acquired = FALSE;
        f_ref_db_info.new_rmd_db_acquired = FALSE;

        for(db_type_idx = 0; db_type_idx < 2; db_type_idx++)
        {
            for(hdl_count = 0; hdl_count < REF_IBSI_HDL_MAX; hdl_count++)
            {
                for(stmt_count = 0; stmt_count < REF_MAX_PREPARE_STATEMENT_SETS; stmt_count++)
                {
                    handle = &(f_ref_prep_stmt_handles[db_type_idx][hdl_count][stmt_count]);
                    memset_s(handle,sizeof(REF_IBSI_PREP_STMTS_HANDLE),0,sizeof(REF_IBSI_PREP_STMTS_HANDLE));
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL handle_type,
                            REF_IBSI_PREP_STMTS_HANDLE **stmt_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_MAX_LIMIT_REACHED;
    SHORT hdl_index = 0;
    REF_IBSI_PREP_STMTS_HANDLE *handle = NULL;
    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params = NULL;
    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_LockAndGetDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    USHORT db_dir_type = 0;

    ref_dpa_config_params = (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    if (!stmt_handle ||
        (handle_type < REF_IBSI_HDL_NUM_SER_ONLY) ||
        (handle_type >= REF_IBSI_HDL_MAX))
    {
       DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid parameter."));
       return DP_API_STATUS_INVALID_PARAMETER;
    }

    LOCK_IBSI_SEMAPHORE();

    if ((handle_type == REF_IBSI_HDL_NUM || handle_type == REF_IBSI_HDL_STR) && (f_ref_db_info.active_basic_db != -1))
    {
        db_dir_type = (f_ref_db_info.active_basic_db ? 1 : 0);
    }
    else if ((handle_type == REF_IBSI_HDL_RMD_NUM || handle_type == REF_IBSI_HDL_RMD_STR) && (f_ref_db_info.active_rmd_db != -1))
    {
        db_dir_type = (f_ref_db_info.active_rmd_db ? 1 : 0);
    }
    else if(handle_type == REF_IBSI_HDL_NUM_SER_ONLY)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("REF_IBSI_HDL_NUM_SER_ONLY"));
        db_dir_type = 0;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DB not yet initialized for handle_type[%d]", handle_type));
        goto Exit;
    }


    for(hdl_index = 0; hdl_index < ref_dpa_config_params->ref_max_prepare_statement_sets; hdl_index++)
    {

        if (REF_IBSI_IS_DB_HANDLE_USED(f_ref_prep_stmt_handles[db_dir_type][handle_type][hdl_index]))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("handle_type [%d] at hdl_index[%d] is in use.",
                handle_type,hdl_index));

            continue;
        }


        REF_IBSI_LOCK_FREE_HANDLE(f_ref_prep_stmt_handles[db_dir_type][handle_type][hdl_index]);
        handle= &f_ref_prep_stmt_handles[db_dir_type][handle_type][hdl_index];

        DIAG_LOG_INFO(g_dp_diag_segment_id,("preparing queries for handle_type[%d] hdl_index[%d] for db_dir_type[%d]",hdl_index, hdl_index, db_dir_type));
        status = PrepareQueries(handle_type, handle);
        if(!SYSTEM_STATUS_IS_OK(status) && DP_API_STATUS_NO_DATA != status)
        {/*Caller is not expected to call the release handle function in error scenario, must unlock this handle before returning.*/

            REF_IBSI_RELASE_LOCKED_HANDLE(handle);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("error while preparing statements, unlocking handle. status[0x%x]",
                status));
        }
        else
        {
            *stmt_handle = handle;
            status = DP_API_STATUS_OK;
            DIAG_LOG_INFO(g_dp_diag_segment_id,("Found handle[0x%x] for handle_type [%d] at hdl_index[%d]",
                handle,handle_type,hdl_index));
        }

        break;
    }

Exit:
    UNLOCK_IBSI_SEMAPHORE();

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(REF_IBSI_PREP_STMTS_HANDLE *handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_ReleaseLockedDBHandle");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("handle[0x%x]\n", handle));

    if (!handle)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid parameters..."));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        REF_IBSI_RELASE_LOCKED_HANDLE(handle);
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static REF_IBSI_HDL geNumberofDBFromHandle(REF_IBSI_HDL handle_type)
{
    REF_IBSI_HDL max_db_count = 0;
    switch(handle_type)
    {
    case REF_IBSI_HDL_NUM_SER_ONLY:
        max_db_count = REF_IBSI_HDL_NUM_SER_ONLY_DB_MAX;
    break;
    case REF_IBSI_HDL_NUM:
        max_db_count = REF_IBSI_HDL_NUM_DB_MAX;
    break;

    case REF_IBSI_HDL_STR:
        max_db_count = REF_IBSI_HDL_STR_DB_MAX;
    break;

    case REF_IBSI_HDL_RMD_NUM:
        max_db_count = REF_IBSI_HDL_RMD_NUM_DB_RMD;
    break;

    case REF_IBSI_HDL_RMD_STR:
        max_db_count = REF_IBSI_HDL_RMD_STR_DB_RMD;
    break;
    default:
        max_db_count = 0;
    }
    return max_db_count;
}
/******************* static functions ***************************/
static SYSTEM_STATUS PrepareQueries(REF_IBSI_HDL handle_type,
                                       REF_IBSI_PREP_STMTS_HANDLE *stmt_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("PrepareQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!stmt_handle->prep_stmt_db)
    {/*Fresh set, allocate memory.*/
        stmt_handle->db_count = geNumberofDBFromHandle(handle_type);

        if (!(stmt_handle->prep_stmt_db = DPA_JSON_Malloc(
            stmt_handle->db_count * sizeof(PREP_STMT_DB))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("malloc failed for pointer[0x%x],  size[%d]",
                stmt_handle->prep_stmt_db,stmt_handle->db_count * sizeof(PREP_STMT_DB)));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }

        memset(stmt_handle->prep_stmt_db, 0,
                (stmt_handle->db_count * sizeof(PREP_STMT_DB)));
    }

    if (handle_type == REF_IBSI_HDL_NUM) /* Basic Non-String DB's */
    {
        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM),
                                  REF_IBSI_HDL_NUM_DB_SER,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_SER),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_SER),
                                  0U,
                                  f_ref_ibsi_service_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing SERVICE statements [0x%x]",status));

        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM),
                                  REF_IBSI_HDL_NUM_DB_SSQ,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_SSQ),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_SSQ),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_NUM_DB_SSQ),
                                  f_ref_ibsi_ser_seq_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing SERVICE_SEQ statements [0x%x]",status));

        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM),
                                  REF_IBSI_HDL_NUM_DB_EVE,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_EVE),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_EVE),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_NUM_DB_EVE),
                                  f_ref_ibsi_event_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing EVENT statements [0x%x]",status));
    }
    else if(handle_type == REF_IBSI_HDL_NUM_SER_ONLY)
    {
        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM_SER_ONLY),
                                  REF_IBSI_HDL_NUM_DB_SER,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_SER),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_SER),
                                  0U,
                                  f_ref_ibsi_service_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing SERVICE statements [0x%x]",status));

    }
    else if (handle_type == REF_IBSI_HDL_STR) /* Basic String DB's */
    {
        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_STR),
                                  REF_IBSI_HDL_STR_DB_EVE,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_STR_DB_EVE),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_STR_DB_EVE),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_STR_DB_EVE),
                                  f_ref_ibsi_string_evt_queries, stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing EVENT STRING statements [0x%x]",status));
    }
    else if (handle_type == REF_IBSI_HDL_RMD_NUM) /* RMD Non-String DB's */
    {
        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_RMD_NUM),
                                  REF_IBSI_HDL_RMD_NUM_DB_RMD,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_RMD),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_RMD),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_NUM_DB_RMD),
                                  f_ref_ibsi_rmd_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
            ("error initializing RMD statements [0x%x]",status));
    }
    else if (handle_type == REF_IBSI_HDL_RMD_STR)/* RMD String DB's */
    {
        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_RMD_STR),
                                  REF_IBSI_HDL_RMD_STR_DB_RMD,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_STR_DB_RMD),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_STR_DB_RMD),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_STR_DB_RMD),
                                  f_ref_ibsi_string_rmd_queries,
                                  stmt_handle);
        EXIT_IF_NOT_OK_OR_NO_DATA(status, status,
          ("error initializing RMD STRING statements [0x%x]",status));
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                "invalid handle_type : 0x%x",status));
    }

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS PrepareIBSIQuery(DBC_IBSI_SOURCE_DB_MASK open_db_mask,
                                         USHORT db_type,
                                         DBC_IBSI_SOURCE_DB_MASK db_mask,
                                         USHORT queries_count,
                                         USHORT db_usage_type,
                                         const char **stmts,
                                         REF_IBSI_PREP_STMTS_HANDLE *stmt_handle)
{
    UBYTE db_alias[MAX_DB_FILE_NAME_SIZE]={0};
    UBYTE db_alias_seperator[MAX_DB_FILE_NAME_SIZE] = {0};
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    char db_ext[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT qry_index = 0U;
    USHORT seg_index = 0U;
    int log_index=0;
    DB_DIR_SEARCH_PARAMS params = {0};
    DB_SEG_INFO db_seg_info = {0};

    DIAG_DECLARE_FUNCTION("PrepareIBSIQuery");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!stmt_handle->db_handle)
    {/*Get SQLite DB handle.*/
        status = DBC_IBSI_AcquireDBAccess(DPA_JSON_REF_GetDBClientHandle(),
                                          open_db_mask,
                                          DBC_DB_ACCESS_TYPE_READ,
                                          &(stmt_handle->db_handle));
        if (DP_API_STATUS_NEW_DB_HANDLE != status &&
            DP_API_STATUS_OK != status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                "failed to acquired DB access. : 0x%x",status));
            goto Exit;
        }
    }
    else
    {
        status = DBC_IBSI_AttachAvailableDBs(DPA_JSON_REF_GetDBClientHandle(),
                                     &(stmt_handle->db_handle));

        if ( DP_API_STATUS_OK != status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                "failed to DBC_IBSI_AttachAvailableDBs. : 0x%x",status));
            goto Exit;
        }
    }

    if(!stmt_handle->prep_stmt_db[db_type].stmt)
    {/*Allocating memory to hold 'query_index_size' number of queries'*/

        stmt_handle->prep_stmt_db[db_type].qry_count = queries_count;

        if(!(stmt_handle->prep_stmt_db[db_type].stmt =
            (sqlite3_stmt ***)DPA_JSON_Malloc(
            (queries_count) * sizeof(sqlite3_stmt *))))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("malloc failed , queries_count[%d]",
                queries_count));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        memset(stmt_handle->prep_stmt_db[db_type].stmt,0,
            queries_count * sizeof(sqlite3_stmt *));
    }

    status = GetSegmentCount(db_mask,
        &(stmt_handle->prep_stmt_db[db_type].seg_count),db_usage_type);
    EXIT_IF_NOT_OK(status, status,
        ("Either directory_db is not downloaded OR db_type[%d] is not yet supported.\
          Try using MOCK DB's. GetSegmentCount status : 0x%x",db_type, status));

    params.criteria = DB_DIR_SEARCH_BY_SEG_NUM;
    params.db_type = db_usage_type;
    /* loop for each query for given db_type */
    for(qry_index = 0 ; qry_index < queries_count; qry_index++)
    {
        if(!stmt_handle->prep_stmt_db[db_type].stmt[qry_index])
        {/*Allocate memory to prepare query for all DB segments.*/
            if(!(stmt_handle->prep_stmt_db[db_type].stmt[qry_index] =
                (sqlite3_stmt**)DPA_JSON_Malloc(
                (REF_IBSI_GET_DB_SEG_COUNT(stmt_handle,db_type)) * sizeof(sqlite3_stmt *))))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("malloc failed for db_type[%d], count[%d]",db_type,
                    REF_IBSI_GET_DB_SEG_COUNT(stmt_handle,db_type)));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                goto Exit;
            }
            memset(stmt_handle->prep_stmt_db[db_type].stmt[qry_index],0,
                REF_IBSI_GET_DB_SEG_COUNT(stmt_handle,db_type) * sizeof(sqlite3_stmt *));
        }

        /* loop for each segment for each query */
        for(seg_index=0; seg_index < REF_IBSI_GET_DB_SEG_COUNT(stmt_handle,db_type);seg_index++)
        {
        /*we need to check the below condition required or not*/
            if(stmt_handle->prep_stmt_db[db_type].stmt[qry_index][seg_index])
                continue;/*To avoid string copy and search operations*/

            params.search_input = (uint32_t)seg_index;
            params.db_seg_num = seg_index;
            if ((db_mask != DBC_IBSI_SOURCE_DB_SERVICE) &&
                !SYSTEM_STATUS_IS_OK(status = DB_DIR_FindSegment(&params,&db_seg_info)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("segment [%d] for db_type[%d] not found in directory db cache.",seg_index,db_type));
                continue;
            }
            else if((db_mask != DBC_IBSI_SOURCE_DB_SERVICE) && !db_seg_info.downloaded)
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("segment [%d] for db_type[%d] not yet downloaded.",seg_index,db_type));
                continue;
            }

            log_index = (uint32_t)seg_index;

            if( ( DBC_IBSI_SOURCE_DB_EVENT_STRING == db_mask ) || (DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING ==db_mask ) )
            {
                if (2 == sscanf((const char *)db_seg_info.file_name,"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
                {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
                    sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&log_index);
                }
                else
                {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,("Unrecognised DB name [%s]. Valid DB name pattern is : [A-Za-z(_-)0-9].\%[db]",
                        db_seg_info.file_name));
                    continue;
                }
           }
           status = GetSegmentAliasName(db_mask, log_index,db_alias,db_alias_seperator);

            EXIT_IF_NOT_OK(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                ("error in getting db alias name : %x", status));

            /*create prepared statement for DB segment number 'seg_index'*/
            status = PrepareStmt(stmt_handle->db_handle,
                                &stmt_handle->prep_stmt_db[db_type].stmt[qry_index][log_index],
                                stmts[qry_index],db_alias,db_alias_seperator);
            EXIT_IF_NOT_OK(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
                ("error while preparing query : %x", status));
        }
    }

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS PrepareStmt(sqlite3 *db_handle,
                                   sqlite3_stmt **stmnt,
                                   const char *sql_stmnt,
                                   UBYTE *db_alias,
                                   UBYTE *db_table_seperator)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE sql_buff[REF_MAX_PREP_QUERY_LEN] = {0};
    SHORT sql_status = SQLITE_OK;

    DIAG_DECLARE_FUNCTION("PrepareStmt");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(*stmnt)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("stmt already prepared "));
        goto Exit;
    }

    if(sprintf((char *)sql_buff,sql_stmnt,db_alias,db_table_seperator) <= 0)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,
            ("error in forming prepared statement in buffer. Cannot form statement."));
        goto Exit;
    }

    if(SQLITE_OK != (sql_status = (SHORT)DP_SQLITE3_PREPARE_V2(db_handle,
                                                                (const char *)sql_buff,
                                                                strnlen_s((const char *)sql_buff,
                                                                        REF_MAX_PREP_QUERY_LEN),
                                                                stmnt, NULL)))
    {/*Its upto the user of the prepared statement to take action. The user may wish skip forming json
            when the prepared statement is unavailable instead of returning an error.*/
        *stmnt = NULL;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(
             "Error while Preparing ERROR[%d : %s]\n query[%s]",
             sql_status,sqlite3_errmsg(db_handle), sql_buff));
    }
    DIAG_LOG_INFO(g_dp_diag_segment_id,(
    "*stmnt [0x%x], query[%s]",*stmnt,sql_buff));


Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetSegmentCount(USHORT db_mask, USHORT *count,USHORT db_usage_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("GetSegmentCount");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(db_mask == DBC_IBSI_SOURCE_DB_SERVICE)
    {
        *count = 1;
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("setting.count[%d] for db_mask[%d] (Service)",*count,db_mask));
    }
    else if(!*count && !(*count = DB_DIR_GetSegmentCountAll(db_usage_type)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("db_mask[%d], db_usage_type[%d],.count[%d]. DB not yet downloaded.",db_mask,db_usage_type,*count));
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("db_mask[%d], db_usage_type[%d].count[%d]",db_mask,db_usage_type,*count));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetSegmentAliasName( DBC_IBSI_SOURCE_DB_MASK source_db,
                                                USHORT db_index,
                                                UBYTE *db_alias_name,
                                                UBYTE *db_alias_sep)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("GetSegmentAliasName");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(((source_db == DBC_IBSI_SOURCE_DB_SERVICE) ||
       (source_db == DBC_IBSI_SOURCE_DB_EVENT_STRING)) && db_index == 0)
    {
        db_alias_name[0] = '\0';
        db_alias_sep[0] = '\0';
    }
    else
    {
        status = DB_DIR_GetSegmentAliasName(source_db, db_index,db_alias_name);
        EXIT_IF_NOT_OK(status, DP_API_STATUS_INTERNAL_SERVER_ERROR,
            ("error in getting db alias name for service sequence "));
        db_alias_sep[0]='.';
        db_alias_sep[1]='\0';
    }

Exit:

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS UpdateDBInfo(ULONG notification_type, DBC_IBSI_INFO *ibsi_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("UpdateDBInfo");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("notification_type[0x%x] dir_db_type[%d] file_name[%s]",
                    notification_type, ibsi_info->dir_db_type, ibsi_info->file_name));

        DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("UpdateDBInfo: info before processing struct info:\n \
                f_ref_db_info.active_basic_db :[%d]\n \
                f_ref_db_info.active_basic_file_name :[%s]\n \
                f_ref_db_info.new_basic_db_acquired :[%d]\n \
                f_ref_db_info.new_basic_file_name :[%s]\n \
                f_ref_db_info.active_rmd_db :[%d]\n \
                f_ref_db_info.active_rmd_file_name :[%s]\n \
                f_ref_db_info.new_rmd_db_acquired :[%d]\n \
                f_ref_db_info.new_rmd_file_name : [%s]\n",
                f_ref_db_info.active_basic_db,
                f_ref_db_info.active_basic_file_name,
                f_ref_db_info.new_basic_db_acquired,
                f_ref_db_info.new_basic_file_name,
                f_ref_db_info.active_rmd_db,
                f_ref_db_info.active_rmd_file_name,
                f_ref_db_info.new_rmd_db_acquired,
                f_ref_db_info.new_rmd_file_name));

    if (notification_type == EVENT_IBSI_DB_OPENED)
    {
        if (ibsi_info->dir_db_type == IBSI_DIR_DB_BASIC)
        {
            /* first db acquisition */
            if (f_ref_db_info.active_basic_db == -1)
            {
                f_ref_db_info.active_basic_db = 0;
                f_ref_db_info.new_basic_db_acquired = FALSE;
                CopyFile(f_ref_db_info.active_basic_file_name, ibsi_info->file_name);
            }
            else if (f_ref_db_info.new_basic_db_acquired == FALSE)
            {
                f_ref_db_info.new_basic_db_acquired = TRUE;
                CopyFile(f_ref_db_info.new_basic_file_name, ibsi_info->file_name);
            }
            else if (f_ref_db_info.new_basic_db_acquired == TRUE)
            {
                if (!CompareFiles(f_ref_db_info.new_basic_file_name, ibsi_info->file_name))
                {
                    CopyFile(f_ref_db_info.new_basic_file_name, ibsi_info->file_name);
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("need to think of use case...f_ref_db_info.active_basic_db[%d] f_ref_db_info.new_basic_db_acquired[%d]",
                    f_ref_db_info.active_basic_db, f_ref_db_info.new_basic_db_acquired));
                status = DP_API_STATUS_NOT_OK;
            }

        }
        else if (ibsi_info->dir_db_type == IBSI_DIR_DB_RMD)
        {
            /* first db acquisition */
            if (f_ref_db_info.active_rmd_db == -1)
            {
                f_ref_db_info.active_rmd_db = 0;
                f_ref_db_info.new_rmd_db_acquired = FALSE;
                CopyFile(f_ref_db_info.active_rmd_file_name, ibsi_info->file_name);
            }
            else if (f_ref_db_info.new_rmd_db_acquired == FALSE)
            {
                f_ref_db_info.new_rmd_db_acquired = TRUE;
                CopyFile(f_ref_db_info.new_rmd_file_name, ibsi_info->file_name);
            }
            else if (f_ref_db_info.new_rmd_db_acquired == TRUE)
            {
                if (!CompareFiles(f_ref_db_info.new_rmd_file_name, ibsi_info->file_name))
                {
                    CopyFile(f_ref_db_info.new_rmd_file_name, ibsi_info->file_name);
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("need to think of use case...f_ref_db_info.active_rmd_db[%d] f_ref_db_info.new_rmd_db_acquired[%d",
                    f_ref_db_info.active_rmd_db, f_ref_db_info.new_rmd_db_acquired));
                status = DP_API_STATUS_NOT_OK;
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Invalid ibsi_info->dir_db_type type[%x]",
                            ibsi_info->dir_db_type));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    else if (notification_type == EVENT_IBSI_DB_CLOSED)
    {
        if (ibsi_info->dir_db_type == IBSI_DIR_DB_BASIC)
        {
            if (f_ref_db_info.active_basic_db == -1)
            {
                 DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error not expected close notification on boot up/no active dbs"));
            }
            else if (f_ref_db_info.new_basic_db_acquired == TRUE)
            {
                if (CompareFiles(f_ref_db_info.active_basic_file_name, ibsi_info->file_name))
                {
                    /* releasing prepared statements */
                    ReleasePreparedStatements(ibsi_info);
                    f_ref_db_info.new_basic_db_acquired = FALSE;
                    f_ref_db_info.active_basic_db = (f_ref_db_info.active_basic_db?0:1); /* activating new db to use */
                    CopyFile(f_ref_db_info.active_basic_file_name, f_ref_db_info.new_basic_file_name);
                    memset_s(f_ref_db_info.new_basic_file_name, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);
                }
                else
                {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,
                        ("Ignoring close db active[%s] got[%s]",
                            f_ref_db_info.active_basic_file_name,
                            ibsi_info->file_name));
                }
            }
            else if (f_ref_db_info.new_basic_db_acquired == FALSE)
            {
                if (CompareFiles(f_ref_db_info.active_basic_file_name, ibsi_info->file_name))
                {
                    /* releasing prepared statements */
                    ReleasePreparedStatements(ibsi_info);
                    f_ref_db_info.active_basic_db = -1;
                    memset_s(f_ref_db_info.active_basic_file_name, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("got closed notification before open notification..."));
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("default case...."));
                status = DP_API_STATUS_NOT_OK;
            }
        }
        else if (ibsi_info->dir_db_type == IBSI_DIR_DB_RMD)
        {
            if (f_ref_db_info.active_rmd_db == -1)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error not expected close notification on boot up/no active dbs"));
            }
            else if (f_ref_db_info.new_rmd_db_acquired == TRUE)
            {
                if (CompareFiles(f_ref_db_info.active_rmd_file_name, ibsi_info->file_name))
                {
                    /* releasing prepared statements */
                    ReleasePreparedStatements(ibsi_info);
                    f_ref_db_info.new_rmd_db_acquired = FALSE;
                    f_ref_db_info.active_rmd_db = (f_ref_db_info.active_rmd_db?0:1); /* activating new db to use */
                    CopyFile(f_ref_db_info.active_rmd_file_name, f_ref_db_info.new_rmd_file_name);
                    memset_s(f_ref_db_info.new_rmd_file_name, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);

                }
                else
                {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,
                        ("Ignoring close db active[%s] got[%s]",
                            f_ref_db_info.active_rmd_file_name,
                            ibsi_info->file_name));
                }
            }
            else if (f_ref_db_info.new_rmd_db_acquired == FALSE)
            {
                if (CompareFiles(f_ref_db_info.active_rmd_file_name, ibsi_info->file_name))
                {
                    /* releasing prepared statements */
                    ReleasePreparedStatements(ibsi_info);
                    f_ref_db_info.active_rmd_db = -1;
                    memset_s(f_ref_db_info.active_rmd_file_name, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH);
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("got closed notification before open notification..."));


            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("default case...."));
                status = DP_API_STATUS_NOT_OK;
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Invalid ibsi_info->dir_db_type[%x] ibsi_info->file_name[%s]",
                            ibsi_info->dir_db_type,
                            ibsi_info->file_name));
            status = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid notification type[%x]",
                            notification_type));
        status = DP_API_STATUS_NOT_OK;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("UpdateDBInfo: info after processing struct info:\n \
        f_ref_db_info.active_basic_db :[%d]\n \
        f_ref_db_info.active_basic_file_name :[%s]\n \
        f_ref_db_info.new_basic_db_acquired :[%d]\n \
        f_ref_db_info.new_basic_file_name :[%s]\n \
        f_ref_db_info.active_rmd_db :[%d]\n \
        f_ref_db_info.active_rmd_file_name :[%s]\n \
        f_ref_db_info.new_rmd_db_acquired :[%d]\n \
        f_ref_db_info.new_rmd_file_name : [%s]\n",
        f_ref_db_info.active_basic_db,
        f_ref_db_info.active_basic_file_name,
        f_ref_db_info.new_basic_db_acquired,
        f_ref_db_info.new_basic_file_name,
        f_ref_db_info.active_rmd_db,
        f_ref_db_info.active_rmd_file_name,
        f_ref_db_info.new_rmd_db_acquired,
        f_ref_db_info.new_rmd_file_name));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

void DPA_JSON_REF_IBSI_HandleOpenDB(DBC_IBSI_INFO *ibsi_info)
{
    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_HandleOpenDB");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DBC_IBSI_DB_OpenAcknowledgement( DPA_JSON_REF_GetDBClientHandle(), ibsi_info);

    LOCK_IBSI_SEMAPHORE();

    if (DP_API_STATUS_OK != UpdateDBInfo(EVENT_IBSI_DB_OPENED, ibsi_info))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("failed while updating db info.."));
    }

    UNLOCK_IBSI_SEMAPHORE();

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

void DPA_JSON_REF_IBSI_HandleCloseDB(DBC_IBSI_INFO *ibsi_info)
{
    DBC_INFO dbc_info = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_HandleOpenDB");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    LOCK_IBSI_SEMAPHORE();

    if (DP_API_STATUS_OK != UpdateDBInfo(EVENT_IBSI_DB_CLOSED, ibsi_info))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("failed while updating db info.."));
    }

    /* Acknowledge DBC after releasing all prepare statements */
    dbc_info.source_db = DBC_SOURCE_DB_EVENT;
    memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
    DBC_CleanUpDBHandles(DPA_JSON_REF_GetDBClientHandle(), &dbc_info);

    UNLOCK_IBSI_SEMAPHORE();

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}


void DPA_JSON_REF_IBSI_HandleCloseLangDB(DBC_IBSI_INFO *ibsi_info)
{
    DBC_INFO dbc_info = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_IBSI_HandleCloseLangDB");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    LOCK_IBSI_SEMAPHORE();

    if (DP_API_STATUS_OK != UpdateDBInfo(EVENT_IBSI_DB_CLOSED, ibsi_info))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("failed while updating db info.."));
    }

    /* Acknowledge DBC after releasing all prepare statements */
    dbc_info.source_db = DBC_SOURCE_DB_EVENT;
    memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if(DP_API_STATUS_OK != DBC_CleanUpLangDBHandles(DPA_JSON_REF_GetDBClientHandle(), &dbc_info))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("failed while cleaning up db handles."));
    }
#endif
    UNLOCK_IBSI_SEMAPHORE();

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}


static SYSTEM_STATUS ReleasePreparedStatements(DBC_IBSI_INFO *ibsi_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN handle_inuse = FALSE;
    REF_IBSI_PREP_STMTS_HANDLE *handle = NULL;
    USHORT hdl_idx = 0U;
    USHORT hdl_max = 0U;
    USHORT db_idx = 0U;
    USHORT stmt_set_idx = 0U;
    USHORT db_dir_type = 0;

    DIAG_DECLARE_FUNCTION("ReleasePreparedStatements");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    REF_DPA_CONFIG_PARAMS *ref_dpa_config_params =
        (REF_DPA_CONFIG_PARAMS *)DPA_JSON_GetRefConfigParams();

    do
    {
        handle_inuse = FALSE;

        /* iterating through all prepare stmt sets */
        for(stmt_set_idx=0;
            stmt_set_idx < ref_dpa_config_params->ref_max_prepare_statement_sets;
            stmt_set_idx++)
        {
            if ((ibsi_info->dir_db_type == IBSI_DIR_DB_BASIC) && (f_ref_db_info.active_basic_db != -1))
            {
                db_dir_type = (f_ref_db_info.active_basic_db ? 1 : 0);
                hdl_idx = REF_IBSI_HDL_NUM;
                hdl_max = REF_IBSI_HDL_RMD_NUM;
            }
            else if ((ibsi_info->dir_db_type == IBSI_DIR_DB_RMD) && (f_ref_db_info.active_rmd_db != -1))
            {
                db_dir_type = (f_ref_db_info.active_rmd_db ? 1 : 0);
                hdl_idx = REF_IBSI_HDL_RMD_NUM;
                hdl_max = REF_IBSI_HDL_MAX;
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("No DB is active to clean up for dir_db_type[%d][MIN:%d][MAX:%d]",
                    ibsi_info->dir_db_type, hdl_idx, hdl_max));
            }

           DIAG_LOG_INFO(g_dp_diag_segment_id,("stmt_set_idx:[%d], ibsi_info->dir_db_type: [%d] , hdl_max: [%d], hdl_idx: [%d]",stmt_set_idx,ibsi_info->dir_db_type,hdl_max,hdl_idx));

            /* iterating through all db handke types(e.g., non strings and strings) */
            for(; hdl_idx < hdl_max; hdl_idx++)
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("hdl_idx:[%d]",hdl_idx));
                 handle = &f_ref_prep_stmt_handles[db_dir_type][hdl_idx][stmt_set_idx];

                 if(REF_IS_DB_HANDLE_USED(f_ref_prep_stmt_handles[db_dir_type][hdl_idx][stmt_set_idx]))
                 {
                    handle_inuse = TRUE;
                    DIAG_LOG_WARN(g_dp_diag_segment_id,("[stmtsetidx:%d][hdl_idx:%d] is in use",stmt_set_idx,hdl_idx));
                    continue;
                 }
                 else if(!handle->prep_stmt_db)
                 {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,
                        ("[stmtsetidx:%d][hdl_idx:%d]->prep_stmt_db is not prepared",stmt_set_idx,hdl_idx));

                    DIAG_LOG_WARN(g_dp_diag_segment_id,("stmt_handle->db_handle: 0x%08X",handle->db_handle));

                    status = DBC_IBSI_ReleaseDBAccess(
                                             DPA_JSON_REF_GetDBClientHandle(),
                                             DBC_DB_ACCESS_TYPE_READ,
                                             &(handle->db_handle));

                    DIAG_LOG_INFO(g_dp_diag_segment_id,("DBC_IBSI_ReleaseDBAccess returns: %u (0x%x)",status,status));

                    continue;
                 }

                /* iterating through all db types */
                 for(db_idx=0; db_idx < handle->db_count; db_idx++)
                 {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("db_idx:[%d]",db_idx));
                     if(!handle->prep_stmt_db[db_idx].stmt)
                     {
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("handle:@[%d] is null",db_idx));
                        continue;
                     }
                     DIAG_LOG_INFO(g_dp_diag_segment_id,
                        ("Finalizing stmt_set_idx:[%d],hdl_idx[%d], db_idx[%d]",stmt_set_idx,hdl_idx,db_idx));
                    /*Currently cannot take any meaning full action uplon an error.
                                     * In case of an error in finalizing prepared statement, the db handle
                                     * close will leave the db handle in zombi state.
                                     * TODO: figure out a way to handle this edge case.*/
                     status = FinalizePreparedIBSIQueries(handle, db_idx);
                 }
                 status = DBC_IBSI_ReleaseDBAccess(
                                         DPA_JSON_REF_GetDBClientHandle(),
                                         DBC_DB_ACCESS_TYPE_READ,
                                         &(handle->db_handle));
            }
        }

        /* If any handle is in use, need to loop again after a short intervel. */
        if(handle_inuse)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("one of the statemnt set is still in use. waiting..."));
            (void)sleep(1U);
        }
    } while(handle_inuse);

    if(DP_API_STATUS_OK == status)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("sucessfully released all ibsi prepare stmts"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FinalizePreparedIBSIQueries(REF_IBSI_PREP_STMTS_HANDLE *handle, USHORT db_idx)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT qry_idx = 0U;
    USHORT seg_idx = 0U;
    sqlite3_stmt **stmt_arr = NULL;

    DIAG_DECLARE_FUNCTION("FinalizePreparedIBSIQueries");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    /* iterating through all queries */
    for(qry_idx=0; qry_idx < handle->prep_stmt_db[db_idx].qry_count; qry_idx++)
    {

        stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(handle,db_idx,qry_idx);

        DIAG_LOG_INFO(g_dp_diag_segment_id,("qry_idx:[%d], handle[0x%x], stmt_arr[0x%x]",qry_idx,handle,stmt_arr));

        /* iterating through all segments */
        for(seg_idx=0; seg_idx < REF_IBSI_GET_DB_SEG_COUNT(handle, db_idx); seg_idx++)
        {
            if (stmt_arr && stmt_arr[seg_idx] &&
                SQLITE_OK!= DP_SQLITE3_FINALIZE(stmt_arr[seg_idx]))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error while releasing [db_idx:%d][qry_idx:%d][seg_idx:%d]",
                db_idx, qry_idx, seg_idx));
               status = DP_API_STATUS_NOT_OK;
            }
            else
            {
               DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("released [db_idx:%d][qry_idx:%d][seg_idx:%d]",
                 db_idx, qry_idx, seg_idx));
            }
        }
        /* freeing allocated segment memory */
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("freeing memory at ptr[0x%x] db_idx:%d , qry_idx:%d ",
            handle->prep_stmt_db[db_idx].stmt[qry_idx],db_idx,qry_idx));
        DPA_JSON_Free(handle->prep_stmt_db[db_idx].stmt[qry_idx]);
        handle->prep_stmt_db[db_idx].stmt[qry_idx] = NULL;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static BOOLEAN CopyFile(char *dest, char *src)
{
    BOOLEAN return_flag = FALSE;

    DIAG_DECLARE_FUNCTION("CopyFile");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!src || !dest)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("CopyFile src or dest is null"));
        return FALSE;
    }

    if (EOK != memset_s(dest, IBSI_MAX_FILE_NAME_LENGTH, 0, IBSI_MAX_FILE_NAME_LENGTH))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("memset failed for src %s", src));
    }
    else if (ERR_IS_OK(strcpy_s((char *)dest, (IBSI_MAX_FILE_NAME_LENGTH-1), src)))
    {
        return_flag = TRUE;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Not able to copy file: src[%s]", src));
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, (" CopyFile: src[%s] return flag[%d]", src, return_flag));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, return_flag);
    return return_flag;
}

static BOOLEAN CompareFiles(char *file_1, char *file_2)
{
    int safec_ret_status = EOK;
    BOOLEAN return_flag = FALSE;

    DIAG_DECLARE_FUNCTION("CompareFiless");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!file_1 || !file_1)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CompareFiles file_1 or file_2 is null"));
        return FALSE;
    }

    if (ERR_IS_OK(strcmp_s((const char *)file_1, IBSI_MAX_FILE_NAME_LENGTH,
        file_2, &safec_ret_status)) && (!safec_ret_status))
    {
        return_flag = TRUE;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CompareFiles failed for %s = %s", file_1, file_2));
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("CompareFiles for %s = %s return flag[%d]", file_1, file_2, return_flag));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, return_flag);
    return return_flag;
}

#endif /*ENABLE_IBSI_SUPPORT*/

