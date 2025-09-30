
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


static sqlite3_stmt *prepare_stmt = ((void *)0);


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
    REF_IBSI_HDL_NUM_DB_OPEN_MASK        = (DBC_IBSI_SOURCE_DB_SERVICE |
                                            DBC_IBSI_SOURCE_DB_SERVICE_SEQ |
                                            DBC_IBSI_SOURCE_DB_EVENT),

    REF_IBSI_HDL_STR_DB_OPEN_MASK        = (DBC_IBSI_SOURCE_DB_EVENT_STRING),

    REF_IBSI_HDL_RMD_NUM_DB_OPEN_MASK       = (DBC_IBSI_SOURCE_DB_RICH_METADATA),

    REF_IBSI_HDL_RMD_STR_DB_OPEN_MASK       = (DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING)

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
                and FAVORITE.S_USERID = IFNULL(:A,FAVORITE.S_USERID) \
        WHERE (s_SystemFlags & \
        ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
         "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
         S_SERVICETRIPLET = IFNULL(:B, S_SERVICETRIPLET) AND \
     (CASE :C WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:D, 0), IFNULL(:E, 0), IFNULL(:F, 0), \
        IFNULL(:G, 0), IFNULL(:H, 0), IFNULL(:I, 0), IFNULL(:J, 0), \
        IFNULL(:K, 0), IFNULL(:L, 0), IFNULL(:M, 0)) END) GROUP BY SERVICE.S_LCN )",
    /* SQL Query for Channels info */
        "SELECT S_SERVICETRIPLET, S_TYPE, S_NAME, SERVICE.S_LCN, \
        GROUP_CONCAT(S_GENRE), s_SystemFlags, \
        case WHEN BLOCKED.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
        case WHEN FAVORITE.S_LCN = SERVICE.S_LCN then 1 else 0 end, \
        S_MEDIA FROM SERVICE \
            LEFT JOIN GENRE ON SERVICE.S_LCN = GENRE.S_LCN \
            LEFT JOIN BLOCKED ON SERVICE.S_LCN = BLOCKED.S_LCN \
            LEFT JOIN FAVORITE ON SERVICE.S_LCN = FAVORITE.S_LCN \
                and FAVORITE.S_USERID = IFNULL(:A,FAVORITE.S_USERID) \
        WHERE (s_SystemFlags & \
        ("GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)")) = \
         "GET_STRING_FROM_INTEGER(BIT_SERVICE_NEW)" AND \
         S_SERVICETRIPLET = IFNULL(:B, S_SERVICETRIPLET)  AND \
     (CASE :C WHEN 65535 THEN S_GENRE = S_GENRE OR S_GENRE IS NULL \
        ELSE S_GENRE IN ( IFNULL(:D, 0), IFNULL(:E, 0), IFNULL(:F, 0), \
        IFNULL(:G, 0), IFNULL(:H, 0), IFNULL(:I, 0), IFNULL(:J, 0), \
        IFNULL(:K, 0), IFNULL(:L, 0), IFNULL(:M, 0)) END) GROUP BY SERVICE.S_LCN \
         LIMIT IFNULL(:N,0),\
             IFNULL(:O,"GET_STRING_FROM_INTEGER(REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE)") ",
    "SELECT s_LCN FROM BLOCKED WHERE s_LCN = IFNULL(:1,0)",
    "SELECT s_LCN FROM FAVORITE WHERE s_LCN = IFNULL(:1,0)"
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

    "SELECT "CONTENT_FIELDS" FROM %s%sEvent WHERE e_row_id = (:1)"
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
static REF_IBSI_HDL geNumberofDBFromHandle(REF_IBSI_HDL handle_type);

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





/******************* External functions declarations ***************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_Init()
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT hdl_count = 0U, stmt_count = 0U, db_type_idx = 0U;
    REF_IBSI_PREP_STMTS_HANDLE *handle = NULL;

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

    return status;
}

SYSTEM_STATUS DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL handle_type,
                            REF_IBSI_PREP_STMTS_HANDLE **stmt_handle)
{

    SHORT hdl_index = 0;
    REF_IBSI_PREP_STMTS_HANDLE *handle = NULL;
    USHORT db_dir_type = 0;

    handle= &f_ref_prep_stmt_handles[db_dir_type][handle_type][hdl_index];

    PrepareQueries(handle_type, handle);

    *stmt_handle = handle;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(REF_IBSI_PREP_STMTS_HANDLE *handle)
{
    handle->is_used = FALSE;

    return DP_API_STATUS_OK;

}

static REF_IBSI_HDL geNumberofDBFromHandle(REF_IBSI_HDL handle_type)
{
    REF_IBSI_HDL max_db_count = 0;
    switch(handle_type)
    {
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


    if (!stmt_handle->prep_stmt_db)
    {/*Fresh set, allocate memory.*/
        stmt_handle->db_count = geNumberofDBFromHandle(handle_type);

        if (!(stmt_handle->prep_stmt_db = DPA_JSON_Malloc(
            stmt_handle->db_count * sizeof(PREP_STMT_DB))))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }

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


        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM),
                                  REF_IBSI_HDL_NUM_DB_SSQ,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_SSQ),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_SSQ),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_NUM_DB_SSQ),
                                  f_ref_ibsi_ser_seq_queries,
                                  stmt_handle);


        status = PrepareIBSIQuery(GET_REF_IBSI_DB_OPEN_MASK(REF_IBSI_HDL_NUM),
                                  REF_IBSI_HDL_NUM_DB_EVE,
                                  GET_REF_IBSI_DBC_MASK(REF_IBSI_HDL_NUM_DB_EVE),
                                  GET_REF_IBSI_DB_MAX_QRY(REF_IBSI_HDL_NUM_DB_EVE),
                                  GET_REF_IBSI_DIR_MASK(REF_IBSI_HDL_NUM_DB_EVE),
                                  f_ref_ibsi_event_queries,
                                  stmt_handle);

    }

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
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT qry_index = 0U;
    int log_index=0;

    stmt_handle->prep_stmt_db[db_type].stmt =
                (sqlite3_stmt ***)DPA_JSON_Malloc( 1 * sizeof(sqlite3_stmt *));

    stmt_handle->prep_stmt_db[db_type].stmt[qry_index] =
    (sqlite3_stmt**)DPA_JSON_Malloc(1 * sizeof(sqlite3_stmt *));

    /*create prepared statement for DB segment number 'seg_index'*/
    status = PrepareStmt(stmt_handle->db_handle,
                        &stmt_handle->prep_stmt_db[db_type].stmt[qry_index][log_index],
                        stmts[qry_index],'\0','\0'); 
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS PrepareStmt(sqlite3 *db_handle,
                                   sqlite3_stmt **stmnt,
                                   const char *sql_stmnt,
                                   UBYTE *db_alias,
                                   UBYTE *db_table_seperator)
{

    prepare_stmt = (sqlite3_stmt *)malloc(1);

   *stmnt = &prepare_stmt ;

    return DP_API_STATUS_OK;
}


void DPA_JSON_REF_IBSI_HandleOpenDB(DBC_IBSI_INFO *ibsi_info)
{

    return DP_API_STATUS_OK;

}

void DPA_JSON_REF_IBSI_HandleCloseDB(DBC_IBSI_INFO *ibsi_info)
{

    return DP_API_STATUS_OK;
}

void DPA_JSON_REF_IBSI_HandleCloseLangDB(DBC_IBSI_INFO *ibsi_info)
{

    return DP_API_STATUS_OK;
}


#endif /*ENABLE_IBSI_SUPPORT*/

