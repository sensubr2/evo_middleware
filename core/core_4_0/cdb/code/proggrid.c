/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "assert.h"
#include "system_common.h"
#include "systemlang.h"

/* API includes */
#include "apitype.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "crtimes.h"
#include "cdb.h"
#include "dbengine_api.h"

/* Intramodule includes */
#include "cdbconfig.h"
#include "dbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "proggrid.h"
#include "cmi_cmm.h"
#include "crcommon.h"
#include "enqutils.h"

#include "systemstring.h"
#ifdef ENABLE_MEM_STATS
#include "sqlite3.h"
#endif /* ENABLE_MEM_STATS */

#ifdef THIRD_PARTY
#define TABLE_WITHOUT_SYNOPSIS \
"e_id, e_name, e_gcre, e_sday, e_duration" OPPV_COLS SERIES_COLS SCRAMBLING_STATUS_COLS CONTENT_INFO_COLS CHARACTER_CODE_COLS
#endif

#ifdef CDB_ENABLE_TMPFS
#define MIN_FILE_SIZE (2 * 1024)
#endif /* CDB_ENABLE_TMPFS */


#define GET_OPERATOR(search_combinations) \
((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING) ? "=" : (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING_MAX) ? "<=" : ">=")

#define HEBREW_LANG "heb"

#ifndef ENABLE_LOCALSI_PLUGIN
#define LOCAL_CMP_FNC "like"
#else
#define LOCAL_CMP_FNC "glob"
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#define SECONDS_FOR_24_HOURS (24*60*60)

#define PT_PERIODIC_SEARCH_MAX_DAYS     2

#define PT_CONDITION_SAME_DAY(query,srv_idx,PTS,PTS_STG,PTS_ETG,PTE,limit) \
    snprintf(query, CDB_QUERY_MAX_LENGTH,\
            "SELECT "EXTENDED_SERIES_SEARCH_RESULT_COLUMN" FROM "TABLE1_NAME\
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            " WHERE (ROWID>=%lld) AND (ROWID<%lld) AND (ROWID&%d>%d AND (ROWID&%d-e_duration)>%d AND ROWID&%d<%d AND (ROWID&%d-e_duration)<%d) LIMIT %d;",\
            (long long)(((int64_t)(srv_idx)<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK),\
            (long long)(((int64_t)((srv_idx)+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK),\
#else
            " WHERE (ROWID>=%d) AND (ROWID<%d) AND (ROWID&%d>%d AND (ROWID&%d-e_duration)>%d AND ROWID&%d<%d AND (ROWID&%d-e_duration)<%d) LIMIT %d;",\
            (srv_idx<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK,\
            ((srv_idx+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK,\
#endif
            CDB_PG_TIME_MASK,\
            (PTS << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTS_STG << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTS_ETG << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTE << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            limit);

#define PT_CONDITION_NEXT_DAY(query,srv_idx,PTS,PTS_STG,HR24_ETG,HR24,PTE_ETG,PTE,limit) \
    snprintf(query, CDB_QUERY_MAX_LENGTH,\
            "SELECT "EXTENDED_SERIES_SEARCH_RESULT_COLUMN" FROM "TABLE1_NAME\
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            " WHERE (ROWID>=%lld) AND (ROWID<%lld) AND ((ROWID&%d > %d AND (ROWID&%d-e_duration)>%d AND ROWID&%d<%d AND (ROWID&%d-e_duration)<%d) OR "\
                                "(ROWID&%d<%d AND (ROWID&%d-e_duration)<%d)) LIMIT %d;",\
            (long long)(((int64_t)(srv_idx)<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK),\
            (long long)(((int64_t)((srv_idx)+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK),\
#else
            " WHERE (ROWID>=%d) AND (ROWID<%d) AND ((ROWID&%d > %d AND (ROWID&%d-e_duration)>%d AND ROWID&%d<%d AND (ROWID&%d-e_duration)<%d) OR "\
                                "(ROWID&%d<%d AND (ROWID&%d-e_duration)<%d)) LIMIT %d;",\
            (srv_idx<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK,\
            ((srv_idx+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK,\
#endif
            CDB_PG_TIME_MASK,\
            (PTS << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTS_STG << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (HR24_ETG << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (HR24 << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTE_ETG << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            CDB_PG_TIME_MASK,\
            (PTE << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK,\
            limit);
#endif

typedef enum cdb_series_search_type
{
    CDB_SERIES_SEARCH_TYPE_IMMEDIATE,
    CDB_SERIES_SEARCH_TYPE_PERIODIC
} CDB_SERIES_SEARCH_TYPE;

typedef struct cdb_series_info
{
    CDB_SERIES_SEARCH_TYPE req_type;
    int num_result;
    union
    {
        IMM_SERIES_CDB_REQUEST_ITEM         *immediate;
        PERIODIC_SERIES_CDB_REQUEST_ITEM    *periodic;
    } type;
} CDB_SERIES_INFO;


/************** Static function Declarations START*****************************/
static STATUS CDB_PG_StartupDb(CDB_CONFIG *cdb_conf);
static STATUS CDB_PG_ShutDownDb(void);
static void CDB_PG_FinalizeTableStmts(USHORT db_index, USHORT tbl_indx);
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
static ULONG  CDB_PG_GetEndTimeFromRowID(int64_t row_id);
static USHORT CDB_PG_GetServiceIndexFromRowID(int64_t row_id);
#else
static ULONG  CDB_PG_GetEndTimeFromRowID(int row_id);
static USHORT CDB_PG_GetServiceIndexFromRowID(int row_id);
#endif
static STATUS CDB_PG_StoreEvent(USHORT subtable_start_date, UBYTE storage_bit, UBYTE event_day, CDB_EVENT_TABLE_DATA *data);
static STATUS CDB_PG_GetDBSize(USHORT db_no, unsigned int *db_size);
static STATUS CDB_PG_InitSearchResultBuffer(USHORT max_search_results, void** res_buf);
static void   CDB_PG_FreeSearchResultBuffer(void** res_buf);
static void   CDB_PG_CancelSearch(void);
static STATUS CDB_PG_SearchEvents(CDB_SEARCH_PARAMS_EX *param, void* result_buf, USHORT *num_row_ids);
static STATUS CDB_PG_GetSearchResults (void *result_buffer, USHORT cur_row, USHORT *get_n_items, void *search_results, cdb_ct_callback callBack);
static int CDB_PG_GetSearchResultsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static void   CDB_PG_DoVacuum(USHORT num_of_serv);
static STATUS CDB_PG_DropSynopsis(USHORT num_of_serv, USHORT day_index);
static STATUS CDB_PG_DropDB(USHORT day_index);
static STATUS CDB_PG_DeleteData(USHORT serv_index, UBYTE storage_bit, UBYTE start_day, UBYTE end_day);

#ifdef EITSC_FLASH_STORAGE
static STATUS CDB_PG_PrepareDbToStore (UBYTE day_index, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char *comp_file, ULONG *comp_db_size);
static STATUS CDB_PG_UpdateDbFile(UBYTE day_index, char *comp_file);

#ifdef THIRD_PARTY
STATUS CDB_PG_PrepareDBToStoreThirdPartyInFlash (SERVICE_REF* service_list, ULONG size,
                                         UBYTE day_index, UBYTE storage_bit[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES],
                                         char *comp_file, ULONG *comp_db_size);
STATUS CDB_PG_FilterThirdPartyToTempDatabase(SERVICE_REF* service_list,UBYTE day_index, UBYTE size, UBYTE storage_bit[][CDB_MAX_EIT_SUBTABLES], char* temp_db_file_name);
SYSTEM_STATUS UpdateTempProperties(DBENGINE_API_DbContext* db_handle);
#endif

#endif
#ifdef STORE_EITSC_ONLY_IN_CDB
static STATUS CDB_PG_SelectEvent(CDB_PG_EVENT_SEARCH *event_search);
static STATUS CDB_PG_SelectEventByID(CDB_PG_EVENT_ID_SEARCH *event_search);
static int CDB_PG_GridWindowInBandEventsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_GridEventCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_ExtendedCRIDInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_PgEpgInformationCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_EventDescriptionCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_ExtendedEventInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#if defined(OPPV_IDENTIFIER)
static int CDB_PG_ContentIdentifierCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif
#ifdef SERIES_LINK
static int CDB_PG_EventRecordReplayAccessInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_EventInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
static int CDB_PG_SeriesCridInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#ifdef ENHANCED_DB_CRID_SEARCH
static STATUS CDB_PG_ImmediateSearchSeries(IMM_SERIES_CDB_REQUEST_ITEM *requestItem);
static int CDB_PG_ImmediateSeriesSearchCB(void *pArg,int argc,char **strVal, int *strLen,int *intVal, int *results);
static void CDB_PG_StoreEnhancedCridData(CDB_EVENT_TABLE_DATA *data,UBYTE *element_no,USHORT db_index);
static int CDB_PG_PeriodicSeriesSearchCB(void *pArg, int argc, char **argv, char **azColName);
static void CDB_PG_BuildPeriodicSeriesSearchStmt(PERIODIC_SERIES_CDB_REQUEST_ITEM *crid_cdb_requestItem,int res_limit,char *stmt);
static STATUS CDB_PG_PeriodicSeriesSearch(PERIODIC_SERIES_CDB_REQUEST_ITEM *crid_cdb_requestItem);

#ifdef XPUSH_USED
static STATUS CDB_PG_SearchPushEvent(PUSH_CDB_REQUEST_ITEM *request_item);
static int CDB_PG_PushSearchCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif /*XPUSH_USED*/
#endif /*ENHANCED_DB_CRID_SEARCH*/
#endif /*SERIES_LINK*/
#ifdef DVB_EXTENDED_INFO_SUPPORT
static int CDB_PG_ExtendedEventDescriptionCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif
static void CDB_PG_GetMemoryStatus( ULONG* free_mem, ULONG *overhead_memory, UBYTE max_num_days );
#endif
static void CDB_PG_SearchLikeFunc(DBENGINE_API_DbContext *context, 
                                          int argc, 
                                          DBENGINE_API_Value **argv);
static int CDB_PG_PatternComp(const UBYTE *zPattern,              
                                     const UBYTE *zString,               
                                     const CDB_PG_COMPARE_INFO *pInfo, 
                                     const int esc);
static int CDB_PG_PatternCompare(CDB_PG_COMPARE_STRING_INFO *string_info,                                                        
                                        const CDB_PG_COMPARE_INFO *pInfo, 
                                        const int esc,
                                        UBYTE *p_reset,
                                        USHORT *string_index);
static void CDB_PG_BuildSelectStatement(CDB_SEARCH_PARAMS_EX *search_params, char* sort_field);

ULONG CDB_PG_GetByteLen(UBYTE* char_ptr, ULONG maxlength);

STATUS CDB_PG_CreateSystemString(const UBYTE *encodedString,
                                              SYSTEMSTRING_Encoding encoding,
                                              SYSTEMLANG_ISO639 language,
                                              SYSTEMSTRING_Handle * pString,
                                              ULONG maxlen);

STATUS CDB_PG_ConvertStringEncoding(UBYTE *tempStr,
                                             SYSTEMSTRING_Encoding out_encod,
                                             ULONG u32MaxLen,
                                             UBYTE **outStr);

#ifndef ENABLE_LOCALSI_PLUGIN
static CDB_PG_COMPARE_INFO LikeInfoAlt = { '%', '_', 0, 1 };
#else
static CDB_PG_COMPARE_INFO LikeInfoAlt = { '%', '?', 0, 1 };
#endif

/************** *****Static function Declarations END*****************************/


static CDB_SCHEMA_CLASS pg_schema_methods =
{
    CDB_PG_StartupDb,
    CDB_PG_ShutDownDb,
    CDB_PG_StoreEvent,
    CDB_PG_GetDBDay,
    CDB_PG_DeleteData,
    CDB_PG_GetDBSize,
    CDB_PG_InitSearchResultBuffer,
    CDB_PG_FreeSearchResultBuffer,
    CDB_PG_CancelSearch,
    CDB_PG_SearchEvents,
    CDB_PG_GetSearchResults,
    CDB_PG_GetSearchResultsCB,
    CDB_PG_DoVacuum,
    CDB_PG_DropSynopsis,
    CDB_PG_DropDB,
#ifdef EITSC_FLASH_STORAGE
    CDB_PG_PrepareDbToStore,
    CDB_PG_UpdateDbFile,
#ifdef THIRD_PARTY
    CDB_PG_PrepareDBToStoreThirdPartyInFlash,
#endif    
#endif
#ifdef STORE_EITSC_ONLY_IN_CDB
    CDB_PG_SelectEvent,
    CDB_PG_SelectEventByID,
    CDB_PG_GridWindowInBandEventsCB,
    CDB_PG_GridEventCB,
    CDB_PG_EventDescriptionCB,
    CDB_PG_ExtendedEventInfoCB,
    CDB_PG_ExtendedCRIDInfoCB,
    CDB_PG_PgEpgInformationCB,
#if defined(OPPV_IDENTIFIER)
    CDB_PG_ContentIdentifierCB,
#endif
#ifdef SERIES_LINK
    CDB_PG_EventInfoCB,
    CDB_PG_SeriesCridInfoCB,
    CDB_PG_EventRecordReplayAccessInfoCB,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    CDB_PG_ExtendedEventDescriptionCB,
#endif
    CDB_PG_GetMemoryStatus
#ifdef ENHANCED_DB_CRID_SEARCH
   ,CDB_PG_ImmediateSearchSeries
   ,CDB_PG_PeriodicSeriesSearch
#ifdef XPUSH_USED
   ,CDB_PG_SearchPushEvent
#endif /*END #ifdef XPUSH_USED*/
#endif
#endif
};

#ifdef CDB_ENABLE_TMPFS_MOUNT
static USHORT f_cdb_uncommitted_events_count = 0;
#endif

/*lint -e786*/
static const char *SEARCH_RESULTS_STMTS[] =
{
    /* Create table */
    "CREATE TABLE " SEARCH_TABLE SEARCH_TABLE_COLTYPES";",

    /*Insert statement */
    "INSERT OR REPLACE INTO " SEARCH_TABLE,

    NULL,

    /*Delete Search Results */
    "DELETE FROM " SEARCH_TABLE";"
};

static const char *PROGRAM_GRID_TABLE1_STMTS[] =
{
    /* Create table */
    "CREATE TABLE "             TABLE1_NAME     TABLE1_COLTYPES ";",

    /*Insert statement */
    "INSERT OR REPLACE INTO "   TABLE1_NAME     TABLE1_COLS,

    /*Select statement */
    "SELECT ROWID,* FROM "      TABLE1_NAME     " WHERE ROWID>=:A AND ROWID<:B LIMIT :C;",

    /*Delete rows stmt */
    "DELETE FROM "              TABLE1_NAME     " WHERE (ROWID>:A) AND (ROWID<:B) AND ((ROWID&%d=:C) AND (ROWID&%d BETWEEN :D AND :E));",

    /* Delete Subtable crossover events*/
    "DELETE FROM "              TABLE1_NAME     " WHERE (ROWID>:A) AND (ROWID<:B) AND (ROWID&%d=:C);",

    /* Vaccum statement */
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    "INSERT INTO "              TABLE1_NAME         TABLE1_COLS     " SELECT ROWID,* "
                                "FROM MAIN_DB."     TABLE1_NAME     " WHERE ROWID>=%lld AND ROWID<%lld;",
#else
    "INSERT INTO "              TABLE1_NAME         TABLE1_COLS     " SELECT ROWID,* "
                                "FROM MAIN_DB."     TABLE1_NAME     " WHERE ROWID>=%d AND ROWID<%d;",
#endif

    /* Drop synopsis statement */
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    "INSERT INTO "              TABLE1_NAME                 "("TABLE1_SYNOPDROPPED_COLS")"  " SELECT "
                                TABLE1_SYNOPDROPPED_COLS    " FROM MAIN_DB."    TABLE1_NAME     " WHERE ROWID>=%lld AND ROWID<%lld;",
#else
    "INSERT INTO "              TABLE1_NAME                 "("TABLE1_SYNOPDROPPED_COLS")"  " SELECT "
                                TABLE1_SYNOPDROPPED_COLS    " FROM MAIN_DB."    TABLE1_NAME     " WHERE ROWID>=%d AND ROWID<%d;",
#endif

    /*Select event from date and time*/
    "SELECT ROWID,* FROM "          TABLE1_NAME                         " WHERE (ROWID>:A) AND (ROWID<:B) AND "
        "((ROWID&%d=:C) OR ((ROWID&%d=:D) AND (ROWID&%d BETWEEN :E AND :F))) AND "
        "( (e_sday=:G AND (ROWID&%d>:H)) OR "
        "((ROWID&%d) - e_duration < 0) "
        "OR (e_sday>:I)) LIMIT :J;",


    /* Select event ID in the database */
    "SELECT ROWID,* FROM "          TABLE1_NAME                             " WHERE (ROWID>:A) AND (ROWID<:B)"
    " AND ((ROWID&%d = :C) OR ((ROWID&%d=:D) AND (ROWID&%d BETWEEN :E AND :F))) AND e_id=:G LIMIT :H;",

    /* store in flash */
    "INSERT INTO "              TABLE1_NAME         TABLE1_COLS     " SELECT ROWID&%d,* "
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    "FROM MAIN_DB."             TABLE1_NAME         " WHERE (ROWID>%lld) AND (ROWID<%lld) "
#else
    "FROM MAIN_DB."             TABLE1_NAME         " WHERE (ROWID>%d) AND (ROWID<%d) "
#endif
    "AND ((ROWID&%d=%d) OR ((ROWID&%d=%d) AND (ROWID&%d BETWEEN %d AND %d)));"

    /*Select event matches crid_id*/
    #ifdef ENHANCED_DB_CRID_SEARCH
    ,"SELECT "  EXTENDED_SERIES_SEARCH_RESULT_COLUMN " FROM " TABLE1_NAME " WHERE e_crid_id=:A LIMIT :B;"
#ifdef XPUSH_USED
    ,"SELECT "  EXTENDED_PUSH_SEARCH_RESULT_COLUMN " FROM " TABLE1_NAME " WHERE ((e_type & :A)= :B) LIMIT :C;"
#endif
    #endif
};


/*lint +e786*/
/* CQ995495 */

CDB_TABLE_ATTRIBUTES    f_cdb_tables[NUM_OF_TABLES] =
{
    {TABLE1_NAME, (USHORT)CDB_TABLE1_NUMBER_OF_COLS,  PROGRAM_GRID_TABLE1_STMTS},
};

extern int f_num_of_tables[CDB_EI_MAX_NUMBER_OF_DAYS];

extern CDB_CONFIG   f_cdb_pg_config;

static DBENGINE_API_DbContext* f_cdb_pg_search_handle;
static DBENGINE_API_Stmt *f_pg_search_insert_stmt;
#ifdef CDB_ENABLE_TMPFS_MOUNT
/*Macro CDB_DB_FILE_SYSTEM_PATH will be replaced with this global variable member f_cdb_storage_info.path_name*/
extern CDB_STORAGE_INFO_CONFIG g_cdb_storage_info;
extern CDB_EIT_INFO_CONFIG g_cdb_eit_info;
#endif /* CDB_ENABLE_TMPFS_MOUNT */

extern DBENGINE_API_DbContext* f_cdb_pg_handle[CDB_EI_MAX_NUMBER_OF_DAYS];

extern DBENGINE_API_Stmt *f_pg_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
extern DBENGINE_API_Stmt *f_pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
extern DBENGINE_API_Stmt *f_pg_delete_stcrossover_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];

static DBENGINE_API_Stmt *f_pg_select_from_date_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
static DBENGINE_API_Stmt *f_pg_select_event_id_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];

#ifdef ENHANCED_DB_CRID_SEARCH
static DBENGINE_API_Stmt *f_pg_search_series_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
#ifdef XPUSH_USED
static DBENGINE_API_Stmt *f_pg_search_push_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
#endif
#endif


#ifdef CDB_ENABLE_TMPFS_MOUNT

/*******************************************************************************
 *
 *  Function Name : CDB_PG_Begin_Transaction
 *  Description   : This function used to begin the transcation for event information
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : status
 ******************************************************************************/
static STATUS CDB_PG_Begin_Transaction(void)
{
    STATUS      status = ERROR;
    uint32_t    loop_index = 0;

    for (loop_index  = 0; loop_index  < f_cdb_pg_config.days_of_ei_to_store; loop_index ++)
    {
        status = DBENGINE_API_Exec(f_cdb_pg_handle[loop_index], "BEGIN TRANSACTION", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "PG_Begin_Transaction", "BEGIN TRANSACTION [%u] Failed with 0x%x", loop_index, status));
        }
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_Commit_Transaction
 *  Description   : This function used to commit the transcation for event information
 *
 *  Parameters    : void
 *
 *  Changes       : none
 *  Returns       : status
 ******************************************************************************/
static STATUS CDB_PG_Commit_Transaction(void)
{
    STATUS      status = ERROR;
    uint32_t    loop_index = 0;

    for (loop_index  = 0; loop_index  < f_cdb_pg_config.days_of_ei_to_store; loop_index ++)
    {
        status = DBENGINE_API_Exec(f_cdb_pg_handle[loop_index], "COMMIT TRANSACTION", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "PG_Commit_Transaction", "COMMIT TRANSACTION [%u] Failed with 0x%x", loop_index, status));
        }
    }

    return DBEERR_TO_CDBERR(status);
}

static SYSTEM_STATUS CDB_PG_SetTransactionProperties(DBENGINE_API_DbContext* db_handle)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string_for_cache[CDB_TRANSACTION_PROPERTY_QUERY_SIZE];
	
    if(g_cdb_eit_info.max_cache_events_to_commit != CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT)
    {
	    /* To speedup the db insertion */
        status = DBENGINE_API_Exec(db_handle, "PRAGMA synchronous=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SetTransactionProperties", "synchronous off Failed with 0x%x", status));
        }
        /* Read from cahed events which are not commited */
        status = DBENGINE_API_Exec(db_handle, "PRAGMA read_uncommitted=true;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SetTransactionProperties", "read_uncommitted=true Failed with 0x%x", status));
        }
    }
	sprintf (query_string_for_cache, "PRAGMA cache_size=%ld;", g_cdb_eit_info.db_page_cache_size);

    /* to cache the uncommited events during transaction */
    status = DBENGINE_API_Exec(db_handle, query_string_for_cache, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SetTransactionProperties", "cache size Failed with 0x%x", status));
    }
    return status;
}

#endif
/*CQ 1147157:Advanced search in THAI*/
/*******************************************************************************
 *
 *  Function Name : CDB_PG_PatternComp
 *  Description       : This function implements the pattern compare function
 *
 *  Parameters    :[IN]zPattern: input string
 *                        [IN]zString: input string
 *                        [IN]pInfo: defining how to do GLOB-style comparisons
 *                        [IN]esc: escape sequence
 *  Changes       : none
 *  Returns       : 1- compare success
 *                      0- compare fail
 ******************************************************************************/
static int CDB_PG_PatternComp(const UBYTE *zPattern,              
                                     const UBYTE *zString,               
                                     const CDB_PG_COMPARE_INFO *pInfo, 
                                     const int esc)                    
{   
    CDB_PG_COMPARE_STRING_INFO str_info = {0};
    int match = 0;
    UBYTE pattern_reset = 0;
    USHORT str_index = 0;
    
    str_info.Pattern = zPattern;
    str_info.String = zString;

#ifdef ENABLE_UNICODE_SEARCH_SUPPORT
    /* in start with pattern comaprison, skip first byte code page from input string */
    /* As of now Hebrew search suuported */
    if (*zString == DVB_HEBREW_PRE && *zPattern != pInfo->matchAll)
    {
        str_info.String = zString + 1;
    }
#endif /* ENABLE_UNICODE_SEARCH_SUPPORT */

#ifndef ENABLE_UNICODE_SEARCH_SUPPORT
    if(*(str_info.Pattern) == pInfo->matchAll)
#endif /* ENABLE_UNICODE_SEARCH_SUPPORT */
    {
        while(((match == 0) && (*(str_info.String) != 0))||(*(str_info.Pattern) == pInfo->matchAll))
        {
            match = CDB_PG_PatternCompare(&str_info, pInfo, esc, &pattern_reset, &str_index);

            if (*zPattern != pInfo->matchAll) // start with search should not continue further
            {
                break;
            }
            if(pattern_reset == 1)
            {
                pattern_reset = 0;
                str_info.String = (zString + str_index);
                str_info.Pattern = zPattern;   
            }
        }
    }
   
    return match;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_PatternCompare
 *  Description       : This function implements the pattern compare function
 *
 *  Parameters    :[IN]string_info: comparison strings
 *                        [IN]pInfo: defining how to do GLOB-style comparisons
 *                        [IN]esc: escape sequence
 *                        [IN]p_reset: pattern reset flag
 *  Changes       : none
 *  Returns       : 1-  success
 *                      0-  fail
 ******************************************************************************/
 static int CDB_PG_PatternCompare(CDB_PG_COMPARE_STRING_INFO *string_info,                                                        
                                         const CDB_PG_COMPARE_INFO *pInfo, 
                                         const int esc,
                                         UBYTE *p_reset,
                                         USHORT *string_index)                    
{
    int c, c2;
    UBYTE matchOne = pInfo->matchOne;
    UBYTE matchAll = pInfo->matchAll;
    UBYTE noCase = pInfo->noCase; 
    int prevEscape = 0;     /* True if the previous character was 'escape' */

    while( (c = (*(string_info->Pattern++)))!=0 )
    {
        if( !prevEscape && c==matchAll )
        {            
            while( (c=(*(string_info->Pattern++))) == matchAll
                    || c == matchOne )
            {
                if( c==matchOne && (*(string_info->String++))==0 )
                {   
                    return 0;
                }
            }
            
            if( c==0 )
            {           
                return 1;
            }
            else if( c == esc )
            {
                c = (*(string_info->Pattern++));
                if( c==0 )
                {
                    return 0;
                }
            }            
            if((c2 = (*(string_info->String++)))!=0)
            {
                *string_index += 1;
                if( noCase )
                {   
                    if((c2 >= ASCII_UPPER_START) && (c2 <= ASCII_UPPER_END))
                    {
                        c2 = tolower(c2);
                    }
                    if((c >= ASCII_UPPER_START) && (c <= ASCII_UPPER_END))
                    {
                        c = tolower(c);
                    }
                    while( c2 != 0 && c2 != c )
                    {
                        *string_index += 1;
                        c2 = (*(string_info->String++));
                        if((c2 >= ASCII_UPPER_START) && (c2 <= ASCII_UPPER_END))
                        {
                            c2 = tolower(c2);
                        }
                    }
                }
                else
                {
                    while( c2 != 0 && c2 != c )
                    {
                        *string_index += 1;
                        c2 = (*(string_info->String++));
                    }
                }                            
            }            
            return 0;
        }
        else if( !prevEscape && c==matchOne )
        {
            if( (*(string_info->String++))== 0 )
            {
                return 0;
            }            
        }      
        else if( esc==c && !prevEscape )
        {
            prevEscape = 1;
        }
        else
        {
            c2 =(*(string_info->String++));
            if( noCase )
            {
                if((c >= ASCII_UPPER_START) && (c <= ASCII_UPPER_END))
                {
                    c = tolower(c);
                }
                if((c2 >= ASCII_UPPER_START) && (c2 <= ASCII_UPPER_END))
                {
                    c2 = tolower(c2);
                }
            }
            if( c!=c2 )
            {         
                *p_reset = 1;
                return 0;
            }
            prevEscape = 0;
        }
    }
    return *(string_info->String) == 0;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_SearchLikeFunc
 *  Description       : This function implements the build-in LIKE operator. 
 *
 *  Parameters    :[IN]context: SQLITE context of DB
 *                        [IN]argc: count of the number of arguments 
 *                        [IN]argv: strings passed for comparison
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CDB_PG_SearchLikeFunc(DBENGINE_API_DbContext *context, 
                   int argc, 
                   DBENGINE_API_Value **argv)
{
    char *zA, *zB;
    int escape = 0;
    char *zEsc;
    USHORT escape_cnt = 0;
    CDB_PG_COMPARE_INFO *pInfo = &LikeInfoAlt;
    
    do
    {
        (void)DBENGINE_API_GetTextValue(argv[0], &zB);
        (void)DBENGINE_API_GetTextValue(argv[1], &zA);
        
        if( argc == 3 )
        {               
            (void)DBENGINE_API_GetTextValue(argv[2], &zEsc);
            
            if(zEsc == NULL) 
            {
                break;
            }
            while(*zEsc)
            {                 
                escape_cnt++;
                zEsc++; 
                if(escape_cnt > 1)
                {      
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchLikeFunc", "ESCAPE expression must be a single character"));
                    break;
                }
                
            }
            if(escape_cnt > 1)
            {
                break;
            }
            if(escape_cnt == 1)
            {
                zEsc--;
                escape = *zEsc;
            }            
        }
        if(zA && zB)
        {        
            (void)DBENGINE_API_SetIntResult(context, CDB_PG_PatternComp((UBYTE *)zB, (UBYTE *)zA, pInfo, escape));
        }
    }while(0);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetSchemaMethods
 *  Description   : Callback function to fill CDB Search Result
 *                      CDB_SEARCH_RESULT for Program grid schema
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_PG_GetSchemaMethods(CDB_SCHEMA_CLASS** methods)
{

    /* program grid methods to use */
    *methods = &pg_schema_methods;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetSearchResultsCB
 *  Description   : Callback function to fill CDB Search Result
 *                  CDB_SEARCH_RESULT for Program grid schema
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static int CDB_PG_GetSearchResultsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
{
    CDB_SEARCH_RESULT *srf;
    USHORT sref_index = 0;
    UBYTE *evt_namePtr;
    USHORT evt_name_len;
    UBYTE temp_evt_name[CDB_MAX_EVENT_NAME_LENGTH];
    SERVICE_REF serv_ref;
    ULONG end_time;
    ULONG overflow = 0;
    USHORT days_back = 0;
    ULONG start_offset = 0;

#if defined(SERIES_LINK)
    UBYTE *temp_buffer = NULL;
    USHORT bytes_processed;
    UBYTE content_tag;
#endif

    argc = argc;
    srf = (CDB_SEARCH_RESULT*) pArg;
    srf += *results;

    *results += 1;

    sref_index = CDB_PG_GetServiceIndexFromRowID(intVal[CDB_SR_ROWID]);

    /* Query CDB controller for filling in the service reference for this index*/
    CDB_CCI_GetServiceRefForServIndex(sref_index, &serv_ref);
    srf->event_reference.service_id = serv_ref.service_id;
    srf->event_reference.transport_stream_id = serv_ref.transport_stream_id;
    srf->event_reference.original_network_id = serv_ref.original_network_id;

    srf->event_reference.event_id = (USHORT)intVal[CDB_SR_EVENT_ID];
    if (srf->event_name != NULL)
    {
        evt_name_len = (USHORT)strLen[CDB_SR_EVENT_NAME];
        /* CQ 681237 */
        evt_namePtr = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_NAME], temp_evt_name, &evt_name_len);
        (void)CopyDvbStringToBuffer(srf->event_name, evt_namePtr, evt_name_len, (USHORT)CDB_MAX_EVENT_NAME_LENGTH);
    }
    srf->event_genre = (UBYTE)((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_GENRE_SHIFT) & 0xFF;
    srf->event_content = (UBYTE)((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_CONTENT_SHIFT) & 0xFF;
    srf->event_parental_rating = (UBYTE)((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_RATING_SHIFT) & 0xFF;
    srf->event_start_day = (USHORT)intVal[CDB_SR_EVENT_START_DAY];
    srf->event_duration = (ULONG)intVal[CDB_SR_EVENT_DURATION];

#if defined(SERIES_LINK)
    temp_buffer = (UBYTE*)strVal[CDB_SR_EVENT_TYPEDATA];
    bytes_processed = 0;
    content_tag = temp_buffer[0];
    bytes_processed += 1;

    if (content_tag & UPID_MASK)
    {
        bytes_processed += BYTES_UPID_DATA;
    }

    if (content_tag & SERIES_MASK)
    {
        srf->event_series_id = CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed + 2], temp_buffer[bytes_processed + 3]);
    }
#endif

    end_time = CDB_PG_GetEndTimeFromRowID(intVal[CDB_SR_ROWID]);
    if (end_time >= srf->event_duration)
    {
        srf->event_start_time = end_time - srf->event_duration;
    }
    else
    {
        /* Crossover event: event started on an earlier day and ends on the current day */
        overflow   = srf->event_duration - end_time;
        days_back = (USHORT)((overflow + END_OF_DAY - 1U) / END_OF_DAY);
        start_offset = overflow % END_OF_DAY;

        /* When overflow is an exact multiple of END_OF_DAY the start time is midnight (0),
           not END_OF_DAY, which the original modulo expression would incorrectly return. */
        srf->event_start_time = (start_offset == 0U) ? 0U : (END_OF_DAY - start_offset);

        /* Decrement start day by the actual number of days crossed over,
           guarding against USHORT underflow if event_start_day is 0. */
        if (srf->event_start_day >= days_back)
        {
            srf->event_start_day = srf->event_start_day - days_back;
        }
        else
        {
            srf->event_start_day = 0;
        }
    }

#if defined(CDB_ENABLE_ROW_PRINTS)
    CDB_PG_PrintResultRows("CDB_PG_GetSearchResultsCB", argc, strVal, strLen, intVal);
#endif

    return (int)OK;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetSearchResults
 *  Description   : to get the search result of the given window of row ids
 *
 *  Parameters    : row_id_list     list of row ids (from the search result)
 *                  get_n_items     no of row ids for which the data are required
 *                  search_results  buffer to copy the data for these row ids from database
 *                  callBack        callback function which copies data
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_GetSearchResults (void *result_buffer, USHORT cur_row, USHORT *get_n_items, void *search_results, cdb_ct_callback callBack)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT row_index;
    DBENGINE_API_Stmt *selectRowid;
    char query_string[CDB_SHORT_QUERY_LENGTH];
    USHORT db_index = 0;
    USHORT subtable_indx = 0;
    int result;

    USHORT serv_index;
    USHORT dbid;
    UBYTE storage_bit;
    UBYTE storage_bits[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES];
    USHORT num_services;

    CDB_SEARCH_RESULT_BUFFER*   resultbuf = (CDB_SEARCH_RESULT_BUFFER*)result_buffer;
    CDB_SEARCH_RESULT_BUFFER*   cur_result = &resultbuf[cur_row];

    /*TODO: stack consumption to be reduced; THis could be done by capturing storage bits for services in a bit rather than
    in a UBYTE; This will be taken later on; alongwith the performance improvement of search result listing*/
    /*Query to retrieve search result; result buffer has row index,  and event ID info*/
    sprintf((char *)query_string, "SELECT ROWID,* FROM evttbl_%d WHERE ROWID=:A AND e_id=:B;", 0);

    CDB_Lock();

    /*After locking database, get current storage bits so that it is sure that query is
    performed on the latest data and until and unless query finishes, database is sure to be the same.*/
    CDB_CCI_GetStorageBit(storage_bits, &num_services);

    result      = 0;
    row_index   = 0;

    while (row_index < *get_n_items)
    {
        /*search result belongs to which database*/
        db_index = cur_result[row_index].db_index;
        if(db_index < f_cdb_pg_config.days_of_ei_to_store)
        {
            serv_index = (cur_result[row_index].row_id & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
            dbid = (cur_result[row_index].row_id & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;

            /*Decide on the storage bit to be used for this database and this service index*/
            subtable_indx = db_index / 4;
            storage_bit = storage_bits[serv_index][subtable_indx];
            if((dbid == STCO_EVENT_DBID) && (subtable_indx > 0))
            {
                /*subtable crossover data is always stored in the first database of next subtable with
                the storage bit of the subtable data belongs to*/
                storage_bit = storage_bits[serv_index][subtable_indx - 1];
            }

            /* Prepare statement for this database index*/
            status = DBENGINE_API_Prepare(f_cdb_pg_handle[db_index], query_string, -1, &selectRowid, (void*)0);

            if (status == DBENGINE_API_STATUS_OK)
            {
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                status = DBENGINE_API_BindInt64(selectRowid, FIRST_ELEMENT, cur_result[row_index].row_id
                                        | (((int)storage_bit<<CDB_PG_STORAGE_BIT_SHIFT)&CDB_PG_STORAGE_BIT_MASK));
#else
                status = DBENGINE_API_BindInt(selectRowid, FIRST_ELEMENT, cur_result[row_index].row_id
                                        | (((int)storage_bit<<CDB_PG_STORAGE_BIT_SHIFT)&CDB_PG_STORAGE_BIT_MASK));
#endif
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetSearchResults", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
                }

                status = DBENGINE_API_BindInt(selectRowid, SECOND_ELEMENT, cur_result[row_index].event_id);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetSearchResults", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
                }

                status = CDBQueryExecute(selectRowid, search_results, &result, callBack);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetSearchResults", "CDBQueryExecute [%u] Failed with 0x%x", db_index, status));
                }

                status = DBENGINE_API_Finalize(selectRowid);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetSearchResults", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
                }
            }
        }
        ++row_index;
    }
    /*Number of search results actually retrieved*/
    *get_n_items    = (USHORT)result;

    CDB_Unlock();

    return DBEERR_TO_CDBERR(status);
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_FinalSearchResultCB
 *  Description   : to get the search result of the given window of row ids
 *
 *  Parameters    : row_id_list     list of row ids (from the search result)
 *                  get_n_items     no of row ids for which the data are required
 *                  search_results  buffer to copy the data for these row ids from database
 *                  callBack        callback function which copies data
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static int CDB_PG_FinalSearchResultCB(void *pArg, int argc, char **argv, char **azColName)
{
    CDB_PG_SELECT_ROWID_PAYLOAD* pl;
    USHORT curindx = 0;
    USHORT dbid;
    USHORT dbindex;
    pl = (CDB_PG_SELECT_ROWID_PAYLOAD *)pArg;

    argc = argc;
    azColName = azColName;
    curindx = pl->num_row_ids;

    dbid = (USHORT)atoi(argv[CDB_S_DBID]);
    dbindex = (USHORT)atoi(argv[CDB_S_DBINDX]);

    /*maintain the rowid, database index (from where the search result was found)
    and the event ID in the search result buffer. All these will be used while search result retrieval*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    pl->row_id_list[curindx].row_id =  (atoll(argv[CDB_S_ROWID]) & ~CDB_PG_DAYOFFSET_STOREBIT_MASK) | (dbid << CDB_PG_DAY_OFFSET_SHIFT);
#else
    pl->row_id_list[curindx].row_id =  (atoi(argv[CDB_S_ROWID]) & ~CDB_PG_DAYOFFSET_STOREBIT_MASK) | (dbid << CDB_PG_DAY_OFFSET_SHIFT);
#endif
    pl->row_id_list[curindx].db_index = dbindex;
    pl->row_id_list[curindx].event_id = (USHORT)atoi(argv[CDB_S_EVENT_ID]);

    ++pl->num_row_ids;

    return (int)OK;

}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_SortSearchResults
 *  Description   : to get the search result of the given window of row ids
 *
 *  Parameters    : row_id_list     list of row ids (from the search result)
 *                      get_n_items     no of row ids for which the data are required
 *                      search_results  buffer to copy the data for these row ids from database
 *                      callBack        callback function which copies data
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_SortSearchResults(CDB_SEARCH_PARAMS_EX *search_params, CDB_PG_SELECT_ROWID_PAYLOAD* final_result)
{
    char query_string[CDB_SHORT_QUERY_LENGTH];
    int chars_written = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /*Sort the search result query*/
    chars_written = sprintf(query_string, "SELECT ROWID,db_indx,db_id,e_id from search_results ");

    if (search_params->group_duplicates == TRUE)
    {
        /* Add the GROUP BY clause also. */
        chars_written += sprintf((char *)query_string+chars_written, " GROUP BY e_name ");
    }

    /* handle sort fileds */
    switch (search_params->search_criteria->sort_field)
    {
        case SORT_EVENT_NAME:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY e_name ");
            break;

        case SORT_EVENT_GENRE:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY (e_gcre & %u) ", CDB_GENRE_MASK);
            break;

        case SORT_EVENT_SYNOPSIS:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY e_synp ");
            break;

        case SORT_EVENT_CONTENT:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY (e_gcre & %u) ", CDB_CONTENT_MASK);
            break;

        case SORT_EVENT_RATING:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY (e_gcre & %u) ", CDB_RATING_MASK);
            break;

        case SORT_EVENT_TIME:
        default:
            /* CQ 760175 */
            /* (event endtime - event duration) may yield negative value but SQL takes care that the negative
            values are also sorted, so eventually we will have events sorted by their start time*/
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY e_sday, db_indx, ((ROWID & %d) - e_duration) ", CDB_PG_TIME_MASK);
            break;

#ifdef DVB_EXTENDED_INFO_SUPPORT
        case SORT_EVENT_EXT_SYNOPSIS:
            chars_written += sprintf((char *)query_string+chars_written, "ORDER BY extended_synp ");
            break;
#endif /* DVB_EXTENDED_INFO_SUPPORT */
    }

    /* handle sort order (only if DESCENDING, because it is ASCENDING by default)*/
    if(SORTORDER_DESCENDING == search_params->search_criteria->order_type)
    {
        chars_written += sprintf((char *)query_string+chars_written, "DESC ");
    }

    /*Limit the maximum number of search results; It may be possible that search result database
    contains more number of search results than the maximum limit set by application*/
    sprintf((char*)query_string+chars_written, "LIMIT %d;", final_result->num_row_ids);
    final_result->num_row_ids = 0;
    status = DBENGINE_API_Exec(f_cdb_pg_search_handle, query_string, CDB_PG_FinalSearchResultCB, (void*)final_result, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SortSearchResults", "DBENGINE_API_Exec Failed with 0x%x", status));
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_SearchResultCB
 *  Description   : callback to search results
 *
 *  Parameters    :
 *
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static int CDB_PG_SearchResultCB(void *pArg, int argc, char **argv, char **azColName)
{
    USHORT servindex = CDB_INVALID_ID;
    UBYTE dbid;
    BOOLEAN include_event = FALSE;
    UBYTE   storage_bit;
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    int64_t rowid;
#else
    int rowid;
#endif
    int chars_written = 0;
    char query_string[CDB_QUERY_MAX_LENGTH];
    USHORT indx = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT subtable_indx = 0;
    UBYTE serv_cur_store_bit;
    CDB_PG_VALID_ROWID_PAYLOAD *pl = NULL;
    UBYTE *str_buff = NULL;
    USHORT length = 0;

    argc = argc;
    azColName = azColName;
    pl = (CDB_PG_VALID_ROWID_PAYLOAD*)pArg;

	/* Get the service index, dbid of the event and storage_bit*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    servindex = ((atoll(argv[SEARCH_RESULT_FIELD_ROWID])) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = (atoll(argv[SEARCH_RESULT_FIELD_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = (atoll(argv[SEARCH_RESULT_FIELD_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
#else
    servindex = ((atoi(argv[SEARCH_RESULT_FIELD_ROWID])) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = (atoi(argv[SEARCH_RESULT_FIELD_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = (atoi(argv[SEARCH_RESULT_FIELD_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
#endif

    subtable_indx = pl->db_indx / 4;
    serv_cur_store_bit = pl->storage_bits[servindex][subtable_indx];
    if((dbid == STCO_EVENT_DBID) && (subtable_indx > 0))
    {
        /*subtable crossover data is always stored in the first database of next subtable with
        the storage bit of the subtable data belongs to*/
        serv_cur_store_bit = pl->storage_bits[servindex][subtable_indx - 1];
    }

    /*Decide on whether this result is the primary data or secondary data.
    If it is primary data, include this in search result otherwise discard*/
    if(storage_bit == serv_cur_store_bit)
    {
        include_event = TRUE;
    }

    if(include_event == TRUE)
    {
        /* Donot increment the number of results though the STCO event shall still be inserted in the
        search result database */
        /*TODO: Looks like this is not required; Since the query will anyhow execute on the whole
        database. Check this with reviewers*/
        if(dbid != STCO_EVENT_DBID)
        {
            pl->num_of_results += 1;
        }

        /*insert this row in search results buffer */
        if(f_pg_search_insert_stmt == NULL)
        {
            /* prepare this statement once */
            chars_written += sprintf((char *)query_string + chars_written, SEARCH_RESULTS_STMTS[ES_INSERT_INTO_TABLE]);
            chars_written += sprintf((char *)query_string + chars_written, "(ROWID,db_indx,db_id,e_id,%s)", pl->sortfield);
            chars_written += sprintf((char *)query_string + chars_written, "VALUES(:A,:B,:C,:D,");
            for(indx = 0; indx < pl->num_of_sort_fields; indx++)
            {
                chars_written += sprintf((char *)query_string + chars_written, ":E%d,", indx);
            }
            chars_written += sprintf((char *)query_string + chars_written-1, ");");

            /*Need to prepare the insert statement; otherwise inserting strings becomes difficult. Strings containing ' character
            are not easily inserted and need extra parsing*/
            status = DBENGINE_API_Prepare(f_cdb_pg_search_handle, (char*)query_string, -1, &f_pg_search_insert_stmt, (void*)0);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_Prepare Failed with 0x%x", status));
            }
        }

        if(DBENGINE_API_STATUS_OK == status)
        {
            status = DBENGINE_API_Reset(f_pg_search_insert_stmt);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_Reset Failed with 0x%x", status));
            }

            /*ROWID is reformed based on start date of event; Otherwise the rowids from different databases
            may be same and data shall be replaced. Since 4 bits are available when rowid is masked with CDB_PG_SEARCH_DBID_MASK
            modulo 16 is done on start date.*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            rowid = (atoll(argv[SEARCH_RESULT_FIELD_ROWID]) & ~CDB_PG_SEARCH_DBID_MASK)
                    | ((((USHORT)atoi(argv[SEARCH_RESULT_FIELD_EVENT_START_DAY])%16) << CDB_PG_SEARCH_DBID_SHIFT) & CDB_PG_SEARCH_DBID_MASK);
#else
            rowid = (atoi(argv[SEARCH_RESULT_FIELD_ROWID]) & ~CDB_PG_SEARCH_DBID_MASK)
                    | ((((USHORT)atoi(argv[SEARCH_RESULT_FIELD_EVENT_START_DAY])%16) << CDB_PG_SEARCH_DBID_SHIFT) & CDB_PG_SEARCH_DBID_MASK);
#endif

            /* table fields starts from value 1 */
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            status = DBENGINE_API_BindInt64(f_pg_search_insert_stmt, FIRST_ELEMENT, rowid);
#else
            status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, FIRST_ELEMENT, rowid);
#endif
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt Failed with 0x%x", status));
            }
            /*Also inserting database index in database; otherwise no record of which database the result belongs to*/
            status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, SECOND_ELEMENT, pl->db_indx);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt [%u] Failed with 0x%x", status));
            }

            /*Also inserting DBID in database; otherwise no record of which database the result belongs to*/
            status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, THIRD_ELEMENT, dbid);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt [%u] Failed with 0x%x", status));
            }

            /* event ID */
            status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, FOURTH_ELEMENT, atoi(argv[SEARCH_RESULT_FIELD_EVENT_ID]));
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt Failed with 0x%x", status));
            }

            switch(pl->sort_field)
            {
                case SORT_EVENT_NAME:
                    /* ULive02385112: Get the string length and pass it to BindText 
                       function otherwise extra NUL characters would be appended by 
                       SQLite internally which would result in GROUP BY clause 
                       not working. */
                    str_buff = (UBYTE *)argv[SEARCH_RESULT_FIELD_SORT_PARAM];
                    APIStrLen(str_buff, &length);
                    status = DBENGINE_API_BindText(f_pg_search_insert_stmt, FIFTH_ELEMENT, (char *)str_buff, length);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindText [%u] Failed with 0x%x", status));
                    }
                    break;

                case SORT_EVENT_GENRE:
                case SORT_EVENT_CONTENT:
                case SORT_EVENT_RATING:
                    status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, FIFTH_ELEMENT, atoi(argv[SEARCH_RESULT_FIELD_SORT_PARAM]));
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt [%u] Failed with 0x%x", status));
                    }
                    break;

                case SORT_EVENT_SYNOPSIS:
                    /* ULive02385112: Get the string length and pass it to BindText 
                       function otherwise extra NUL characters would be appended by 
                       SQLite internally which would result in GROUP BY clause 
                       not working. */
                    str_buff = (UBYTE *)argv[SEARCH_RESULT_FIELD_SORT_PARAM];
                    APIStrLen(str_buff, &length);
                    status = DBENGINE_API_BindText(f_pg_search_insert_stmt, FIFTH_ELEMENT, (char *)str_buff, length);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindText [%u] Failed with 0x%x", status));
                    }
                    break;


                case SORT_EVENT_TIME:
                default:
                    status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, FIFTH_ELEMENT, atoi(argv[SEARCH_RESULT_FIELD_EVENT_START_DAY]));
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt [%u] Failed with 0x%x", atoi(argv[CDB_SR_EVENT_START_DAY]), status));
                    }

                    status = DBENGINE_API_BindInt(f_pg_search_insert_stmt, FIFTH_ELEMENT+1, atoi(argv[SEARCH_RESULT_FIELD_SORT_PARAM]));
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindInt [%u] Failed with 0x%x", atoi(argv[CDB_SR_EVENT_DURATION]), status));
                    }
                    break;

#ifdef DVB_EXTENDED_INFO_SUPPORT
                case SORT_EVENT_EXT_SYNOPSIS:
                    /* ULive02385112: Get the string length and pass it to BindText 
                       function otherwise extra NUL characters would be appended by 
                       SQLite internally which would result in GROUP BY clause 
                       not working. */
                    str_buff = (UBYTE *)argv[SEARCH_RESULT_FIELD_SORT_PARAM];
                    APIStrLen(str_buff, &length);
                    status = DBENGINE_API_BindText(f_pg_search_insert_stmt, FIFTH_ELEMENT, (char *)str_buff, length);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_BindText [%u] Failed with 0x%x", status));
                    }
                    break;
#endif /* DVB_EXTENDED_INFO_SUPPORT */
            }

            status = DBENGINE_API_Step(f_pg_search_insert_stmt);
            if (status != DBENGINE_API_STATUS_DONE)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchResultCB", "DBENGINE_API_Step [%u] Failed with 0x%x", status));
            }
        }
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_BuildCommonSearchString.
 *  Description   :
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_BuildCommonSearchString(CDB_SEARCH_PARAMS_EX *search_params,
                                                char primary_buffer[][CDB_MAX_INPUT_STRING_LENGTH],
                                                int* num_strings)
{
    /*TODO: This function can be moved to cdbcomn.c. This will be taken later on; alongwith the performance
    improvement of search result listing*/
    /*Currently only one input search string is supported. In case, we go for multiple search strings,
    need to make changes to this function*/
    char *input_str = search_params->search_criteria->input_string;
    int str_index = 0;

    if(input_str != NULL)
    {
        /* NOTE!! The maximum no. of strings allowed is CDB_MAX_SEARCH_COMMON_STRING.
        Make sure that str_index doesnot exceed CDB_MAX_SEARCH_COMMON_STRING -1*/
        switch(search_params->search_criteria->type)
        {
            case CDB_WILD_CARD:
                sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer[str_index], "%s%q%s",
                                         CDB_WILD_CARD_SEARCH_STRING_PRIMARY_PRFIX,
                                         input_str,
                                         CDB_WILD_CARD_SEARCH_STRING_PRIMARY_SUFFIX);
                str_index++;
                break;

            case CDB_WORD_MATCH:
                sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer[str_index], "%s%q%s",
                                         CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_PRFIX,
                                         input_str,
                                         CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_SUFFIX);
                str_index++;

                sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer[str_index], "%s%q%s", 
                                         CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_PRFIX,
                                         input_str,
                                         CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_SUFFIX);
                str_index++;
                break;

            case CDB_STARTS_WITH:
                sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer[str_index], "%s%q%s",
                                         CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_PRFIX,
                                         input_str,
                                         CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_SUFFIX);
                str_index++;
                break;

            default:                
                sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer[str_index], "%q", input_str);
                str_index++;
                break;
        }
    }
    *num_strings = str_index;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_BuildSearchStmt
 *  Description   : The function builds the SQLITE query string for searching the
                    database based on the provided search criteria.
 *
 *  Parameters    : search_params   search parameters provided by APP
 *  Changes       : stmt            the search statement
 *  Returns       : None
 *
 ******************************************************************************/
static void CDB_PG_BuildSearchStmt(CDB_SEARCH_PARAMS_EX *search_params, char *stmt)
{
    NDS_TIME curr_time;
    STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);
    SEARCHFIELDS search_combinations;
    int   chars_counts = 0;
    int str_index = 0;
    char primary_buffer[CDB_MAX_SEARCH_COMMON_STRING][CDB_MAX_INPUT_STRING_LENGTH];
    int num_strings = 0;
    char secondary_buffer[CDB_MAX_INPUT_STRING_LENGTH] = { 0 };
    NDS_TIME end_date_time = {0};
    char selectfields[100] = {0};
#ifdef ENABLE_UNICODE_SEARCH_SUPPORT
    char *operator = (char *)"GLOB";
#else
    char *operator = (char *)"LIKE";
#endif /* ENABLE_UNICODE_SEARCH_SUPPORT */
    SYSTEMLANG_ISO639_CODE lang_code;

    search_combinations = search_params->search_criteria->search_combo;

    /*Sort criteria requested*/
    CDB_PG_BuildSelectStatement(search_params, selectfields);

    /*Basic search criteria; either event name or event synopsis*/
    CDB_BuildCommonSearchString(search_params, primary_buffer, &num_strings);
	/*Select only the required fields*/
    chars_counts = sprintf((char *)stmt, "SELECT ROWID,e_id,e_sday,%s FROM evttbl_%d WHERE", selectfields, 0);
    stmt += chars_counts;

    /* ULive02381552 - Query to be modified to make the search proper.
     */
    if (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME)
#ifdef DVB_EXTENDED_INFO_SUPPORT
        || ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_EXT_SYNOPSIS)
#endif /* DVB_EXTENDED_INFO_SUPPORT */
        || ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS))
    {
        /* Add starting braces. */
        chars_counts = sprintf((char *)stmt, " (");
        stmt += chars_counts;
    }

    /* CQ995495 - Query to be modified to search from the evttbl_0 itself,
     *     as the extended event synopsis is added into it.*/
#ifdef DVB_EXTENDED_INFO_SUPPORT
    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_EXT_SYNOPSIS) /* incase of extended synopsis search.*/
    {
        for(str_index = 0; str_index < num_strings; str_index++)
        {
            /* incase of extended synopsis search.*/
            chars_counts = sprintf((char *)stmt, "(evttbl_%d.extended_synp %s %s) ", 0, operator, primary_buffer[str_index]);
            stmt += chars_counts;
            
            /* Append OR clause if needed between different criteria. */
            if (str_index + 1 < num_strings)
            {
                chars_counts = sprintf((char *)stmt, "OR ");
                stmt += chars_counts;
            }
        }
    }
#endif /* DVB_EXTENDED_INFO_SUPPORT */

    /* ULive00995193 - [Bharti] My Search Implementation */
    if(((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME) && ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS))
    {
        for(str_index = 0; str_index < num_strings; str_index++)
        {
            /* incase of extended synopsis search.*/
            chars_counts = sprintf((char *)stmt, "((evttbl_%d.e_name %s %s) OR (evttbl_%d.e_synp %s %s)) ", 0, operator, primary_buffer[str_index],0, operator, primary_buffer[str_index]);
            stmt += chars_counts;

            /* Append OR clause if needed between different criteria. */
            if (str_index + 1 < num_strings)
            {
                chars_counts = sprintf((char *)stmt, "OR ");
                stmt += chars_counts;
            }
        }
    }
    else
    {
        if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME)
        {
            for(str_index = 0; str_index < num_strings; str_index++)
            {
                /* incase of extended synopsis search.*/
                chars_counts = sprintf((char *)stmt, "(evttbl_%d.e_name %s %s) ", 0, operator, primary_buffer[str_index]);
                stmt += chars_counts;

                /* Append OR clause if needed between different criteria. */
                if (str_index + 1 < num_strings)
                {
                    chars_counts = sprintf((char *)stmt, "OR ");
                    stmt += chars_counts;
                }
            }
        }

        if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS)
        {
            for(str_index = 0; str_index < num_strings; str_index++)
            {
                /* incase of extended synopsis search.*/
                chars_counts = sprintf((char *)stmt, "(evttbl_%d.e_synp %s %s) ", 0, operator, primary_buffer[str_index]);
                stmt += chars_counts;

                /* Append OR clause if needed between different criteria. */
                if (str_index + 1 < num_strings)
                {
                    chars_counts = sprintf((char *)stmt, "OR ");
                    stmt += chars_counts;
                }
            }
        }
    }

    /* ULive02381552 - Query to be modified to make the search proper.
     */
    if (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME)
#ifdef DVB_EXTENDED_INFO_SUPPORT
        || ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_EXT_SYNOPSIS)
#endif /* DVB_EXTENDED_INFO_SUPPORT */
        || ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS))
    {
        /* Add ending braces. */
        chars_counts = sprintf((char *)stmt, ") ");
        stmt += chars_counts;
    }

    /*If none of basic search criteria; (either event name or event synopsis) is specified*/
    if( (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME) == 0) &&
        (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS) == 0)
#ifdef DVB_EXTENDED_INFO_SUPPORT
        && (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_EXT_SYNOPSIS) == 0) /* Enter here only if name or synopsis or extended synopsis is not set.*/
#endif
    )
    {
        /* It is assumed that event name or synopsys mask is always set. If it is not set then
        * to keep the query correct add "ename LIKE '%%'" */
        strcpy(secondary_buffer, "'%");
        strcat(secondary_buffer, "%'");
        chars_counts = sprintf((char *)stmt, "(evttbl_%d.e_name %s %s) ", 0, operator, secondary_buffer);
        stmt += chars_counts;
    }
/*CQ 1151070: [Phase 2.1] Xpush Events are getting Listed on Performing search Resulting in STB hang*/
#ifdef SERIES_LINK
    chars_counts = sprintf((char *)stmt, "AND ((evttbl_%d.e_type & %d) != %d) ", 0, PUSH_MASK, PUSH_MASK);
    stmt += chars_counts;
#endif

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_GENRE)
    {
        chars_counts = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %u) = %lu ", 0, CDB_GENRE_MASK,
                                (ULONG)(search_params->search_criteria->event_genre << CDB_GENRE_SHIFT));
        stmt += chars_counts;
    }

    if (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING_MIN) ||
        ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING_MAX) || 
        ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING))
    {
        chars_counts = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %u) %s %lu ", 0, CDB_RATING_MASK,  GET_OPERATOR(search_combinations),
        (ULONG)(search_params->search_criteria->event_rating << CDB_RATING_SHIFT));
        stmt += chars_counts;
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_CONTENT)
    {
        chars_counts = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %u) = %lu ", 0, CDB_CONTENT_MASK,
        (ULONG)(search_params->search_criteria->event_content << CDB_CONTENT_SHIFT));
        stmt += chars_counts;
    }

    if((ULONG)search_combinations & (ULONG)CDB_SF_EVENTS_AT_DATE)
    {
        if (OK == GetUtcNdsCurrentTime(&curr_time))
        {
            /* This query is to search the events within a day 
            For My search CR - writing this query to limit the events from 12 midnight to next 12 midnight
            Suppose If user wants to search for events that are starting today,
            EPG will be giving the proper UTC time that are equivalant to local india time (12 midnight) from which 
            we have to search from that start day & time we will search for next 24 hrs 
            For Example - To search for TODAY's event - Assume today's mjd is 55680
            EPG has to fill the search_params->event_time.mjd as 55679 and 
            search_params->event_time.mutc as 66600 (equivalant to 12 midnight (IST) */

            end_date_time.mjd = (search_params->event_time.mjd + 1);
            end_date_time.mutc = search_params->event_time.mutc;

            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_BuildSearchStmt", 
                "START day : 0x%x time : 0x%x END day : 0x%x time : 0x%x",
                search_params->event_time.mjd,search_params->event_time.mutc,
                end_date_time.mjd, end_date_time.mutc));	

            /* If we are searching for events that are starting within today,
            we have to limit the query to search events that are greater than curren time 
            otherwise we will end up in shoing the expired events */
            if(curr_time.mjd == end_date_time.mjd)
            {
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_BuildSearchStmt", " TODAY"));

                chars_counts = sprintf((char *)stmt, "AND ((((evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration>=%lu) OR (evttbl_%d.e_sday=%d AND ((evttbl_%d.ROWID & %u) < (evttbl_%d.e_duration))))) OR ((evttbl_%d.e_sday=%d AND ((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration<%lu)) AND (evttbl_%d.e_sday=%d AND ((evttbl_%d.ROWID & %u) > (evttbl_%d.e_duration))))) AND ((evttbl_%d.e_sday<=%d) AND ((evttbl_%d.ROWID & %u)>=%lu)))) ",
                    0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK,0 , search_params->event_time.mutc, 
                    0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK,0 ,
                    0, end_date_time.mjd, 0, CDB_PG_TIME_MASK, 0, end_date_time.mutc,
                    0, end_date_time.mjd, 0,CDB_PG_TIME_MASK, 0,
                    0, curr_time.mjd, 0, CDB_PG_TIME_MASK, curr_time.mutc);
            }
            else
            {
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_BuildSearchStmt", " NOT TODAY"));

                chars_counts = sprintf((char *)stmt, "AND ((evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration>=%lu) OR (evttbl_%d.e_sday=%d AND ((evttbl_%d.ROWID & %u) < (evttbl_%d.e_duration))))) OR ((evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration<%lu) AND (evttbl_%d.e_sday=%d AND ((evttbl_%d.ROWID & %u) > (evttbl_%d.e_duration))))))) ", 
                0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK,0, search_params->event_time.mutc,
                0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK ,0, 
                0, end_date_time.mjd, 0, CDB_PG_TIME_MASK, 0,end_date_time.mutc,
                0, end_date_time.mjd, 0, CDB_PG_TIME_MASK ,0);

            }

            stmt += chars_counts;
        }
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENTS_AT_TIME)
    {
        if (OK == GetUtcNdsCurrentTime(&curr_time))
        {
            if (search_params->event_time.mjd == curr_time.mjd)
            {
                chars_counts = sprintf((char *)stmt, "AND evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration)<=%lu) AND ((evttbl_%d.ROWID & %u)>%lu) AND ((evttbl_%d.ROWID & %u)>=%lu) ",
                                        0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK, 0, search_params->event_time.mutc,
                                        0, CDB_PG_TIME_MASK,
                                        search_params->event_time.mutc, 0, CDB_PG_TIME_MASK, curr_time.mutc);
                stmt += chars_counts;
            }
            else
            {
                chars_counts = sprintf((char *)stmt, "AND evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)-evttbl_%d.e_duration)<=%lu) AND ((evttbl_%d.ROWID & %u)>%lu) ",
                                        0, search_params->event_time.mjd, 0, CDB_PG_TIME_MASK, 0,
                                        search_params->event_time.mutc, 0, CDB_PG_TIME_MASK, search_params->event_time.mutc);
                stmt += chars_counts;
            }
        }
    }
    /* fetch event should be greater than or equal to current time */
    else if ((OK == GetUtcNdsCurrentTime(&curr_time)) && (((ULONG)search_combinations & (ULONG)CDB_SF_EVENTS_AT_DATE) == 0))
    {
        chars_counts = sprintf((char *)stmt, "AND (evttbl_%d.e_sday>%d OR ((evttbl_%d.ROWID & %u)>%lu)) ", 0, curr_time.mjd, 0, CDB_PG_TIME_MASK, curr_time.mutc);
        stmt += chars_counts;

        /* consider given time also */
        if (search_params->start_time_of_search)
        {
            /* TODO: Future use - consider ANSI Time conversion to UTC Time */
        }
        if (search_params->end_time_of_search)
        {
            /* TODO: Future use - consider ANSI Time conversion to UTC Time */
        }
    }

    if (search_params->group_duplicates == TRUE)
    {
        /* Add the GROUP BY clause also. */
        chars_counts += sprintf((char *)stmt, " GROUP BY e_name");
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetSortField
 *  Description   : The function builds the SQLITE query string for searching the
                    database based on the provided search criteria.
 *
 *  Parameters    : search_params   search parameters provided by APP
 *  Changes       : stmt            the search statement
 *  Returns       : None
 *
 ******************************************************************************/
static void CDB_PG_GetSortField(CDB_SEARCH_PARAMS_EX *search_params, char* sort_field, USHORT* num_of_sort_fields)
{
    switch(search_params->search_criteria->sort_field)
    {
        case SORT_EVENT_NAME:
            strcpy(sort_field, "e_name");
            *num_of_sort_fields = 1;
            break;

        case SORT_EVENT_GENRE:
        case SORT_EVENT_CONTENT:
        case SORT_EVENT_RATING:
            strcpy(sort_field, "e_gcre");
            *num_of_sort_fields = 1;
            break;

        case SORT_EVENT_SYNOPSIS:
            strcpy(sort_field, "e_synp");
            *num_of_sort_fields = 1;
            break;

#ifdef DVB_EXTENDED_INFO_SUPPORT
        case SORT_EVENT_EXT_SYNOPSIS:
            strcpy(sort_field, "extended_synp");
            *num_of_sort_fields = 1;
            break;
#endif /* DVB_EXTENDED_INFO_SUPPORT */

        case SORT_EVENT_TIME:
        default:
            strcpy(sort_field, "e_sday, e_duration");
            *num_of_sort_fields = 2;
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_BuildSelectStatement
 *  Description   : The function provides the query string for the requested sort criteria.
 *
 *  Parameters    : search_params   search parameters provided by APP
 *                : sort_field output string
 *  Returns       : None
 *
 ******************************************************************************/
static void CDB_PG_BuildSelectStatement(CDB_SEARCH_PARAMS_EX *search_params, char* sort_field)
{
    switch(search_params->search_criteria->sort_field)
    {
        case SORT_EVENT_NAME:
            strcpy(sort_field, "e_name");
            break;

        case SORT_EVENT_GENRE:
        case SORT_EVENT_CONTENT:
        case SORT_EVENT_RATING:
            strcpy(sort_field, "e_gcre");
            break;

        case SORT_EVENT_SYNOPSIS:
            strcpy(sort_field, "e_synp");
            break;

#ifdef DVB_EXTENDED_INFO_SUPPORT
        case SORT_EVENT_EXT_SYNOPSIS:
            strcpy(sort_field, "extended_synp");
            break;
#endif /* DVB_EXTENDED_INFO_SUPPORT */

        case SORT_EVENT_TIME:
        default:
            /* Start day has been added in the query statement directly */
            strcpy(sort_field, "e_duration");
            break;
    }
}

#ifdef ENABLE_UNICODE_SEARCH_SUPPORT
ULONG CDB_PG_GetByteLen(UBYTE* char_ptr, ULONG maxlength) 
{
    ULONG byte_len = 0;

    while(maxlength > byte_len)
    {
        if(*char_ptr == '\0') { /*hit NULL character*/
            break; /* <EOS>*/
        }
        else { /*not NULL; continue*/
            char_ptr++; 
            byte_len++;
        }
    }

    return byte_len; 
}

STATUS CDB_PG_CreateSystemString(const UBYTE *encodedString,
                                              SYSTEMSTRING_Encoding encoding,
                                              SYSTEMLANG_ISO639 language,
                                              SYSTEMSTRING_Handle *pString,
                                              ULONG maxlen)
{
    SYSTEM_STATUS sys_stat = SYSTEMSTRING_STATUS_OK;
    ULONG  byteLength = 0;

    if(NULL == encodedString)
    {
        pString = NULL;
    }
    else
    {
        byteLength = CDB_PG_GetByteLen((UBYTE*)encodedString, maxlen);
       
        sys_stat = SYSTEMSTRING_CreateLong(encodedString,
                                   (uint16_t)byteLength,
                                   (SYSTEMSTRING_Encoding) encoding,
                                   (SYSTEMLANG_ISO639) language,
                                   XTRUE,
                                   pString);
    }

    return ((sys_stat == SYSTEMSTRING_STATUS_OK) ? OK : ERROR);
}

STATUS CDB_PG_ConvertStringEncoding(UBYTE *tempStr,
                                                 SYSTEMSTRING_Encoding  out_encod,
                                                 ULONG u32MaxLen,
                                                 UBYTE **outStr) 
{
    SYSTEM_STATUS           sys_stat = SYSTEMSTRING_STATUS_OK;
    STATUS                  status = OK;
    ULONG                   fetch_length = 0;
    ULONG                   u32Length = 0;
    SYSTEMLANG_ISO639*      sys_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
    SYSTEMSTRING_Encoding    sys_encod =  SYSTEMSTRING_ENCODING_UTF8;
    SYSTEMSTRING_Handle      sysstr = SYSTEMSTRING_NULL_HANDLE; 

    status = CDB_PG_CreateSystemString(
                        tempStr, sys_encod,*sys_lang, &sysstr,u32MaxLen);
    if (status == OK)
    {
        sys_stat = SYSTEMSTRING_GetByteLength(sysstr, out_encod, &u32Length);

        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ConvertStringEncoding", 
                "u32Length : 0x%x",u32Length));

        if ((0 != u32Length) && (SYSTEMSTRING_STATUS_OK == sys_stat))
        {
            *outStr = (UBYTE*) PseudoMalloc(u32Length + 1);
            if (NULL != *outStr)
            {
                sys_stat = SYSTEMSTRING_GetBytes(sysstr, out_encod, 
                            u32Length, &fetch_length, *outStr);
                if ((0 != fetch_length) && (SYSTEMSTRING_STATUS_OK == sys_stat))
                {
                    *(*outStr + fetch_length) = '\0';
                    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ConvertStringEncoding",
                        "Converted string(Length = %lu) retrieved buffer is %s",fetch_length, *outStr));
                }
                else
                {
                    PseudoFree(*outStr);
                    *outStr = NULL;
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ConvertStringEncoding",
                        "SYSTEMSTRING_GetBytes Failed: status: %X", sys_stat));
                }
            }
            else
            {
                 /* Memory allocation failed. Report Error. */
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ConvertStringEncoding", "PseudoMalloc Failed for size %u", u32Length + 1));
                 status  = (STATUS)E_CDB_NO_MEMORY;
            }
        }
    }

    if(SYSTEMSTRING_NULL_HANDLE != sysstr)
    {
        SYSTEMSTRING_Destroy(sysstr);
    }
    return ((sys_stat == SYSTEMSTRING_STATUS_OK) ? OK : ERROR);
}

#endif /* #ifdef ENABLE_UNICODE_SEARCH_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : CDB_PG_SearchEvents
 *  Description   : To start the search of events from the program grid schema
 *
 *  Parameters    : param           search parameters
 *                  query_buffer    buffer to generate the sql query based on search params
 *                  rowid_list      buffer to store the search result
 *                  num_row_ids     maximum number of search result
 *  Changes       : num_row_ids     the number of search results found
                    rowid_list      buffer with search results
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_SearchEvents(CDB_SEARCH_PARAMS_EX* param, void* result_buf, USHORT* num_row_ids)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  day_index = 0;
    USHORT  query_len = 0;
    char query_buffer[1024] = {0};
#ifdef ENABLE_UNICODE_SEARCH_SUPPORT	
    char *input_string_cpy = NULL;
    char *dvb_search_string = NULL;
    SYSTEMLANG_ISO639_CODE lang_code;
#endif /* ENABLE_UNICODE_SEARCH_SUPPORT */	
    USHORT num_of_serv;
    CDB_PG_VALID_ROWID_PAYLOAD valid_rowid_list;
    CDB_PG_SELECT_ROWID_PAYLOAD    final_result;

    /*TODO: stack consumption to be reduced; THis could be done by capturing storage bits for services in a bit rather than
    in a UBYTE; This will be taken later on; alongwith the performance improvement of search result listing*/
    final_result.row_id_list = (CDB_SEARCH_RESULT_BUFFER*)result_buf;
    final_result.num_row_ids = 0;

    valid_rowid_list.num_of_results = 0;

#ifdef ENABLE_UNICODE_SEARCH_SUPPORT
    /* As of now Hebrew search handled, for other langaunge string encoding should be called 
     * with corresponding encoding */
    if (SYSTEMLANG_STATUS_OK == SYSTEMLANG_GetIso639Code(param->lang_handle, &lang_code))
    {
        if (0 == strncmp(HEBREW_LANG, lang_code.code, SYSTEMLANG_BYTES_IN_ISO639_CODE))
        {
             if (OK == CDB_PG_ConvertStringEncoding(param->search_criteria->input_string,
                                                 SYSTEMSTRING_ENCODING_ISO_8859_8,
                                                 63,
                                                 &dvb_search_string))
            {
                /* take backup of original input_string address */
                input_string_cpy = param->search_criteria->input_string;
                param->search_criteria->input_string = dvb_search_string;
            }
        }
    }
#endif /* ENABLE_UNICODE_SEARCH_SUPPORT */
    
    /*Sort criteria requested*/
    CDB_PG_GetSortField(param, valid_rowid_list.sortfield, &valid_rowid_list.num_of_sort_fields);

    valid_rowid_list.sort_field = param->search_criteria->sort_field;

    CDB_PG_BuildSearchStmt(param, query_buffer);
    query_len = strlen(query_buffer);

    /* Add the limit clause also. */
    query_len += sprintf((char *)(query_buffer + query_len), " LIMIT %d", *num_row_ids);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchEvents", "Search query :[%s] query_len : %ld", query_buffer,query_len));
    CDB_Lock();

    /*Query CDB controller of the current storage bits used by services*/
    CDB_CCI_GetStorageBit(valid_rowid_list.storage_bits, &num_of_serv);

    for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
    {
        query_len = (USHORT)strlen(query_buffer);
        sprintf( query_buffer + query_len, ";");

        /*Need to pass on the info to callback to maintain the DB index if search result is found*/
        valid_rowid_list.db_indx = day_index;

        /* start quering all  the database files */
        status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_buffer, CDB_PG_SearchResultCB, (void*)&valid_rowid_list, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchEvents", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }

        /*Terminate query if sufficient results available*/
        if(valid_rowid_list.num_of_results >= *num_row_ids)
        {
            break;
        }
    }

    /*If some search results were found; Sort them*/
    if(valid_rowid_list.num_of_results > 0)
    {
        final_result.num_row_ids = *num_row_ids;
        CDB_PG_SortSearchResults(param, &final_result);
    }

    CDB_Unlock();

    *num_row_ids = final_result.num_row_ids;

#ifdef ENABLE_UNICODE_SEARCH_SUPPORT
    if (NULL != dvb_search_string)
    {
        PseudoFree(dvb_search_string);
        dvb_search_string = NULL;
        /* This pointer is freed by caller*/
        param->search_criteria->input_string = input_string_cpy;
    }
#endif

    return (STATUS)OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_CancelSearch
 *  Description   : to cancel the current search request.
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_CancelSearch(void)
{
    char query_string[CDB_QUERY_MAX_LENGTH];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    CDB_Lock();

    /*Delete all existing search results*/
    sprintf((char *)query_string, SEARCH_RESULTS_STMTS[ES_DELETE_FROM_TABLE]);
    status = DBENGINE_API_Exec(f_cdb_pg_search_handle, query_string, NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CancelSearch", "DBENGINE_API_Exec for deleting all search results Failed with 0x%x", status));
    }

    status  = DBENGINE_API_Finalize(f_pg_search_insert_stmt);
    f_pg_search_insert_stmt = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CancelSearch", "DBENGINE_API_Finalize searcvh stmt Failed with 0x%x", status));
    }

    CDB_Unlock();
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_InitSearchResultBuffer
 *  Description   : to cancel the current search request.
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_InitSearchResultBuffer(USHORT max_search_results, void** res_buf)
{
     STATUS status = OK;

     /* Allocate memory to store Row IDs of search result */
     *res_buf    = (CDB_SEARCH_RESULT_BUFFER*)PseudoMalloc(max_search_results * sizeof (CDB_SEARCH_RESULT_BUFFER));

     if ((max_search_results > 0) && (*res_buf == NULL))
     {
         /* Memory allocation failed. Report Error. */
         CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_InitSearchResultBuffer", "PseudoMalloc Failed for size %u", max_search_results*sizeof (CDB_SEARCH_RESULT_BUFFER)));
         status  = (STATUS)E_CDB_NO_MEMORY;
     }
     return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_FreeSearchResultBuffer
 *  Description   : to cancel the current search request.
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_FreeSearchResultBuffer(void** res_buf)
{
    /* NULL pointer check to be performed at the caller side */
    PseudoFree((CDB_SEARCH_RESULT_BUFFER*)*res_buf);
    *res_buf = NULL;
}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_PrepareTableStmts
 *    Description   : prepares all the required query statements in advance
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_PrepareTableStmts(USHORT day_index, USHORT tbl_indx)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char    query_string[CDB_QUERY_MAX_LENGTH];
    USHORT  col_indx  = 0;
    int chars_written = 0;

    /* NOTE! No Lock, Unlock should be put here */
    if(f_cdb_tables[tbl_indx].table_stmts[ES_INSERT_INTO_TABLE] != NULL)
    {
        /* prepare the INSERT statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_INSERT_INTO_TABLE]);
        chars_written += sprintf((char *)query_string + chars_written, " VALUES(");

        for(col_indx = 0; col_indx < f_cdb_tables[tbl_indx].num_of_cols; col_indx++)
        {
            chars_written += sprintf((char *)query_string + chars_written, ":%c,", 'A'+col_indx);
        }
        chars_written += sprintf((char *)query_string + chars_written -1, ");");
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_insert_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare [day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    if(f_cdb_tables[tbl_indx].table_stmts[ES_DELETE_FROM_TABLE] != NULL)
    {
        /* prepare the General DELETE statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_DELETE_FROM_TABLE],
                                        CDB_PG_STORAGE_BIT_MASK, CDB_PG_DAY_OFFSET_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_delete_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
           CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare Delete 03 events[day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    if(f_cdb_tables[tbl_indx].table_stmts[ES_DELETE_ALL_FROM_TABLE] != NULL)
    {
        /* prepare the DELETE STCO events statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_DELETE_ALL_FROM_TABLE],
                                        CDB_PG_DAYOFFSET_STOREBIT_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_delete_stcrossover_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
           CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare Delete 47 events[day:%u][tbl:%u]Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    if(f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_FROM_TIME] != NULL)
    {
        /* Prepare select from time statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_FROM_TIME],
                                            CDB_PG_DAYOFFSET_STOREBIT_MASK, CDB_PG_STORAGE_BIT_MASK, CDB_PG_DAY_OFFSET_MASK,
                                            CDB_PG_TIME_MASK,
                                            CDB_PG_TIME_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_select_from_date_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare Select from time[%s] [day:%u][tbl:%u] Failed with 0x%x",
                    query_string, day_index, tbl_indx, status));
        }

    }

    if(f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_EVENT_ID_STMT] != NULL)
    {
        /* Prepare select eventID statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_EVENT_ID_STMT],
                                            CDB_PG_DAYOFFSET_STOREBIT_MASK, CDB_PG_STORAGE_BIT_MASK, CDB_PG_DAY_OFFSET_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_select_event_id_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare [day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }
    #ifdef ENHANCED_DB_CRID_SEARCH
    if(f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_CRID_ID_STMT] != NULL)
    {
        /* Prepare select crid_id statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_CRID_ID_STMT]);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_search_series_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare [day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }
    #ifdef XPUSH_USED
    if(f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_PUSH_EVE_STMT] != NULL)
    {
        /* Prepare select push search statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_tables[tbl_indx].table_stmts[ES_SELECT_PUSH_EVE_STMT]);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_search_push_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareTableStmts", "DBENGINE_API_Prepare [day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }
    #endif /* END XPUSH_USED*/
    #endif
    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_DeleteFile
 *    Description   : Deletes the input file
 *
 *    Parameters    : db_file_name - Input file name which is to be deleted.
 *    Changes       : none
 *    Returns       : void
 *
 ******************************************************************************/
static void CDB_PG_DeleteFile(char *db_file_name)
{
#ifndef CDB_ENABLE_TMPFS
    BFS_API_Delete(db_file_name);
#else
    remove(db_file_name);
#endif /* CDB_ENABLE_TMPFS */

}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_RenameFile
 *    Description   : Rename the input file
 *
 *    Parameters    : old_file_name - Old file name.
 *                    new_file_name - New File name.
 *    Changes       : none
 *    Returns       : void
 *
 ******************************************************************************/
static void CDB_PG_RenameFile(char *old_file_name, char *new_file_name)
{
#ifndef CDB_ENABLE_TMPFS
    BFS_API_Rename(old_file_name, new_file_name);
#else
    rename(old_file_name, new_file_name);
#endif /* CDB_ENABLE_TMPFS */
}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_CloseSearchDb
 *    Description   : prepares all the required query statements in advance
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_CloseSearchDb(BOOLEAN del_flag)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /* Finalize all prepared statements */
    status  = DBENGINE_API_Finalize(f_pg_search_insert_stmt);
    f_pg_search_insert_stmt = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CloseSearchDb", "DBENGINE_API_Finalize searcvh stmt Failed with 0x%x", status));
    }

    /* Now cloase the search databse */
    status  = DBENGINE_API_Close(f_cdb_pg_search_handle);
    f_cdb_pg_search_handle  = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CloseSearchDb", "DBENGINE_API_Close Failed with 0x%x", status));
    }

    if(del_flag == TRUE)
    {
        sprintf (db_file_name, "%s%s", CDB_DB_FILE_SYSTEM_PATH, SEARCH_DATABASE);
        CDB_PG_DeleteFile(db_file_name);
    }
}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_CreateSearchDatabase
 *    Description   : prepares all the required query statements in advance
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_CreateSearchDatabase(BOOLEAN create_flag)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[GRID_TABLE_QUERY_SIZE];
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /* Prepare the database file name */
    sprintf (db_file_name, "%s%s%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, SEARCH_DATABASE);

    /* Open the daywise database */
    status = DBENGINE_API_Open(db_file_name, (DBENGINE_API_DbContext **)&f_cdb_pg_search_handle);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CreateSearchDatabase", "DBENGINE_API_Open Search database Failed with 0x%x", status));
    }

    status = DBENGINE_API_Exec(f_cdb_pg_search_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CreateSearchDatabase", "jorunal off Failed with 0x%x", status));
    }

    status = DBENGINE_API_Exec(f_cdb_pg_search_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CreateSearchDatabase", "cache size Failed with 0x%x", status));
    }
    
    if(create_flag == TRUE)
    {
        sprintf(query_string, SEARCH_RESULTS_STMTS[ES_CREATE_TABLE]);
        status = DBENGINE_API_Exec(f_cdb_pg_search_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CreateSearchDatabase", "create table  Failed with 0x%x", status));
        }
    }
}

#ifdef ENABLE_MEM_STATS
void Mem_Stats_CDB_SQLite(void)
{
    USHORT db_index = 0;
    int pCur = 0;
    int pHiwtr = 0;
    int opcode = SQLITE_DBSTATUS_CACHE_USED;
    int opcode_status = SQLITE_STATUS_MEMORY_USED;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    
    for (db_index = 0; (db_index < f_cdb_pg_config.days_of_ei_to_store); ++db_index)
    {
        if (NULL != f_cdb_pg_handle[db_index])
        {
            sprintf (db_file_name, "%s%s%s_%d.%s", 
                CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, db_index, CDB_FILE_NAME_EXTN);
            sqlite3_db_status(f_cdb_pg_handle[db_index], opcode, &pCur, &pHiwtr, false);
            printf("DBSTATUS_CACHE_USED - sqlite3_db_status() for CDB - %s pCur: [%d]\n", db_file_name, pCur);
            pCur = 0;
        }
    }
}
#endif /* ENABLE_MEM_STATS */

/*******************************************************************************
 *
 *  Function Name : CDB_PG_OpenDB
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDB_PG_OpenDB(BOOLEAN create_flag, USHORT start_db_index, USHORT end_db_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[GRID_TABLE_QUERY_SIZE];
    USHORT  db_index = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/
    for (db_index = start_db_index; (db_index < end_db_index) && (db_index < f_cdb_pg_config.days_of_ei_to_store); ++db_index)
    {
        /* Prepare the database file name */
        sprintf (db_file_name, "%s%s%s_%d.%s", 
            CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, db_index, CDB_FILE_NAME_EXTN);

        /* Open the daywise database */
        status = DBENGINE_API_Open(db_file_name, (DBENGINE_API_DbContext **)&f_cdb_pg_handle[db_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_OpenDB", "DBENGINE_API_Open [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_OpenDB", "jorunal off [%u] Failed with 0x%x", db_index, status));
        }

#ifdef CDB_ENABLE_TMPFS_MOUNT		
        status = CDB_PG_SetTransactionProperties(f_cdb_pg_handle[db_index]);
        if (DBENGINE_API_STATUS_OK != status)
        { 
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_OpenDB", "CDB_PG_SetTransactionProperties [%u] Failed with 0x%x",db_index, status));
        }
#else
        status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], "PRAGMA cache_size=-1;", NULL, NULL, NULL);
		if (DBENGINE_API_STATUS_OK != status)
		{
		    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_OpenDB", "cache size [%u] Failed with 0x%x", db_index, status));
		}
#endif

        if (create_flag == TRUE)
        {
            /* Always Create all tables */
            for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
            {
                sprintf(query_string, f_cdb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

                status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], query_string, NULL,NULL,NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_OpenDB", "create table [%u][%u] Failed with 0x%x", db_index, tbl_indx, status));
                }
            }
        }
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_FinalizeTableStmts
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static void CDB_PG_FinalizeTableStmts(USHORT db_index, USHORT tbl_indx)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/
    status  = DBENGINE_API_Finalize(f_pg_insert_stmt[db_index][tbl_indx]);
    f_pg_insert_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
    status  = DBENGINE_API_Finalize(f_pg_delete_stmt[db_index][tbl_indx]);
    f_pg_delete_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }

    status  = DBENGINE_API_Finalize(f_pg_delete_stcrossover_stmt[db_index][tbl_indx]);
    f_pg_delete_stcrossover_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }

    status  = DBENGINE_API_Finalize(f_pg_select_from_date_stmt[db_index][tbl_indx]);
    f_pg_select_from_date_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }

    status  = DBENGINE_API_Finalize(f_pg_select_event_id_stmt[db_index][tbl_indx]);
    f_pg_select_event_id_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
#ifdef ENHANCED_DB_CRID_SEARCH
    status  = DBENGINE_API_Finalize(f_pg_search_series_stmt[db_index][tbl_indx]);
    f_pg_search_series_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
#ifdef XPUSH_USED
    status  = DBENGINE_API_Finalize(f_pg_search_push_stmt[db_index][tbl_indx]);
    f_pg_search_push_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
#endif /* END XPUSH_USED*/
#endif

}

/*******************************************************************************
 *  Function Name : CDB_PG_CloseDb
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_PG_CloseDb(BOOLEAN del_flag, USHORT start_db_index, USHORT end_db_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT db_index = 0;
    USHORT tbl_indx = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/
#ifdef CDB_ENABLE_TMPFS_MOUNT
    if((g_cdb_eit_info.max_cache_events_to_commit != CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT) && (f_cdb_uncommitted_events_count > 0))
    {
        CDB_PG_Commit_Transaction();
        f_cdb_uncommitted_events_count=0;
    }
#endif
    for (db_index = start_db_index; (db_index < end_db_index) && (db_index < f_cdb_pg_config.days_of_ei_to_store); ++db_index)
    {
        for(tbl_indx = 0; tbl_indx < (USHORT)f_num_of_tables[db_index]; tbl_indx++)
        {
            CDB_PG_FinalizeTableStmts(db_index, tbl_indx);
        }

        /* After finalizing all prepared statements for this database, close the databvase */
        status  = DBENGINE_API_Close(f_cdb_pg_handle[db_index]);
        f_cdb_pg_handle[db_index]  = NULL;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CloseDb", "DBENGINE_API_Close [%u] Failed with 0x%x", db_index, status));
        }

        if(del_flag == TRUE)
        {
            sprintf ((char*)db_file_name, "%s%s_%d.%s", 
                CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, db_index, CDB_FILE_NAME_EXTN);
            CDB_PG_DeleteFile(db_file_name);
        }

    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetDBSize
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_PG_GetDBSize(USHORT db_no, unsigned int *db_size)
{
    STATUS status = OK;
#ifndef CDB_ENABLE_TMPFS
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, db_no, CDB_FILE_NAME_EXTN);
    BFS_API_GetFileSize(db_file_name, db_size);
#else
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    struct stat buf = {0,};

    /* Prepare the database file name */
    sprintf (db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, db_no, CDB_FILE_NAME_EXTN);
    if(OK == stat(db_file_name, &buf))
    {
        *db_size = buf.st_size;
    }
    else
    {
        *db_size = 0;
        status = NOT_OK;
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetDBSize", "stat failed for %s", db_file_name));
    }
        
#endif /* CDB_ENABLE_TMPFS */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_StoreEvent
 *  Description   : To store the event into program grid db on the given day
 *
 *  Parameters    : event_day       day the event belongs to
 *                  data            event data to store
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_StoreEvent(USHORT subtable_start_date, UBYTE storage_bit,
                                                                UBYTE event_day, CDB_EVENT_TABLE_DATA *data)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    ULONG   end_time;
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    int64_t     btree_key = 0;
#else
    int     btree_key = 0;
#endif
    UBYTE   element_no;
    USHORT  db_index;
    USHORT db_id = 0;
    USHORT  syn_len = 0;
    USHORT  ev_namelen = 0;
    UBYTE   *synopsis;
    UBYTE   *ename;
    UBYTE   reduced_synop[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    UBYTE   reduced_ename[32];

    db_index = CDB_PG_GetDBDay(event_day, subtable_start_date, data, &db_id);

    if ((data->start_time + data->duration) > END_OF_DAY)
    {
        end_time    = (data->start_time + data->duration) % END_OF_DAY;
    }
    else
    {
        end_time    = data->start_time + data->duration;
    }
#ifdef CDB_ENABLE_TMPFS_MOUNT

    /* Commit cached events. Done as a part of performance improvement*/
     if(g_cdb_eit_info.max_cache_events_to_commit != CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT)
     {
        CDB_Lock();
        if (f_cdb_uncommitted_events_count >= g_cdb_eit_info.max_cache_events_to_commit)
        {
	        CDB_PG_Commit_Transaction();
		    f_cdb_uncommitted_events_count=0;
        }
	    if(f_cdb_uncommitted_events_count == 0)
        {
            CDB_PG_Begin_Transaction();
        }
        f_cdb_uncommitted_events_count++;
		
        CDB_Unlock();
     }

#endif

    CDB_PG_GenerateRowId(storage_bit,
                        data->service_ref_index,
                        end_time,
                        (USHORT)db_id,
                        &btree_key);

    /* chop out the bytes if unicode, so that we can reframe */
    ename = (UBYTE*)(data->event_name);
    ev_namelen = data->event_name_length;

    /* CQ 681237 */
    ename = DVBStringCompress((UBYTE*)data->event_name, reduced_ename , &ev_namelen);

    /* chop out the bytes if unicode, so that we can reframe */
    synopsis = (UBYTE*)(data->synopsis);
    syn_len = data->event_synopsis_length;

    /* CQ 681237 */
    synopsis = DVBStringCompress((UBYTE*)data->synopsis, reduced_synop, &syn_len);

    CDB_Lock();

    if (f_pg_insert_stmt[db_index][TABLE1] != NULL)
    {
        status = DBENGINE_API_Reset(f_pg_insert_stmt[db_index][TABLE1]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", db_index, status));
        }

        /* table fields starts from value 1 */
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
        status = DBENGINE_API_BindInt64(f_pg_insert_stmt[db_index][TABLE1], FIRST_ELEMENT, btree_key);
#else
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FIRST_ELEMENT, (int)btree_key);
#endif
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], SECOND_ELEMENT, (int)data->event_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1],THIRD_ELEMENT, (char *)ename, ev_namelen);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FOURTH_ELEMENT, (int)data->event_gcre);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        /*NOTE! Start date of event is in ULONG in the table data structure but while storing it converting to int*/
        /*Even on the retrieval of any event info, start_day is considered as USHORT*/
        /*So the actual type of start_day supported is USHORT*/
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FIFTH_ELEMENT, (int)data->start_day);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], SIXTH_ELEMENT, (int)data->duration);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], SEVENTH_ELEMENT, (char *)synopsis, syn_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", event_day, status));
        }

        /*element_no should be equal to the last element in the query values binded plus one*/
        element_no  = SEVENTH_ELEMENT + 1;

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
        /* CQ995495: Insert the extended synopsis into the first table, evttbl_0. */
        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)data->extended_synp, data->extended_info_length);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#endif

#ifdef OPPV_IDENTIFIER

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->content_type);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)(data->oppv_content_identifier), 5);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#endif  /* OPPV_IDENTIFIER */

#ifdef SERIES_LINK
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->event_type);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)(data->event_typedata), data->typedata_length);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#ifdef ENHANCED_DB_CRID_SEARCH
        CDB_PG_StoreEnhancedCridData(data,&element_no,db_index);
#endif /*ENHANCED_DB_CRID_SEARCH */
#endif /* SERIES_LINK */

        status = DBENGINE_API_Step(f_pg_insert_stmt[db_index][TABLE1]);
        if (status != DBENGINE_API_STATUS_DONE)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Step [%u][%u] Failed with 0x%x", db_index, TABLE1, status));
        }

        status = DBENGINE_API_Reset(f_pg_insert_stmt[db_index][TABLE1]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", db_index, status));
        }

    }

    CDB_Unlock();

    return OK;
}

#ifdef ENHANCED_DB_CRID_SEARCH

/*******************************************************************************
 *
 *  Function Name : CDB_PG_StoreEnhancedCridData
 *  Description   : To store the event SERIES Id, SERIES EXP, UPID ID , UPID EXP into program grid db on the given day
 *
 *  Parameters    : event_day       day the event belongs to
 *                  data            event data to store
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void CDB_PG_StoreEnhancedCridData(CDB_EVENT_TABLE_DATA *data,UBYTE *element_no,USHORT db_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    BOOLEAN extended_data_found = FALSE;
    UBYTE   *temp_buffer;
    USHORT   bytes_processed;
    UBYTE    content_tag;
    ULONG ucrid_id;
    USHORT ucrid_exp;
    USHORT crid_id;
    USHORT crid_exp;

       if((data->event_typedata != NULL)&&((data->typedata_length)>1))
       {
          temp_buffer = (UBYTE *)(data->event_typedata);
          bytes_processed = 0;
          content_tag = temp_buffer[0];
          bytes_processed += 1;
         if ((content_tag & SERIES_MASK)||(content_tag & PUSH_MASK))
            {
               extended_data_found = TRUE;
            }
       }
      if(extended_data_found == TRUE)
       {
            if (content_tag & UPID_MASK)
            {
                ucrid_id = CDB_UBYTES_TO_ULONG(temp_buffer[bytes_processed + 2], temp_buffer[bytes_processed + 3],
                temp_buffer[bytes_processed + 4], temp_buffer[bytes_processed + 5]);
                status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], *element_no, ucrid_id);
                ++(*element_no);
                if (DBENGINE_API_STATUS_OK != status)
                {
                  CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
                }
                ucrid_exp = CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed], temp_buffer[bytes_processed + 1]);
                status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], *element_no, ucrid_exp);
                ++(*element_no);
                if (DBENGINE_API_STATUS_OK != status)
                {
                  CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
                }
                bytes_processed += BYTES_UPID_DATA;
            }else
            {
               status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
               
               status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
           }
           if(content_tag & SERIES_MASK)
           {
               crid_id =  CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed + 2], temp_buffer[bytes_processed + 3]);
               status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], *element_no, crid_id);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
               crid_exp =  CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed], temp_buffer[bytes_processed + 1]);
               status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], *element_no, crid_exp);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
               bytes_processed += BYTES_SERIES_DATA;
           }else
            {
               status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
               
               status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
               ++(*element_no);
               if (DBENGINE_API_STATUS_OK != status)
               {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
               }
           }
        }/*end if(extended_data_found == TRUE)*/
        else
        {
           status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
            ++(*element_no);
            if (DBENGINE_API_STATUS_OK != status)
            {
              CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
            }
            status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
            ++(*element_no);
            if (DBENGINE_API_STATUS_OK != status)
            {
              CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
            }
            status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
            ++(*element_no);
            if (DBENGINE_API_STATUS_OK != status)
            {
              CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
            }
            status = DBENGINE_API_BindNull(f_pg_insert_stmt[db_index][TABLE1], *element_no);
            ++(*element_no);
       }
}
#endif


/*******************************************************************************
 *
 *  Function Name : CDB_PG_DeleteData
 *  Description   : Remove the service from table, Discard is common for all schema's.
 *                  In future if schema changes, corresponding functions has to be written
 *  Parameters    : serv_index          Index of the serv ref internal to CDB.
 *                  start_day           Start day of the subtable, say day 0 for subtable
 *                                      0-3 or day 4 for subtable 4-7.
 *                  end_day             End day of the subtable, say day 3 for subtable
 *                                      0-3 or day 7 for subtable 4-7.
 *                  start_date          Start date of the first event for the subtable.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_DeleteData(USHORT serv_index, UBYTE storage_bit, UBYTE start_day, UBYTE end_day)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int  ret_status = OK;
    USHORT day_index = 0;
    USHORT tbl_indx  = 0;
    char query_string[1024];

    /*end_day is not used but need to keep this to follow similar prototype of delete function for different schemas.*/
    end_day = end_day;

    CDB_Lock(); /* make sure to lock */

#ifdef CDB_ENABLE_TMPFS_MOUNT
    if((g_cdb_eit_info.max_cache_events_to_commit != CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT) && (f_cdb_uncommitted_events_count > 0))
    {
        CDB_PG_Commit_Transaction();
        f_cdb_uncommitted_events_count=0;
    }
#endif
    if (storage_bit != CDB_INVALID_BYTE)
    {
        /* Discard the events of the particualr service in the day range 0-7, having the start
           day in the range of 0-3 days. */
        /*TODO: Make this function generic; As of now, only 7 days handled */
        /*This wwill be taken later on*/
        if (start_day == CDB_DAY0)
        {
            (void)CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt,  CDB_DAY0,  CDB_DAY0+3, serv_index, storage_bit);

            /*Start deleting subtable crossover events from day 0 database; It may happen that some of these are present in day0-3 day
            database; like in the case of load from flash where some days are elapsed*/
            for(day_index = CDB_DAY0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
            {
                for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
                {
                    status = DBENGINE_API_Reset(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                    }
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                    status = DBENGINE_API_BindInt64(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int64_t)serv_index << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)serv_index << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                    status = DBENGINE_API_BindInt64(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int64_t)(serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)(serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }

                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], THIRD_ELEMENT, (((int)storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK) );
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }


                    status = DBENGINE_API_Step(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                    if (status != DBENGINE_API_STATUS_DONE)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Step [%u] Failed with 0x%x", day_index, status));
                        status = DBENGINE_API_Reset(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                        if (DBENGINE_API_STATUS_OK != status)
                        {
                            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                        }

                        ret_status  = (int)E_CDB_INTERNAL_ERROR;
                        break;
                    }
                    else
                    {
                        ret_status = OK;
                    }
                }

            }

        }

        /* Discard the events of the particualr service in the day range 4-7, having the start
           day in the range of 4-7 days. */
        else
        {
            (void)CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt, CDB_DAY4,  f_cdb_pg_config.days_of_ei_to_store-1, serv_index, storage_bit);
        }
    }
    else /* need to disable/discard full service */
    {
        for (day_index  = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
        {
            for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
            {
                if (f_cdb_pg_handle[day_index] != NULL)
                {
                    sprintf((char *)query_string, "DELETE FROM %s WHERE ((ROWID & %u)>>%u)=%d;",
                                                f_cdb_tables[tbl_indx].table_name, CDB_PG_SERV_INDEX_MASK,
                                                CDB_PG_SERVICE_INDEX_SHIFT, serv_index);

                    status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_string, NULL, NULL, NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Exec [%u] on TABLE1 Failed with 0x%x", day_index, status));
                        ret_status = (int)E_CDB_INTERNAL_ERROR;
                        break;
                    }
                }
            }
        }
    }

    CDB_Unlock(); /* unlock */

    return (STATUS)ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_StartupDb
 *  Description   : starts up the program grid database
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_StartupDb(CDB_CONFIG *cdb_conf)
{
    STATUS      status = (STATUS)E_CDB_INTERNAL_ERROR;
    USHORT dbindx;
    USHORT tbl_indx;

    f_cdb_pg_config = *cdb_conf;

    CDB_Lock();

    status = CDB_PG_OpenDB(TRUE, (USHORT)0, (USHORT)f_cdb_pg_config.days_of_ei_to_store);

    for(dbindx = 0; dbindx < f_cdb_pg_config.days_of_ei_to_store; dbindx++)
    {
        f_num_of_tables[dbindx] = (int)NUM_OF_TABLES;
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[dbindx]; tbl_indx++)
        {
            CDB_PG_PrepareTableStmts(dbindx, tbl_indx);
        }
     /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
     status = DBENGINE_API_Create_Function(f_cdb_pg_handle[dbindx], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
     status = DBENGINE_API_Create_Function(f_cdb_pg_handle[dbindx], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */

    }   
         
    CDB_PG_CreateSearchDatabase(TRUE);

    CDB_Unlock();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_ShutDownDb
 *  Description   : shut down the pg db
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_ShutDownDb(void)
{

    CDB_Lock();

    CDB_PG_CloseDb(TRUE, (USHORT)0, (USHORT)f_cdb_pg_config.days_of_ei_to_store);
    CDB_PG_CloseSearchDb(TRUE);
    memset (&f_cdb_pg_config, 0, sizeof(CDB_CONFIG));

    CDB_Unlock();

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetStartTimeFromRowID
 *  Description   : This function computes the end time of the event from the ROWID.
 *
 *  Parameters    : row_id
 *  Changes       : none
 *  Returns       : Event end time on that particular day
 *
 ******************************************************************************/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
static ULONG CDB_PG_GetEndTimeFromRowID(int64_t row_id)
#else
static ULONG CDB_PG_GetEndTimeFromRowID(int row_id)
#endif
{
    return (ULONG)((row_id & CDB_PG_TIME_MASK) >> CDB_PG_END_TIME_SHIFT);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetServiceIndexFromRowID
 *  Description   : To get the service index from the row id
 *
 *  Parameters    : row_id
 *  Changes       : none
 *  Returns       : service index of service as stored in CDB service list
 *
 ******************************************************************************/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
static USHORT CDB_PG_GetServiceIndexFromRowID(int64_t row_id)
#else
static USHORT CDB_PG_GetServiceIndexFromRowID(int row_id)
#endif
{
    return (USHORT)((row_id & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT);
}

/*****************[START] MEMORY RECOVEWRY RELATED FUNCTIONS *************************/

/*******************************************************************************
 *
 *    Function Name : CDB_PG_DoVacuum
 *    Description   : run vacuum on program grid tables
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_DoVacuum(USHORT num_of_serv)
{
    char query_string[GRID_TABLE_QUERY_SIZE];
    USHORT  day_index = 0;
    USHORT tbl_indx = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS vaccum_status = DBENGINE_API_STATUS_OK;
    USHORT  serv_list_index;
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    int64_t row_begin;
    int64_t row_end;
#else
    int row_begin;
    int row_end;
#endif

    CDB_Lock();

    /* Close all the databases before running vacuum */
    CDB_PG_CloseDb(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
    {
        /* Prepare the database file name */
        sprintf ((char*)v_db_file_name, "%s%sv_%s_%d.%s", 
            CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf ((char*)v_db_file_name_actual, "%sv_%s_%d.%s", 
            CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        status = DBENGINE_API_Open(v_db_file_name, &db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Open DB [%s] Failed with 0x%x", v_db_file_name, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "journal_mode off [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "cache_size [%s] Failed with 0x%x", v_db_file_name, status));
        }

        /* Create all tables otherwise SQLITE calls will fail */
        for(tbl_indx = 0; tbl_indx < (int)NUM_OF_TABLES; tbl_indx++)
        {
            sprintf(query_string, f_cdb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "create table [%u] Failed with 0x%x", day_index, status));
                break;
            }
        }

        sprintf((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Attaching [%s] Failed with 0x%x", db_file_name, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Journal OFF [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "CACHE Size [%s] Failed with 0x%x", v_db_file_name, status));
        }

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {
            /* All rows for this service in this database irrespective of storage bit*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            row_begin = ((int64_t)serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK;
            row_end = ((int64_t)(serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK;
#else
            row_begin = (int)((serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
            row_end = (int)(((serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
#endif
            /* Perform Vaccum */
            for(tbl_indx = 0; tbl_indx < (int)NUM_OF_TABLES; tbl_indx++)
            {
                if(f_cdb_tables[tbl_indx].table_stmts[ES_VACCUM] != NULL)
                {
                    sprintf((char*)query_string, f_cdb_tables[tbl_indx].table_stmts[ES_VACCUM], row_begin, row_end);

                    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "VACUUM_BY_SERV_STMT [%s] Failed with 0x%x", db_file_name, status));
                        /* failure here will lead to corruption in database */
                        vaccum_status = status;
                    }
                }
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            /* DETACH Database should not fail. Investigate if it fails */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Detach [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Close(db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            /* Close Database should not fail. Investigate if it fails */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Close db [%s] Failed with 0x%x", v_db_file_name, status));
        }

        /*Assign db_handle to NULL sincle the handle has been closed and doesnot hold a valid file pointer*/
        db_handle = NULL;

        CDB_PG_DeleteFile(db_file_name);
        CDB_PG_RenameFile(v_db_file_name_actual, db_file_name);

        if(DBENGINE_API_STATUS_OK != vaccum_status)
        {
            /* 
             * Vaccum opeartion has failed; hence data base file would have courrpted.
             * New data base file is created for further data collection
             */
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Vaccum of [%s] is failed [0x%x] (or corrupted); recreate is in progress", db_file_name,vaccum_status));

            CDB_PG_DeleteFile(db_file_name);
            status = CDB_PG_OpenDB(TRUE, day_index, (day_index+1));
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "CDB_PG_OpenDB (%s) Failed with 0x%x", db_file_name, status));
            }

            status = DBENGINE_API_Close(f_cdb_pg_handle[day_index]);
            if (DBENGINE_API_STATUS_OK != status)
            {
                /* Close Database should not fail. Investigate if it fails */
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Close db [%s] Failed with 0x%x", db_file_name, status));
            }
        }

    }

    if (DBENGINE_API_STATUS_OK != status)
    {
        /* virtual file still exists in the system; delete this file */
        if (db_handle != NULL)
        {
            if (OK != DBENGINE_API_Close(db_handle))
            {
                /* Close Database should not fail. Investigate if it fails */
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Close db [%s] Failed; Investogate;", v_db_file_name));
            }
        }
        CDB_PG_DeleteFile(v_db_file_name_actual);
    }

    CDB_PG_OpenDB(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for(day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
    {
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            (void)CDB_PG_PrepareTableStmts(day_index, tbl_indx);
        }
        /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */

     }

    CDB_Unlock();

#ifdef ENABLE_CDB_DIAG
    CDB_CCI_UpdateSchemaDiags(VACUUM_PROCESS, &status);
#endif /* ENABLE_CDB_DIAG */

}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_DropSynopsis
 *    Description   : drop synopsis from program grid table
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_DropSynopsis(USHORT num_of_serv, USHORT day_index)
{
    char query_string[GRID_TABLE_QUERY_SIZE];
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    SYSTEM_STATUS drop_synopsis_status = DBENGINE_API_STATUS_OK;
    USHORT  serv_list_index;
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    int64_t row_begin;
    int64_t row_end;
#else
    int row_begin;
    int row_end;
#endif
    USHORT tbl_indx = 0;

    /* Close the day database before droping synopsis */
    CDB_Lock();

    /* CQ995495: Do not care about the second tables of the database, as it no more exists.*/

    CDB_PG_CloseDb(FALSE, day_index, day_index+1);

    sprintf ((char*)v_db_file_name, "%s%sv_%s_%d.%s", 
        CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    sprintf ((char*)v_db_file_name_actual, "%sv_%s_%d.%s", 
        CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    status = DBENGINE_API_Open(v_db_file_name, (DBENGINE_API_DbContext **)&db_handle);
    if (status == DBENGINE_API_STATUS_OK)
    {
        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "journal off [%u] Failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "cache size [%u] Failed with 0x%x", day_index, status));
        }

        /* the number of tables to be craeted has to be the same as was created initially*/
        /*Otherwise the SQLITE calls fail*/
        for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
        {
            sprintf(query_string, f_cdb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "create table [%u] Failed with 0x%x", day_index, status));
            }
        }

        if (status == DBENGINE_API_STATUS_OK)
        {
            sprintf ((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
            sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB", db_file_name);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "attach db [%u] Failed with 0x%x", day_index, status));
            }

            if (status == DBENGINE_API_STATUS_OK)
            {
                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "jour off [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "cache size [%u] Failed with 0x%x", day_index, status));
                }

                for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
                {
                    /* All rows for this service in this database irrespective of storage bit*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                    row_begin = ((int64_t)serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK;
                    row_end = ((int64_t)(serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK;
#else
                    row_begin = (int)((serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
                    row_end = (int)(((serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
#endif
                    for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
                    {
                        if(f_cdb_tables[tbl_indx].table_stmts[ES_DROP_SYNOPSIS] != NULL)
                        {
                            /* Execute Drop synopsis call for main data table*/
                            sprintf((char*)query_string, f_cdb_tables[MAIN_DATA_TABLE].table_stmts[ES_DROP_SYNOPSIS], row_begin, row_end);

                            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                            if (DBENGINE_API_STATUS_OK != status)
                            {
                                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Drop synop [%s] Failed with 0x%x", db_file_name, status));
                                /* failure here will lead to corruption in database */
                                drop_synopsis_status = status;
                            }
                        }
                    }
                }

                sprintf((char *)query_string, "DETACH MAIN_DB;");

                status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "detach [%u] Failed with 0x%x", day_index, status));
                }

                if (status == DBENGINE_API_STATUS_OK)
                {
                    status = DBENGINE_API_Close(db_handle);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "DBENGINE_API_Close [%u] Failed with 0x%x", day_index, status));
                    }
                    db_handle = NULL;
                    CDB_PG_DeleteFile(db_file_name);
                    CDB_PG_RenameFile(v_db_file_name_actual, db_file_name);

                    if(DBENGINE_API_STATUS_OK != drop_synopsis_status)
                    {
                        /* 
                         * Drop synopsis opeartion has failed; hence data base file would have courrpted.
                         * New data base file is created for further data collection
                         */
                        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Vaccum of [%s] is failed [0x%x] (or corrupted); recreate is in progress", db_file_name,drop_synopsis_status));

                        CDB_PG_DeleteFile(db_file_name);
                        status = CDB_PG_OpenDB(TRUE, day_index, (day_index+1));
                        if (DBENGINE_API_STATUS_OK != status)
                        {
                            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "CDB_PG_OpenDB (%s) Failed with 0x%x", db_file_name, status));
                        }

                        status = DBENGINE_API_Close(f_cdb_pg_handle[day_index]);
                        if (DBENGINE_API_STATUS_OK != status)
                        {
                            /* Close Database should not fail. Investigate if it fails */
                            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Close db [%s] Failed with 0x%x", db_file_name, status));
                        }
                    }
                }
                else
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Dettach on [%s] Failed with 0x%x", db_file_name, status));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Attach DB [%s] Failed with 0x%x", db_file_name, status));
            }
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Open DB [%s] Failed with 0x%x", v_db_file_name, status));
        }

        if (DBENGINE_API_STATUS_OK != status)
        {
            if(db_handle != NULL)
            {
                status = DBENGINE_API_Close(db_handle);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Close DB [%s] Failed with 0x%x", v_db_file_name, status));
                }
            }
            CDB_PG_DeleteFile(v_db_file_name_actual);
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Open DB [%s] Failed with 0x%x", db_file_name, status));
    }

    CDB_PG_OpenDB(FALSE, day_index, day_index+1);

    f_num_of_tables[day_index] = 1;

    /* Synopsis table shall exist without any data; statements are not prepared for the synopsis table */
    /*Main data table shall surely exist*/
    CDB_PG_PrepareTableStmts(day_index, (USHORT)MAIN_DATA_TABLE);
    /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
    status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
    status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */
    CDB_Unlock();

    return OK;
}



/*******************************************************************************
 *
 *  Function Name : CDB_PG_DropDB
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : day_index       day of which db to dropped.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_DropDB(USHORT day_index)
{
    USHORT db_indx = 0;

    CDB_Lock();

    for(db_indx = day_index; db_indx < f_cdb_pg_config.days_of_ei_to_store; db_indx++)
    {
        CDB_PG_CloseDb(TRUE, day_index, day_index+1);
        f_num_of_tables[db_indx] = 0;
    }

    f_cdb_pg_config.days_of_ei_to_store = (UBYTE)day_index;

    CDB_Unlock();

    return OK;
}

#ifdef STORE_EITSC_ONLY_IN_CDB
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_SelectEventCB
  *  Description   : To dump database stored in the ram fs (BFS) into os file system.
  *
  *  Parameters    : dump_path           path where to dump the db.
 
  *  Changes       : none
  *  Returns       : none
  *
  ******************************************************************************/
static int CDB_PG_SelectEventCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     ULONG evt_end_day = 0;
     CDB_PG_EVT_SEARCH_PAYLOAD* pl = (CDB_PG_EVT_SEARCH_PAYLOAD*)pArg;
     ULONG evt_end_time = 0;
     BOOLEAN include_event = FALSE;
     ULONG event_end_time = 0;
     ULONG num_diff_days = 0;
 
     results = results;
 
     evt_end_time = intVal[CDB_SR_ROWID] & CDB_PG_TIME_MASK;
     /*Crossover event*/
     if((int)evt_end_time < intVal[CDB_SR_EVENT_DURATION])
     {
         /*Below loop is used to calculate number of days the event is crossing*/
         event_end_time = evt_end_time;
         while (event_end_time < intVal[CDB_SR_EVENT_DURATION])
         {
             event_end_time += END_OF_DAY;
             num_diff_days++;
         }
 
         /*ULive00981983*/
         evt_end_day = ((USHORT)intVal[CDB_SR_EVENT_START_DAY]) + num_diff_days;
         if(evt_end_day > pl->req_date)
         {
             include_event = TRUE;
         }
         else if(evt_end_day == pl->req_date)
         {
             evt_end_time = intVal[CDB_SR_ROWID] & CDB_PG_TIME_MASK;
             if(evt_end_time > pl->req_time)
             {
                 include_event = TRUE;
             }
             else
             {
                 include_event = FALSE;
             }
         }
         else
         {
             include_event = FALSE;
         }
     }
     else
     {
         include_event = TRUE;
     }
 
     /*(*(pl->num_results) < pl->num_results_reqd)  is incorporated
     to make sure that we never exceed the array boundaries since in the select event query, we query 2 extra events.*/
     if((include_event == TRUE) && (*(pl->num_results) < pl->num_results_reqd))
     {
         pl->cbfn(pl->result, argc, strVal, strLen, intVal, pl->num_results);
     }
     return (int)OK;
 }
 
 
 
 /*******************************************************************************
  *
  *  Function Name   : CDB_PG_SelectEvent
  *  Description     : To select a group of events from the given time. The event that ends at the given time
                  shall also be selected.
  *
  *  Parameters      : event_search
  *  Changes         : event_search->result, event_search->num_events
  *  Returns         : STATUS
  *
  ******************************************************************************/
static STATUS CDB_PG_SelectEvent(CDB_PG_EVENT_SEARCH *event_search)
 {
     SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
     int total_events = 0;
 
     USHORT day_index = 0;
     USHORT subtable_indx;
     UBYTE primary_storage_bit = 0;
     UBYTE stco_storage_bit = 0;
     USHORT tbl_indx = 0;
     ULONG end_time;
     CDB_PG_EVT_SEARCH_PAYLOAD evt_search_payload;
 
     end_time    = event_search->start_time;
 
     /* NOTE! the Query is scalable with an extra array has to be introduced that contains the STCO event info and
     storage bit can be used accordingly */
     CDB_Lock();
 
     if (event_search->num_events > 0)
     {
         evt_search_payload.req_date = event_search->start_date;
         evt_search_payload.req_time = event_search->start_time;
         evt_search_payload.cbfn = event_search->callback;
         evt_search_payload.num_results = &total_events;
         evt_search_payload.result = event_search->result;
         /*NOTE! Though event_search->num_events is ULONG, the maximum number of results would be limited by the below
         statement to the size of int.
         Reviewers please check if this is OK*/
         evt_search_payload.num_results_reqd = (int)event_search->num_events;
 
         for(day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
         {
             if(day_index % CDB_DAYS_IN_SUBTABLE == 0)
             {
                 subtable_indx = day_index / CDB_DAYS_IN_SUBTABLE;
 
                 primary_storage_bit =  event_search->storage_bit[subtable_indx];
 
                 if(subtable_indx != 0)
                 {
                     stco_storage_bit = event_search->storage_bit[subtable_indx-1];
                 }
                 else
                 {
                     stco_storage_bit = primary_storage_bit;
                 }
             }
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
             status = DBENGINE_API_BindInt64(f_pg_select_from_date_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int64_t)(event_search->serv_index) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)(event_search->serv_index) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
             status = DBENGINE_API_BindInt64(f_pg_select_from_date_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int64_t)(event_search->serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)(event_search->serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], THIRD_ELEMENT, (((int)stco_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], FOURTH_ELEMENT, ((primary_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK) );
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], FIFTH_ELEMENT, ((1 << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], SIXTH_ELEMENT, ((LDCO_EVENT_DBID << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], SEVENTH_ELEMENT, event_search->start_date);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], EIGHTH_ELEMENT, (end_time << CDB_PG_END_TIME_SHIFT) & CDB_PG_TIME_MASK);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], NINTH_ELEMENT, event_search->start_date);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             /*There could be one extra event returned which is the crossover event*/
             /*For OCN, there could be max of 2 crossover events present in the same DB for a service; So request 2 events extra*/
             status = DBENGINE_API_BindInt(f_pg_select_from_date_stmt[day_index][tbl_indx], TENTH_ELEMENT, ((int)event_search->num_events - total_events)+2);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = CDBQueryExecute(f_pg_select_from_date_stmt[day_index][tbl_indx], &evt_search_payload, NULL, CDB_PG_SelectEventCB);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEvent", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
             }
 
             if ((ULONG)total_events == event_search->num_events)
             {
                 break;
             }
         }
     }
     event_search->num_events    = (ULONG)total_events;
 
     CDB_Unlock();
 
     return OK;
 }
 
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_SelectEventByID
  *  Description   : To select the event information from the event id
  *
  *  Parameters    : event_desc
  *  Changes       : event_desc->result
  *  Returns       : STATUS
  *
  ******************************************************************************/
static STATUS CDB_PG_SelectEventByID(CDB_PG_EVENT_ID_SEARCH *event_search)
 {
     SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
     int lwResults = 0;
     USHORT day_index = 0;
     USHORT subtable_indx;
     UBYTE primary_storage_bit = 0;
     UBYTE stco_storage_bit = 0;
     USHORT tbl_indx = 0;
 
     tbl_indx = (USHORT)TABLE1;
 
     /* CQ995495: Enum CDB_QUERY_FIELDS is retained, though not necessary now,
      *           as it might be required in future. */
     CDB_Lock();
 
     for(day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
     {
         if(f_pg_select_event_id_stmt[day_index][tbl_indx] != NULL)
         {
             if(day_index % CDB_DAYS_IN_SUBTABLE == 0)
             {
                 subtable_indx = day_index / CDB_DAYS_IN_SUBTABLE;
 
                 primary_storage_bit =  event_search->storage_bit[subtable_indx];
 
                 if(subtable_indx != 0)
                 {
                     stco_storage_bit = event_search->storage_bit[subtable_indx-1];
                 }
                 else
                 {
                     stco_storage_bit = primary_storage_bit;
                 }
             }
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
             status = DBENGINE_API_BindInt64(f_pg_select_event_id_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int64_t)(event_search->serv_index) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)(event_search->serv_index) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
             status = DBENGINE_API_BindInt64(f_pg_select_event_id_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int64_t)(event_search->serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK);
#else
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)(event_search->serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
#endif
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], THIRD_ELEMENT, ((stco_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], FOURTH_ELEMENT, ((primary_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK) );
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], FIFTH_ELEMENT, ((1 << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], SIXTH_ELEMENT, ((LDCO_EVENT_DBID << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], SEVENTH_ELEMENT, event_search->event_id);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = DBENGINE_API_BindInt(f_pg_select_event_id_stmt[day_index][tbl_indx], EIGHTH_ELEMENT, 1);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
             }
 
             status = CDBQueryExecute(f_pg_select_event_id_stmt[day_index][tbl_indx], event_search->result, &lwResults, event_search->callback);
             if (DBENGINE_API_STATUS_OK != status)
             {
                 CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SelectEventByID", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
             }
 
             if (lwResults > 0)
             {
                 status = DBENGINE_API_STATUS_OK;
                 break;
             }
         }
 
     }
 
     CDB_Unlock();
 
     if (lwResults == 0)
     {
         /* When there is no row selected by sql query sqlite returns OK. in that case change the return value to NOT_OK */
         status = DBENGINE_API_STATUS_ERROR;
     }
 
     return DBEERR_TO_CDBERR(status);
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_GridWindowInBandEventsCB
  *  Description   : callback function to fill GENRE_SCH_GRID_EVENT from CDB
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_GridWindowInBandEventsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     CDB_GRID_WINDOW     *payload;
     GRID_EVENT_INFO     *grid_event = NULL;
     GRID_EVENT_INFO      event_curr = {0};
     GRID_WINDOW_REQ     *grid_req;
     GRID_WINDOW_RESP    *grid_resp;
     ULONG               end_time;
     BOOLEAN             include_event = TRUE;
     UBYTE               temp_evt_name[CDB_MAX_EVENT_NAME_LENGTH];
     UBYTE               temp_evt_syn[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
     UBYTE               *temp_buffer;
     USHORT              temp_len;     
#if defined(SERIES_LINK)
     USHORT              bytes_processed;
     UBYTE               content_tag;
#endif
     ULONG curr_event_time = 0;
 
 
     /* READ IT! */
     /*
      * This CALLBACK is different from others.
      *
      * THIS LOGIC is a tradeoff between number of queries to support grid window and code reusability
      *
      * DB will send n events where n is grid_resp->no_of_events from the start_time of the grid window
      * CALLBACK will decide whether to process the event or not.
      *
      *
      */
 
     argc = argc;
     payload = (CDB_GRID_WINDOW*)pArg;
 
     if (payload)
     {
         grid_req    = payload->grid_req;
         grid_resp   = payload->grid_resp;
 
         /*CQ 961132:Highlight is missing and dual highlight is seen in EPG guide navigation*/
         event_curr.start_date_time.mutc = CDB_PG_GetEndTimeFromRowID(intVal[CDB_SR_ROWID]);
         event_curr.event_duration = (ULONG)intVal[CDB_SR_EVENT_DURATION];
         if (event_curr.start_date_time.mutc >= event_curr.event_duration)
         {
             event_curr.start_date_time.mutc -= event_curr.event_duration;
         }
         else
         {
            event_curr.start_date_time.mutc = END_OF_DAY - ((event_curr.event_duration - event_curr.start_date_time.mutc) % END_OF_DAY);
         }
         event_curr.start_date_time.mjd = (USHORT)intVal[CDB_SR_EVENT_START_DAY];
 
         if ((grid_req->include_current_event == (UBYTE)TRUE) && (*results == 0))
         {
             /* Very first event for the grid window for this service */
             if ((grid_req->start_date_time.mjd < event_curr.start_date_time.mjd) ||
                 ((grid_req->start_date_time.mjd == event_curr.start_date_time.mjd) &&
                     (grid_req->start_date_time.mutc < event_curr.start_date_time.mutc)))
             {
                 /* This is a future event with respect to the start time of the grid window */
                 /* Stop processing for this service. */
                 include_event   = FALSE;
 
                 /* This will stop the query */
                 *results        = grid_resp->no_of_events;
                 payload->grid_serv ->no_of_events = 0;
             }
         }
         else if (*results >= payload->grid_serv ->no_of_events)
         {
             /* We may still get events. keep ignoring... */
             include_event = FALSE;
         }
         /*CQ 961132:Highlight is missing and dual highlight is seen in EPG guide navigation*/
         if(include_event == TRUE)
         {
             curr_event_time = ConvertNdsTimeToTimeStamp(&event_curr.start_date_time);
             /*Confine the events only to the requested grid window*/
             if ( curr_event_time >= payload->request_end_time)
             {
                 include_event = FALSE;
                 payload->grid_serv->no_of_events = (UBYTE)*results;
             }
         }
 
         if (include_event == TRUE)
         {
             /* need to process this event. */
             grid_event   = (payload->grid_serv->p_grid_event + *results);
 
             *results += 1;
 
#ifdef SERIES_LINK
             if( grid_event->event_crid_info != NULL )
             {
                grid_event->event_crid_info->series_id    = 0;
                grid_event->event_crid_info->upid         = 0;
 
                grid_event->event_crid_info->series_exp_date  = 0;
                grid_event->event_crid_info->upid_exp_date    = 0;
             }
#endif /* SERIES_LINK */
             /*CQ 961132:Highlight is missing and dual highlight is seen in EPG guide navigation*/
             grid_event->start_date_time.mutc = event_curr.start_date_time.mutc;
             grid_event->event_duration = event_curr.event_duration;
             grid_event->event_id = (USHORT)intVal[CDB_SR_EVENT_ID];
 
             if (grid_event->event_title != NULL)
             {
                 temp_buffer = (UBYTE *)strVal[CDB_SR_EVENT_NAME];
                 temp_len = (USHORT)strLen[CDB_SR_EVENT_NAME];
                 /* CQ 681237 */
                 temp_buffer = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_NAME], temp_evt_name, &temp_len);
                 (void)CopyDvbStringToBuffer(grid_event->event_title,
                                             temp_buffer,
                                             temp_len,
                                             grid_resp->max_title_length);
 
             }
 
             grid_event->user_nibble = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE]) >> CDB_GENRE_SHIFT) & 0xFF;
             grid_event->event_content = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE])  >> CDB_CONTENT_SHIFT) & 0xFF;
             grid_event->event_rating = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE])  >> CDB_RATING_SHIFT) & 0xFF;
             grid_event->start_date_time.mjd= (USHORT)intVal[CDB_SR_EVENT_START_DAY];
 
             if (grid_event->synopsis != NULL)
             {
                 temp_buffer = (UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS];
                 temp_len = (USHORT)strLen[CDB_SR_EVENT_SYNOPSIS];
 
                 /* CQ 760175 */
                 if(temp_buffer != NULL)
                 {
                     /* CQ 681237 */
                     temp_buffer = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS], temp_evt_syn, &temp_len);
                     (void)CopyDvbStringToBuffer(grid_event->synopsis,
                                                 temp_buffer,
                                                 temp_len,
                                                 grid_resp->max_synopsis_length);
                 }
                 else
                 {
                     grid_event->synopsis[0] = '\0';
                 }
             }
 
#if defined(SERIES_LINK)
             if(grid_event->event_crid_info != NULL)
             {
                  temp_buffer = (UBYTE*)strVal[CDB_SR_EVENT_TYPEDATA];
 
                  bytes_processed = 0;
                  content_tag = temp_buffer[0];
                  bytes_processed += 1;
 
                  if (content_tag & UPID_MASK)
                  {
                      /* CQ789116: corrected typo mistake. */
                      grid_event->event_crid_info->upid_exp_date =
                                  CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed], temp_buffer[bytes_processed + 1]);
                      grid_event->event_crid_info->upid =
                                  CDB_UBYTES_TO_ULONG(temp_buffer[bytes_processed + 2], temp_buffer[bytes_processed + 3],
                      temp_buffer[bytes_processed + 4], temp_buffer[bytes_processed + 5]);
                      bytes_processed += BYTES_UPID_DATA;
                  }
 
                  if (content_tag & SERIES_MASK)
                  {
                      grid_event->event_crid_info->series_exp_date =
                                  CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed], temp_buffer[bytes_processed + 1]);
                      grid_event->event_crid_info->series_id =
                                  CDB_UBYTES_TO_USHORT(temp_buffer[bytes_processed + 2], temp_buffer[bytes_processed + 3]);
                      bytes_processed += BYTES_SERIES_DATA;
                  }
             }
#endif
 
             end_time = ConvertNdsTimeToTimeStamp(&grid_event->start_date_time) + grid_event->event_duration;
 
             /* Check we reached the end of the grid window on this service */
             if (end_time >= payload->request_end_time)
             {
                 /*NOTE! the number of events returned for a service that can be shown in a grid
                 are limited to UBYTE by the below statement*/
                  payload->grid_serv->no_of_events = (UBYTE)*results;
             }
         }
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
         CDB_PG_PrintResultRows("CDB_PG_GridWindowInBandEventsCB", argc, strVal, strLen, intVal);
#endif
     return (int)OK;
 }
 
 
 /*******************************************************************************
 *
 *  Function Name : CDB_PG_GridEventCB
 *  Description   : callback function to fill GENRE_SCH_GRID_EVENT from CDB
 *
 *  Parameters    :
 *
 *
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
static int CDB_PG_GridEventCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     GENRE_SCH_GRID_EVENT    *pGridEvent;
     CDB_SCH_GRID_EVENT      *payload = (CDB_SCH_GRID_EVENT*)pArg;
     UBYTE *evt_namePtr;
     USHORT evt_name_len;
     UBYTE temp_evt_name[CDB_MAX_EVENT_NAME_LENGTH];
 
     argc = argc;
 
     pGridEvent  = payload->grid_event;
 
     if (pGridEvent)
     {
         pGridEvent += *results;
 
         *results += 1;
 
 
         pGridEvent->event_start_time = CDB_PG_GetEndTimeFromRowID(intVal[CDB_SR_ROWID]);
         pGridEvent->event_id = (USHORT)intVal[CDB_SR_EVENT_ID];
         if (pGridEvent->event_name != NULL)
         {
             evt_name_len = (USHORT)strLen[CDB_SR_EVENT_NAME];
             /* CQ 681237 */
             evt_namePtr = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_NAME], temp_evt_name, &evt_name_len);
             (void)CopyDvbStringToBuffer(pGridEvent->event_name, evt_namePtr, evt_name_len, payload->max_event_name_length);
         }
         pGridEvent->event_genre = (UBYTE)((((ULONG)intVal[CDB_SR_EVENT_GCRE]) >> CDB_GENRE_SHIFT) & 0xFF);
         pGridEvent->event_content = (UBYTE)((((ULONG)intVal[CDB_SR_EVENT_GCRE])  >> CDB_CONTENT_SHIFT) & 0xFF);
         pGridEvent->event_rating = (UBYTE)((((ULONG)intVal[CDB_SR_EVENT_GCRE])  >> CDB_RATING_SHIFT) & 0xFF);
 
         pGridEvent->event_start_day = (USHORT)intVal[CDB_SR_EVENT_START_DAY];
         pGridEvent->event_duration = (ULONG)intVal[CDB_SR_EVENT_DURATION];
 
 
         if (pGridEvent->event_start_time >= pGridEvent->event_duration)
         {
             pGridEvent->event_start_time -= pGridEvent->event_duration;
         }
         else
         {
             pGridEvent->event_start_time = END_OF_DAY - ((pGridEvent->event_duration - pGridEvent->event_start_time) % END_OF_DAY);
         }
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_GridEventCB", argc, strVal, strLen, intVal);
#endif
 
     return 0;
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_EventDescriptionCB
  *  Description   : callback function to fill event description from CDB
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_EventDescriptionCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     CDB_SCH_EVENT_DESC  *payload;
     UBYTE               *event_description;
     UBYTE *evt_synPtr;
     USHORT evt_syn_len;
     UBYTE temp_evt_syn[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
     USHORT actlength = 0;
 
     intVal = intVal;
 
     payload = (CDB_SCH_EVENT_DESC *)pArg;
     event_description = payload->event_description;
 
     *results += 1;
 
     evt_synPtr = (UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS];
     evt_syn_len = (USHORT)strLen[CDB_SR_EVENT_SYNOPSIS];
 
     /* CQ 760175 */
     if(evt_synPtr != NULL)
     {
         /* CQ 681237 */
         evt_synPtr = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS], temp_evt_syn, &evt_syn_len);
         if ((event_description != NULL) && ((int)CDB_SR_EVENT_SYNOPSIS < argc))
         {
             actlength = CopyDvbStringToBuffer(event_description,  evt_synPtr, evt_syn_len, payload->max_length);
             payload->max_length = actlength;
         }
     }
     else
     {
         payload->max_length = 0;
     }
 
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_EventDescriptionCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_ExtendedEventInfoCB
  *  Description   : Callback function to fill Extended event Information
  *                  EXTENDED_EVENT_INFO
  *  Parameters    :
  *  Changes       : none
  *  Returns       : STATUS
  *
  ******************************************************************************/
static int CDB_PG_ExtendedEventInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     EXTENDED_EVENT_INFO *event_info = (EXTENDED_EVENT_INFO *)pArg;
     UBYTE *evt_namePtr;
     USHORT evt_name_len;
     UBYTE *evt_synPtr;
     USHORT evt_syn_len;
     UBYTE temp_ename_syn[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
     USHORT actlength = 0;
 
     argc = argc;
 
     *results += 1;
     evt_name_len = (USHORT)strLen[CDB_SR_EVENT_NAME];
     /* CQ 681237 */
     evt_namePtr = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_NAME], temp_ename_syn, &evt_name_len);
     if (event_info->event_title != NULL)
     {
         actlength = CopyDvbStringToBuffer(event_info->event_title, evt_namePtr, evt_name_len, event_info->event_title_length);
         event_info->event_title_length = (UBYTE)actlength;
     }
     event_info->event_genre = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_GENRE_SHIFT) & 0xFF);
     event_info->event_content = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_CONTENT_SHIFT) & 0xFF);
     event_info->event_rating = (UBYTE)(((ULONG)intVal[CDB_SR_EVENT_GCRE] >> CDB_RATING_SHIFT) & 0xFF);
 
     event_info->event_duration = (ULONG)intVal[CDB_SR_EVENT_DURATION];
 
     evt_synPtr = (UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS];;
     evt_syn_len = (USHORT)strLen[CDB_SR_EVENT_SYNOPSIS];
 
     /* CQ 760175 */
     if(evt_synPtr != NULL)
     {
         /* CQ 681237 */
         evt_synPtr = DVBStringUnCompress((UBYTE *)strVal[CDB_SR_EVENT_SYNOPSIS], temp_ename_syn, &evt_syn_len);
 
         if (event_info->event_synopsis != NULL)
         {
             actlength = CopyDvbStringToBuffer(event_info->event_synopsis, evt_synPtr, evt_syn_len, event_info->event_synopsis_length);
             event_info->event_synopsis_length = (UBYTE)actlength;
         }
     }
     else
     {
         event_info->event_synopsis_length = 0;
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_ExtendedEventInfoCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_ExtendedCRIDInfoCB
  *  Description   : callback function to fill extended CRID info
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_ExtendedCRIDInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
#ifdef SERIES_LINK
 
     DATA_IN_EX_INFO *data_in_ex_info = (DATA_IN_EX_INFO *)pArg;
 
     intVal = intVal;
 
     *results += 1;
 
     if ((data_in_ex_info != NULL)
         && (data_in_ex_info->data != NULL)
         && ((int)CDB_SR_EVENT_TYPEDATA < argc))
     {
         if (strLen[CDB_SR_EVENT_TYPEDATA] > 0)
         {
             memcpy(data_in_ex_info->data, strVal[CDB_SR_EVENT_TYPEDATA], (ULONG)strLen[CDB_SR_EVENT_TYPEDATA]);
             data_in_ex_info->data[strLen[CDB_SR_EVENT_TYPEDATA]] = '\0';
             data_in_ex_info->length = (USHORT)strLen[CDB_SR_EVENT_TYPEDATA];
         }
         else
         {
             data_in_ex_info->length = 0;
         }
     }
 
#endif /* SERIES_LINK */
 
     return (int)OK;
 }
 
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_PgEpgInformationCB
  *  Description   : callback function to fill epg info from CDB
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_PgEpgInformationCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     UBYTE *epg_info;
 
     strLen = strLen;
     strVal = strVal;
 
     epg_info = (UBYTE *)pArg;
 
     *results += 1;
 
     if ((epg_info != NULL) && ((int)CDB_SR_EVENT_GCRE < argc))
     {
         *epg_info = (UBYTE)(intVal[CDB_SR_EVENT_GCRE] & 0xFF);
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_PgEpgInformationCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
 
 
#if defined(OPPV_IDENTIFIER)
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_ContentIdentifierCB
  *  Description   : callback function to content identifier info from CDB
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_ContentIdentifierCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     CDB_CONTENT_IDENTIFIER_SEARCH *content_identifier = (CDB_CONTENT_IDENTIFIER_SEARCH *)pArg;
 
     CONTENT_IDENTIFIER *content = (CONTENT_IDENTIFIER *)(content_identifier->result);
 
     /*The result is incremented only when the content type matches. This is handled in callback function now*/
     /*In the old code, this is handled in the query itself. In case the cotent type of the first event found doesnot match, the query executes on 2nd database
     It may happen that the event is missed out*/
     /*Reviewers : please check; Can the same event ID exist with different content type*/
     if ((int)CDB_SR_EVENT_CONTENT_IDENTIFER < argc)
     {
         if(intVal[CDB_SR_EVENT_CONTENT_TYPE] == (int)(content_identifier->identifier_type))
         {
             *results += 1;
             memcpy(content->oppv_content_identifier, strVal[CDB_SR_EVENT_CONTENT_IDENTIFER], (ULONG)strLen[CDB_SR_EVENT_CONTENT_IDENTIFER]);
         }
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_ContentIdentifierCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
#endif
 
#ifdef SERIES_LINK
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_SeriesCridInfoCB
  *  Description   : callback function to fill series CRID info
  *
  *  Parameters    :
  *
  *
  *  Changes       : none
  *  Returns       : status
  *
  ******************************************************************************/
static int CDB_PG_SeriesCridInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
 
     CRID_INFO   *crid_info = (CRID_INFO *)pArg;
     UBYTE       temp_ex_info[255];
     UBYTE       content_tag = 0;
     USHORT      bytes_processed = 0;
 
     intVal = intVal;
 
     *results += 1;
 
     crid_info->series_id    = 0;
     crid_info->upid         = 0;
 
     crid_info->series_exp_date  = 0;
     crid_info->upid_exp_date    = 0;
 
     if (((int)CDB_SR_EVENT_TYPEDATA < argc) && (strLen[CDB_SR_EVENT_TYPEDATA] > 0))
     {
         memcpy(temp_ex_info, strVal[CDB_SR_EVENT_TYPEDATA], (ULONG)strLen[CDB_SR_EVENT_TYPEDATA]);
 
         content_tag = temp_ex_info[0];
         bytes_processed += 1;
 
         if (content_tag & UPID_MASK)
         {
             crid_info->upid_exp_date =
                         CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed], temp_ex_info[bytes_processed + 1]);
             crid_info->upid =
                         CDB_UBYTES_TO_ULONG(temp_ex_info[bytes_processed + 2], temp_ex_info[bytes_processed + 3],
             temp_ex_info[bytes_processed + 4], temp_ex_info[bytes_processed + 5]);
             bytes_processed += BYTES_UPID_DATA;
         }
 
         if (content_tag & SERIES_MASK)
         {
             crid_info->series_exp_date =
                         CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed], temp_ex_info[bytes_processed + 1]);
             crid_info->series_id =
                         CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed + 2], temp_ex_info[bytes_processed + 3]);
             bytes_processed += BYTES_SERIES_DATA;
         }
     }
 
     return (int)OK;
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_EventRecordReplayAccessInfoCB
  *  Description   : Callback function to fill event record replay access Information
  *
  *  Parameters    :
  *  Changes       : none
  *  Returns       : STATUS
  *
  ******************************************************************************/
static int CDB_PG_EventRecordReplayAccessInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     UBYTE   temp_ex_info[255];
     UBYTE   content_tag = 0;
     USHORT  bytes_processed = 0;
     CDB_PG_REC_REPLAY_DESC_INFO *access_info_bytes =  (CDB_PG_REC_REPLAY_DESC_INFO *)pArg;
 
     intVal = intVal;
 
     if ((int)CDB_SR_EVENT_TYPEDATA < argc)
     {
         *results += 1;
 
         if (strLen[CDB_SR_EVENT_TYPEDATA])
         {
             /* Perform the memcpy only if data exists. */
             memcpy(temp_ex_info, strVal[CDB_SR_EVENT_TYPEDATA], (ULONG)strLen[CDB_SR_EVENT_TYPEDATA]);
             content_tag = temp_ex_info[0];
             bytes_processed += 1;
 
             /* Check for record replay descriptor availability for the event. */
             if (content_tag & RECORD_REPLAY_INFO_MASK)
             {
                 if (content_tag & UPID_MASK)
                 {
                     bytes_processed += BYTES_UPID_DATA;
                 }
 
                 if (content_tag & SERIES_MASK)
                 {
                     bytes_processed += BYTES_SERIES_DATA;
                 }
 
                 if (content_tag & PUSH_MASK)
                 {
                     bytes_processed = bytes_processed + (MIN_BYTES_PUSH_DATA * (UBYTE)temp_ex_info[bytes_processed]);
                     bytes_processed += 1;
                 }
 
                 if (content_tag & PULL_MASK)
                 {
                     bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)temp_ex_info[bytes_processed]);
                     bytes_processed += 1;
                 }
 
                 if (content_tag & REPEAT_INFO_MASK)
                 {
                     bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)temp_ex_info[bytes_processed]);
                     bytes_processed += 1;
                 }
 
                 if (content_tag & EXTENDED_INFO_MASK)
                 {
                     bytes_processed += 2;
                 }
 
                 if (content_tag & BDL_INFO_MASK)
                 {
                     bytes_processed += MAX_BDL_INFO_LENGTH;
                 }

                /* current spec Jun-2016 xtv_record_replay_desc can take max 2 bytes */
                access_info_bytes->num_bytes = (access_info_bytes->num_bytes > MAX_RECORD_REPLAY_INFO_LENGTH) ? 
                            MAX_RECORD_REPLAY_INFO_LENGTH :access_info_bytes->num_bytes;
                memcpy(access_info_bytes->access_info, &temp_ex_info[bytes_processed], access_info_bytes->num_bytes);
                bytes_processed += MAX_RECORD_REPLAY_INFO_LENGTH;
             }
             else
             {
                 /*results found is assigned to zero to set status NOT_OK returned to application
                 as there is no record replay descriptor is available for the event*/
                 *results = 0;
                 access_info_bytes->access_info = 0x00;
             }
         }
         else
         {
             /*results found is assigned to zero to set status NOT_OK returned to application
             as the length of temp_ex_info is zero so that we can't expect record replay descriptor for this particular event*/
             *results = 0;
             access_info_bytes->access_info = 0x00;
         }
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
         CDB_PG_PrintResultRows("CDB_PG_EventRecordReplayAccessInfoCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_EventInfoCB
  *  Description   : Callback function to fill CDB Search Result
  *                  CR_EVENT_DATA of program grid schema
  *  Parameters    :
  *  Changes       : none
  *  Returns       : STATUS
  *
  ******************************************************************************/
static int CDB_PG_EventInfoCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     CDB_EVENT_BY_TIME_SEARCH* search_payload = (CDB_EVENT_BY_TIME_SEARCH*)pArg;
     CR_EVENT_DATA *event_data = NULL;
     NDS_TIME nds_time = {0};
     UBYTE content_tag = 0;
     USHORT bytes_processed = 0;
     USHORT exp_date;
     UBYTE   *temp_ex_info;
 
     argc = argc;
     strLen = strLen;
 
     event_data = (CR_EVENT_DATA*)(search_payload->result);
 
 
     event_data->upid_exp_time.time = 0;
     event_data->upid_exp_time.milli = 0;
     event_data->ucrid = 0;
     event_data->exp_time.time = 0;
     event_data->exp_time.milli = 0;
     event_data->series_id = 0;
 
     nds_time.mutc = CDB_PG_GetEndTimeFromRowID(intVal[CDB_SR_ROWID]); /* end time */
     event_data->event_id = (USHORT)intVal[CDB_SR_EVENT_ID];
     nds_time.mjd = (USHORT)intVal[CDB_SR_EVENT_START_DAY];
     event_data->duration = (XULONG)intVal[CDB_SR_EVENT_DURATION];
     if (nds_time.mutc >= event_data->duration)
     {
         nds_time.mutc -= event_data->duration;
     }
     else
     {
         nds_time.mutc = END_OF_DAY - ((event_data->duration - nds_time.mutc) % END_OF_DAY);
     }
     event_data->start_time.time = ConvertNdsTimeToTimeStamp(&nds_time);
     event_data->start_time.milli = 0;
 
     /* Should succeed when the first is demanded but the check would be enforced from the next event demand onwards */
     /*fOr select next event by time; if this condition fails, the next event in the same database shall be returned;
     The behaviour differs here from the existing code; In the existing code:  if this condition fails--- event from next databsae
     is returned*/
     /*Please check this reviewers*/
     if((search_payload->prev_event_time_check == FALSE) || (search_payload->prev_event_time < event_data->start_time.time))
     {
         *results += 1;
 
         temp_ex_info    = (UBYTE *)strVal[CDB_SR_EVENT_TYPEDATA];
         if (temp_ex_info[0])
         {
             content_tag = temp_ex_info[0];
             bytes_processed += 1;
 
             if (content_tag & UPID_MASK)
             {
                 exp_date =
                     CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed], temp_ex_info[bytes_processed + 1]);
 
                 event_data->upid_exp_time.time = ConvertExpiryDateToXTime(exp_date);
                 event_data->upid_exp_time.milli = 0;
 
                 event_data->ucrid =
                     CDB_UBYTES_TO_ULONG(temp_ex_info[bytes_processed + 2], temp_ex_info[bytes_processed + 3],
                     temp_ex_info[bytes_processed + 4], temp_ex_info[bytes_processed + 5]);
 
                 bytes_processed += BYTES_UPID_DATA;
             }
 
             if (content_tag & SERIES_MASK)
             {
                 exp_date =
                     CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed], temp_ex_info[bytes_processed + 1]);
 
                 event_data->exp_time.time = ConvertExpiryDateToXTime(exp_date);
                 event_data->exp_time.milli = 0;
 
                 event_data->series_id =
                     CDB_UBYTES_TO_USHORT(temp_ex_info[bytes_processed + 2], temp_ex_info[bytes_processed + 3]);
                 bytes_processed += BYTES_SERIES_DATA;
             }
         }
     }
 
 
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_EventInfoCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
#endif
 
#ifdef DVB_EXTENDED_INFO_SUPPORT
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_ExtendedEventDescriptionCB
  *  Description   : Callback function to Handle the Query results
  *
  *  Parameters    :
  *  Changes       : none
  *  Returns       : STATUS
  *
  ******************************************************************************/
static int CDB_PG_ExtendedEventDescriptionCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
 {
     CDB_SCH_EVENT_DESC *ext_event_description = (CDB_SCH_EVENT_DESC*)pArg;
     SHORT length_to_copy = 0;   /* A -2 is done in code. If the length goes negative, no need to copy data */
     USHORT actlength = 0;
 
     intVal = intVal;
 
     /* CQ995495 */
     if (((int)CDB_SR_EVENT_EXT_SYNOPSIS < argc)
         && (ext_event_description != NULL))
     {
         /* CQ 760175 */
         if(strVal[CDB_SR_EVENT_EXT_SYNOPSIS] != NULL)
         {
             if (ext_event_description->max_length >= (strLen[CDB_SR_EVENT_EXT_SYNOPSIS] + 2))
             {
                 length_to_copy = (SHORT)strLen[CDB_SR_EVENT_EXT_SYNOPSIS];
             }
             else
             {
                 length_to_copy = (SHORT)(ext_event_description->max_length - 2);
             }
 
             if (length_to_copy > 0)
             {
                 actlength = CopyDvbStringToBuffer(ext_event_description->event_description,(UBYTE*)(strVal[CDB_SR_EVENT_EXT_SYNOPSIS]),
                                                       (USHORT)length_to_copy,  ext_event_description->max_length);
                 ext_event_description->max_length = actlength;
 
                 *results += 1;
             }
         }
         else
         {
             ext_event_description->max_length = 0;
         }
     }
 
#if defined(CDB_ENABLE_ROW_PRINTS)
     CDB_PG_PrintResultRows("CDB_PG_ExtendedEventDescriptionCB", argc, strVal, strLen, intVal);
#endif
 
     return (int)OK;
 }
#endif

/*******************************************************************************
 *
 *  Function Name : CDB_PG_GetMemoryStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CDB_PG_GetMemoryStatus( ULONG* free_mem, ULONG *overhead_memory, UBYTE max_num_days )
{
#ifndef CDB_ENABLE_TMPFS
    unsigned int used_mem;

    /* Currently, we do not need this value to calculate the memory 
     * in case of BFS, so it stays unused. */
    max_num_days = max_num_days; 

    BFS_API_MemoryStatus(BFS_PARTITION_A,(unsigned int *) free_mem,&used_mem);

    *overhead_memory = CDB_BFS_BLOCK_OVERHEAD;
#else
    UBYTE count = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    struct stat buf = {0,};
    ULONG used_mem = 0;

    /* Currently, we do not need this value to calculate the memory,
     * so it stays unused. */
    max_num_days = max_num_days; 

    for (count = 0; count < f_cdb_pg_config.days_of_ei_to_store; count++)
    {
        /* Prepare the database file name */
        sprintf (db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, count, CDB_FILE_NAME_EXTN);
        
        memset (&buf, 0, sizeof(buf)); /* reset everytime */
        if(OK == stat(db_file_name, &buf))
        {
            used_mem += buf.st_size;
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetMemoryStatus", "stat failed for %s", db_file_name));
        }
    }

    /* Prepare the database file name */
    sprintf (db_file_name, "%s%s", CDB_DB_FILE_SYSTEM_PATH, SEARCH_DATABASE);

    memset (&buf, 0, sizeof(buf)); /* reset everytime */
    if(OK == stat(db_file_name, &buf))
    {
        used_mem += buf.st_size;
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_GetMemoryStatus", "stat failed for %s", db_file_name));
    }

#ifdef CDB_ENABLE_TMPFS_MOUNT
    *free_mem = g_cdb_storage_info.max_mem_size - used_mem;
#endif

    /*
     * An empty file in unix has 2KB of size, marked as MIN_FILE_SIZE.
     * To do vacuum/ to drop synopsis one more file is created.
     * 2 extra are added for safety.
     */
    *overhead_memory = ( ( f_cdb_pg_config.days_of_ei_to_store + 1 + 2 ) * MIN_FILE_SIZE );
    
#endif /* CDB_ENABLE_TMPFS */
}

 
#endif

#ifdef  EITSC_FLASH_STORAGE
/*******************************************************************************
 *
 *  Function Name : CDB_PG_CopyToTempDatabase
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : day_index       day of which db to dropped.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_CopyToTempDatabase(USHORT day_indx, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char* out_file_name)
{

    char query_string[1024];
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char out_file_name_withprefix[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT tbl_indx = 0;
    USHORT  serv_list_index;
    USHORT subtable_indx;
    UBYTE primary_storage_bit ;
    UBYTE stco_storage_bit;

    /* Prepare the database file name */
    /* ULive00998002 : EIT files are not stored in flash even after Update task.
     * While accessing the DB file via DBengine, Filesystem prefix is required.
     * This prefix is used by DBengine to identify the filesystem.
     * This prefix will be removed by the DBengine before passing it to BFS APIs.
     * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
     */
    sprintf ((char*)out_file_name_withprefix, "%s%s%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, out_file_name);

    status = DBENGINE_API_Open(out_file_name_withprefix, &db_handle);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Open DB [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "journal_mode off [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "cache_size [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    /* Create table */
    for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
    {
        sprintf(query_string, f_cdb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "create table [%u] Failed with 0x%x", day_indx, status));
        }
    }

    sprintf((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_indx, CDB_FILE_NAME_EXTN);

    sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Attaching [%s] Failed with 0x%x", db_file_name, status));
    }
    else
    {

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Journal OFF [%s] Failed with 0x%x", db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "CACHE Size [%s] Failed with 0x%x", db_file_name, status));
        }

        subtable_indx = day_indx / CDB_DAYS_IN_SUBTABLE;

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {
            primary_storage_bit =  storage_bits[serv_list_index][subtable_indx];

            if(subtable_indx != 0)
            {
                stco_storage_bit = storage_bits[serv_list_index][subtable_indx-1];
            }
            else
            {
                stco_storage_bit = primary_storage_bit;
            }


            /* Perform store in flash */
            for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
            {
                /* There may be need not to store some table in flash */
                if(f_cdb_tables[tbl_indx].table_stmts[ES_STORE_IN_FLASH_STMT] != NULL)
                {
                    sprintf((char*)query_string, f_cdb_tables[tbl_indx].table_stmts[ES_STORE_IN_FLASH_STMT],
                            ~CDB_PG_STORAGE_BIT_MASK,
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
                            (long long)(((int64_t)serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK),
                            (long long)(((int64_t)(serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&(int64_t)CDB_PG_SERV_INDEX_MASK),
#else
                            ((int)serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK,
                            ((int)(serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK,
#endif
                            CDB_PG_DAYOFFSET_STOREBIT_MASK,
                            (((int)stco_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK),
                            CDB_PG_STORAGE_BIT_MASK,
                            ((primary_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK),
                            CDB_PG_DAY_OFFSET_MASK,
                            ((1 << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK),
                            ((LDCO_EVENT_DBID << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));

                    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Flash storage statement [%s] for [%s] Failed with 0x%x", query_string, db_file_name, status));
                    }
                }
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");
        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Detach [%s] Failed with 0x%x", out_file_name_withprefix, status));
            /* DETACH Database should not fail. Investigate if it fails */
        }
    }

    if (db_handle != NULL)
    {
        status = DBENGINE_API_Close(db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Close db [%s] Failed with 0x%x", out_file_name_withprefix, status));
            /* Close Database should not fail. Investigate if it fails */
        }
    }

    if (DBENGINE_API_STATUS_OK != status)
    {
       /*
        * While accessing the DB file via DBengine, Filesystem prefix is required.
        * This prefix is used by DBengine to identify the filesystem.
        * This prefix will be removed by the DBengine before passing it to BFS APIs.
        * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
        */
        CDB_PG_DeleteFile(out_file_name);
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_UpdateDbFile
 *  Description   : To update the program grid database with the given compressed file
 *
 *  Parameters    : day_index           day for which the database to be updated
 *                  comp_file           bfs file name
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_UpdateDbFile(UBYTE day_index, char *comp_file)
{
    STATUS  status;
    ULONG   uncomp_db_size;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_UpdateDbFile", "update DB [%u] from %s", day_index, comp_file));

    CDB_Lock();

    CDB_PG_CloseDb(FALSE, day_index, day_index+1);

    sprintf((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    CDB_UncompressFile((UBYTE *) comp_file, (UBYTE *) db_file_name, &uncomp_db_size);

    status = CDB_PG_OpenDB(FALSE, day_index, day_index+1);

    /*Everything is fine if enough memory is available*/
    /* Consider the case when memory recovery begins even before the data is loaded from flash*/
    /*THIS CASE IS NOT YET HANDLED: NEED TO HANDLE*/
    for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
    {
        (void)CDB_PG_PrepareTableStmts(day_index, tbl_indx);
    }
    /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
    status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
    status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */

    CDB_Unlock();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_PrepareDbToStore
 *  Description   : To prepare any program grid database file to store into flash.
 *                  As BFS doesnt allow the same file to be opened twice. So
 *                  the db is closed. Then the bfs file is compressed and stored into
 *                  another db file.
 *
 *  Parameters    : day_index               day for which the database
 *                  comp_file               bfs file name in which the db to be stored
 *                  comp_db_size            compressed file length
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_PrepareDbToStore (UBYTE day_index, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char *comp_file, ULONG *comp_db_size)
{
    STATUS  status = NOT_OK;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareDbToStore", "DB to store [%u] in %s", day_index, comp_file));

    CDB_Lock();

    if (f_cdb_pg_config.days_of_ei_to_store >  day_index)
    {
        CDB_PG_CloseDb(FALSE, day_index, day_index+1);

        /* ULive00998002 : EIT files are not stored in flash even after Update task.
         * While accessing the DB file via DBengine, Filesystem prefix is required.
         * This prefix is used by DBengine to identify the filesystem.
         * This prefix will be removed by the DBengine before passing it to BFS APIs.
         * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
         */
        sprintf ((char*)db_file_name, "%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        status = CDB_PG_CopyToTempDatabase(day_index, num_of_serv, storage_bits, db_file_name);

        if(status == OK)
        {
            CDB_CompressFile((UBYTE *) db_file_name, (UBYTE *) comp_file, comp_db_size);
            CDB_PG_DeleteFile(db_file_name);
        }

        status = CDB_PG_OpenDB(FALSE, day_index, day_index+1);

        /*Need to prepare statements only for the number of tables to be considered*/
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            (void)CDB_PG_PrepareTableStmts(day_index, tbl_indx);
        }

        /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */
    }

    CDB_Unlock();

    return status;
}

#ifdef THIRD_PARTY
/*******************************************************************************
 *
 *  Function Name : CDB_PG_PrepareDBToStoreThirdPartyInFlash
 *  Description   : To prepare any program grid database file to store into flash.
 *                  As BFS doesnt allow the same file to be opened twice. So
 *                  the db is closed. Then the bfs file is compressed and stored into
 *                  another db file.
 *
 *  Parameters    : service_list    the filtered service list containing only 3rd party services
                    size            the size of the above list
                    day_index       day for which the database
                    storage_bit     storage bits for the days
 *                  comp_file       bfs file name in which the db to be stored
 *                  comp_db_size    compressed file length
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_PG_PrepareDBToStoreThirdPartyInFlash (SERVICE_REF* service_list, ULONG size,
                                         UBYTE day_index, UBYTE storage_bit[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES],
                                         char *comp_file, ULONG *comp_db_size)
{

    STATUS  status = NOT_OK;
    USHORT tbl_indx = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareDBToStoreThirdPartyInFlash", "DB to store [%u] day", day_index));

    CDB_Lock();
    if (f_cdb_pg_config.days_of_ei_to_store >  day_index)
    {
        CDB_PG_CloseDb(FALSE, day_index, day_index+1);
        sprintf ((char*)db_file_name, "%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        status = CDB_PG_FilterThirdPartyToTempDatabase(service_list,day_index, size, storage_bit, db_file_name);
        if(status == OK)
        {  
            CDB_CompressFile((UBYTE *) db_file_name, (UBYTE *) comp_file, comp_db_size);
        }
        CDB_PG_DeleteFile(db_file_name);

        status = CDB_PG_OpenDB(FALSE, day_index, day_index+1);

        /*Need to prepare statements only for the number of tables to be considered*/
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            (void)CDB_PG_PrepareTableStmts(day_index, tbl_indx);
        }

        /*CQ 1147157:Advanced search in THAI*/
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
        status = DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */
    }
    CDB_Unlock();
	CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareDBToStoreThirdPartyInFlash", "return status %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_FilterThirdPartyToTempDatabase
 *  Description   : The temporary database file created 
 *
 *  Parameters    : service_list   	  the filtered service list containing only 3rd party services
                    size              the size of the above list
                    day_index         day for which the database
                    storage_bit       storage bits for the days
 *                  temp_db_file_name db file name 
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_PG_FilterThirdPartyToTempDatabase(SERVICE_REF* service_list,UBYTE day_index, UBYTE size, UBYTE storage_bit[][CDB_MAX_EIT_SUBTABLES], char* temp_db_file_name)
{

   DBENGINE_API_DbContext* db_handle = NULL;
   DBENGINE_API_Stmt *pStmt;
   char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
   UBYTE query[1024];
   ULONG table = 0;
   ULONG subtable = 0;
   ULONG service_index = 0;
   UBYTE primary_storage_bit ;
   UBYTE stco_storage_bit;
   USHORT main_index = 0;
   SYSTEM_STATUS status = NOT_OK;
   
   CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FilterThirdPartyToTempDatabase", "size is %d for day %d",size, day_index));

   /* When the database file is accessed via DBEngine API, it needs to be prefixed*/
   sprintf ((char*)db_file_name, "%s%s%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_DB_FILE_SYSTEM_PATH, temp_db_file_name);
   status = DBENGINE_API_Open(db_file_name, &db_handle);
   status = UpdateTempProperties(db_handle);
   
   /*Create a table in the temp db*/
   for(table = 0; table < (USHORT)NUM_OF_TABLES; table++)
   {
       sprintf(query, f_cdb_tables[table].table_stmts[ES_CREATE_TABLE]);
       status = DBENGINE_API_Exec(db_handle, query, NULL,NULL,NULL);
       if (DBENGINE_API_STATUS_OK != status)
       {
           CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FilterThirdPartyToTempDatabase", "create table [%u] Failed with 0x%x", day_index, status));
       }
   }

    /*Attach the db to the temp - required to access it to filter out the data*/
    sprintf((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    sprintf((char *)query, "ATTACH '%s' AS MAIN_DB;", db_file_name);

    status = DBENGINE_API_Exec(db_handle, query, NULL,NULL,NULL);

    if (status == DBENGINE_API_STATUS_OK)
    {
        /*Prepare the query statement to filter out the EIT info for 3rd party services from the DB.*/
        sprintf((char*)query,"INSERT INTO " TABLE1_NAME " " "("TABLE1_SYNOPDROPPED_COLS")" " SELECT (ROWID&%d)|:A,"TABLE_WITHOUT_SYNOPSIS " FROM MAIN_DB."TABLE1_NAME" WHERE (ROWID>:B) AND " "(ROWID<:C) AND " "((ROWID&%d=:D) OR ((ROWID&%d=:E) AND (ROWID&%d BETWEEN %d AND %d)));",
                       CDB_PG_THIRD_PARTY_ROW_RESET_MASK,                                              
                       CDB_PG_DAYOFFSET_STOREBIT_MASK,CDB_PG_STORAGE_BIT_MASK,CDB_PG_DAY_OFFSET_MASK,
                       ((1<<CDB_PG_DAY_OFFSET_SHIFT)& CDB_PG_DAY_OFFSET_MASK),
                       ((LDCO_EVENT_DBID<<CDB_PG_DAY_OFFSET_SHIFT)&CDB_PG_DAY_OFFSET_MASK));
		
        status = DBENGINE_API_Prepare(db_handle, (char *)query, 1024, &pStmt, (void*)0);
        /*Get storage bit*/
        subtable = day_index / CDB_DAYS_IN_SUBTABLE;

        for (service_index = 0; service_index < size; service_index++)
        {
            primary_storage_bit =  storage_bit[service_index][subtable];

            if(subtable != 0)
            {
                stco_storage_bit = storage_bit[service_index][subtable-1];
            }
            else
            {
                stco_storage_bit = primary_storage_bit;
            }
            /*Get the service index from the RAM*/
            CDB_CC_GetServiceIndex(&(service_list[service_index]), &main_index);
			
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_PG_FilterThirdPartyToTempDatabase index %d service_list [%d %d %d] main_index %d\n",service_index,service_list[service_index].service_id,service_list[service_index].transport_stream_id,service_list[service_index].original_network_id,main_index));
                                    
            /*A - Shift the filtered service index 21 places - need all the data for this service*/
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            DBENGINE_API_BindInt64(pStmt,FIRST_ELEMENT,(int64_t)service_index<<CDB_PG_SERVICE_INDEX_SHIFT);
#else
            DBENGINE_API_BindInt(pStmt,FIRST_ELEMENT,service_index<<CDB_PG_SERVICE_INDEX_SHIFT);     
#endif
            /*B - set the service index to be filtered */
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            DBENGINE_API_BindInt64(pStmt,SECOND_ELEMENT,((int64_t)main_index<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK);
#else
            DBENGINE_API_BindInt(pStmt,SECOND_ELEMENT,(main_index<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);     
#endif
            /*C - set the service index to be filtered */        
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
            DBENGINE_API_BindInt64(pStmt,THIRD_ELEMENT,((int64_t)(main_index+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & (int64_t)CDB_PG_SERV_INDEX_MASK);
#else
            DBENGINE_API_BindInt(pStmt,THIRD_ELEMENT,((main_index+1)<<CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);        
#endif
            /*D - Shift the crossover storage mask*/
            DBENGINE_API_BindInt(pStmt,FOURTH_ELEMENT,(((int)stco_storage_bit<<CDB_PG_STORAGE_BIT_SHIFT)) & CDB_PG_STORAGE_BIT_MASK);         
            /*E - Shift and set the storage mask*/
            DBENGINE_API_BindInt(pStmt,FIFTH_ELEMENT,(((int)(primary_storage_bit << CDB_PG_STORAGE_BIT_SHIFT)) & CDB_PG_STORAGE_BIT_MASK));     
            /*Execute the query*/
            DBENGINE_API_Step(pStmt);        
            DBENGINE_API_Reset(pStmt);
        }
        
        if (status == DBENGINE_API_STATUS_OK)
        {        
			/*Delete the sqlite statement after use to avoid resource leaks - the sqlite statement should not be used after its deleted.*/
            status = DBENGINE_API_Finalize(pStmt);                         
        }
        /*Detach file from temp*/
        sprintf(query,"DETACH MAIN_DB;");
        status = DBENGINE_API_Exec(db_handle, query, NULL,NULL,NULL);
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FilterThirdPartyToTempDatabase", "Detach status 0x%x",status));
      
    }

    if (db_handle != NULL)
    { 
        status = DBENGINE_API_Close(db_handle);
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FilterThirdPartyToTempDatabase", "Close db status 0x%x",status));     
    }      

    return DBEERR_TO_CDBERR(status); 
}

SYSTEM_STATUS UpdateTempProperties(DBENGINE_API_DbContext* db_handle)
{

    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateTempProperties", "Updating properties"));

    status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateTempProperties", "journal_mode off Failed with 0x%x",status));
    }

    status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateTempProperties", "cache_size Failed with 0x%x",status));
    }
    return status;
}
#endif ////THIRD_PARTY
#endif //EITSC_FLASH_STORAGE

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT

/*******************************************************************************
 *
 *  Function Name : CDB_PG_DropDBOnrequest
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : Size       memory size needs to be freed up from CMI.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_PG_DropDBOnRequest(ULONG size)
{
    BOOLEAN eit_drop = FALSE;
    SYSTEM_STATUS status = NOT_OK;
    USHORT day_index =0;
    ULONG db_size = 0;
    ULONG max_size = 0;
    ULONG max_db_size = 0;
    ULONG required_size = 0;

    day_index = f_cdb_pg_config.days_of_ei_to_store;

    if ( size > (EIT_MAX_CMM_MEM_USAGE  * 1024 ))
    return status;
    
    for(;day_index > 0; day_index --)
    {
        status = CDB_PG_GetDBSize(day_index, &db_size);
        max_size += db_size;
        if (db_size >= max_db_size)
        {
            max_db_size = db_size;
        }
    }

    if ( (max_size  + max_db_size)   <= ( EIT_MAX_CMM_MEM_USAGE   * 1024 ) )
    {
        if(((EIT_MAX_CMM_MEM_USAGE * 1024 ) -( max_size  + max_db_size ) ) < size )
        {
            eit_drop=TRUE;	
            required_size = size - ((EIT_MAX_CMM_MEM_USAGE * 1024 ) -( max_size  + max_db_size ) ); 
        
        }
         else
        {
        eit_drop=FALSE;
        }
    }
    else
    {
        eit_drop = TRUE;
        required_size = size;
    }
    if (eit_drop  == TRUE)
    {
        day_index=f_cdb_pg_config.days_of_ei_to_store;
        max_size =0;
        for(;day_index > 0; day_index --)
        {
            status = CDB_PG_GetDBSize(day_index, &db_size);
            max_size += db_size;
            if (max_size >= required_size)
            {
            break;
            }
        }

        status= CDB_PG_DropDB(day_index);
    }
    else
    {
        status=OK;
    }

}
#endif //ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT

#ifdef ENABLE_CDB_DIAG
 
 /*******************************************************************************
  *
  *  Function Name : CDB_PG_DumpDB
  *  Description   : To dump database stored in the ram fs (BFS) into os file system.
  *
  *  Parameters    : dump_path           path where to dump the db.
 
  *  Changes       : none
  *  Returns       : none
  *
  ******************************************************************************/
 void CDB_PG_DumpDB(UBYTE *dump_path)
 {
     UBYTE db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
     USHORT  day_index;
     USHORT tbl_indx;
 
     CDB_Lock();
 
     /*Close all the databases before dumping*/
     CDB_PG_CloseDb(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);
     CDB_PG_CloseSearchDb(FALSE);
 
     for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
     {
         sprintf((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
         CDB_DumpFile(db_file_name, dump_path);
     }
     sprintf((char*)db_file_name, "%s%s", CDB_DB_FILE_SYSTEM_PATH, SEARCH_DATABASE);
     CDB_DumpFile(db_file_name, dump_path);
 
     /*Reopen all the databases*/
     CDB_PG_OpenDB(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);
 
     for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
     {
         for(tbl_indx = 0; tbl_indx < (USHORT)f_num_of_tables[day_index]; tbl_indx++)
         {
             /*Prepare statements only for the number of tables to be considered in the database */
             CDB_PG_PrepareTableStmts(day_index, tbl_indx);
         }
#if (!defined(ENABLE_LOCALSI_PLUGIN)) || (defined ENABLE_UNICODE_SEARCH_SUPPORT)
         /*CQ 1147157:Advanced search in THAI*/
         DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 2, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
         DBENGINE_API_Create_Function(f_cdb_pg_handle[day_index], LOCAL_CMP_FNC, 3, DBENGINE_API_ENCODING_ANY, NULL, CDB_PG_SearchLikeFunc, 0, 0);
#endif /* ENABLE_LOCALSI_PLUGIN */
     } 
 
     CDB_PG_CreateSearchDatabase(FALSE);
    CDB_Unlock();
}

/*******************************************************************************
 *
 *  Function Name : CDBEventPrintCB
 *  Description   : To print the events of a specific days
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
int CDBEventPrintCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
    {
    GENRE_SCH_GRID_EVENT *pGridEvent;
    UBYTE *evt_namePtr;
    USHORT evt_name_len;
    UBYTE temp_evt_name[CDB_MAX_EVENT_NAME_LENGTH];
    USHORT      serv_index;

    *results += 1;

    pGridEvent  = (GENRE_SCH_GRID_EVENT *)pArg;

    pGridEvent->event_start_time = CDB_PG_GetEndTimeFromRowID(intVal[CDB_SR_ROWID]);
    serv_index  = CDB_PG_GetServiceIndexFromRowID(intVal[CDB_SR_ROWID]);

    pGridEvent->event_id = (USHORT)intVal[CDB_SR_EVENT_ID];

    if (pGridEvent->event_name != NULL)
    {
        evt_name_len = strLen[CDB_SR_EVENT_NAME];
        /* CQ 681237 */
        evt_namePtr = DVBStringUnCompress((UBYTE*)strVal[CDB_SR_EVENT_NAME], temp_evt_name, &evt_name_len);
        (void)CopyDvbStringToBuffer(pGridEvent->event_name, evt_namePtr, evt_name_len, (USHORT)CDB_MAX_EVENT_NAME_LENGTH);
    }

    pGridEvent->event_genre = (intVal[CDB_SR_EVENT_GCRE] >> CDB_GENRE_SHIFT) & 0xFF;
    pGridEvent->event_content = (intVal[CDB_SR_EVENT_GCRE] >> CDB_CONTENT_SHIFT) & 0xFF;
    pGridEvent->event_rating = (intVal[CDB_SR_EVENT_GCRE] >> CDB_RATING_SHIFT) & 0xFF;
    pGridEvent->event_start_day = intVal[CDB_SR_EVENT_START_DAY];

    pGridEvent->event_duration = intVal[CDB_SR_EVENT_DURATION];
    if (pGridEvent->event_start_time >= pGridEvent->event_duration)
    {
        pGridEvent->event_start_time -= pGridEvent->event_duration;
    }
    else
    {
        pGridEvent->event_start_time = END_OF_DAY - ((pGridEvent->event_duration - pGridEvent->event_start_time) % END_OF_DAY);
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBEventPrintCB", "serv %u, event id %u name %s",
        serv_index,
        pGridEvent->event_id,
        pGridEvent->event_name));

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBEventPrintCB", "day %u, start time %u duration %u",
        pGridEvent->event_start_day,
        pGridEvent->event_start_time,
        pGridEvent->event_duration));

    return 0;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_PrintDayEvents
 *  Description   : To print the events of a specific days
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_PG_PrintDayEvents (UBYTE day_index, void *argv, cdb_ct_callback callBack)
{
    int lwResults = 0;
    DBENGINE_API_Stmt *sel;

    CDB_Lock();

    if (DBENGINE_API_Prepare(f_cdb_pg_handle[day_index],
            "SELECT ROWID, * FROM evttbl_0;",
            -1,
            &sel,
            (void *)0) == OK)
    {
        CDBQueryExecute(sel, argv, &lwResults, callBack);
        DBENGINE_API_Finalize(sel);
    }

    CDB_Unlock();
}

#endif /* ENABLE_CDB_DIAG */

#if defined(CDB_ENABLE_ROW_PRINTS)
/*******************************************************************************
 *
 *  Function Name : CDB_PG_PrintResultRows
 *  Description   : Remove the service from table, Discard is common for all schema's.
 *                  In future if schema changes, corresponding functions has to be written
 *  Parameters    : serv_index          Index of the serv ref internal to CDB.
 *                  start_day           Start day of the subtable, say day 0 for subtable
 *                                      0-3 or day 4 for subtable 4-7.
 *                  end_day             End day of the subtable, say day 3 for subtable
 *                                      0-3 or day 7 for subtable 4-7.
 *                  start_date          Start date of the first event for the subtable.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_PrintResultRows(char* fname,int argc, char **strVal, int *strLen, int *intVal)
{
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, fname, "%d | %d | ENLen:%d | %d | %d | %d | ESLen:%d \n",
            intVal[CDB_SR_ROWID],
            intVal[CDB_SR_EVENT_ID],
            strLen[CDB_SR_EVENT_NAME],
            intVal[CDB_SR_EVENT_GCRE],
            intVal[CDB_SR_EVENT_START_DAY],
            intVal[CDB_SR_EVENT_DURATION],
            strLen[CDB_SR_EVENT_SYNOPSIS]));
}
#endif



#ifdef ENHANCED_DB_CRID_SEARCH
/*******************************************************************************
 *
 *  Function Name : CDB_PG_ImmediateSeriesSearchCB
 *  Description   : This function parse the result data and store in structure CR_EVENT_DATA .
 *  Changes       : none
 *  Returns       : None
 *
 ******************************************************************************/
static int CDB_PG_ImmediateSeriesSearchCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
{
    CR_EVENT_DATA   cr_ev_data = {0,};
    IMM_SERIES_CDB_REQUEST_ITEM *request_item = (IMM_SERIES_CDB_REQUEST_ITEM*)pArg;
    USHORT sref_index = 0;
    SERVICE_REF serv_ref = {0};
    USHORT exp_date = 0;
    NDS_TIME nds_time = {0};
    USHORT servindex = CDB_INVALID_ID;
    UBYTE dbid;
    UBYTE   storage_bit;
    UBYTE serv_cur_store_bit;
    USHORT subtable_indx = 0;

    servindex = ((intVal[CDB_CR_ROWID]) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = ((intVal[CDB_CR_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = ((intVal[CDB_CR_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
    subtable_indx = request_item->db_indx;

    if((dbid == STCO_EVENT_DBID) && (subtable_indx > 0))
    {
        /*subtable crossover data is always stored in the first database of next subtable with
        the storage bit of the subtable data belongs to*/
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx -1, &serv_cur_store_bit);
    }
    else
    {
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx, &serv_cur_store_bit);
    }
    /*Decide on whether this result is the primary data or secondary data.
    If it is primary data, include this in search result otherwise discard*/
    if(storage_bit == serv_cur_store_bit)
    {
        nds_time.mutc = CDB_PG_GetEndTimeFromRowID(intVal[CDB_CR_ROWID]); /* end time */
        nds_time.mjd = (USHORT)intVal[CDB_CR_EVENT_START_DAY];
        cr_ev_data.duration = (XULONG)intVal[CDB_CR_EVENT_DURATION];

        if (nds_time.mutc >= cr_ev_data.duration)
        {
            nds_time.mutc -= cr_ev_data.duration;
        }
        else
        {
            nds_time.mutc = END_OF_DAY - ((cr_ev_data.duration - nds_time.mutc) % END_OF_DAY);
        }

        cr_ev_data.start_time.time = ConvertNdsTimeToTimeStamp(&nds_time);
        cr_ev_data.start_time.milli = 0;

        cr_ev_data.event_id = (USHORT)intVal[CDB_CR_EVENT_ID];
        sref_index = CDB_PG_GetServiceIndexFromRowID(intVal[CDB_CR_ROWID]);
        /* Query CDB controller for filling in the service reference for this index*/
        CDB_CCI_GetServiceRefForServIndex(sref_index, &serv_ref);
        cr_ev_data.service_id = serv_ref.service_id;
        cr_ev_data.transport_stream_id = serv_ref.transport_stream_id;
        cr_ev_data.original_network_id = serv_ref.original_network_id;

        cr_ev_data.ucrid =(ULONG)intVal[CDB_CR_EVENT_UCRID_ID];
        exp_date = (ULONG)intVal[CDB_CR_EVENT_UCRID_ID_EXP];
        cr_ev_data.upid_exp_time.time = ConvertExpiryDateToXTime(exp_date);
        cr_ev_data.upid_exp_time.milli = 0;

        cr_ev_data.series_id = (USHORT)intVal[CDB_CR_EVENT_CRID_ID];
        exp_date = (ULONG)intVal[CDB_CR_EVENT_CRID_ID_EXP];
        cr_ev_data.exp_time.time = ConvertExpiryDateToXTime(exp_date);
        cr_ev_data.exp_time.milli = 0;

        /* Calling CRID function SearchEventForMatches . To add the matching crid Event*/
        request_item->DoSeariesEventMatches(cr_ev_data,request_item->request_item.type);
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ImmediateSeriesSearchCB", " Even_id %d,Serv_id %d,tranp_id %d,NW_id %d,start_time %u,duration %d,sereis_id %d,exp_time %u ",
                  cr_ev_data.event_id,
                  cr_ev_data.service_id,
                  cr_ev_data.transport_stream_id,
                  cr_ev_data.original_network_id,
                  cr_ev_data.start_time.time,
                  cr_ev_data.duration,
                  cr_ev_data.series_id,
                  cr_ev_data.exp_time.time));

        *results = (*results) + 1;
    }
    return (int)OK;
}


static SYSTEM_STATUS BindSeriesInfo(DBENGINE_API_Stmt   *stmt,
                                    int                 crid_id,
                                    int                 res_limit)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    status = DBENGINE_API_BindInt(stmt, FIRST_ELEMENT, crid_id);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "BindSeriesInfo", "DBENGINE_API_BindInt[%u] Failed with 0x%x", crid_id, status));
    }

    status = DBENGINE_API_BindInt(stmt, SECOND_ELEMENT, res_limit);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "BindSeriesInfo", "DBENGINE_API_BindInt [%u] Failed with 0x%x", res_limit, status));
    }
    return status;
}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
static void CDB_PG_BuildPeriodicCSERSearchStmt(SRS_REQUEST_ITEM    *request_item,
                                                int                 res_limit,
                                                USHORT              *day_index,
                                                char                *query_buffer)
{
    NDS_TIME            current_time = {0};
    NDS_TIME            prime_time_start = {0};
    NDS_TIME            prime_time_end = {0};
    USHORT              service_index = 0;

    /* Get Prime Time Start in UTC */
    ConvertTimeStampToNdsTime(request_item->start_time, &prime_time_start);
    APIConvertLocalTimeToUtcTime(&prime_time_start);

    /* Get Prime Time End in UTC */
    ConvertTimeStampToNdsTime(request_item->start_time + request_item->duration,
                            &prime_time_end);
    APIConvertLocalTimeToUtcTime(&prime_time_end);

    /* Get Current Time in UTC */
    APIGetUtcNdsCurrentTime(&current_time);

    /* Get the service index for the serv_ref */
    CDB_CC_GetServiceIndex(&request_item->service, &service_index);

    if ((*day_index == 0) && (prime_time_start.mutc < prime_time_end.mutc))
    {
        if (prime_time_end.mutc < current_time.mutc)
        {
            // Prime time window is completed expired for current day.
            *day_index = 1;
        }
        else if (prime_time_start.mutc < current_time.mutc)
        {
            // Prime time start window is expired partially for current day.
            prime_time_start.mutc = current_time.mutc;
        }
    }

    if (prime_time_start.mutc < prime_time_end.mutc)
    {
        PT_CONDITION_SAME_DAY(query_buffer,
                    service_index,
                    prime_time_start.mutc,
                    (prime_time_start.mutc - request_item->start_guard_duration),
                    (prime_time_end.mutc + request_item->end_guard_duration),
                    prime_time_end.mutc,
                    res_limit);
    }
    else
    {
        PT_CONDITION_NEXT_DAY(query_buffer,
                    service_index,
                    prime_time_start.mutc,
                    (prime_time_start.mutc - request_item->start_guard_duration),
                    (SECONDS_FOR_24_HOURS + request_item->end_guard_duration),
                    SECONDS_FOR_24_HOURS,
                    (prime_time_end.mutc - request_item->end_guard_duration),
                    prime_time_end.mutc,
                    res_limit);
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : CDB_PG_ImmediateSearchSeries
 *  Description   : This function cecute the CDB query to fetch the all data matching with series id .Passed in IMM_SERIES_CDB_REQUEST_ITEM
 *  Parameters    : series_cdb_request_item
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_ImmediateSearchSeries(IMM_SERIES_CDB_REQUEST_ITEM *series_cdb_request_item)
{
    USHORT day_index = 0;
    USHORT tbl_indx = (USHORT)TABLE1;
    int res_limit = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    char query_buffer[1024] = {0};
#endif
    CDB_SERIES_INFO series_result = {0};

    if(series_cdb_request_item == NULL)
    {
        return NOT_OK;
    }

    res_limit = series_cdb_request_item->total_result;

    for(day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
    {
        series_result.num_result = 0;
        series_cdb_request_item->db_indx = day_index / 4;

        CDB_Lock();

        if ((CR_S_CRID == series_cdb_request_item->request_item.type) &&
            (f_pg_search_series_stmt[day_index][tbl_indx] != NULL))
        {
            status = BindSeriesInfo(f_pg_search_series_stmt[day_index][tbl_indx],
                            ((int)series_cdb_request_item->request_item.crid_id),
                            res_limit);
            if (DBENGINE_API_STATUS_OK == status)
            {
                status = CDBQueryExecute(f_pg_search_series_stmt[day_index][tbl_indx], series_cdb_request_item, &series_result.num_result, CDB_PG_ImmediateSeriesSearchCB);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ImmediateSearchSeries", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
                }
            }
        }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        else if (CR_CSER_CRID == series_cdb_request_item->request_item.type)
        {
            CDB_PG_BuildPeriodicCSERSearchStmt(&series_cdb_request_item->request_item,
                                             res_limit,&day_index, query_buffer);

            series_result.req_type = CDB_SERIES_SEARCH_TYPE_IMMEDIATE;
            series_result.type.immediate = series_cdb_request_item;
            status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_buffer, CDB_PG_PeriodicSeriesSearchCB,&series_result,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_ImmediateSearchSeries", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
            }
        }
#endif
        res_limit -= series_result.num_result;

        CDB_Unlock();

        if (res_limit <= 0)
        {
            /* CRID Task is limiting the matched crid result to MAX_MATCHING_EVENTS.
               Hence breaking the search if result count has reach to same value*/
            break;
        }
    }
    
    return OK;
 }

/*******************************************************************************
 *
 *  Function Name : CDB_PG_PeriodicSeriesSearchCB
 *  Description   : This function parse the result data and store in structure CR_EVENT_DATA .
 *  Changes       : none
 *  Returns       : None
 *
 ******************************************************************************/
static int CDB_PG_PeriodicSeriesSearchCB(void *pArg, int argc, char **argv, char **azColName)
{
    CR_EVENT_DATA   cr_ev_data = {0,};
    CDB_SERIES_INFO *series_result = (CDB_SERIES_INFO *)pArg;
    USHORT sref_index = 0;
    SERVICE_REF serv_ref = {0};
    USHORT exp_date = 0;
    NDS_TIME nds_time = {0};
    USHORT servindex = CDB_INVALID_ID;
    UBYTE dbid;
    UBYTE   storage_bit;
    UBYTE serv_cur_store_bit;
    USHORT subtable_indx = (series_result->req_type == CDB_SERIES_SEARCH_TYPE_IMMEDIATE) ?
                ((IMM_SERIES_CDB_REQUEST_ITEM *)(series_result->type.immediate))->db_indx :
                ((PERIODIC_SERIES_CDB_REQUEST_ITEM *)(series_result->type.periodic))->db_indx;

    argc = argc;
    azColName = azColName;

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    servindex = ((atoll(argv[CDB_SR_ROWID])) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = (atoll(argv[CDB_SR_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = (atoll(argv[CDB_SR_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
#else
    servindex = ((atoi(argv[CDB_SR_ROWID])) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = (atoi(argv[CDB_SR_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = (atoi(argv[CDB_SR_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
#endif

    if((dbid == STCO_EVENT_DBID) && (subtable_indx > 0))
    {
        /*subtable crossover data is always stored in the first database of next subtable with
        the storage bit of the subtable data belongs to*/
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx -1, &serv_cur_store_bit);
    }
    else
    {
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx, &serv_cur_store_bit);
    }
    /*Decide on whether this result is the primary data or secondary data.
    If it is primary data, include this in search result otherwise discard*/
    if(storage_bit == serv_cur_store_bit)
    {
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
        nds_time.mutc = CDB_PG_GetEndTimeFromRowID(atoll(argv[CDB_CR_ROWID])); /* end time */
#else
        nds_time.mutc = CDB_PG_GetEndTimeFromRowID(atoi(argv[CDB_CR_ROWID])); /* end time */
#endif
        nds_time.mjd = (USHORT)atoi(argv[CDB_CR_EVENT_START_DAY]);
        cr_ev_data.duration = (XULONG)atoi(argv[CDB_CR_EVENT_DURATION]);
        
        if (nds_time.mutc >= cr_ev_data.duration)
        {
            nds_time.mutc -= cr_ev_data.duration;
        }
        else
        {
            nds_time.mutc = END_OF_DAY - ((cr_ev_data.duration - nds_time.mutc) % END_OF_DAY);
        }
        
        cr_ev_data.start_time.time = ConvertNdsTimeToTimeStamp(&nds_time);
        cr_ev_data.start_time.milli = 0;
        cr_ev_data.event_id = (USHORT)atoi(argv[CDB_CR_EVENT_ID]);
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
        sref_index = CDB_PG_GetServiceIndexFromRowID(atoll(argv[CDB_CR_ROWID]));
#else
        sref_index = CDB_PG_GetServiceIndexFromRowID(atoi(argv[CDB_CR_ROWID]));
#endif
        /* Query CDB controller for filling in the service reference for this index*/
        CDB_CCI_GetServiceRefForServIndex(sref_index, &serv_ref);
        cr_ev_data.service_id = serv_ref.service_id;
        cr_ev_data.transport_stream_id = serv_ref.transport_stream_id;
        cr_ev_data.original_network_id = serv_ref.original_network_id;
        if (argv[CDB_CR_EVENT_UCRID_ID])
        {
           cr_ev_data.ucrid =(ULONG)atoi(argv[CDB_CR_EVENT_UCRID_ID]);
        }
        if (argv[CDB_CR_EVENT_UCRID_ID_EXP])
        {
           exp_date = (ULONG)atoi(argv[CDB_CR_EVENT_UCRID_ID_EXP]);
           cr_ev_data.upid_exp_time.time = ConvertExpiryDateToXTime(exp_date);
           cr_ev_data.upid_exp_time.milli = 0;
        }

        if(argv[CDB_CR_EVENT_CRID_ID])
        {
        cr_ev_data.series_id = (USHORT)atoi(argv[CDB_CR_EVENT_CRID_ID]);
        }

        if(argv[CDB_CR_EVENT_CRID_ID_EXP])
        {
        exp_date = (ULONG)atoi(argv[CDB_CR_EVENT_CRID_ID_EXP]);
        }
        cr_ev_data.exp_time.time = ConvertExpiryDateToXTime(exp_date);
        cr_ev_data.exp_time.milli = 0;
         /* Calling CRID function SearchEventForMatches . To add the matching crid Event*/
        if (series_result->req_type == CDB_SERIES_SEARCH_TYPE_IMMEDIATE)
        {
            ((IMM_SERIES_CDB_REQUEST_ITEM *)(series_result->type.immediate))->DoSeariesEventMatches(cr_ev_data,
                    ((IMM_SERIES_CDB_REQUEST_ITEM *)(series_result->type.immediate))->request_item.type);
        }
        else
        {
            ((PERIODIC_SERIES_CDB_REQUEST_ITEM *)(series_result->type.periodic))->DoSeariesEventMatches(cr_ev_data,
                    ((PERIODIC_SERIES_CDB_REQUEST_ITEM *)(series_result->type.periodic))->request_item[0].type);
        }
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PeriodicSeriesSearchCB", " Even_id %d,Serv_id %d,tranp_id %d,NW_id %d,start_time %u,duration %d,sereis_id %d,exp_time %u ",
                 cr_ev_data.event_id,
                 cr_ev_data.service_id,
                 cr_ev_data.transport_stream_id,
                 cr_ev_data.original_network_id,
                 cr_ev_data.start_time.time,
                 cr_ev_data.duration,
                 cr_ev_data.series_id,
                 cr_ev_data.exp_time.time));

        ++series_result->num_result;
    }
    return (int)OK;
}


/*****************************************************************************************************************************
 *
 *  Function Name : CDB_PG_BuildPeriodicSeriesSearchStmt
 *  Description   : This function build the CDB Query dynamically, depend upon the number of crid present in the structure 
 *                  crid_cdb_request_item .
 *  Parameters    : crid_cdb_request_item      It contain all the Series crid id for which statment has to be build.
 *                  res_limit                  It will limit the number of result
 *                  stmt                       This is out parmeter. It contain the built query statement
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************************************************************/
static void CDB_PG_BuildPeriodicSeriesSearchStmt(PERIODIC_SERIES_CDB_REQUEST_ITEM *crid_cdb_request_item,int res_limit,char *stmt)
{
    int chars_counts = 0;
    int crid_count = 0;

    chars_counts = sprintf((char *)stmt, "SELECT " EXTENDED_SERIES_SEARCH_RESULT_COLUMN " FROM " TABLE1_NAME " WHERE (");
    stmt += chars_counts;
    for(crid_count = 0; crid_count < crid_cdb_request_item->number_of_crid; crid_count++)
    {
        chars_counts = sprintf((char *)stmt, "(evttbl_0.e_crid_id=%ld)",crid_cdb_request_item->request_item[crid_count].crid_id);
        stmt += chars_counts;

        /* Append OR clause ifmore than one crid */
        if ((crid_count + 1) < crid_cdb_request_item->number_of_crid)
        {
            chars_counts = sprintf((char *)stmt, " OR ");
            stmt += chars_counts;
        }
    }
    chars_counts = sprintf((char *)stmt, ") LIMIT %d;",res_limit);
}

/*****************************************************************************************************************************
 *
 *  Function Name : CDB_PG_PeriodicSeriesSearch
 *  Description   : This function will execute the CDB query and make a call to callback functio with search result
 *  Parameters    : crid_cdb_request_item      It contain all the Series crid id for which statment has to be build.
 *                  res_limit                  It will limit the number of result
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************************************************************/
static STATUS CDB_PG_PeriodicSeriesSearch(PERIODIC_SERIES_CDB_REQUEST_ITEM *crid_cdb_request_item)
{
    USHORT day_index = crid_cdb_request_item->day_index;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_buffer[1024] = {0};
    int res_limit;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    int crid_count = 0;
#endif
    CDB_SERIES_INFO series_result = {0};

    res_limit = crid_cdb_request_item->limit;
    crid_cdb_request_item->db_indx = day_index / 4;

    series_result.req_type = CDB_SERIES_SEARCH_TYPE_PERIODIC;
    series_result.type.periodic = crid_cdb_request_item;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    if (crid_cdb_request_item->number_of_crid > 0 &&
            crid_cdb_request_item->request_item[0].type == CR_CSER_CRID)
    {
        for(crid_count = 0; crid_count < crid_cdb_request_item->number_of_crid; crid_count++)
        {
            series_result.num_result = 0;
            /* PT events will be searched form DAY 0 to PT_PERIODIC_SEARCH_MAX_DAYS until  res_limit reached */
            for(day_index = 0; day_index < PT_PERIODIC_SEARCH_MAX_DAYS && res_limit > 0; day_index++)
            {
                CDB_PG_BuildPeriodicCSERSearchStmt(&crid_cdb_request_item->request_item[crid_count],
                                                res_limit,&day_index, query_buffer);
                if (DBENGINE_API_STATUS_OK == status)
                {
                    CDB_Lock();
                    status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_buffer, CDB_PG_PeriodicSeriesSearchCB,&series_result,NULL);
                    CDB_Unlock();

                    res_limit -= series_result.num_result;
                }
            }
        }
    }
    else
#endif
    {
        CDB_PG_BuildPeriodicSeriesSearchStmt(crid_cdb_request_item,res_limit,query_buffer);
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PeriodicSeriesSearch", "Search query :[%s]", query_buffer));

        CDB_Lock();
        status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_buffer, CDB_PG_PeriodicSeriesSearchCB,&series_result,NULL);
        CDB_Unlock();
    }
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PeriodicSeriesSearch", "status of Search query = %d", status ));
    return OK;
}


#ifdef XPUSH_USED
/*******************************************************************************
 *
 *  Function Name : CDB_PG_PushSearchCB
 *  Description   : This function parse the result data and store in structure CR_EVENT_DATA and send to CRID task to Report to XTV .
 *  Changes       : none
 *  Returns       : None
 *
 ******************************************************************************/
static int CDB_PG_PushSearchCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
{
    CR_EVENT_DATA cr_ev_data = {0,};
    UBYTE ex_info[255] = {0,};
    USHORT length = 0;
    PUSH_CDB_REQUEST_ITEM *request_item = (PUSH_CDB_REQUEST_ITEM*)pArg;
    USHORT sref_index = 0;
    SERVICE_REF serv_ref = {0,};
    USHORT exp_date = 0;
    NDS_TIME nds_time = {0};
    USHORT servindex = CDB_INVALID_ID;
    UBYTE dbid;
    UBYTE   storage_bit;
    UBYTE serv_cur_store_bit;
    USHORT subtable_indx = 0;

    servindex = ((intVal[CDB_CR_PUSH_ROWID]) & CDB_PG_SERV_INDEX_MASK) >> CDB_PG_SERVICE_INDEX_SHIFT;
    dbid = ((intVal[CDB_CR_PUSH_ROWID]) & CDB_PG_DAY_OFFSET_MASK) >> CDB_PG_DAY_OFFSET_SHIFT;
    storage_bit = ((intVal[CDB_CR_PUSH_ROWID]) & CDB_PG_STORAGE_BIT_MASK) >> CDB_PG_STORAGE_BIT_SHIFT;
    subtable_indx = request_item->db_indx;

    if((dbid == STCO_EVENT_DBID) && (subtable_indx > 0))
    {
        /*subtable crossover data is always stored in the first database of next subtable with
        the storage bit of the subtable data belongs to*/
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx -1, &serv_cur_store_bit);
    }
    else
    {
    
        CDB_CC_GetPrimaryDataBit(servindex, subtable_indx, &serv_cur_store_bit);
    }
    /*Decide on whether this result is the primary data or secondary data.
    If it is primary data, include this in search result otherwise discard*/
    if(storage_bit == serv_cur_store_bit)
    {
        if(strLen[CDB_CR_PUSH_EVENT_TYPEDATA] > 0)
        {
            nds_time.mutc = CDB_PG_GetEndTimeFromRowID(intVal[CDB_CR_PUSH_ROWID]); /* end time */
            nds_time.mjd = (USHORT)intVal[CDB_CR_PUSH_EVENT_START_DAY];
            cr_ev_data.duration = (XULONG)intVal[CDB_CR_PUSH_EVENT_DURATION];
            if (nds_time.mutc >= cr_ev_data.duration)
            {
                nds_time.mutc -= cr_ev_data.duration;
            }
            else
            {
                nds_time.mutc = END_OF_DAY - ((cr_ev_data.duration - nds_time.mutc) % END_OF_DAY);
            }
            cr_ev_data.start_time.time = ConvertNdsTimeToTimeStamp(&nds_time);
            cr_ev_data.start_time.milli = 0;
            
            cr_ev_data.event_id = (USHORT)intVal[CDB_CR_PUSH_EVENT_ID];
            sref_index = CDB_PG_GetServiceIndexFromRowID(intVal[CDB_CR_PUSH_ROWID]);
            /* Query CDB controller for filling in the service reference for this index*/
            CDB_CCI_GetServiceRefForServIndex(sref_index, &serv_ref);
            cr_ev_data.service_id = serv_ref.service_id;
            cr_ev_data.transport_stream_id = serv_ref.transport_stream_id;
            cr_ev_data.original_network_id = serv_ref.original_network_id;
            
            cr_ev_data.ucrid =(ULONG)intVal[CDB_CR_PUSH_EVENT_UCRID_ID];
            exp_date = (ULONG)intVal[CDB_CR_PUSH_EVENT_UCRID_ID_EXP];
            cr_ev_data.upid_exp_time.time = ConvertExpiryDateToXTime(exp_date);
            cr_ev_data.upid_exp_time.milli = 0;
      
            memcpy(ex_info, strVal[CDB_CR_PUSH_EVENT_TYPEDATA], strLen[CDB_CR_PUSH_EVENT_TYPEDATA]);
            ex_info[strLen[CDB_CR_PUSH_EVENT_TYPEDATA]] = '\0';
            length = strLen[CDB_CR_PUSH_EVENT_TYPEDATA];
      
            /* Calling CRID function CheckPushCrid . To add the push Event*/
            request_item->DoPushCridCheck(ex_info,cr_ev_data,length);
    
            *results = (*results) + 1;
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PushSearchCB", " Event_id %d,Serv_id %d,tranp_id %d,NW_id %d,start_time %u,duration %d ,ucrid %d",
                      cr_ev_data.event_id,
                      cr_ev_data.service_id,
                      cr_ev_data.transport_stream_id,
                      cr_ev_data.original_network_id,
                      cr_ev_data.start_time.time,
                      cr_ev_data.duration,
                      cr_ev_data.ucrid));
        }/* END if(strLen[CDB_CR_PUSH_EVENT_TYPEDATA] > 0)*/

    }

    return (int)OK;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_SearchPushEvent
 *  Description   : This function execute the CDB query to fetch the all data matching with push mask
 *                   for Immediate search it will execute for 6 hour schdule and for periodic search. 
 *                   It will execute in 24 hour schdule 
 *  Parameters    : push_cdb_requestItem
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_SearchPushEvent(PUSH_CDB_REQUEST_ITEM *push_cdb_request_item)
{
    USHORT day_index = 0;
    USHORT tbl_indx = 0;
    int lwResults = 0;
    int res_limit;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    tbl_indx = (USHORT)TABLE1;
    if(push_cdb_request_item == NULL)
    {
        return (int)NOT_OK;
    }
    
    res_limit = push_cdb_request_item->total_result;
    day_index = push_cdb_request_item->day_index;
    push_cdb_request_item->db_indx = day_index / 4;
   
    CDB_Lock();
    if(f_pg_search_push_stmt[day_index][tbl_indx] != NULL)
    {
        status = DBENGINE_API_BindInt(f_pg_search_push_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)PUSH_MASK));
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchPushEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_search_push_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)PUSH_MASK));
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchPushEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_search_push_stmt[day_index][tbl_indx], THIRD_ELEMENT, ((int)res_limit));
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchPushEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
        }
        
        status = CDBQueryExecute(f_pg_search_push_stmt[day_index][tbl_indx], push_cdb_request_item, &lwResults, CDB_PG_PushSearchCB);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_SearchPushEvent", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
        }
    }
    CDB_Unlock();

    return (int)OK;
}
#endif /* #ifdef XPUSH_USED*/
#endif /* ENHANCED_DB_CRID_SEARCH*/


