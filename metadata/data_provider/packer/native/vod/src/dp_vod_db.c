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
*  Project Name        :  Metadata Services                                   *
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  dp_vod_db.c                                         *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interfaces for processing DB and DB updates         *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "dbengine_api.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "apimdm.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* Internal Includes */
#include "sqlite3.h"
#include "pkr_init.h"
#include "dp_event.h"
#include "pkr_task.h"
#include "pkn_query.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "gsutil.h"
#include "applog.h"
#include "cmc_util.h"
#include "parental.h"
#include "videoguard.h"
#include "dp_vod_db.h"
#include "dpglobalsearch.h"
#include "dpmdm.h"
#include "dp_sql.h"

#define DP_VOD_CONFIG_FILE                             "dp_vod.cfg"
#define DP_FILE_READ_ITERATION 256
#define IS_TMPFS (0 != g_vod_storage_info.enc_mount_path_len)
#define IS_STORED_IN_TMPFS(src_str) (( NULL != src_str) && IS_TMPFS && (NULL != strstr(src_str, g_vod_storage_info.enc_mount_path)))
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define IS_RCMD(dStatInfo) ((API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == dStatInfo->asset_config_params.asset_property) || \
    (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == dStatInfo->asset_config_params.asset_property))
#define IS_ENC(dStatInfo) (API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == dStatInfo->asset_config_params.asset_property)

#define RCMD_AVAILABLE   (f_rcmd_db_info.db_file != NULL)
#define RCMD_ATTACHED    (f_rcmd_db_info.dbe_db_handle != NULL)

#define IS_RCMD_STMT    (TRUE == is_recommendation)
#define CLASSIF_TBL     (IS_RCMD_STMT?(RCMD_CLASSIF_TABLE_NAME):(CLASSIF_TABLE_NAME))
#define MAP_TBL         (IS_RCMD_STMT?(RCMD_DP_MAP_TABLE_NAME):(DP_MAP_TABLE_NAME))
#define CONTENT_TBL     DP_CONTENT_TABLE_NAME
#define IS_COLUMN_EXIST(column_name) (column_name & (IS_RCMD_STMT?(f_rcmd_db_info.db_column_mask):(f_vod_db_info.db_column_mask)))


/* ULive02395113: This is an optional SQLite page cache size definition
used while opening the VOD database. Each SQLite page = 1KB.
Projects can configure this value from defines.mk */
#ifndef DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE
#define DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE                   (-1)		/* Default value */
#endif /* DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE */

typedef struct _VOD_STORAGE_INFO_CONFIG
{
    UBYTE enc_mount_path[MAX_FS_MOUNT_PATH_LENGTH];
    UBYTE enc_mount_path_len;
    UBYTE enc_mount_size;
} VOD_STORAGE_INFO_CONFIG;

/********** Extern Global Variable Declarations *************/
extern SYSTEMUTIL_THR_Mutex_t g_dp_sync_sem;

/********** Static Variable Declarations *************/

static VOD_DB_INFO f_vod_db_info = {0};
static VOD_DB_INFO f_rcmd_db_info = {0};

/* The List of SQL prepare statements per each retrieval type on the main VOD DB*/
static sqlite3_stmt *f_retrieval_sql_stmts[DP_STMT_TYPE_LAST] = {NULL};

/* The List of SQL prepare statements per each retrieval type on Recommendation DB*/
static sqlite3_stmt *f_retrieval_rcmd_sql_stmts[DP_STMT_TYPE_LAST] = {NULL};

static VOD_STORAGE_INFO_CONFIG g_vod_storage_info;

/* This contain the list of NCID Bits set in Smart Card Area B*/
static UBYTE f_region_data[CARD_PERSONAL_AREA_B_SIZE] = {0};

/*************************STATIC FUNCTION DECLARATIONS***************************************/
static API_MDM_STATUS MDMToDPDatabaseStatusClbk(_in_ API_MDM_DOWNLOAD_STATUS_DATA  * download_status_info);

static STATUS OpenDBAndSetPragma(_in_ const char * db_file_path,
                                 _in_ sqlite3 **db_handle,
                                 _in_ int flags);

static void HandleVODDBUpdateRequest(_in_ DP_VOD_DB_PAYLOAD *search_payload);

static STATUS DetachRcmdDB(sqlite3* db_handle);

static STATUS FinalizeStmtsAndCloseDB(void);

static STATUS FinalizeStmtsAndDetachRcmdDB(void);

static void HandleRcmdDbUpdate(void);

static STATUS PrepareSqliteStmts(_in_ sqlite3 *dbe_db_handle,bool isRecommendation);

static void MountTmpFileSystem(void);

static STATUS StoreFileInRam(uint8_t *db_file_path, VOD_DB_INFO* pDbInfo);

static STATUS DeleteFileInRam(const UBYTE *path);

static void ReadVodConfigFile(void);

static STATUS RemoveTmpfsFileIdentifier(char **tmpfs_file_path, const char *db_file_path);

static void GetDBFileName(uint8_t *db_file_path, uint8_t **db_file_name);

static void isEntitled(sqlite3_context *context,int argc,sqlite3_value **argv);

static int SetColumnMaskClbk(void *info, int argc, char **argv, char **azColName);

static void SetColumnMask(sqlite3 *dbe_db_handle,bool isRecommendation,const char *tbl_name);

/************************************DP External Functions Definitions************************/
SYSTEM_STATUS DPVODDB_Init(void)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("DPVODDB_Init"));

    mdm_status = APIMdmRegisterDownloadStatusCallback(MDMToDPDatabaseStatusClbk);
    EPGE_DBG(("DPVODDB_Init: APIMdmRegisterDownloadStatusCallback mdm_status[0x%x] ", mdm_status));

    f_vod_db_info.dbe_db_handle = NULL;
    f_vod_db_info.db_file = NULL;

    f_rcmd_db_info.dbe_db_handle = NULL;
    f_rcmd_db_info.db_file = NULL;

    EPGE_EXIT_DBG(("DPVODDB_Init"));

    ReadVodConfigFile();
    if(IS_TMPFS)
    {
        /* If tempfs is enabled, RAM is mounted for DB files */
        MountTmpFileSystem();
    }
    return ((API_MDM_STATUS_OK == mdm_status) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
}

STATUS DPVODDB_OpenDB(_out_ sqlite3 **dbe_db_handle)
{
    STATUS  status = ERROR;
    int  sql_status = SQLITE_ERROR;

    EPGE_ENTRY_DBG(("DPVODDB_OpenDB"));
    if(NULL != dbe_db_handle)
    {
        if((NULL == f_vod_db_info.dbe_db_handle) && (NULL != f_vod_db_info.db_file) && ('\0' != f_vod_db_info.db_file[0]) )
        {
            EPGE_DBG(("VOD file name %s",f_vod_db_info.db_file));
            if (OK != (status = OpenDBAndSetPragma((const char *)f_vod_db_info.db_file, dbe_db_handle,(SQLITE_OPEN_READWRITE))))
            {
                EPGE_ERROR_DBG(("OpenDB: OpenDBAndSetPragma: status[%d]",status));
            }
            else
            {
                f_vod_db_info.dbe_db_handle = *dbe_db_handle;
                sql_status = sqlite3_create_function(f_vod_db_info.dbe_db_handle,
                            "is_entitled", 2, SQLITE_ANY, NULL, isEntitled, NULL, NULL);
                EPGE_DBG(("DPVODDB_OpenDB: is_entitled create function status %d ", sql_status));
            }
        }
        else if(NULL != f_vod_db_info.dbe_db_handle)
        {
            *dbe_db_handle = f_vod_db_info.dbe_db_handle;
            status = OK;
            EPGE_DBG(("DPVODDB_OpenDB: DB already opened !!! db_handle[0x%x] ", f_vod_db_info.dbe_db_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("DPVODDB_OpenDB failed"));
        }
    }

    EPGE_EXIT_DBG(("DPVODDB_OpenDB: Exit status[%d]",status));
    return status;
}

STATUS DPVODDB_GetDBHandle(_out_ sqlite3 **dbe_db_handle)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("DPVODDB_GetDBHandle"));

    if (NULL != f_vod_db_info.dbe_db_handle)
    {
        status = OK;
        *dbe_db_handle = f_vod_db_info.dbe_db_handle;
    }
    EPGE_EXIT_DBG(("DPVODDB_GetDBHandle: Exit status[%d]",status));
    return status;
}

STATUS DPVODDB_PrepareStatements(_in_ sqlite3 *dbe_db_handle)
{
    STATUS status = OK;

    status = PrepareSqliteStmts(dbe_db_handle,FALSE);

    if (RCMD_ATTACHED) {
        status |= PrepareSqliteStmts(dbe_db_handle,TRUE);
    }
    return status;
}

STATUS DPVODDB_GetPreparedStatements(_in_ DP_STMT_TYPE type, bool is_recommendation,
                                     _out_ sqlite3_stmt ** stmt)
{
    STATUS          status = OK;
    sqlite3_stmt**  retrieval_stmts_array = f_retrieval_sql_stmts;

    EPGE_ENTRY_DBG(("DPVODDB_GetPreparedStatements"));
    EPGE_DBG(("DPVODDB_GetPreparedStatements : stmt type[%d] DB Type [%s]", type,(IS_RCMD_STMT?"Recommendation":"VOD")));

    if (IS_RCMD_STMT) {
        if (RCMD_ATTACHED) {
            retrieval_stmts_array = f_retrieval_rcmd_sql_stmts;
        }
        else {
            EPGE_DBG(("DPVODDB_GetPreparedStatements : Recommendation DB is not attached"));
            status = ERROR;
        }
    }

    if ((NULL != stmt) &&  (ERROR != status))
    {
        switch (type)
        {
            case DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE];
            break;

            case DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID];
            break;

            case DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE];
            break;

            case DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE];
            break;

            case DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE];
            break;

            case DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE];
            break;

            case DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE];
            break;

            case DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE];
            break;

            case DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE];
            break;

            case DP_STMT_TYPE_COUNT_PER_GROUP:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_PER_GROUP"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_GROUP];
            break;

            case DP_STMT_TYPE_CONTENT_LIST_RETRIEVE:
                EPGE_DBG(("DP_STMT_TYPE_CONTENT_LIST_RETRIEVE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_CONTENT_LIST_RETRIEVE];
            break;

            case DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE:
                EPGE_DBG(("DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE];
            break;

            case DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS];
            break;

            case DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID:
                EPGE_DBG(("DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID];
            break;

            case DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE:
                EPGE_DBG(("DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE];
            break;

            case DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID:
                EPGE_DBG(("DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID"));
                *stmt = retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID];
            break;

            default:
                EPGE_DBG(("DPVODDB_GetPreparedStatements: Default case"));
                status = ERROR;
            break;
        }

        if (NULL == *stmt)
        {
            status = ERROR;
            EPGE_ERROR_DBG((" DPVODDB_GetPreparedStatements: Stmt returned is NULL"));
        }
        else
        {
            EPGE_DBG(("statement handle returned : 0x%08X",*stmt));
        }
    }
    EPGE_EXIT_DBG(("DPVODDB_GetPreparedStatements: status[%d]",status));
    return status;
}

STATUS DPVODDB_CloseDB(sqlite3 ** db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_error = SQLITE_ERROR;

    EPGE_ENTRY_DBG(("DPVODDB_CloseDB"));

    if (NULL != db_handle)
    {
        if (SQLITE_OK != (sqlite_error = sqlite3_close_v2(*db_handle)))
        {
            EPGE_DBG(("sqlite3_close_v2(handle: 0x%08x) return 0x%08X" \
                "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
                *db_handle, sqlite_error, sqlite_error));
        }
        else
        {
            return_status = DP_API_STATUS_OK;
        }
    }

    /* for pcLint warning */
    sqlite_error = sqlite_error;

    EPGE_EXIT_DBG(("DPVODDB_CloseDB"));
    return ((DP_API_STATUS_OK == return_status) ? OK : ERROR);
}

void DPVODDB_EventHandler(_in_ uint32_t event,
                          _in_ void* payload)
{
    DP_VOD_DB_PAYLOAD *db_payload = (DP_VOD_DB_PAYLOAD *)payload;

    EPGE_ENTRY_DBG(("DPVODDB_EventHandler"));
    EPGE_DBG(("DPVODDB_EventHandler : event[0x%x]: payload[0x%x]", event,payload));

    if (db_payload != NULL)
    {
        DPVODDB_SemLock();

        switch(event)
        {
            case DP_EVENT_VOD_DB_UPDATE:
                HandleVODDBUpdateRequest(payload);
                //break; /*INtentionally made fallthrough. because for every VOD DB update need to handle Rcmd DB also.*/
            case DP_EVENT_RCMD_DB_UPDATE:
                if ((f_vod_db_info.dbe_db_handle != NULL) && (RCMD_AVAILABLE)) {
                    HandleRcmdDbUpdate();
                }
                break;

            default:
                break;
        }

        DPVODDB_SemUnlock();
    }
    else
    {
        EPGE_DBG(("DPVODDB_EventHandler :payload empty "));
    }
    EPGE_EXIT_DBG(("DPVODDB_EventHandler EXIT "));
}

STATUS DPVODDB_GetDBLanguage(_out_ UBYTE *lang)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    USHORT length = 0;
    USHORT pos = -1;

    if (NULL != f_vod_db_info.db_file)
    {
        length = strlen((char *)f_vod_db_info.db_file);
        EPGE_DBG(("DPVODDB_GetDBLanguage: length[%d] file_name[%s]",
            length, f_vod_db_info.db_file));

        //This logic works only for single char pattern match
        for (idx = 0; idx < (length - 1 /*length - size of pattern*/); idx++)
        {
            if ((f_vod_db_info.db_file[idx] == '\\') || (f_vod_db_info.db_file[idx] == '/'))
            {
                pos = idx;
            }
        }
        if (pos != ((USHORT)-1))
        {
            for (idx = 0; idx < SYSTEMLANG_BYTES_IN_ISO639_CODE; idx++)
            {
                lang[idx] = f_vod_db_info.db_file[pos+1];
                pos++;
            }
            lang[SYSTEMLANG_BYTES_IN_ISO639_CODE] = '\0';
            status = OK;
            EPGE_DBG(("DPVODDB_GetDBLanguage :lang[%s]", lang));
        }
    }
    EPGE_DBG(("DPVODDB_GetDBLanguage: status[%d]",status));
    return status;
}

STATUS DPVODDB_SemLock(void)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status;

    EPGE_ENTRY_DBG(("DPVODDB_SemLock"));
    sys_status = SYSTEMUTIL_THR_MutexLock(&g_dp_sync_sem);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        EPGE_ERROR_DBG(("Pending on g_dp_sync_sem returned sys_status = 0x%X", sys_status));
        status = ERROR;
    }
    EPGE_EXIT_DBG(("DPVODDB_SemLock: status[%d]", status));
    return status;
}

STATUS DPVODDB_SemUnlock(void)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status;

    EPGE_ENTRY_DBG(("DPVODDB_SemUnlock"));
    sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_dp_sync_sem);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        EPGE_ERROR_DBG(("Pending on g_dp_sync_sem returned sys_status = 0x%X", sys_status));
        status = ERROR;
    }
    EPGE_EXIT_DBG(("DPVODDB_SemUnlock: status[%d]", status));
    return status;
}

/*************************************Static Functions Definitions**************************************/
static STATUS FinalizeStmtsAndCloseDB(void)
{
    STATUS  status = ERROR;
    USHORT  stmt_idx = 0;
    int32_t sqlite_status = SQLITE_OK;

    for (stmt_idx = 0; stmt_idx < DP_STMT_TYPE_LAST; stmt_idx++)
    {
        if (f_retrieval_sql_stmts[stmt_idx] != NULL)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_finalize(f_retrieval_sql_stmts[stmt_idx])))
            {
                EPGE_ERROR_DBG(("sqlite3_finalizestatement_type[%d] stmt_handle[0x%x] status[0x%x] msg[%s]",
                    stmt_idx, f_retrieval_sql_stmts[stmt_idx], sqlite_status,
                    sqlite3_errmsg(f_vod_db_info.dbe_db_handle)));
                sqlite_status = SQLITE_ERROR;
            }
            else
            {
                f_retrieval_sql_stmts[stmt_idx] = NULL;
            }
        }
    }

    status = ((SQLITE_OK == sqlite_status)? OK : ERROR);

    if ((SQLITE_OK == sqlite_status) && (f_vod_db_info.dbe_db_handle != NULL))
    {
        status = DPVODDB_CloseDB(&f_vod_db_info.dbe_db_handle);
        f_vod_db_info.dbe_db_handle = NULL;
    }
    if((f_vod_db_info.dbe_db_handle == NULL) && (IS_STORED_IN_TMPFS(f_vod_db_info.db_file)))
    {
        status = DeleteFileInRam((const UBYTE *)f_vod_db_info.db_file);
    }
    EPGE_DBG(("FinalizeStmtsAndCloseDB: status[%d]",status));
    return status;
}

static STATUS FinalizeStmtsAndDetachRcmdDB(void)
{
    STATUS  status = ERROR;
    USHORT  stmt_idx = 0;
    int32_t sqlite_status = SQLITE_OK;

    EPGE_DBG(("FinalizeStmtsAndDetachRcmdDB"));

    for (stmt_idx = DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE; stmt_idx < DP_STMT_TYPE_LAST; stmt_idx++)
    {
        if(DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS == stmt_idx)
        {
            continue; /*this statement should not be finalized from recommendation*/
        }

        if (f_retrieval_rcmd_sql_stmts[stmt_idx] != NULL)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_finalize(f_retrieval_rcmd_sql_stmts[stmt_idx])))
            {
                EPGE_DBG(("sqlite3_finalize statement_type[%d] stmt_handle[0x%x] status[0x%x] msg[%s]",
                    stmt_idx, f_retrieval_rcmd_sql_stmts[stmt_idx], sqlite_status,
                    sqlite3_errmsg(f_vod_db_info.dbe_db_handle)));
                sqlite_status = SQLITE_ERROR;
            }
            else
            {
                f_retrieval_rcmd_sql_stmts[stmt_idx] = NULL;
            }
        }
    }

    status = ((SQLITE_OK == sqlite_status)? OK : ERROR);

    if ((SQLITE_OK == sqlite_status) && (RCMD_ATTACHED))
    {
        status = DetachRcmdDB(f_rcmd_db_info.dbe_db_handle);
        f_rcmd_db_info.dbe_db_handle = NULL;
    }

    if(IS_STORED_IN_TMPFS(f_rcmd_db_info.db_file))
    {
        status = DeleteFileInRam((const UBYTE *)f_rcmd_db_info.db_file);
    }

    EPGE_DBG(("FinalizeStmtsAndDetachRcmdDB: status[%d]",status));
    return status;
}

static STATUS AttachRcmdDB(sqlite3** db_handle)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;
    char    query_string[PREPARE_STATEMENT_MAX_LENGTH] = {0};
    char*   db_file_path = NULL;
    *db_handle = f_vod_db_info.dbe_db_handle;


    if ((NULL != f_rcmd_db_info.db_file) || (NULL != *db_handle))
    {
        if(IS_STORED_IN_TMPFS(f_rcmd_db_info.db_file))
        {
            if(OK != (status = RemoveTmpfsFileIdentifier(&db_file_path, f_rcmd_db_info.db_file)))
            {
                EPGE_ERROR_DBG(("AttachRcmdDB: RemoveTmpfsFileIdentifier has failed"));
                db_file_path = f_rcmd_db_info.db_file;
            }
        }
        else
        {
            db_file_path = f_rcmd_db_info.db_file;
        }
        EPGE_DBG(("Attach: DATABASE File Name[%s] ", db_file_path));
        sprintf (query_string, "ATTACH DATABASE \'%s\' as \'%s\';", db_file_path, RCMD_DB_NAME);

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(*db_handle, query_string, NULL, NULL, NULL)))
        {
            EPGE_DBG(("AttachRcmdDB: sqlite3_exec(db_file_path:[%s], %s ) failed with 0x%08X [%s]",
                            db_file_path, query_string, sqlite_status, sqlite3_errmsg(*db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
            f_rcmd_db_info.dbe_db_handle = f_vod_db_info.dbe_db_handle;
        }
    }
    else if (NULL == *db_handle) {
        EPGE_DBG(("VOD DB handle is null... need to wait"));
    }
    return status;
}

static STATUS DetachRcmdDB(sqlite3* db_handle)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;
    char    query_string[PREPARE_STATEMENT_MAX_LENGTH] = {0};

    if ((NULL != f_rcmd_db_info.db_file) || (NULL != db_handle))
    {
        EPGE_DBG(("DETACH: DATABASE [%s] from ENC ", RCMD_DB_NAME));
        sprintf (query_string, "DETACH DATABASE \'%s\';",RCMD_DB_NAME );

        if (SQLITE_OK != (sqlite_status = sqlite3_exec(db_handle, query_string, NULL, NULL, NULL)))
        {
            EPGE_DBG(("DetachRcmdDB: sqlite3_exec[%s] failed with 0x%08X [%s]",
                            query_string, sqlite_status, sqlite3_errmsg(db_handle)));

            status = ERROR;
        }
        else {
            status = OK;
        }
    }
    return status;
}

#ifdef FEATURE_MEM_STATS
void Mem_Stats_VODDB_SQLite(void)
{
    int pCur = 0;
    int pHiwtr = 0;
    int opcode = SQLITE_DBSTATUS_CACHE_USED;
    int opcode_status = SQLITE_STATUS_MEMORY_USED;

    if (NULL != f_vod_db_info.dbe_db_handle)
    {
        sqlite3_db_status(f_vod_db_info.dbe_db_handle, opcode, &pCur, &pHiwtr, false);
        printf("DBSTATUS_CACHE_USED - sqlite3_db_status() for ENCDB (%s) pCur: [%d]\n", f_vod_db_info.db_file, pCur);
        pCur = 0;
    }
    
    if (NULL != f_rcmd_db_info.dbe_db_handle)
    {
        sqlite3_db_status(f_rcmd_db_info.dbe_db_handle, opcode, &pCur, &pHiwtr, false);
        printf("DBSTATUS_CACHE_USED - sqlite3_db_status() for RCMDB (%s) pCur: [%d]\n",f_rcmd_db_info.db_file,  pCur);
        pCur = 0;
    }

    sqlite3_status(opcode_status, &pCur, &pHiwtr, false);
    printf("TOTAL MEMORY_USED - sqlite3_db_status() pCur: [%d]\n", pCur);
    pCur = 0;
}
#endif /* FEATURE_MEM_STATS */

static STATUS PrepareSqliteStmts(_in_ sqlite3 *dbe_db_handle, bool is_recommendation)
{
    STATUS	        status = OK;
    int             sqlite_status = SQLITE_ERROR;
    char            temp_buffer[PREPARE_STATEMENT_MAX_LENGTH] = {0};
    sqlite3_stmt*   stmt;
    sqlite3_stmt**  retrieval_stmts_array = f_retrieval_sql_stmts;

    EPGE_DBG(("PrepareSqliteStmts : DB Type [%s]", (IS_RCMD_STMT?"Recommendation":"VOD")));

    if (IS_RCMD_STMT) {
        retrieval_stmts_array = f_retrieval_rcmd_sql_stmts;
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_ROOT_CLASSIF_COUNT, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_ROOT_CLASSIF_COUNT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG((" DPVODDB_PrepareStatements:  <DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_SUB_CLASSIF_COUNT, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_SUB_CLASSIF_COUNT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID>stmt_handle: 0x%08X for [%s]", stmt, temp_buffer));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_COUNT, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_COUNT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_COUNT, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_COUNT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_HEIRARCHY, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_HEIRARCHY [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_HEIRARCHY, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_HEIRARCHY [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_ROOT_CLASSIF_HEIRARCHY, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_ROOT_CLASSIF_HEIRARCHY [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_SUB_CLASSIF_HEIRARCHY, CLASSIF_TBL);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_SUB_CLASSIF_HEIRARCHY [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        if (IS_RCMD_STMT)
        {
            /* To support entitilement filter for recommendation screen, ENTITLEMENT_CLASSIF_CONTENT_LIST is added */
            sprintf(&temp_buffer[0], DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_COUNT_MULTI_DB,
            MAP_TBL, CONTENT_TBL,MAP_TBL, MAP_TBL, CONTENT_TBL,CONTENT_TBL);
        }
        else if(IS_COLUMN_EXIST(DP_DB_COLUMN_CA_PRODUCT_BITS))
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_COUNT_MULTI_DB,
            MAP_TBL, CONTENT_TBL,MAP_TBL, MAP_TBL, CONTENT_TBL,CONTENT_TBL);
        }
        else
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_CLASSIF_CONTENT_LIST_COUNT, MAP_TBL);
        }

        EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_CONTENT_LIST_COUNT[%s]", temp_buffer));
        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2 failed with 0x%08X [%s]",
                 sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_GROUP] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        if (IS_RCMD_STMT)
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_GROUP_CONTENT_LIST_COUNT_MULTI_DB,
            MAP_TBL, CONTENT_TBL,MAP_TBL, MAP_TBL, CONTENT_TBL);
        }
        else if(IS_COLUMN_EXIST(DP_DB_COLUMN_CA_PRODUCT_BITS))
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_ENTITLEMENT_GROUP_CONTENT_LIST_COUNT_MULTI_DB,
            MAP_TBL, CONTENT_TBL,MAP_TBL, MAP_TBL, CONTENT_TBL,CONTENT_TBL);
        }
        else
        {
           sprintf(&temp_buffer[0], DBC_QUERY_GET_GROUP_CONTENT_LIST_COUNT, MAP_TBL);
        }

        EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_GROUP_CONTENT_LIST_COUNT[%s]", temp_buffer));
        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2 failed with 0x%08X [%s]",
                sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_PER_GROUP> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_PER_GROUP] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_CONTENT_LIST_RETRIEVE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        /* To support entitilement filter for recommendation screen, IS_RCMD_STMT is added */
        if((IS_COLUMN_EXIST(DP_DB_COLUMN_CA_PRODUCT_BITS)) || (IS_RCMD_STMT))
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_RESULT ,
            CONTENT_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,
            MAP_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,CONTENT_TBL);
            EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_RESULT[%s]", temp_buffer));
        }
        else
        {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_CLASSIF_CONTENT_LIST_RESULT,
            CONTENT_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,
            MAP_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL);
            EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_CLASSIF_CONTENT_LIST_RESULT[%s]", temp_buffer));
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_CONTENT_LIST_RETRIEVE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_CONTENT_LIST_RETRIEVE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
         if(IS_COLUMN_EXIST(DP_DB_COLUMN_CA_PRODUCT_BITS))
         {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_ENTITLEMENT_GROUP_CONTENT_LIST_RESULT ,
            CONTENT_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,
            MAP_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,CONTENT_TBL);
            EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_ENTITLEMENT_GROUP_CONTENT_LIST_RESULT[%s]", temp_buffer));
         }
         else
         {
            sprintf(&temp_buffer[0], DBC_QUERY_GET_GROUP_CONTENT_LIST_RESULT,
            CONTENT_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,
            MAP_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL);
            EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_GROUP_CONTENT_LIST_RESULT[%s]", temp_buffer));
         }

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS] == NULL)
    {
        if (IS_RCMD_STMT) {
            /*there is no flags query for the recommendation database; so the same VOD DB statmenet hadle is copied here.
            regarding cleaning up, the recomd DB is cleand up first and then the VOD DB, so no flaws expected.*/

            if (NULL != f_retrieval_sql_stmts[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS]) {
                retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS] = f_retrieval_sql_stmts[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS];
            }
            else {/*cant do anything..*/}
        }
        else {
            memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
            sprintf(&temp_buffer[0], DBC_QUERY_GET_AVAILABILITY_FLAGS, CONTENT_TBL, MAP_TBL, CONTENT_TBL, MAP_TBL,
                CONTENT_TBL, CONTENT_TBL, MAP_TBL);
            EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_AVAILABILITY_FLAGS[%s]", temp_buffer));

            if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
            {
                EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                    temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
                status |= ERROR;
            }
            else
            {
                EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS> stmt_handle: 0x%08X ", stmt));
                status |= OK;
                retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS] = stmt;
            }
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf((char *)temp_buffer, DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_COUNT, DP_CONTENT_TABLE_NAME);
        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_COUNT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));

            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID] = stmt;
        }
    }

    if (retrieval_stmts_array[DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE] == NULL)
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);

        sprintf(&temp_buffer[0], DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_RESULT,
            DP_CONTENT_TABLE_NAME, DP_CONTENT_TABLE_NAME, DP_CONTENT_TABLE_NAME,
            DP_CONTENT_TABLE_NAME);

        EPGE_DBG(("DPVODDB_PrepareStatements:DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_RESULT [%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, (const char *)temp_buffer, -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));

            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE> stmt_handle: 0x%08X", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE] = stmt;
        }
    }

    /* This statement has to be prepared for recommendation query as season and episode id
    is present in recommendation db only. If required for ENC data it needs to be extended further */
    if ((retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID] == NULL) &&
       IS_COLUMN_EXIST(DP_DB_COLUMN_SEASON_CONTENT_INSTANCE_ID) &&
       IS_COLUMN_EXIST(DP_DB_COLUMN_EPISODE_CONTENT_INSTANCE_ID))
    {
        memset(temp_buffer, '\0', PREPARE_STATEMENT_MAX_LENGTH);
        sprintf(&temp_buffer[0], DBC_QUERY_GET_SEASON_EPISODE_CONTENT_ID,
            IS_RCMD_STMT ? RCMD_DP_CONTENT_TABLE_NAME :DP_CONTENT_TABLE_NAME, MAP_TBL, MAP_TBL,
            MAP_TBL, MAP_TBL, IS_RCMD_STMT ? RCMD_DP_CONTENT_TABLE_NAME :DP_CONTENT_TABLE_NAME,
            IS_RCMD_STMT ? RCMD_DP_CONTENT_TABLE_NAME :DP_CONTENT_TABLE_NAME,
            IS_RCMD_STMT ? RCMD_DP_CONTENT_TABLE_NAME :DP_CONTENT_TABLE_NAME,
            MAP_TBL,MAP_TBL);

        EPGE_DBG(("DPVODDB_PrepareStatements: DBC_QUERY_GET_SEASON_EPISODE_CONTENT_ID[%s]", temp_buffer));

        if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(dbe_db_handle, &temp_buffer[0], -1, &stmt, NULL)))
        {
            EPGE_ERROR_DBG(("DPVODDB_PrepareStatements: sqlite3_prepare_v2(query: [%s]) failed with 0x%08X [%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));

            status |= ERROR;
        }
        else
        {
            EPGE_DBG(("DPVODDB_PrepareStatements: <DBC_QUERY_GET_SEASON_EPISODE_CONTENT_ID> stmt_handle: 0x%08X ", stmt));
            status |= OK;
            retrieval_stmts_array[DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID] = stmt;
        }
    }

    EPGE_DBG(("DPVODDB_PrepareStatements: EXIT status[%d]", status));
    return status;
}


static API_MDM_STATUS UpdateDbNameInCache(_in_ API_MDM_DOWNLOAD_STATUS_DATA  *dinfo)
{
    VOD_DB_INFO* pDbInfo = NULL;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    STATUS ram_storage_status = NOT_OK;

    EPGE_DBG(("UpdateDbNameInCache: Enter"));

    if (IS_ENC(dinfo)) {
        pDbInfo = &f_vod_db_info;
        EPGE_DBG(("UpdateDbNameInCache: VOD DB[%s]",dinfo->data.vod_db_info.db_file_name));
    }
    else if (IS_RCMD(dinfo)) {
        pDbInfo = &f_rcmd_db_info;
        EPGE_DBG(("UpdateDbNameInCache: RECO DB[%s]",dinfo->data.vod_db_info.db_file_name));
    }

    if ((NULL != pDbInfo) && (NULL != dinfo->data.vod_db_info.db_file_name))
    {
        /* Free the memory, which was allocated previously for last DB update */
        if (NULL != pDbInfo->db_file)
        {
            APIFree(pDbInfo->db_file);
            pDbInfo->db_file = NULL;
        }

        if(IS_TMPFS)
        {
            ram_storage_status = StoreFileInRam(dinfo->data.vod_db_info.db_file_name, pDbInfo);
            if(OK == ram_storage_status)
            {
                mdm_status = API_MDM_STATUS_OK;
            }
        }

        /* IS_TMPFS is not enabled OR failure of StoreFileInRam */
        if(OK != ram_storage_status)
        {
            pDbInfo->db_file = (UBYTE *)APIMalloc(
                (1 + strlen((char *)(dinfo->data.vod_db_info.db_file_name))) * sizeof(UBYTE));
            if (NULL != pDbInfo->db_file)
            {
                memset(pDbInfo->db_file,0,((1 + strlen((char *)(dinfo->data.vod_db_info.db_file_name))) * sizeof(UBYTE)));
                APIStrCpy(pDbInfo->db_file, dinfo->data.vod_db_info.db_file_name);
                mdm_status = API_MDM_STATUS_OK;
            }
        }
        EPGE_DBG(("UpdateDbNameInCache: db_file[%s]updated status:%x",pDbInfo->db_file,mdm_status));
    }
    return mdm_status;

}


static API_MDM_STATUS MDMToDPDatabaseStatusClbk(_in_ API_MDM_DOWNLOAD_STATUS_DATA  *download_status_info)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    DP_VOD_DB_PAYLOAD dp_payload = {0};
    SYSTEM_STATUS     system_status;
    STATUS status = ERROR;
    UBYTE   region_block_index  = CARD_PERSONAL_AREA_B; /* In Future better to made this project configurable*/

    if (NULL == download_status_info)
    {
        EPGE_ERROR_DBG(("MDMToDPDatabaseStatusClbk: db_file_name is NULL"));
        return API_MDM_STATUS_NOT_OK;
    }

    DPVODDB_SemLock();

    EPGE_DBG(("<DP>: MDMToDPDatabaseStatusClbk: property[0x%x], DB status[%d]; DB name [%s] failure_reason = [0x%x]",
            download_status_info->asset_config_params.asset_property,
            download_status_info->data.vod_db_info.db_status,
            download_status_info->data.vod_db_info.db_file_name,
            download_status_info->data.vod_db_info.failure_reason));

    switch (download_status_info->data.vod_db_info.db_status)
    {
        case API_MDM_VOD_DB_DOWNLOADED:
            if (IS_ENC(download_status_info))
            {
                if( (f_vod_db_info.db_file == NULL) ||
                    (API_MDM_VOD_DB_UPDATE_NO_UPDATE != download_status_info->data.vod_db_info.failure_reason))
                {
                    if(f_vod_db_info.db_file != NULL)
                    {
                        if (RCMD_ATTACHED)
                        {
                            /*old RCMD DB exists? finlaize and detach that first*/
                            status = FinalizeStmtsAndDetachRcmdDB();
                        }
                        FinalizeStmtsAndCloseDB();
                    }
                    mdm_status = UpdateDbNameInCache(download_status_info);
                }
            }
            else if (IS_RCMD(download_status_info))
            {
                if (RCMD_ATTACHED)
                {
                    /*old RCMD DB exists? finlaize and detach that first*/
                    FinalizeStmtsAndDetachRcmdDB();
                }
                /*Save the RCMD available status*/
                mdm_status = UpdateDbNameInCache(download_status_info);
                /* Reading NCID Bit from Smart Card only on VOD launch.*/
                status = ENGAPIVideoguardReadCARegionBlock(region_block_index,f_region_data);
            }
            else
            {
                EPGE_DBG(("MDMToDPDatabaseStatusClbk: neither ENC nor UXP db updated: returning error"));
            }
            break;

        case API_MDM_VOD_DB_DELETED:
            if (IS_ENC(download_status_info))
            {
                if (RCMD_ATTACHED)
                {
                    /*old RCMD DB exists? finlaize and detach that first*/
                    status = FinalizeStmtsAndDetachRcmdDB();
                }
                status = FinalizeStmtsAndCloseDB();
            }
            else if (IS_RCMD(download_status_info)) {
                if (RCMD_ATTACHED) {
                    /*old RCMD DB exists? finlaize and detach that first*/
                    status = FinalizeStmtsAndDetachRcmdDB();
                }
            }
            mdm_status = ((status== OK)?(API_MDM_STATUS_OK):(API_MDM_STATUS_NOT_OK));
            break;

        case API_MDM_VOD_DB_DOWNLOAD_FAILED:
            if (download_status_info->data.vod_db_info.failure_reason == API_MDM_VOD_DB_UPDATE_STORAGE_FAILED)
            {
                if (IS_ENC(download_status_info))
                {
                    if (RCMD_ATTACHED)
                    {
                        /*old RCMD DB exists? finlaize and detach that first*/
                        status = FinalizeStmtsAndDetachRcmdDB();
                    }
                    status = FinalizeStmtsAndCloseDB();

                }
                else if (IS_RCMD(download_status_info))
                {
                    if (RCMD_ATTACHED)
                    {
                        /*old RCMD DB exists? finlaize and detach that first*/
                        status = FinalizeStmtsAndDetachRcmdDB();
                    }
                }
                mdm_status = API_MDM_STATUS_OK;
            }
            break;

        default:
            break;
    }

    DPVODDB_SemUnlock();

    EPGE_DBG(("mdm status %x and db stat = %d",mdm_status,download_status_info->data.vod_db_info.db_status));

    if ((API_MDM_STATUS_OK == mdm_status) &&
        (API_MDM_VOD_DB_DOWNLOADED == download_status_info->data.vod_db_info.db_status))
    {
        /*Prepare notification search initiated for Application as the create request is being called*/
        dp_payload.status = download_status_info->data.vod_db_info.db_status;
        /* Handle the VOD DB update event in DP context */
        if (IS_ENC(download_status_info))
        {
            system_status = DP_PostEventToDPTask(DP_EVENT_VOD_DB_UPDATE,
                (const void *) &dp_payload, sizeof(DP_VOD_DB_PAYLOAD));
            EPGE_DBG(("MDMToDPDatabaseStatusClbk: DP_PostEventToDPTask: VOD DB UPDATE post status [0x%x]",system_status));
        }
        else if (IS_RCMD(download_status_info))
        {
            /*is VOD DB already downloaded check needs to be done only at the handling side.*/
            /*attach RCMD DB and prepare statements*/
            system_status = DP_PostEventToDPTask(DP_EVENT_RCMD_DB_UPDATE,
                    (const void *) &dp_payload, sizeof(DP_VOD_DB_PAYLOAD));
            EPGE_DBG(("MDMToDPDatabaseStatusClbk: DP_PostEventToDPTask: RCMD DB UPDATE post status [0x%x]",system_status));
        }
        else {
            EPGE_ERROR_DBG(("MDMToDPDatabaseStatusClbk: cannot identify the db type ERROR"));
        }
    }

    EPGE_DBG(("MDMToDPDatabaseStatusClbk EXIT status[0X%X]", mdm_status));
    return mdm_status;
}

static STATUS OpenDBAndSetPragma(_in_ const char * db_file_path,
                                 _in_ sqlite3 **db_handle,
                                 _in_ int flags)
{
    STATUS  status = OK;
    int     sqlite_status = SQLITE_ERROR;
    char    query_string_for_cache[PREPARE_STATEMENT_MAX_LENGTH] = {0};
    LONG    db_page_cache_size = DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE;
    char    *tmpfs_file_path = NULL;


    EPGE_DBG(("OpenDBAndSetPragma: DATABASE File Name[%s] ", db_file_path));
    sprintf ((char*)query_string_for_cache, "PRAGMA cache_size=%ld;", db_page_cache_size);
    if(IS_STORED_IN_TMPFS(db_file_path))
    {
        if(OK != (status = RemoveTmpfsFileIdentifier(&tmpfs_file_path, db_file_path)))
        {
            EPGE_ERROR_DBG(("OpenDBAndSetPragma: RemoveTmpfsFileIdentifier has failed"));
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_open_v2(tmpfs_file_path, db_handle, flags, DP_DB_UNIX_IDENTIFIER)))
        {
            EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_open_v2(tmpfs_file_path:[%s %s], flags: 0x%08X) failed with 0x%08X",
                DP_DB_OFS_IDENTIFIER, tmpfs_file_path, flags, sqlite_status));
            status = ERROR;
        }
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_open_v2(db_file_path, db_handle, flags, DP_DB_OFS_IDENTIFIER)))
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_open_v2(db_file_path:[%s%s], flags: 0x%08X) failed with 0x%08X",
            DP_DB_OFS_IDENTIFIER, db_file_path, flags, sqlite_status));
        status = ERROR;
    }
    if(OK != status)
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: dbsqlite3_open_v2 is failed"));
    }
    else if(SQLITE_OK != (sqlite_status = sqlite3_exec(*db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL)))
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_exec(db_file_path:[%s], 'PRAGMA journal_mode=OFF;') failed with 0x%08X [%s]",
                        db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));
        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(*db_handle, query_string_for_cache, NULL, NULL, NULL)))
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_exec(db_file_path:[%s], for query [%s]) failed with 0x%08X [%s]",
                        db_file_path, query_string_for_cache, sqlite_status, sqlite3_errmsg(*db_handle)));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(*db_handle, "PRAGMA read_uncommitted=true;", NULL, NULL, NULL)))
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_exec(db_file_path:[%s], 'PRAGMA read_uncommitted=true;') failed with 0x%08X [%s]",
                        db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

        status = ERROR;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec( *db_handle, "PRAGMA synchronous=OFF;", NULL, NULL, NULL)))
    {
        EPGE_ERROR_DBG(("OpenDBAndSetPragma: sqlite3_exec(db_file_path:[%s], 'PRAGMA synchronous=OFF;') failed with 0x%08X [%s]",
                        db_file_path, sqlite_status, sqlite3_errmsg(*db_handle)));

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    EPGE_DBG(("OpenDBAndSetPragma: Exit status[%d]",status));
    return (status);
}

static void HandleVODDBUpdateRequest(_in_ DP_VOD_DB_PAYLOAD *search_payload)
{
    sqlite3 *dbe_db_handle = NULL;
    STATUS status = ERROR;

    EPGE_DBG(("HandleVODDBUpdateRequest: DB UPdate!!!"));

    status = DPVODDB_OpenDB(&dbe_db_handle);
    if (OK == status) {
        SetColumnMask(dbe_db_handle,FALSE,DP_CONTENT_TABLE_NAME);
        status = PrepareSqliteStmts(dbe_db_handle,FALSE);
    }
    EPGE_DBG(("HandleVODDBUpdateRequest: DB Open status[%d]",status));

    return;
}
static void HandleRcmdDbUpdate(void)
{
    sqlite3 *dbe_db_handle = NULL;
    STATUS status = ERROR;

    EPGE_DBG(("HandleRcmdDbUpdate: DB UPdate!!!"));

    /*no need to open this db as it is being attached to the other db
    status = DPVODDB_OpenDB(&dbe_db_handle);*/

    status = AttachRcmdDB(&dbe_db_handle);

    if (OK == status) {
        SetColumnMask(dbe_db_handle,TRUE,DP_MAP_TABLE_NAME);
        status = PrepareSqliteStmts(dbe_db_handle,TRUE);
    }
    EPGE_DBG(("HandleRcmdDbUpdate: DB attach and prepare statement status[%d]",status));

    return;
}

static void MountTmpFileSystem(void)
{
     STATUS status = NOT_OK;
     STORAGE_PARTITIONS_INFO partition_info;
     FS_MOUNT_OPTIONS_INFO mount_data;
     ULONG mount_flag = FS_MOUNT_OPTION_NONE;

     /* Initialising all the local variables */
     memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
     memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));

     partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
     mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */

     sprintf((char*)mount_data.size, "size=%dm", g_vod_storage_info.enc_mount_size);
     mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */

     status = APIMountStoragePartition((UBYTE *)g_vod_storage_info.enc_mount_path, &partition_info, mount_flag, &mount_data);
     if(OK != status)
     {
        EPGE_ERROR_DBG(("MountTmpFileSystem : APIMountStoragePartition is failed with 0x%x",status));
     }
     EPGE_DBG(("InitializeGlobals, mount path = [%s] : memory size = [%dm] status = [%d]", g_vod_storage_info.enc_mount_path, g_vod_storage_info.enc_mount_size, status));
}

static STATUS StoreFileInRam(uint8_t *db_file_path, VOD_DB_INFO* pDbInfo)
{
     OBJ_TAG    object_src_tag = 0;
     OBJ_TAG    object_dst_tag = 0;
     STATUS     ofs_status = OK;
     BYTE       buffer[DP_FILE_READ_ITERATION];
     LONG       bytes_written = 0;
     LONG       bytes_read = 0;
     LONG       bytes_written_count = 0;
     BYTE       *db_filename = NULL;
     GetDBFileName(db_file_path, &db_filename);

    /* Allocate memory */
    pDbInfo->db_file = (UBYTE *)APIMalloc((1+(strlen(DP_DB_LINUX_IDENTIFIER) +
                                            strlen(g_vod_storage_info.enc_mount_path) +
                                            strlen((char *)(db_filename)))));
    memset(pDbInfo->db_file, 0, (1+(strlen(DP_DB_LINUX_IDENTIFIER) +
                                                strlen(g_vod_storage_info.enc_mount_path) +
                                                strlen((char *)(db_filename)))));
    if (NULL != pDbInfo->db_file)
    {
        sprintf((char*)pDbInfo->db_file, "%s%s%s", DP_DB_LINUX_IDENTIFIER, g_vod_storage_info.enc_mount_path, db_filename);
    }

    /* Open the given file with ofs as "r" mode */
    if(OK != (ofs_status = APIOfsObjectOpen((const UBYTE *)db_file_path,
                        (UBYTE *)"r",
                        0,
                        &object_src_tag)))
    {
        EPGE_DBG(("APIOfsObjectOpen failed for %s Open Status:0x%X", db_file_path,ofs_status));
    }
    /* Create new Index File into the tmpfs using ofs as "w" mode */
    else if(OK != (ofs_status = APIOfsObjectOpen(
                        (const UBYTE *)pDbInfo->db_file,
                        (UBYTE *)"w+",
                        0, /* since this arg is not referred for tmpfs, made as zero*/
                        &object_dst_tag)))
    {
        EPGE_DBG(("APIOfsObjectOpen failed for %s Open Status:0x%X", pDbInfo->db_file,ofs_status));
    }

    while(1)
    {
        if(OK != ofs_status)
        {
            break;
        }

        /* Read data into the pbuffer from the file */
        ofs_status = APIOfsObjectReadData(
                            object_src_tag,
                            &buffer,
                            DP_FILE_READ_ITERATION,
                            (BOOLEAN)true, /* for synchronous read operation */
                            &bytes_read);

        if(ERR_OFS_END_OF_FILE == ofs_status)
        {
            EPGE_DBG(("ERR_OFS_END_OF_FILE has reached while reading"));
            ofs_status = OK;
        }
        if(OK != ofs_status)
        {
            EPGE_DBG(("APIOfsObjectReadData Failed to Read data with OFS, Status: 0x%X ",ofs_status));
            break;
        }

        if(!bytes_read)
        {
            EPGE_DBG(("NO more Data to read so breaking bytes_written_count = %d", bytes_written_count));
            break;
        }

        ofs_status = APIOfsObjectWriteData(object_dst_tag, &buffer, bytes_read,TRUE,&bytes_written);
        if(ofs_status != OK)
        {
            EPGE_DBG(("APIOfsObjectWriteData Failed to Write data with OFS, Status: 0x%X ",ofs_status));
            break;
        }

        if(bytes_written < bytes_read)
        {
            /*Since less data is written, let us consider as error */
            EPGE_DBG(("bytes_written (%d) is less than  bytes_read (%d)",bytes_written,bytes_read));
            ofs_status = NOT_OK;
            break;
        }
        else if(bytes_read < DP_FILE_READ_ITERATION)
        {
            /* we would have reached EOF */
            EPGE_DBG(("bytes_read (%d) is less than DP_FILE_READ_ITERATION",bytes_read));
            break;
        }
        else
        {
            bytes_written_count += bytes_written;
        }
    }

    if(0 != object_src_tag)
    {
        if(OK != APIOfsObjectClose(object_src_tag))
        {
            EPGE_DBG(("Failed to close File with object_src_tag %u",
                                    object_src_tag));
        }
    }
    if(0 != object_dst_tag)
    {
        if(OK != APIOfsObjectClose(object_dst_tag))
        {
            EPGE_DBG(("Failed to close File with object_dst_tag %u",
                                    object_dst_tag));
        }

        if((OK != ofs_status))
        {
            EPGE_DBG(("Failed to APIOfsObjectWriteData with OFS, Status: 0x%X ",
                                    ofs_status));
            /* This use case in not handled properly. Some more enhancements are needed*/
            DeleteFileInRam((const UBYTE *)pDbInfo->db_file);
        }
    }
    return ofs_status;
}

static STATUS DeleteFileInRam(const UBYTE *path)
{
    STATUS              ofs_status = OK;
    ofs_status = APIOfsObjectRemove(path);
    if(OK != ofs_status)
    {
        EPGE_ERROR_DBG(("DeleteFileInRam : APIOfsObjectRemove path [%s]is failed with 0x%x",path, ofs_status));
    }
    return ofs_status;
}

static void ReadVodConfigFile(void)
{
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if( SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( DP_VOD_CONFIG_FILE, &cfg_file_handle)))
    {
        memset(g_vod_storage_info.enc_mount_path, 0, MAX_FS_MOUNT_PATH_LENGTH);
        if (SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue( cfg_file_handle,
              "ENC_MEMORY_CONFIGURATION",
              "ENC_MOUNT_PATH",
              &(g_vod_storage_info.enc_mount_path_len),
              (char *)g_vod_storage_info.enc_mount_path)))
        {
            if (SYSTEMCONFIG_STATUS_OK == (SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                        (const char *)"ENC_MEMORY_CONFIGURATION",
                                        (const char *)"ENC_MOUNT_MEM_SIZE",
                                        (uint32_t *)&g_vod_storage_info.enc_mount_size)))
            {
                EPGE_DBG(("ReadVodConfigFile : enc_mount_path is %s and enc_mount_size is %dm",
                        g_vod_storage_info.enc_mount_path, g_vod_storage_info.enc_mount_size));
            }
            else
            {
                EPGE_ERROR_DBG(("Failed to get enc_mount_size from file"));
                g_vod_storage_info.enc_mount_size = 0;
                memset(g_vod_storage_info.enc_mount_path, 0, MAX_FS_MOUNT_PATH_LENGTH);
                g_vod_storage_info.enc_mount_path_len = 0;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to get enc_mount_path from file"));
            memset(g_vod_storage_info.enc_mount_path, 0, MAX_FS_MOUNT_PATH_LENGTH);
            g_vod_storage_info.enc_mount_path_len = 0;
        }
        if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
        {
            EPGE_ERROR_DBG(("Failed to close config file"));
        }
    }
    else
    {
        EPGE_DBG(("Cannot open config file, try with the default configuration"));
    }
}
static STATUS RemoveTmpfsFileIdentifier(char **filename_start, const char *db_file_path)
{
    STATUS status = NOT_OK;

    /* Since this is static function, null check is not added */

     /* First few characters of file name specifies the file system to be used.
          * For BFS file system name will start with bfs://<filename>, eg bfs://day1.
          * Incase of invalid db_name, file system will be sent as NULL.
          */
    *filename_start = (char *)strstr(db_file_path, DP_DB_LINUX_IDENTIFIER);
    if(*filename_start)
    {
        /* File system identifier is available in db_name*/
        *filename_start += strlen(DP_DB_LINUX_IDENTIFIER);
        EPGE_DBG(("File name [%s] after removing identifier", *filename_start));
        status = OK;
    }
    else
    {
        /* Error : File name does not have file system identifier */
        EPGE_ERROR_DBG(("File name does not have file system identifier"));
    }
    return status;
}


void GetDBFileName(uint8_t *db_file_path, uint8_t **db_file_name)
{
    USHORT idx = 0;
    USHORT length = 0;

    length = strlen((char *)db_file_path);
    EPGE_DBG(("GetDBFileName: length[%d] db_file_path[%s]",
        length, db_file_path));

    //This logic works only for single char pattern match
    for (idx = 0; idx < (length - 1 /*length - size of pattern*/); idx++)
    {
        if ((db_file_path[idx] == '\\') || (db_file_path[idx] == '/'))
        {
            *db_file_name = &db_file_path[idx+1];
        }
    }
    EPGE_DBG(("GetDBFileName: db_file_name[%s]",*db_file_name));

}

/*******************************************************************************
 *
 *  Function Name : isEntitled
 *  Description   : it compare the NCID bit with the VOD DB CA_PRODUCT_ID  blob data. If
 *                  Content is not associated with any blob data . That case will be consider as successs
 *
 *  Parameters    :     sqlite3_context *context
 *                      int argc
 *                      sqlite3_value **argv
 *  Changes       :
 *  Returns       :  1 On success. And 0 on Failure.
 *
 ******************************************************************************/
static void isEntitled(sqlite3_context *context,
                   int argc,
                   sqlite3_value **argv)
{
    int result = 0;
    UBYTE *in_arr = NULL;
    int counter = 0;

    if (argc < 1)
        return ;

      /* CA_PRODUCT_BITS column is present in DB , but Entitlement filter is not set by APP or the
         blob data is NULL in both the case bypass the Entitlement check */
    if((sqlite3_value_int(argv[1]) != 0)&&((in_arr = (UBYTE *)sqlite3_value_blob(argv[0])) != NULL))
    {
        for (counter = 0; counter < CA_PRODUCT_BITS_BLOB_DATA_LENGTH; counter++)
        {
          /* Comparing the Smart Card NCID Bits with BLOB Data fetch from VOD DB
          .* Even if the single Entitlement Bit is matched result matched will
           be returned */
           if (in_arr[counter] & f_region_data[counter])
            {
                result = 1;
                break;
            }
        }
    }
    else
    {
        result = 1;
    }

    (void)sqlite3_result_int(context, result);
}


/*******************************************************************************
 *
 *  Function Name : SetColumnMaskClbk
 *  Description   : This method set the coreesponding column mask , if the column are present in DB
 *
 *  Parameters    :     void *info -is VOD_DB_INFO -
 *                      int argc
 *                      char **argv
 *                      char **azColName
 *  Changes       :
 *  Returns       :  1 On success. And 0 on Failure.
 *
 ******************************************************************************/
static int SetColumnMaskClbk(void *info, int argc, char **argv, char **azColName)
{
    VOD_DB_INFO* pDbInfo = info;
    int arg_index =0,result =0;
    for(arg_index=0; arg_index < argc; arg_index++)
    {
        if(strcmp(azColName[arg_index],"name") == 0)
        {
            if(strcmp((const char *)argv[arg_index],DP_DB_SEARCH_FIELD_SEASON_CONTENT_INSTANCE_ID)== 0)
            {
               pDbInfo->db_column_mask |= DP_DB_COLUMN_SEASON_CONTENT_INSTANCE_ID;
            }
            else if(strcmp((const char *)argv[arg_index],DP_DB_SEARCH_FIELD_EPISODE_CONTENT_INSTANCE_ID)== 0)
            {
              pDbInfo->db_column_mask |= DP_DB_COLUMN_EPISODE_CONTENT_INSTANCE_ID;
            }
            else if(strcmp((const char *)argv[arg_index],DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS)== 0)
            {
              pDbInfo->db_column_mask |= DP_DB_COLUMN_CA_PRODUCT_BITS;
            }
            break;
        }
    }
    return result;
}

/*******************************************************************************
 *
 *  Function Name : SetColumnMask
 *  Description   : This method check column with matching name is present in Table and it set the Mask.
 *
 *  Parameters    :  bool isRecommendation - Wether Recomedation DB or VOD DB
 *                   const char * tbl_name - Table in which column need to search
 *                   char **azColName
 *
 ******************************************************************************/
static void SetColumnMask(sqlite3 *dbe_db_handle,bool isRecommendation,const char *tbl_name)
{
   char query_buffer[255]= {0};
   int     sqlite_status = SQLITE_ERROR;
   VOD_DB_INFO* pDbInfo = NULL;
  /* check column CA_PRODUCT_BITS */
  if(isRecommendation)
  {
      sprintf(query_buffer,"PRAGMA %s.table_info( %s);",RCMD_DB_NAME, tbl_name);
      pDbInfo = &f_rcmd_db_info;
  }
  else
  {
      sprintf(query_buffer,"PRAGMA table_info( %s);", tbl_name);
      pDbInfo = &f_vod_db_info;
  }

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(dbe_db_handle,query_buffer, SetColumnMaskClbk, pDbInfo, NULL)))
    {
        EPGE_ERROR_DBG(("SetColumnMask: sqlite3_exec(query: [%s]) failed with 0x%08X [%s]",
            query_buffer, sqlite_status, sqlite3_errmsg(dbe_db_handle)));
    }

    EPGE_DBG(("SetColumnMask Column Mask %d",pDbInfo->db_column_mask));
}

