/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service Queries for DB
*  File Name            : service_query.c
*  Author               : Devendhiran Subbaiah
*  Originated           : 05-May-2015
*
*  Description          : Provides DB queries for service.
*
******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "ucos.h"

/* CMCF Includes */
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "rtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "appbase.h"
#include "favourites.h"
#include "blocked.h"
#include "profile.h"
#include "storage.h"
#include "autofav.h"
#include "transportstream.h"
#include "dvbsim.h"
#include "onsim.h"
#include "servicequery.h"

/* DB includes */
#include "dp_api.h"
#include "dp_common.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db.h"
#include "service_onsdb.h"
#include "service_onsutil.h"
#include "db_util.h"
#include "service_api.h"
#include "dp_internal.h"
#include "dp_db_service.h"
#include "sqlite3.h"
#include "service_db_cfg.h"
#include "blocked_query.h"
#include "favorite_query.h"
#include "dbutil.h"
#include "dbsadapter.h"
#include "pkn_internal.h"
#include "service_query.h"
#include "pkn_query.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Debug section */
#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_DBG(params)         //printf("service_query.c %d> ", __LINE__); printf params; printf("\n");
#define EPGE_ERROR_DBG(params)   //printf("service_query.c %d> <ERROR> ", __LINE__); printf params; printf("\n");

/* Macros section */
#define MAX_QUERY_SIZE                  (512)
#define MAX_SERVICES                    (0xFFFF)
#define MAX_DB_STRING_LENGTH            (256)

#define SQL_STMT_PRAGMA_READ_UNCOMMITTED \
            "PRAGMA read_uncommitted=true;"

#define SQL_STMT_PRAGMA_READ_UNCOMMITTED_SERVICE_DB \
            "PRAGMA db_service.read_uncommitted=true;"

#define SQL_STMT_PRAGMA_CACHE_SIZE_DEFAULT \
            "PRAGMA cache_size=100;"

#define SQL_STMT_PRAGMA_JOURNAL_MODE_OFF \
            "PRAGMA journal_mode=OFF;"

#define SQL_STMT_PRAGMA_SYNCHRONOUS_OFF \
            "PRAGMA synchronous=OFF;"
#define SQL_COLLATE_NOCASE    "COLLATE NOCASE "

/* To get the first bit set from LSB */
#define GET_FIRST_BIT_SET_IN_INT(X)     ((X) ^ ((X) & ((X) - 1)))
/* To reset the first bit set from LSB */
#define RESET_FIRST_BIT_SET(X)          ((X) &= ((X) - 1))

#define GET_FIRST_DELIVERY_MASK_SET(X) GET_FIRST_BIT_SET_IN_INT((X))
#define RESET_FIRST_DELIVERY_MASK_SET(X) RESET_FIRST_BIT_SET((X))

/* SQL statments for ServiceListManager Table */
#define PREPARE_DB_NAME_QUERY(sql_query) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, "%s%s%s",\
             DP_DB_FOLDER_PATH, SLM_DB_NAME, DP_DB_EXTENSION);

#define PREPARE_SERVICE_TABLE_ATTACH_STMT(sql_query) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
            "ATTACH DATABASE '%s%s%s' as db_service", \
            DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);

/* SQL statments for ServiceList Table */
#define GET_SQL_STMT_CREATE_SERVICE_LIST(sql_query, id) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        SQL_CREATE_TABLE TABLE_SERVICE_LIST"%u "\
            "(RecPos INTEGER PRIMARY KEY AUTOINCREMENT, " \
            "ServiceTriplet INTEGER, LCN INTEGER, IsMarked INTEGER);", id);

#define GET_SQL_STMT_INSERT_INTO_SERVICE_LIST(sql_query, id) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        SQL_INSERT_INTO TABLE_SERVICE_LIST"%u (LCN,ServiceTriplet) VALUES (:A,:B);",id);

#define GET_SQL_STMT_GET_LIST_SIZE(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        SQL_SELECT "COUNT(*),MAX(RecPos) FROM "TABLE_SERVICE_LIST"%u WHERE LCN!=:A;", id);

#define GET_SQL_STMT_GET_RECPOS_FROM_LCN(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        "SELECT RecPos FROM "TABLE_SERVICE_LIST"%u WHERE LCN=:A LIMIT 1", id);

#define GET_SQL_STMT_GET_RECPOS_FROM_TRIPLET(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        "SELECT RecPos FROM "TABLE_SERVICE_LIST"%u WHERE ServiceTriplet=:A", id);

#define GET_SQL_STMT_GET_LIST_ITEM(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        "SELECT LCN, ServiceTriplet FROM "TABLE_SERVICE_LIST"%u WHERE RecPos=:A", id);

#define GET_SQL_STMT_GET_LIST_ALL_ITEMS(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        "SELECT LCN, ServiceTriplet FROM "TABLE_SERVICE_LIST"%u WHERE LCN!=:A;",id);

#define GET_SQL_STMT_UPDATE_ITEM_IN_SERVICE_LIST(sql_query, id)  \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "UPDATE "TABLE_SERVICE_LIST"%u SET LCN=:A, ServiceTriplet=:B WHERE RecPos=:C;", id);

#define GET_SQL_STMT_DECREMENT_REC_POS(sql_query, id) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "UPDATE "TABLE_SERVICE_LIST"%u SET RecPos=RecPos-1 WHERE RecPos>:A AND RecPos<=:B;", id);

#define GET_SQL_STMT_UPDATE_REC_POS(sql_query, id) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "UPDATE "TABLE_SERVICE_LIST"%u SET RecPos=:A WHERE RecPos=:B;", id);

#define GET_SQL_STMT_DELETE_ALL_ITEMS_IN_SERVICE_LIST(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "DELETE FROM "TABLE_SERVICE_LIST"%u;", id);

#define GET_SQL_STMT_DELETE_ITEM_IN_SERVICE_LIST(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "DELETE FROM "TABLE_SERVICE_LIST"%u WHERE RecPos=:A;", id);

#define GET_SQL_STMT_RESET_SERVICE_LIST_SEQUENCE(sql_query, id) \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        "UPDATE SQLITE_SEQUENCE SET SEQ=:A WHERE NAME=\""TABLE_SERVICE_LIST"%u\"", id);

#define GET_SQL_STMT_INSERT_INTO_SERVICE_LIST_BY_FILTER(sql_query, id, filter)  \
        snprintf((char *)sql_query, MAX_QUERY_STRING_LENGTH,\
        "INSERT INTO "TABLE_SERVICE_LIST"%u (ServiceTriplet, LCN) %s;", id, filter);

#define GET_SQL_STMT_INSERT_INTO_SERVICE_LIST_SORTED_BY_FILTER(sql_query, id, filter) \
        snprintf((char *)sql_query, MAX_QUERY_STRING_LENGTH,\
        "INSERT INTO "TABLE_SERVICE_LIST"%u (ServiceTriplet, LCN) "\
            "SELECT "SERVICE_COL_TRIPLET","SERVICE_COL_LCN" FROM (%s);", id, filter);

#define GET_SQL_STMT_GET_MISSING_SERVICE(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE, \
        SQL_SELECT SERVICE_COL_TRIPLET"," \
            SERVICE_COL_LCN"," \
            SERVICE_COL_DISPLAY_ORDER"," \
            SERVICE_COL_FLAGS","\
            SERVICE_COL_DESC_INDEX","\
            SERVICE_COL_DELIVERY_TYPE" FROM "TABLE_SERVICE" WHERE "SERVICE_COL_LCN">=:A AND "\
            ""SERVICE_COL_LCN"<:B AND "SERVICE_COL_LCN" NOT IN (SELECT LCN FROM "TABLE_SERVICE_LIST"%u "\
            "WHERE LCN>=:A AND LCN<:B);", id);

/* Selecting all scanned services to store excluding invalid service type */
#define GET_SQL_STMT_ADD_ALL_SCANNED_ITEMS_IN_SERVICE_LIST(sql_query, id)   \
        snprintf((char *)sql_query, MAX_QUERY_SIZE,\
        SQL_INSERT_INTO TABLE_SERVICE_LIST"%u (LCN,ServiceTriplet)" \
        SQL_SELECT SERVICE_COL_LCN","SERVICE_COL_TRIPLET" FROM "TABLE_SERVICE \
        " WHERE "SERVICE_COL_FLAGS"&"GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_SCAN)">0"\
        " AND "SERVICE_COL_FLAGS"&"GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_PERSIST_SERVICE)"=0"\
        " AND "SERVICE_COL_TYPE" != 0 LIMIT "\
        GET_STRING_FROM_INTEGER(EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)";", id);

#define SQL_STMT_DELIVERY_TYPE_CONDITION \
        "("SERVICE_COL_DELIVERY_TYPE"&%u)=%u"

#ifdef FEATURE_VWS_SUPPORT
#define STRING_SEARCH_FROM_START    "((removeDvbPref("SERVICE_COL_NAME"))"" Like \"%s%%\")"
#else
/* The above query string("((removeDvbPref("SERVICE_COL_NAME"))"" Like \"%s%%\")") itself
 * can be used for all projects, but needs to tested once then ifdef(FEATURE_VWS_SUPPORT) can be removed  */
#define STRING_SEARCH_FROM_START    SERVICE_COL_NAME" Like \"_%s%%\""
/* Added _ to ignore the language code */
#endif /* FEATURE_VWS_SUPPORT */

#define STRING_SEARCH_BETWEEN       SERVICE_COL_NAME" Like \"%%%s%%\""

#define STRING_SEARCH_FROM_END      SERVICE_COL_NAME" Like \"%%%s\""

/* "Service.s_LCN IS NULL" added to return the FAVORITE/BLOCKED service
 * when service not present from SERVICE table */
#define SQL_STMT_SERVICE_START_NUMBER \
        "("TABLE_SERVICE"."SERVICE_COL_LCN">=%lu OR "TABLE_SERVICE"."SERVICE_COL_LCN" IS NULL)"

#define SQL_STMT_SERVICE_END_NUMBER \
        "("TABLE_SERVICE"."SERVICE_COL_LCN"<=%lu OR "TABLE_SERVICE"."SERVICE_COL_LCN" IS NULL)"

typedef enum _PREPARE_STM_INDEX
{
    PREPARE_STM_CREATE_SERVICE_INDEX_LIST           = 0,
    PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT  = 1,
    PREPARE_STM_MAX                                 = 2
} PREPARE_STM_INDEX;

/* Caching structure for the Service List table select queries filter */
typedef struct _SL_STATEMENTS
{
    sqlite3_stmt        *sqlite_statement;
    BOOLEAN             is_bind_done;
    BOOLEAN             is_valid_cache; // This will be set when data in cache
    union
    {
        USHORT          rec_pos;
        USHORT          channel_number;
        sqlite_int64    service_triplet;
    } data;
} SL_STATEMENTS;

/**********************Static members section******************/
sqlite3 *g_slm_db_handle = 0;

/* ServiceList select/update statments per list */
static SL_STATEMENTS f_sl_select_stmts[EPGE_MAX_EPG_SERVICE_LIST][SL_STATEMENT_SELECT_MAX];
static sqlite3_stmt *f_sl_update_stmts[EPGE_MAX_EPG_SERVICE_LIST][SL_STATEMENT_UPDATE_TYPE_MAX] = {{NULL}};

/* SLM cache data per list */
static SLM_RECORD f_slm_info[EPGE_MAX_EPG_SERVICE_LIST];

/*
 * Statement holding the previous service list returned by
 * SERVICEQUERY_GetServiceRefList()
 */
static sqlite3_stmt *f_service_prepare_stmts[PREPARE_STM_MAX] = {NULL};
static SERVICE_INDEX_LIST_FILTER f_service_index_list_filter = {{0}};

static USHORT f_num_entry_committed = 0;
static USHORT f_no_of_entry_to_be_committed = NO_OF_TRANSACTION_TO_BE_COMMITED;


/*********************Static function declaration**************/
static STATUS OpenSLMDb(sqlite3 **db_handle, BOOLEAN attach_service_db);

static STATUS ApplyDbProperties(sqlite3 **db_handle,
                                BOOLEAN service_db_attached);

static void GetServiceListSelectStatement(
                                UBYTE                     list_id,
                                SL_STATEMENT_SELECT_TYPE  statement_type,
                                SL_STATEMENTS             **sl_statement);

static sqlite3_stmt *GetServiceListUpdateStatement(
                            UBYTE                       list_id,
                            SL_STATEMENT_UPDATE_TYPE    statement_type);

static STATUS AllocateQuery(_in_ UBYTE              filter_count,
                            _out_ COMPOSITE_FILTER  **comp_filter,
                            _out_ UBYTE             **filter_string);

static void DeAllocateQuery(_in_out_ COMPOSITE_FILTER **comp_filter,
                            _in_out_ UBYTE **filter_string);

static STATUS UpdateListEntry(_in_ EPG_SERVICE_LIST *serv_list,
        _in_ UBYTE *filter_string, _in_ UBYTE ref_count, _in_ UBYTE user_id);

static STATUS UpdateServiceList(_in_ UBYTE          list_id,
                                _in_ UBYTE          *filter_string,
                                _in_ BOOLEAN        is_manual_list,
                                _out_ USHORT        *list_size,
                                _out_ USHORT        *list_valid_size,
                                _in_ COLUMN_TYPE     sort_column,
                                _in_ UBYTE          *invalid_fav_sql_stmt);

static STATUS InsertIntoServiceList(_in_ UBYTE          list_id,
                                    _in_ UBYTE          *filter_string,
                                    _in_ COLUMN_TYPE     sort_column);

static STATUS UpdateSLM(_in_ UBYTE                      *filter_string,
                        _in_ UBYTE                      fav_user_id,
                        _in_out_ EPG_SERVICE_LIST       *serv_list,
                        _out_ EPG_SERVICE_LIST_STATUS   *list_status,
                        _in_ COLUMN_TYPE                sort_column,
                        _in_ UBYTE                      *fav_filter_string);

static void ProcessServiceFilter(
                        _in_ EPG_SERVICE_LIST_FILTER *service_filter,
                        _in_ DB_TABLE_TYPE           from,
                        _in_ BOOLEAN                 genre_exclude,
                        _out_ UBYTE                  *where,
                        _out_ UBYTE                  *fav_user_id,
                        _out_ ULONG                  *system_flags);

static void FormTheBasicQuery(_in_ EPG_SERVICE_LIST_FILTER  *list_filter,
                              _in_ SQL_STATMENT             *sql_statment);

static void GeneralToSQL(_in_ ULONG         net_type,
                         _out_ SQL_STATMENT *sql_statment);

static void OtherNWSourceToSQL(_in_ ULONG           other_nw_source_mask,
                               _in_ ULONG           list_type,
                               _in_ ULONG           list_sub_type,
                               _out_ SQL_STATMENT   *sql_statment);

static void BlockedToSQL(_in_ ULONG         net_type,
                         _in_ ULONG         list_type,
                         _in_ ULONG         list_sub_type,
                         _out_ SQL_STATMENT *sql_statment);

static void FavoriteToSQL(_in_ ULONG            net_type,
                          _in_ ULONG            list_type,
                          _in_ ULONG            list_sub_type,
                          _out_ SQL_STATMENT    *sql_statment);

static void FillAutoList(_in_ ULONG         list_sub_type,
                         _in_ ULONG         net_type,
                         _in_ DB_TABLE_TYPE table_type,
                         _out_ SQL_STATMENT *sql_statment);

static void FillManualList(_in_ ULONG           list_sub_type,
                           _in_ ULONG           net_type,
                           _out_ SQL_STATMENT   *sql_statment);

static void FillUniqueList(_in_ ULONG           list_sub_type,
                           _in_ ULONG           net_type,
                           _out_ SQL_STATMENT   *sql_statment);

static void ProcessCommonServiceGenre(EPG_SERVICE_LIST_FILTER   *service_filter,
                                      SQL_STATMENT              *sql_statment,
                                      UBYTE                     *filter_string,
                                      USHORT                    *query_index,
                                      UBYTE                     *columns);

static void ServiceMaskToSQL(_in_ ULONG serv_type_mask, _out_ UBYTE *sql_query);

static void ServiceStartNoToSQL(_in_ ULONG start_chan_num,
        _out_ UBYTE *sql_query);

static void ServiceEndNoToSQL(_in_ ULONG end_chan_num, _out_ UBYTE *sql_query);

static void GenreToSQL(_in_ DVB_SERVICE_GENRE_INFO  *service_genre_info,
                       _in_ DB_TABLE_TYPE           table_type,
                       _in_ BOOLEAN                 exclude_flag,
                       _out_ UBYTE                  *sql_query);

static void RadioGroupToSQL(_out_ UBYTE *sql_query);

static void FavouriteGroupToSQL(_in_ UBYTE *fav_user_id,
        _in_ ULONG list_type, _in_ ULONG list_sub_type,
        _out_ UBYTE *sql_query);

static void EITInfoToSQL(_in_ ULONG eit_info, _out_ ULONG *system_flags);

static void EPGInfoToSQL(_in_ ULONG epg_info_bits, _out_ UBYTE *sql_query);

static void StringSearchToSQL(_in_ USHORT string_search_criteria,
        _in_ UBYTE *search_string, _out_ UBYTE *sql_query);

static void UserListSourceToSQL(_in_ ULONG user_list_source,
        _in_ ULONG user_mask, _out_ UBYTE *sql_query);

static void CATypeToSQL(_in_ ULONG ca_type_mask,
                        _in_ UBYTE *sql_query,
                        _out_ ULONG *system_flags);

static void CriteriaFlagToSQL(_in_ ULONG service_criteria_flags,
                _out_ ULONG *system_flags);

static void DeliveryTypeToSQL(_in_ ULONG    delivery_type_mask,
                              _in_ UBYTE    *sql_query);

static char *GetTableName(_in_ DB_TABLE_TYPE table_type);

static char *GetJoinTypeString(_in_ TABLE_JOIN_TYPE join_type);

static char *GetOnQueryString(_in_ DB_TABLE_TYPE table_type);

static void SelectColumns(_in_ DB_TABLE_TYPE    table_type,
                          _in_ COLUMN_TYPE      sort_column,
                          _out_ UBYTE           *columns);

static void GetSortColumn(_in_ UBYTE                list_category,
                          _in_ LIST_SORT_CRITERIA   *criteria,
                          _out_ DB_TABLE_TYPE       *table_type,
                          _out_ COLUMN_TYPE         *col_type);

static void GetColumnName(_in_ DB_TABLE_TYPE   table_type,
                          _in_ COLUMN_TYPE     col_type,
                          _out_ UBYTE          *column_name);

static STATUS PrepareServiceIndexListStatement(
                         _in_ DBS_DB_SERVICE_TYPE db_service_type,
                         _in_ EPG_SERVICE_LIST_FILTER *epg_serv_filter,
                         _in_ LIST_SORT_CRITERIA *sort_criteria,
                         _in_out_ UBYTE *sql_query);

static STATUS ResetServiceListStatements(void);

static int GetServiceTripletListCallback(DVB_SERVICE_REF_LIST *serv_list,
        int argc, char** argv, char** azColName);

static STATUS CommitFavorite(UBYTE  list_id, const UBYTE user_id);

static STATUS CommitBlock(UBYTE list_id);

static STATUS CommitOtherNetworkStored(UBYTE list_id);

static STATUS UpdateAutoFavouriteList(_in_ const UBYTE list_id,
                                      _in_ const UBYTE user_id,
                                      _in_ NVRAM_FAVORITE_CHANNEL *fav_channels);

static STATUS UpdateManualFavouriteList(_in_ const UBYTE  list_id,
                                        _in_ const UBYTE user_id,
                                        _in_ NVRAM_FAVORITE_CHANNEL *fav_channels);

static void FormInvalidFavQuery(
                            _in_ COLUMN_TYPE     sort_column,
                            _in_ SQL_STATMENT   *invalid_fav_sql_stmt,
                            _out_ UBYTE *        fav_filter_string);

static void SatelliteTypeToSQL(
                            _in_ NETWORK_ID_FILTER_INFO nw_id_info,
                            _out_ UBYTE *sql_query);

static STATUS FormatFilterStr(_in_ EPG_SERVICE_LIST     *serv_list,
                              _in_ LIST_SORT_CRITERIA   *criteria,
                              _out_ UBYTE				*filter,
                              _out_ UBYTE				*fav_filter_string,
                              _out_ COLUMN_TYPE     	*sort_column,
                              _out_ UBYTE				*fav_user_id);

/* To get the filter Delivery type passed from user for creating service list */
static SERVICE_DELIVERY_TYPE GetDeliveryTypeFromServiceListFilter(_in_ UBYTE list_id);

static void removeDvbPref(sqlite3_context *context,
   int argc, sqlite3_value **argv);

/*********************Function declaration*********************/
STATUS SERVICEQUERY_InitServiceListManager(void)
{
    STATUS  status = ERROR;
    USHORT  loop_var = 0;

    status = sqlite3_enable_shared_cache(TRUE);
    EPGE_DBG(("SERVICEQUERY_InitServiceListManager: sqlite3_enable_shared_cache: "
            "status[%d]", status));

    status = OpenSLMDb(&g_slm_db_handle, TRUE);
    EPGE_DBG(("SERVICEQUERY_InitServiceListManager: OpenSLMDb: status[%d]", status));

    sqlite3_create_function(g_slm_db_handle, "removeDvbPref", 1, SQLITE_ANY, NULL,
        removeDvbPref, NULL, NULL);

    /* Initialize to default */
    memset(f_sl_select_stmts, 0x00,
        EPGE_MAX_EPG_SERVICE_LIST * SL_STATEMENT_SELECT_MAX * sizeof(SL_STATEMENTS));

    memset(f_slm_info, 0x00, EPGE_MAX_EPG_SERVICE_LIST * sizeof(SLM_RECORD));
    for (loop_var = 0; loop_var < EPGE_MAX_EPG_SERVICE_LIST; loop_var ++)
    {
        f_slm_info[loop_var].list_id = loop_var;
    }
    return status;
}

static USHORT GetNumberOfFilteredListsAllocated(_in_ UBYTE list_category,
    _in_ UBYTE general_list_type)
{
    USHORT num_of_allocated_lists = 0;
    UBYTE list_index = 0;

    for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
    {
        if ((TRUE == f_slm_info[list_index].is_list_in_use) &&
            ((list_category == f_slm_info[list_index].list_category) ||
            ((general_list_type & SERVICEQUERY_GetFilteredGeneralListType(f_slm_info[list_index].list_id)) > 0)))
        {
            num_of_allocated_lists ++;
        }
    }

    return num_of_allocated_lists;
}

STATUS SERVICEQUERY_GetSLMInfo(SLM_STATEMENT_SELECT_TYPE   statement_type,
                               SLM_RECORD                  *slm_record)
{
    STATUS  status = ERROR;
    UBYTE   list_index = 0;

    switch (statement_type)
    {
        case SLM_STATEMENT_SELECT_FREE_ENTRY:
        {
            for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
            {
                if (FALSE == f_slm_info[list_index].is_list_in_use)
                {
                    slm_record->list_id = list_index;
                    status = OK;
                    break;
                }
            }
        }
            break;

        case SLM_STATEMENT_SELECT_ENTRY_BY_ID:
        {
            for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
            {
                if (slm_record->list_id == f_slm_info[list_index].list_id)
                {
                    *slm_record = f_slm_info[list_index];
                    status = OK;
                    break;
                }
            }
        }
            break;

        case SLM_STATEMENT_SELECT_ENTRY_BY_FILTER:
        {
            for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
            {
                if ((NULL != f_slm_info[list_index].service_filter) &&
					(slm_record->filter_count == f_slm_info[list_index].filter_count) &&
                    (0 == memcmp(slm_record->service_filter, f_slm_info[list_index].service_filter,
                    	(sizeof(EPG_SERVICE_LIST_FILTER) * (slm_record->filter_count)))) )
                {
                    *slm_record = f_slm_info[list_index];
                    status = OK;
		            EPGE_DBG(("SERVICEQUERY_GetSLMInfo: NOT_ERROR[0x%x]", slm_record->service_filter));
                    break;
                }
            }
        }
            break;

        default:
        {
            EPGE_DBG(("SERVICEQUERY_GetSLMInfo: ERROR[%d]", statement_type));
        }
            break;
    }
    EPGE_DBG(("SERVICEQUERY_GetSLMInfo: status[%d] statement_type[%d]",
                status, statement_type));
    return status;
}

STATUS SERVICEQUERY_UpdateSLMTable(SLM_RECORD *slm_record)
{
    UBYTE   *filter = NULL;
    USHORT  filter_len = 0;
    SLM_RECORD slm_loc_rec = {0};

    EPGE_DBG(("SERVICEQUERY_UpdateSLMTable "));

    /* Update the Service filter if changed */
    if ((NULL != slm_record->service_filter) &&
        (f_slm_info[slm_record->list_id].service_filter != slm_record->service_filter))
    {
        /* Release the memory allocated for the existing filter */
        if (NULL != f_slm_info[slm_record->list_id].service_filter)
        {
            DP_Free(f_slm_info[slm_record->list_id].service_filter);
            f_slm_info[slm_record->list_id].service_filter = NULL;
        }

        /* Allocate memory and store the filter string */
        if ((NULL == f_slm_info[slm_record->list_id].service_filter) &&
            (0 != slm_record->filter_count))
        {
            filter_len = sizeof(EPG_SERVICE_LIST_FILTER) * (slm_record->filter_count);
            filter = DP_Malloc(filter_len);

            if (NULL != filter)
            {
                memset(filter, 0x00, filter_len);
                memcpy(filter, slm_record->service_filter, filter_len);
                f_slm_info[slm_record->list_id].service_filter = (EPG_SERVICE_LIST_FILTER *)filter;
                EPGE_DBG(("SERVICEQUERY_UpdateSLMTable: update_filter: %p", filter));
            }
        }
    }

    if (0 == slm_record->list_refcount)
    {
        EPGE_DBG(("SERVICEQUERY_UpdateSLMTable: update_filter: %p",
            f_slm_info[slm_record->list_id].service_filter));

        if (NULL != f_slm_info[slm_record->list_id].service_filter)
        {
            DP_Free(f_slm_info[slm_record->list_id].service_filter);
            f_slm_info[slm_record->list_id].service_filter = NULL;
        }
    }

    /* Taking the local copy of filter string allocated */
    slm_loc_rec = f_slm_info[slm_record->list_id];

    /* Updating the latest SLM information received */
    f_slm_info[slm_record->list_id] = *slm_record;
    f_slm_info[slm_record->list_id].service_filter = slm_loc_rec.service_filter;

    return OK;
}

STATUS SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_TYPE statement_type,
                                   SL_GET_DATA              *get_data)
{
    STATUS          status = ERROR;
    int             sql_status = SQLITE_OK;
    SL_STATEMENTS   *sl_statement = NULL;
    sqlite3_stmt    *sql_stmt = NULL;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetServiceInfo"));

    GetServiceListSelectStatement(get_data->list_id, statement_type, &sl_statement);
    sql_stmt = sl_statement->sqlite_statement;
    if (NULL != sql_stmt)
    {
        switch (statement_type)
        {
            case SL_STATEMENT_SELECT_ITEM:
            {
                get_data->channel_number = 0U;
                get_data->service_triplet = INVALID_SERVICE_TRIPLET;

                if ((sl_statement->is_valid_cache == FALSE) ||
                    (sl_statement->data.rec_pos != get_data->rec_pos))
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: New request, "
                            "rec_pos[%d %d]", sl_statement->data.rec_pos,
                            get_data->rec_pos));

                    sl_statement->data.rec_pos = get_data->rec_pos;

                    DP_SQLITE3_RESET(sql_stmt);

                    sqlite3_bind_int(sql_stmt, 1, get_data->rec_pos);

                    sql_status = sqlite3_step(sql_stmt);
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: "
                            "status[%d]", sql_status));
                    if (SQLITE_ROW == sql_status)
                    {
                        status = OK;
                        sl_statement->is_valid_cache = TRUE;
                    }
                    else
                    {
                        DP_SQLITE3_RESET(sql_stmt);
                        sl_statement->data.rec_pos = 0;
                        sl_statement->is_valid_cache = FALSE;
                    }
                }
                else
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Same request, "
                            "rec_pos:[%d]", get_data->rec_pos));
                    status = OK;
                }
                if (OK == status)
                {
                    get_data->channel_number = sqlite3_column_int(sql_stmt, 0);
                    get_data->service_triplet = sqlite3_column_int64(sql_stmt, 1);

                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: ch_no: [%d] "
                            "triplet[%llu]", get_data->channel_number,
                            get_data->service_triplet));
                }
            }
                break;

            case SL_STATEMENT_SELECT_ALL_ITEMS:
            {
                /*
                 * Bind once and fetch till the result ends.
                 * Caller of this statement will be called till last result
                 * so that statment gets reset.
                 */
                if (FALSE == sl_statement->is_bind_done)
                {
                    sqlite3_bind_int(sql_stmt, 1, get_data->channel_number);
                    sl_statement->is_bind_done = TRUE;
                }

                /* Initialize to default */
                get_data->channel_number = 0U;
                get_data->service_triplet = INVALID_SERVICE_TRIPLET;

                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: "
                            "status[%d]", sql_status));
                if (SQLITE_ROW == sql_status)
                {
                    status = OK;
                    get_data->channel_number = sqlite3_column_int(sql_stmt, 0);
                    get_data->service_triplet = sqlite3_column_int64(sql_stmt, 1);
                }
                else
                {
                    status = ERROR;
                    DP_SQLITE3_RESET(sql_stmt);
                    sl_statement->is_bind_done = FALSE;
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Select all item resetted"));
                }
            }
                break;

            case SL_STATEMENT_SELECT_RECPOS_FROM_LCN:
            {
                /* Initialize to default */
                get_data->service_index = 0;

                if ((sl_statement->is_valid_cache == FALSE) ||
                    (sl_statement->data.channel_number != get_data->channel_number))
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: New request, "
                            "ch_no[%d %d]", sl_statement->data.channel_number,
                            get_data->channel_number));

                    sl_statement->data.channel_number = get_data->channel_number;

                    DP_SQLITE3_RESET(sql_stmt);

                    sqlite3_bind_int(sql_stmt, 1, get_data->channel_number);
                    sql_status = sqlite3_step(sql_stmt);
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: status[%d]", sql_status));
                    if (SQLITE_ROW == sql_status)
                    {
                        status = OK;
                        sl_statement->is_valid_cache = TRUE;
                    }
                    else if (SQLITE_DONE == sql_status)
                    {
                        DP_SQLITE3_RESET(sql_stmt);
                        sl_statement->data.channel_number = 0;
                        sl_statement->is_valid_cache = FALSE;
                    }
                }
                else
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Same request, "
                            "ch_no:[%d]", get_data->channel_number));
                    status = OK;
                }
                if (OK == status)
                {
                    get_data->service_index = sqlite3_column_int(sql_stmt, 0) - 1; // -1 is to get index from Rec pos
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Index[%d]",
                        get_data->service_index));
                }
            }
                break;

            case SL_STATEMENT_SELECT_RECPOS_FROM_TRIPLET:
            {
                /* Initialize to default */
                get_data->service_index = 0;

                if ((sl_statement->is_valid_cache == FALSE) ||
                    (sl_statement->data.service_triplet != get_data->service_triplet))
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: New request, "
                            "triplet[%llu %llu]",
                            sl_statement->data.service_triplet,
                            get_data->service_triplet));

                    sl_statement->data.service_triplet = get_data->service_triplet;

                    DP_SQLITE3_RESET(sql_stmt);

                    sqlite3_bind_int64(sql_stmt, 1, get_data->service_triplet);
                    sql_status = sqlite3_step(sql_stmt);
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: "
                            "status[%d]", sql_status));
                    if (SQLITE_ROW == sql_status)
                    {
                        status = OK;
                        sl_statement->is_valid_cache = TRUE;
                    }
                    else if (SQLITE_DONE == sql_status)
                    {
                        DP_SQLITE3_RESET(sql_stmt);
                        sl_statement->data.service_triplet = INVALID_SERVICE_TRIPLET;
                        sl_statement->is_valid_cache = FALSE;
                    }
                }
                else
                {
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Same request, "
                            "triplet:[%llu]", get_data->service_triplet));
                    status = OK;
                }
                if (OK == status)
                {
                    get_data->service_index = sqlite3_column_int(sql_stmt, 0) - 1; // -1 is to get index from Rec pos
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Index[%d]",
                        get_data->service_index));
                }
            }
                break;

            case SL_STATEMENT_SELECT_LIST_SIZE:
            {
                /* Initialize to default */
                get_data->list_size = 0;

                sqlite3_bind_int(sql_stmt, 1, get_data->channel_number);
                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_ROW == sql_status)
                {
                    get_data->list_size = sqlite3_column_int(sql_stmt, 0);
                    get_data->rec_pos = sqlite3_column_int(sql_stmt, 1); // Position of last item
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_SELECT_MISSING_SERVICE:
            {
                /*
                 * Bind once and fetch till the result ends.
                 * Caller of this statement will be called till last result
                 * so that statment gets reset.
                 */
                if (FALSE == sl_statement->is_bind_done)
                {
                    sqlite3_bind_int(sql_stmt, 1, get_data->rec_pos); // Start index
                    sqlite3_bind_int(sql_stmt, 2, get_data->channel_number);
                    sl_statement->is_bind_done = TRUE;
                }
                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_GetServiceInfo: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_ROW == sql_status)
                {
                    status = OK;
                    get_data->service_triplet = sqlite3_column_int64(sql_stmt, 0);
                    get_data->channel_number = sqlite3_column_int(sql_stmt, 1);
                    get_data->display_order = sqlite3_column_int(sql_stmt, 2);
                    get_data->system_flags = sqlite3_column_int(sql_stmt, 3);
                    get_data->service_index = sqlite3_column_int(sql_stmt, 4);
                    get_data->delivery_type = sqlite3_column_int(sql_stmt, 5);
                }
                else
                {
                    status = ERROR;
                    DP_SQLITE3_RESET(sql_stmt);
                    sl_statement->is_bind_done = FALSE;
                    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: Select all item resetted"));
                }
            }
                break;

            default:
            {
                EPGE_DBG(("SERVICEQUERY_GetServiceInfo: <ERROR> "
                        "statement_type: %d", statement_type));
                status = ERROR;
            }
                break;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SERVICEQUERY_GetServiceInfo: Failed to get "
                "statement: %d", statement_type));
    }
    EPGE_DBG(("SERVICEQUERY_GetServiceInfo: status: %d list_id: %d "
            "statement_type: %d", status, get_data->list_id, statement_type));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetServiceInfo"));
    return status;
}

STATUS SERVICEQUERY_UpdateSLTable(SL_STATEMENT_UPDATE_TYPE    statement_type,
                                  SL_UPDATE_DATA              *update_data)
{
    STATUS          status = ERROR;
    int             sql_status = SQLITE_OK;
    sqlite3_stmt    *sql_stmt = GetServiceListUpdateStatement(
                                    update_data->list_id, statement_type);
    if (NULL != sql_stmt)
    {
        /* Resetting the cached data before updating to the table */
        ResetServiceListStatements();

        /* Transaction is not required for table creation */
        if ((SL_STATEMENT_UPDATE_TYPE_CREATE_LIST != statement_type) &&
            (SL_STATEMENT_UPDATE_TYPE_MAX != statement_type))
        {
            SERVICEQUERY_BeginTransaction();
        }

        switch (statement_type)
        {
            case SL_STATEMENT_UPDATE_TYPE_ADD_SERVICE:
            {
                sqlite3_bind_int(sql_stmt, 1, update_data->channel_number);
                sqlite3_bind_int64(sql_stmt, 2, update_data->service_triplet);

                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE:
            {
                sqlite3_bind_int(sql_stmt, 1, update_data->channel_number);
                sqlite3_bind_int64(sql_stmt, 2, update_data->service_triplet);
                sqlite3_bind_int(sql_stmt, 3, update_data->rec_pos_from);

                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_DELETE_SERVICE:
            case SL_STATEMENT_UPDATE_TYPE_RESET_RECPOS:
            {
                sqlite3_bind_int(sql_stmt, 1, update_data->rec_pos_from);

                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS:
            case SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS:
            {
                sqlite3_bind_int(sql_stmt, 1, update_data->rec_pos_from);
                sqlite3_bind_int(sql_stmt, 2, update_data->rec_pos_to);

                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_CREATE_LIST:
            {
                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_REMOVE_ALL_ENTRY:
            {
                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_ADD_ALL_SERVICE:
            {
                sql_status = sqlite3_step(sql_stmt);
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: sqlite3_step: "
                    "status[%d]", sql_status));
                if (SQLITE_DONE == sql_status)
                {
                    status = OK;
                }
                DP_SQLITE3_RESET(sql_stmt);
            }
                break;

            default:
            {
                EPGE_DBG(("SERVICEQUERY_UpdateSLTable: <ERROR> "
                        "statement_type: %d", statement_type));
            }
                break;
        }
        SERVICEQUERY_CommitTransaction(FALSE);
    }
    else
    {
        EPGE_ERROR_DBG(("SERVICEQUERY_UpdateSLTable: Failed to get "
                "statement: %d", statement_type));
    }
    EPGE_DBG(("SERVICEQUERY_UpdateSLTable: status: %d list_id: %d "
            "statement_type: %d", status, update_data->list_id, statement_type));
    return status;
}

STATUS SERVICEQUERY_GetEPGServiceList(_in_out_ EPG_SERVICE_LIST     *serv_list,
                                      _out_ EPG_SERVICE_LIST_STATUS *list_status,
                                      _in_ LIST_SORT_CRITERIA       *criteria)
{
    STATUS                  status = OK;
    UBYTE                   *filter_string = NULL;
    UBYTE                   *fav_filter_string = NULL;
    COLUMN_TYPE             sort_column = COLUMN_TYPE_INVALID;
    UBYTE                   fav_user_id = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetEPGServiceList"));
    EPGE_DBG(("SERVICEQUERY_GetEPGServiceList: "));

    do
    {
        if ((NULL == serv_list) || (NULL == list_status) || (NULL == criteria))
        {
            status = ERROR;
            break;
        }

        /* 1. Allocating memory for filter string which is going to be used
         * to create service list in sqlite db 'SLM.db' */
        filter_string = DP_Malloc(MAX_QUERY_STRING_LENGTH);

        if (NULL == filter_string)
        {
            status = ERROR;
            break;
        }

        memset(filter_string, 0x00, MAX_QUERY_STRING_LENGTH);

        /* 2. Allocating memory for favorite filter string for getting the invalid favourite services,
         * which will be used only in case of 'favourite services' requested along with GENERAL service list
         *
         * As the invalid favorite needs to be in bottom of the service list, this query being maintained seperately
         */
        fav_filter_string = DP_Malloc(MAX_QUERY_STRING_LENGTH);

        if (NULL == fav_filter_string)
        {
            status = ERROR;
            break;
        }

        memset(fav_filter_string, 0x00, MAX_QUERY_STRING_LENGTH);

        /* 3. Forming the sqlite query based on the filters passed by application */
        status = FormatFilterStr(serv_list, criteria,
                    filter_string, fav_filter_string,
                    &sort_column, &fav_user_id);

        if (OK == status)
        {
            /* 4. Creating the service list from the formed sqlite query */
            status = UpdateSLM(filter_string,
                               fav_user_id,
                               serv_list,
                               list_status,
                               sort_column,
                               fav_filter_string);
        }
    }while (FALSE);

    EPGE_DBG(("SERVICEQUERY_GetEPGServiceList: status[%d] list_id[%d] category[%d] "
        "type[%d] sub_type[%d] list_counter[%d] list_size[%d] num_valid_service[%d]",
        status, serv_list->list_id, serv_list->list_category, serv_list->list_type,
        serv_list->list_sub_type, serv_list->list_counter,
        serv_list->list_size, serv_list->num_valid_service));

    /* 5. Freeing up the local resources */
    if (NULL != filter_string)
    {
        DP_Free(filter_string);
    }

    if (NULL != fav_filter_string)
    {
        DP_Free(fav_filter_string);
    }

    EPGE_EXIT_DBG(("SERVICEQUERY_GetEPGServiceList"));
    return status;
}

STATUS SERVICEQUERY_GetServiceRefList(
            _in_ DVB_SERVICE_FILTER *serv_list_filter,
            _in_ DVB_SERVICE_REF    *serv_ref_list,
            _in_out_ USHORT         *serv_ref_list_size)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    sqlite3                 *db_handle = NULL;
    UBYTE                   *err_msg = 0;
    UBYTE                   *sql_query = NULL;
    UBYTE                   *where = NULL;
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
    DVB_SERVICE_REF_LIST    srv_list = {0};
    ULONG                   system_flags = 0U;
    USHORT                  query_length = 0;
    UBYTE                   fav_user_id = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetServiceRefList"));

    if ((NULL != serv_list_filter) && (NULL != serv_ref_list)
            && (NULL != serv_ref_list_size))
    {
        sql_query = DP_Malloc(MAX_WHERE_QUERY_LENGTH);
        where = DP_Malloc(MAX_WHERE_QUERY_LENGTH);
        if ((NULL != sql_query) && (NULL != where))
        {
            memset(sql_query, 0x00, MAX_WHERE_QUERY_LENGTH);
            memset(where, 0x00, MAX_WHERE_QUERY_LENGTH);

            SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter(
                serv_list_filter, &epg_serv_filter);

            ProcessServiceFilter(&epg_serv_filter,
                    DB_TABLE_TYPE_SERVICE,
                    FALSE,
                    where,
                    &fav_user_id,
                    &system_flags);

            if (where[0] != '\0')
            {
                query_length = snprintf((char *)sql_query, MAX_WHERE_QUERY_LENGTH,
                        "SELECT "SERVICE_COL_TRIPLET" From "TABLE_SERVICE" WHERE %s"sqlAND
                        "("SERVICE_COL_FLAGS"&%lu)=%lu", where, system_flags, system_flags);
            }
            else
            {
                query_length = APIStrnCpy((UBYTE *)sql_query,
                    (UBYTE *)"SELECT "SERVICE_COL_TRIPLET" FROM "TABLE_SERVICE";",
                    MAX_WHERE_QUERY_LENGTH);
            }

            srv_list.serv_ref_list = serv_ref_list;
            srv_list.max_service = *serv_ref_list_size;

            int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
            if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
            {
                status = sqlite3_exec(db_handle,
                            (char *)sql_query,
                            (void *)GetServiceTripletListCallback,
                            &srv_list,
                            (char **)&err_msg);
                EPGE_DBG(("SERVICEQUERY_GetServiceRefList: sqlite3_exec: status[%d] "
                        "sql[%s] Err[%s]", status, sql_query, err_msg));
                if (err_msg)
                {
                    sqlite3_free(err_msg);
                }

                DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
            }

            if (OK == status)
            {
                EPGE_DBG(("SERVICEQUERY_GetServiceRefList: index[%d] max[%d]",
                    srv_list.current_index, srv_list.max_service));
                if (srv_list.current_index != srv_list.max_service)
                {
                    *serv_ref_list_size = srv_list.current_index;
                }
            }
        }

        if (NULL != sql_query)
        {
            DP_Free(sql_query);
        }
        if (NULL != where)
        {
            DP_Free(where);
        }
    }
    EPGE_EXIT_DBG(("SERVICEQUERY_GetServiceRefList"));
    return status;
}

STATUS SERVICEQUERY_GetServiceIndexList(
            _in_ DBS_DB_SERVICE_TYPE        db_service_type,
            _in_ EPG_SERVICE_LIST_FILTER    *epg_serv_filter,
            _in_ LIST_SORT_CRITERIA         *sort_criteria,
            _in_out_ DBS_FILTERED_LIST      *filtered_list)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    sqlite3_stmt    *sql_stmt = NULL;
    UBYTE           *sql_query = NULL;
    UBYTE           *sql_count_query = NULL;
    USHORT          result_index = 0;
    BOOLEAN         filter_changed = FALSE;

    EPGE_ENTRY_DBG(("SERVICEQUERY_GetServiceIndexList"));
    EPGE_DBG(("SERVICEQUERY_GetServiceIndexList:"));

    if ((NULL != epg_serv_filter) && (NULL != sort_criteria)
            && (NULL != filtered_list))
    {
        if ((NULL == f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST]) ||
             (0 != memcmp(&f_service_index_list_filter.serv_filter,
                    epg_serv_filter, sizeof(EPG_SERVICE_LIST_FILTER))) ||
             (0 != memcmp(&f_service_index_list_filter.sort_criteria,
                    sort_criteria, sizeof(LIST_SORT_CRITERIA))))
        {
            filter_changed = TRUE;

            sql_query = DP_Malloc(MAX_QUERY_STRING_LENGTH);
            if (NULL != sql_query)
            {
                memset(sql_query, 0x00, MAX_QUERY_STRING_LENGTH);

                status = PrepareServiceIndexListStatement(db_service_type,
                            epg_serv_filter, sort_criteria, sql_query);
            }
        }
        if (NULL != f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST])
        {
            sql_stmt = f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST];

            int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
            if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
            {
                sqlite3_bind_int(sql_stmt, 1, filtered_list->start_index);
                sqlite3_bind_int(sql_stmt, 2, filtered_list->num_services);

                while (SQLITE_ROW == (status = sqlite3_step(sql_stmt)))
                {
                    if (NULL != filtered_list->service_index)
                    {
                        filtered_list->service_index[result_index] =
                            sqlite3_column_int(sql_stmt, 0);
                    }
                    if (NULL != filtered_list->service_triplet)
                    {
                        filtered_list->service_triplet[result_index] =
                                sqlite3_column_int64(sql_stmt, 1);
                    }
                    result_index ++;
                }
                status = DP_SQLITE3_RESET(sql_stmt);

                DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
            }
            EPGE_DBG(("SERVICEQUERY_GetServiceIndexList: start_index[%d] "
                "max_num_services[%d] num_services_filtered[%d]",
                filtered_list->start_index, filtered_list->num_services, result_index));
            /* Override the available number of services */
            if (result_index != filtered_list->num_services)
            {
                filtered_list->num_services = result_index;
            }
        }

        if (NULL != filtered_list->total_result)
        {
            if ((TRUE == filter_changed) ||
                (NULL == f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT]))
            {
                /* finalize the statement if valid */
                if (NULL != f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT])
                {
                    DP_SQLITE3_FINALIZE(f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT]);
                    f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT] = NULL;
                }

                sql_count_query = DP_Malloc(MAX_QUERY_STRING_LENGTH);
                memset(sql_count_query, 0x00, MAX_QUERY_STRING_LENGTH);

                snprintf((char *)sql_count_query, MAX_QUERY_STRING_LENGTH,
                        (char *)"SELECT COUNT(*) FROM (%s)", sql_query);

                int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
                if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
                {
                    status = DP_SQLITE3_PREPARE_V2(db_handle,
                                (char *)sql_count_query, -1,
                                &f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT], 0);
                    EPGE_DBG(("SERVICEQUERY_GetServiceIndexList: sqlite3_prepare_v2: "
                            "status[%d] sql_stmt[%x] sql_query[%s]", status,
                            sql_stmt, sql_count_query));

                    DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
                }
                DP_Free(sql_count_query);
            }

            if (NULL != f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT])
            {
                sql_stmt = f_service_prepare_stmts[PREPARE_STM_GET_SERVICE_INDEX_LIST_TOTAL_COUNT];

                int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
                if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
                {
                    sqlite3_bind_int(sql_stmt, 1, 0);
                    sqlite3_bind_int(sql_stmt, 2, MAX_SERVICES);

                    if (SQLITE_ROW == (status = sqlite3_step(sql_stmt)))
                    {
                        *filtered_list->total_result = sqlite3_column_int(sql_stmt, 0);
                    }
                    DP_SQLITE3_RESET(sql_stmt);
                    status = OK;

                    DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
                }
            }
        }
        if (NULL != sql_query)
        {
            DP_Free(sql_query);
        }
    }
    EPGE_DBG(("SERVICEQUERY_GetServiceIndexList: status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_GetServiceIndexList"));
    return status;
}

STATUS SERVICEQUERY_RollbackServiceList(_in_ UBYTE list_category)
{
    STATUS          status = ERROR;
    UBYTE           list_index = 0;
    SL_UPDATE_DATA  update_data = {0};
    UBYTE           *fav_filter_string = NULL;
    UBYTE           *filter_string = NULL;
    EPG_SERVICE_LIST serv_list = {0};

    EPGE_ENTRY_DBG(("SERVICEQUERY_RollbackServiceList"));
    EPGE_DBG(("SERVICEQUERY_RollbackServiceList: list_category[%d]", list_category));

    SERVICEQUERY_CommitTransaction(TRUE);

    for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
    {
        do
        {
            if ((list_category != f_slm_info[list_index].list_category) ||
                (TRUE != f_slm_info[list_index].is_modified))
            {
                break;
            }

            filter_string = DP_Malloc(MAX_QUERY_STRING_LENGTH);

            if (NULL == filter_string)
            {
                status = ERROR;
                break;
            }

            memset(filter_string, 0x00, MAX_QUERY_STRING_LENGTH);

            fav_filter_string = DP_Malloc(MAX_QUERY_STRING_LENGTH);

            if (NULL == fav_filter_string)
            {
                status = ERROR;
                break;
            }

            memset(fav_filter_string, 0x00, MAX_QUERY_STRING_LENGTH);

            serv_list.filter_count = f_slm_info[list_index].filter_count;
            memcpy(serv_list.service_filter, f_slm_info[list_index].service_filter,
            sizeof(EPG_SERVICE_LIST_FILTER) * serv_list.filter_count);
            serv_list.list_category = f_slm_info[list_index].list_category;
            serv_list.criteria = f_slm_info[list_index].criteria;
            serv_list.list_type = f_slm_info[list_index].list_type;
            serv_list.list_sub_type = f_slm_info[list_index].list_sub_type;

            status = FormatFilterStr(&serv_list, &(serv_list.criteria),
                        filter_string, fav_filter_string, NULL, NULL);

            /* concat string while storing. so that we can take correct service list id */
            if ((NULL != filter_string) && (NULL != fav_filter_string))
            {
                strncat((char *)filter_string,(char *)fav_filter_string,MAX_QUERY_STRING_LENGTH);
            }

            EPGE_DBG(("SERVICEQUERY_RollbackServiceList: list_id[%d] user_id[%d] "
                "filter_string[%s]", f_slm_info[list_index].list_id,
                f_slm_info[list_index].user_id, filter_string));

            update_data.list_id = f_slm_info[list_index].list_id;
            status |= SERVICEQUERY_UpdateSLTable(
                            SL_STATEMENT_UPDATE_TYPE_REMOVE_ALL_ENTRY,
                            &update_data);

            EPGE_DBG(("SERVICEQUERY_RollbackServiceList: remove all entries: "
                "status: %d", status));

            if (OK == status)
            {
                status = UpdateServiceList(f_slm_info[list_index].list_id,
                                           filter_string,
                                           IS_MANUAL_LIST(f_slm_info[list_index].list_type,
                                           f_slm_info[list_index].list_sub_type),
                                           &f_slm_info[list_index].list_size,
                                           &f_slm_info[list_index].num_valid_service,
                                           COLUMN_TYPE_INVALID,
                                           NULL);
                EPGE_DBG(("SERVICEQUERY_RollbackServiceList: UpdateServiceList: "
                    "status[%d] list_size[%d] num_valid_service[%d]", status,
                    f_slm_info[list_index].list_size,
                    f_slm_info[list_index].num_valid_service));

                /* Resetting the filter string field as no need to update again */
                if (OK == status)
                {
                    f_slm_info[list_index].is_modified = TRUE;
                }
            }
        } while (FALSE);

        if (NULL != filter_string)
        {
            DP_Free(filter_string);
        }

        if (NULL != fav_filter_string)
        {
            DP_Free(fav_filter_string);
        }
    }
    EPGE_DBG(("SERVICEQUERY_RollbackServiceList: status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_RollbackServiceList"));
    return status;
}

STATUS SERVICEQUERY_BeginTransaction(void)
{
    STATUS  status = OK;
    int32_t sqlite_status = SQLITE_ERROR;

    EPGE_ENTRY_DBG("SERVICEQUERY_BeginTransaction");

    if (f_num_entry_committed == 0)
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                g_slm_db_handle,
                                SQL_BEGIN_TRANSACTION,
                                NULL, NULL, NULL)))
        {
            EPGE_ERROR_DBG(("sqlite3_exec('BEGIN TRANSACTION') failed with 0x%08X [%s]",
                    sqlite_status, sqlite3_errmsg(g_slm_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
    f_num_entry_committed ++;
    EPGE_DBG(("SERVICEQUERY_BeginTransaction: status[%d]", status));
    EPGE_EXIT_DBG("SERVICEQUERY_BeginTransaction");
    return (status);
}

STATUS SERVICEQUERY_CommitTransaction(BOOLEAN forced)
{
    STATUS  status = OK;
    int32_t sqlite_status = SQLITE_ERROR;

    EPGE_ENTRY_DBG("SERVICEQUERY_CommitTransaction");

    if ((f_num_entry_committed > 0) &&
        ((TRUE == forced) || (f_num_entry_committed >= f_no_of_entry_to_be_committed)))
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                g_slm_db_handle,
                                SQL_COMMIT_TRANSACTION,
                                NULL, NULL, NULL)))
        {
            EPGE_ERROR_DBG(("sqlite3_exec('COMMIT TRANSACTION') failed with 0x%08X [%s]",
                    sqlite_status, sqlite3_errmsg(g_slm_db_handle)));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
        f_num_entry_committed = 0;
    }
    EPGE_DBG(("SERVICEQUERY_CommitTransaction: status[%d]", status));
    EPGE_EXIT_DBG("SERVICEQUERY_CommitTransaction");
    return (status);
}

STATUS SERVICEQUERY_CommitServiceList(UBYTE list_category)
{
    STATUS status = OK;
    UBYTE list_index = 0;

    EPGE_ENTRY_DBG(("SERVICEQUERY_CommitServiceList"));
    EPGE_DBG(("SERVICEQUERY_CommitServiceList: list_category[%d]", list_category));

    SERVICEQUERY_CommitTransaction(TRUE);

    for (list_index = 0; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
    {
        if ((list_category == f_slm_info[list_index].list_category) &&
            (TRUE == f_slm_info[list_index].is_modified))
        {
            EPGE_DBG(("SERVICEQUERY_CommitServiceList: list_id[%d] user_id[%d]",
                f_slm_info[list_index].list_id, f_slm_info[list_index].user_id));

            switch (list_category)
            {
                case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
                    status = CommitFavorite(f_slm_info[list_index].list_id,
                                    f_slm_info[list_index].user_id);
                        EPGE_DBG(("SERVICEQUERY_CommitEPGServiceList: "
                                "CommitFavorite: status = %d", status));
                    break;

                case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                    status = CommitBlock(f_slm_info[list_index].list_id);
                        EPGE_DBG(("SERVICEQUERY_CommitEPGServiceList: "
                                "CommitBlock: status = %d", status));
                        break;

                case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
                status = CommitOtherNetworkStored(f_slm_info[list_index].list_id);
                    EPGE_DBG(("SERVICEQUERY_CommitEPGServiceList: "
                            "CommitOtherNetworkStored: status = %d", status));
                    break;

                default:
                    break;
            }
            /* Reset the is_modified field as data committed */
            f_slm_info[list_index].is_modified = FALSE;
            status = SERVICEQUERY_UpdateSLMTable(&f_slm_info[list_index]);
            EPGE_DBG(("SERVICEQUERY_CommitServiceList: UpdateEntry: status[%d]", status));
        }
    }
    EPGE_DBG(("SERVICEQUERY_CommitServiceList: status[%d]", status));
    EPGE_EXIT_DBG(("SERVICEQUERY_CommitServiceList"));
    return status;
}

/* Checks whether the given psuedo channel number belongs to user's filtered service list */
BOOLEAN SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList(_in_ USHORT pseudo_ch, _in_ UBYTE list_id,
    _out_ USHORT *client_pcn_map_index)
{
    BOOLEAN is_belongs_to = FALSE;

    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    EPGE_ENTRY_DBG(("SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList"));

    EPGE_DBG(("IsPCNBelongsToUserFilteredFTAList being called with pseudo_ch %d",
        pseudo_ch));

    /* 1. Checking the given pcn is in FTA range */
    if (TRUE == ONSDB_IsPCNInClientOrderingRange(pseudo_ch, client_pcn_map_index))
    {
        /* 2. Getting client configuration for PCN mapping */
        if (OK == CLIENT_GetOtherNetworkServicesPCNOrderingRange(*client_pcn_map_index,
                &pcn_range, &type))
        {
            /* 3. Checking the pcn ordering type is DELIVERY based */
            if ((ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE == type)
                && (INVALID_SERVICE_LIST_INDEX != list_id))
            {
                /* 4. Checking whether given PCN lies in user filtered list (according to delivery type)
                 */
                if ((GetDeliveryTypeFromServiceListFilter(list_id)) & pcn_range->type_mask)
                {
                    is_belongs_to = TRUE;
                }
            }
        }
    }

    EPGE_DBG(("IsPCNBelongsToUserFilteredFTAList being called is_belongs_to %d", is_belongs_to));
    EPGE_EXIT_DBG(("SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList"));
    return is_belongs_to;
}

/* Returns general list type used for creating filtered list  */
GENERAL_LIST_SUB_TYPE_MASK SERVICEQUERY_GetFilteredGeneralListType(UBYTE list_id)
{
    SLM_RECORD slm_record = {0};
    GENERAL_LIST_SUB_TYPE_MASK general_list_type = GENERAL_LIST_SUB_TYPE_MASK_NONE;
    UBYTE filt_index = 0;

    slm_record.list_id = list_id;

    if ((OK == SERVICEQUERY_GetSLMInfo(SLM_STATEMENT_SELECT_ENTRY_BY_ID, &slm_record)) &&
        (EPG_SERVICE_LIST_CATEGORY_GENERAL == slm_record.list_category))
    {
        while (filt_index < slm_record.filter_count)
        {
            if (USER_INFO_NONE != slm_record.service_filter[filt_index].fav_user_id_mask)
            {
                /* General list for Favorite  */
                general_list_type |= GENERAL_LIST_SUB_TYPE_MASK_FAV;

                if (((filt_index + 1) < EPGE_MAX_FILTER_COUNT) &&
                    (USER_INFO_NONE != slm_record.service_filter[filt_index].fav_user_id_mask))
                {
                    filt_index += 2; // Jump 2 filters (BAT+ONS)
                }
                else
                {
                    filt_index += 1;
                }
            }
            else if (slm_record.service_filter[filt_index].net_type == NETWORK_TYPE_MASK_BROADCASTER)
            {
                /* General list for Broadcaster service */
                general_list_type |= GENERAL_LIST_SUB_TYPE_MASK_BROADCASTER;
                ++filt_index;
            }
            else if (slm_record.service_filter[filt_index].net_type == NETWORK_TYPE_MASK_OTHER)
            {
                /* General list for Other network service */
                general_list_type |= GENERAL_LIST_SUB_TYPE_MASK_ONS_STORED;
                ++filt_index;
            }
        }
    }

    return general_list_type;
}

static SERVICE_DELIVERY_TYPE GetDeliveryTypeFromServiceListFilter(UBYTE list_id)
{
    SLM_RECORD slm_record = {0};
    SERVICE_DELIVERY_TYPE serv_del_type = SERVICE_DELIVERY_TYPE_NONE;

    USHORT loop_index = 0;

    EPGE_ENTRY_DBG(("GetDeliveryTypeFromServiceListFilter"));

    slm_record.list_id = list_id;

    /* If entry already available then update the information */
    if ((OK == SERVICEQUERY_GetSLMInfo(SLM_STATEMENT_SELECT_ENTRY_BY_ID, &slm_record)) &&
        (TRUE == slm_record.is_list_in_use))
    {
        EPGE_DBG(("GetDeliveryTypeFromServiceListFilter slm_record.filter_count %d", slm_record.filter_count));

        for (loop_index = 0; loop_index < slm_record.filter_count; loop_index++)
        {
            EPGE_DBG(("GetDeliveryTypeFromServiceListFilter: filter_mask[0x%X] del_mask[0x%X]",
                slm_record.service_filter[loop_index].filter_mask,
                slm_record.service_filter[loop_index].delivery_type_mask));

            if ((slm_record.service_filter[loop_index].filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
                    == DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
            {
                serv_del_type |= slm_record.service_filter[loop_index].delivery_type_mask;
            }
        }
    }

    EPGE_EXIT_DBG(("GetDeliveryTypeFromServiceListFilter"));
    return serv_del_type;
}

static STATUS CommitFavorite(UBYTE  list_id, const UBYTE user_id)
{
    STATUS status = OK;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
    {
        status = STORAGE_API_GetFavoriteList(fav_channels);
        if (OK == status)
        {
            status = UpdateManualFavouriteList(list_id, user_id, fav_channels);
        }
    }
    else
    {
        status = UpdateAutoFavouriteList(list_id, user_id,
                        fav_channels);
    }
    EPGE_DBG(("CommitFavorite: status[%d]", status));

    status = FAVORITEQUERY_UpdateFavouriteIntoDB(fav_channels);
    EPGE_DBG(("FAVORITEQUERY_UpdateFavouriteIntoDB: 0x%x", status));

    return status;
}

static STATUS CommitBlock(UBYTE list_id)
{
    STATUS status = ERROR;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT nvram_index = 0;
    BOOLEAN cache_has_no_more_rows = FALSE;
    SL_GET_DATA get_data = {0};

    get_data.list_id = list_id;
    get_data.channel_number = SERVICE_LIST_GET_ALL_VALID_ENTRIES;

    /* TODO: Need to check and confirm whether Block will have filter of
     * VALID services in MANUAL list */
    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
    {
        /* Getting the block lcn from cache table */
        if (FALSE == cache_has_no_more_rows)
        {
            if (OK == SERVICEQUERY_GetServiceInfo(
                    SL_STATEMENT_SELECT_ALL_ITEMS, &get_data))
            {
                blocked_channels[nvram_index].pseudo_channel = get_data.channel_number;
                EPGE_DBG(("cache_block_lcn[%d]", get_data.channel_number));
            }
            else
            {
                cache_has_no_more_rows = TRUE;
                blocked_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
                EPGE_DBG(("No more rows in cache"));
            }
        }
        else
        {
            blocked_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
        }
    }

    if(nvram_index == EPGE_NV_MAX_BLOCKED_SERVICES)
    {
        SERVICEQUERY_ResetServiceListStatementByType(
                        SL_STATEMENT_SELECT_ALL_ITEMS, list_id);
    }

    status = BLOCKED_CommitIntoDB(blocked_channels);
    EPGE_DBG(("CommitBlock: BLOCKED_CommitIntoDB: status[%d]", status));

    return status;
}

static STATUS AddServiceToONS(USHORT    scan_descriptor_index,
                              USHORT    *stored_desc_index)
{
    STATUS status = ERROR;
    DELIVERY_DESC_INFO *desc_info = NULL;

    desc_info = DBS_ONS_GetDeliveryDescriptor(scan_descriptor_index);
    EPGE_DBG(("AddServiceToONS: DBS_ONS_GetDeliveryDescriptor: "
                    "scan desc_index[%d]", scan_descriptor_index));
    if (desc_info != NULL)
    {
        status = ONSDB_AddEPGDelivery(desc_info,
            MASK_DELIVERY_ADDED_BY_NEW_SERVICE, stored_desc_index);
        EPGE_DBG(("AddServiceToONS: ONSDB_AddEPGDelivery: status[%d] "
                    "stored desc_index[%d]", status, *stored_desc_index));
    }
    return status;
}

/* This funcion being called for 'Delete All' FTA services only */
static STATUS ResetDeliveryListAndServices(UBYTE list_id)
{
    SERVICE_DELIVERY_TYPE serv_del_type = SERVICE_DELIVERY_TYPE_NONE;
    SERVICE_DELIVERY_TYPE filter_del_type = SERVICE_DELIVERY_TYPE_NONE;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    USHORT old_service_count = 0;

    filter_del_type = GetDeliveryTypeFromServiceListFilter(list_id);
    do
    {
        serv_del_type = GET_FIRST_DELIVERY_MASK_SET(filter_del_type);
        /*
        * Remove BIT_IN_3RD_PARTY_PERSIST_SERVICE if BIT_IN_3RD_PARTY_SCAN and
        * BIT_IN_3RD_PARTY_PERSIST_SERVICE flag set else remove new flag
        * (to delete based on new flag) when only persist flag set
        */
        system_status = DBS_DB_ONSResetService(DBS_DB_SERVICE_TYPE_ONS_STORED, serv_del_type);
        EPGE_DBG(("DBS_DB_ONSResetService: system_status[0x%X]", system_status));

        /* Remove persist services and genre for which new flag not set */
        (void)DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE_ONS_STORED, TRUE, &old_service_count);
        EPGE_DBG(("CommitOtherNetworkStored: DBS_DB_RemoveService: "
                "old_service_count[%d]", old_service_count));

        /* Remove all the delivery entries */
        status = ONSDB_RemoveDeliveryList(
                    ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(serv_del_type), 0);
    } while (RESET_FIRST_DELIVERY_MASK_SET(filter_del_type));

    return status;
}

static STATUS GetClientPCNRangesByDeliveryType(SERVICE_DELIVERY_TYPE filter_del_type,
    ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range)
{
    STATUS status = ERROR;
    USHORT range_idx = 0;
    ONS_CLIENT_PCN_ORDERING_TYPE type= ONS_CLIENT_PCN_ORDERING_TYPE_NONE;

    if ((SERVICE_DELIVERY_TYPE_NONE != filter_del_type) && (NULL != pcn_range))
    {
        while (OK == CLIENT_GetOtherNetworkServicesPCNOrderingRange(range_idx,
                    pcn_range, &type))
        {
            if ((*pcn_range != NULL) && ((*pcn_range)->valid_bit == TRUE) &&
                (ONS_CLIENT_PCN_ORDERING_TYPE_DELIVERY_TYPE == type))
            {
                if ((*pcn_range)->type_mask & filter_del_type)
                {
                    status = OK;
                    break;
                }
            }
            range_idx++;
        }
    }

    return status;
}

static STATUS RemoveOldOtherNetworkStored(UBYTE list_id)
{
    STATUS status = OK;
    SL_GET_DATA get_data = {0};
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;
    USHORT fta_base_ch_num = CLIENT_GetFTABaseChannelNumber();
    USHORT old_service_count = 0;
    SERVICE_DELIVERY_TYPE filter_del_type = SERVICE_DELIVERY_TYPE_NONE;
    ONS_CLIENT_PCN_ORDERING_RANGE *pcn_range = NULL;

    /* Getting delivery filter param from service list filter */
    filter_del_type = GetDeliveryTypeFromServiceListFilter(list_id);

    do
    {
        get_data.list_id = list_id;

        /* Checking the delivery filter falls under any client defined ONS FTA Psuedo channel Number range
         * Based on this start & end PCN ranges assigned to find out removed services in manipulated
         * service list
         */
        if (OK == GetClientPCNRangesByDeliveryType(GET_FIRST_DELIVERY_MASK_SET(filter_del_type), &pcn_range) &&
            (NULL != pcn_range))
        {
            get_data.rec_pos = pcn_range->start_PCN;
            get_data.channel_number = pcn_range->end_PCN;
        }
        else
        {
            get_data.rec_pos = fta_base_ch_num;
            get_data.channel_number = (fta_base_ch_num + EPGE_MAX_OTHER_NETWORK_SERVICES_STORED);
        }

        /* Finding out the removed services from given list */
        while(OK == SERVICEQUERY_GetServiceInfo(
                    SL_STATEMENT_SELECT_MISSING_SERVICE, &get_data))
        {
            EPGE_DBG(("RemoveOldOtherNetworkStored: MISSING_SERVICE: triplet[%llu] "
                "lcn[%d] system_flags[0x%X] desc_index[%d] delivery_type[0x%X] filter_del_type[%d]",
                get_data.service_triplet, get_data.channel_number,
                get_data.system_flags, get_data.service_index,
                get_data.delivery_type, filter_del_type));

            /* Safe check to avoid the services which are not belongs to user's delivery filter param */
            if ((SERVICE_DELIVERY_TYPE_NONE != filter_del_type) &&
                ((get_data.delivery_type & filter_del_type) != get_data.delivery_type))
            {
                continue;
            }

            /*
             * Remove persist flag for old service if both scan and stored set,
             * else remove BIT_SERVICE_NEW flag to remove the service
             */
            if ((get_data.system_flags & BIT_IN_3RD_PARTY_SCAN) > 0)
            {
                get_data.system_flags &= ~(BIT_IN_3RD_PARTY_PERSIST_SERVICE);
            }
            else
            {
                get_data.system_flags &= ~(BIT_SERVICE_NEW);
            }

            int_status = DBS_DB_ONSUpdateInfo(get_data.service_triplet,
                            get_data.system_flags, get_data.display_order,
                            INVALID_PSEUDO_CHANNEL_NUMBER, get_data.service_index);

            EPGE_DBG(("RemoveOldOtherNetworkStored: DBS_DB_ONSUpdateInfo: "
                "int_status[0x%X] triplet[%llu] system_flags[0x%X] display_order[%d] "
                "delivery_index[%d]", int_status, get_data.service_triplet,
                get_data.system_flags, get_data.display_order, get_data.service_index));

            /* Remove the delivery details added */
            status = ONSDB_RemoveDelivery(get_data.service_index,
                            ONSUTIL_GetStoredDeliveryTypeFromServiceDeliveryType(
                                get_data.delivery_type));
            EPGE_DBG(("ONSDB_RemoveDelivery: status[%d] delivery_index[%d]"
                " lcn[%d] delivery_type[0x%X]", status, get_data.service_index,
                get_data.channel_number, get_data.delivery_type));
        }
    }while (RESET_FIRST_DELIVERY_MASK_SET(filter_del_type));/* Resetting the least processed delivery type mask */

    /* Remove persist services and genre for which new flag not set */
    (void)DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE_ONS_STORED,
                        TRUE, &old_service_count);
    EPGE_DBG(("RemoveOldOtherNetworkStored: DBS_DB_RemoveService: "
        "old_service_count[%d]", old_service_count));

    return status;
}

static STATUS CommitOtherNetworkStored(UBYTE list_id)
{
    NVRAM_FAVORITE_CHANNEL  *mod_fav_list = NULL;
    NVRAM_BLOCKED_CHANNEL   *mod_blocked_list = NULL;
    NVRAM_FAVORITE_CHANNEL  *nvram_fav_list = NULL;
    NVRAM_BLOCKED_CHANNEL   *nvram_blocked_list = NULL;
    BOOLEAN                 is_fav_list_refreshed = FALSE;
    BOOLEAN                 is_fav_list_rebuilt   = FALSE;
    BOOLEAN                 is_blockedlist_refreshed = FALSE;
    BOOLEAN                 is_blockedlist_rebuilt   = FALSE;
    STATUS                  status = ERROR;
    SYSTEM_STATUS           system_status = DP_API_STATUS_OK;
    DBS_SERVICE_INFO        svc_info = {{0}, 0};
    SL_GET_DATA             get_data = {0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};
    USHORT                  display_order = 0;
    USHORT                  descriptor_index = 0;
    USHORT                  *pcn_offsets = NULL;
    USHORT                  pcn = INVALID_PSEUDO_CHANNEL_NUMBER;
    BOOLEAN                 fav_list_rebuilt_loop = FALSE;
    BOOLEAN                 blk_list_rebuilt_loop = FALSE;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;


    mod_fav_list = (NVRAM_FAVORITE_CHANNEL *)DP_Malloc(
        (sizeof(NVRAM_FAVORITE_CHANNEL)) * (EPGE_NV_MAX_FAV_SERVICES));
    nvram_fav_list = (NVRAM_FAVORITE_CHANNEL *)DP_Malloc(
        (sizeof(NVRAM_FAVORITE_CHANNEL)) * (EPGE_NV_MAX_FAV_SERVICES));
    mod_blocked_list = (NVRAM_BLOCKED_CHANNEL*)DP_Malloc(
        (sizeof(NVRAM_BLOCKED_CHANNEL)) * (EPGE_NV_MAX_BLOCKED_SERVICES));
    nvram_blocked_list = (NVRAM_BLOCKED_CHANNEL*)DP_Malloc(
        (sizeof(NVRAM_BLOCKED_CHANNEL)) * (EPGE_NV_MAX_BLOCKED_SERVICES));

    if((mod_fav_list != NULL) && (nvram_fav_list != NULL) &&
        (mod_blocked_list != NULL) && (nvram_blocked_list != NULL))
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memzero_s(mod_fav_list, (EPGE_NV_MAX_FAV_SERVICES * sizeof(NVRAM_FAVORITE_CHANNEL)));
        memzero_s(nvram_fav_list, (EPGE_NV_MAX_FAV_SERVICES * sizeof(NVRAM_FAVORITE_CHANNEL)));
        memzero_s(mod_blocked_list, (EPGE_NV_MAX_BLOCKED_SERVICES * sizeof(NVRAM_BLOCKED_CHANNEL)));
        memzero_s(nvram_blocked_list, (EPGE_NV_MAX_BLOCKED_SERVICES * sizeof(NVRAM_BLOCKED_CHANNEL)));
#else
        memset(mod_fav_list, 0 , (EPGE_NV_MAX_FAV_SERVICES * sizeof(NVRAM_FAVORITE_CHANNEL)));
        memset(nvram_fav_list, 0 , (EPGE_NV_MAX_FAV_SERVICES * sizeof(NVRAM_FAVORITE_CHANNEL)));
        memset(mod_blocked_list, 0 , (EPGE_NV_MAX_BLOCKED_SERVICES * sizeof(NVRAM_BLOCKED_CHANNEL)));
        memset(nvram_blocked_list, 0 , (EPGE_NV_MAX_BLOCKED_SERVICES * sizeof(NVRAM_BLOCKED_CHANNEL)));

#endif/*#ifdef ENABLE_SAFEC_LIB_SUPPORT*/

        status = FAVORITEQUERY_RefreshListBeforeFTAUpdate(list_id, mod_fav_list, &is_fav_list_refreshed);
        EPGE_DBG(("CommitOtherNetworkStored: FAVORITEQUERY_RefreshListBeforeFTAUpdate: "
                    "status[%d]", status));

        status |= BLOCKEDQUERY_RefreshListBeforeFTAUpdate(list_id, mod_blocked_list, &is_blockedlist_refreshed);
        EPGE_DBG(("CommitOtherNetworkStored: BLOCKEDQUERY_RefreshListBeforeFTAUpdate: "
                    "status[%d]", status));
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(nvram_fav_list, sizeof(NVRAM_FAVORITE_CHANNEL) * EPGE_NV_MAX_FAV_SERVICES,
            mod_fav_list, sizeof(NVRAM_FAVORITE_CHANNEL) * EPGE_NV_MAX_FAV_SERVICES);
        memcpy_s(nvram_blocked_list, sizeof(NVRAM_BLOCKED_CHANNEL) * EPGE_NV_MAX_BLOCKED_SERVICES,
            mod_blocked_list, sizeof(NVRAM_BLOCKED_CHANNEL) * EPGE_NV_MAX_BLOCKED_SERVICES);
#else
        memcpy(nvram_fav_list, mod_fav_list, sizeof(NVRAM_FAVORITE_CHANNEL) * EPGE_NV_MAX_FAV_SERVICES);
        memcpy(nvram_blocked_list, mod_blocked_list, sizeof(NVRAM_BLOCKED_CHANNEL) * EPGE_NV_MAX_BLOCKED_SERVICES);
#endif/*#ifdef ENABLE_SAFEC_LIB_SUPPORT*/

        if (f_slm_info[list_id].list_size == 0)
        {
            EPGE_DBG(("Removing all services"));

            status = ResetDeliveryListAndServices(list_id);
        }
        else
        {
            EPGE_DBG(("Add/Removing specified services"));

            status |= RemoveOldOtherNetworkStored(list_id);
            EPGE_DBG(("CommitOtherNetworkStored: RemoveOldOtherNetworkStored: "
                            "status[%d]", status));

            pcn_offsets = AllocPCNOffsetArray();

            /* Loop through all the entries and update the ONS info */
            get_data.list_id = list_id;
            get_data.channel_number = SERVICE_LIST_GET_ALL_ENTRIES;
            while (OK == SERVICEQUERY_GetServiceInfo(
                            SL_STATEMENT_SELECT_ALL_ITEMS, &get_data))
            {
                /*
                 * Get the descriptor_index of scanned descriptor for the old service.
                 * Add to the ONS delivery and get the stored descriptor_index to
                 * update into the DB.
                 */
                DP_GET_SERVICE_REF(get_data.service_triplet, (&filter.serv_ref));
                filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
                if (DP_API_STATUS_OK == (system_status = DBS_DB_GetServiceInfo(
                        &filter, &svc_info)))
                {
                    descriptor_index = svc_info.descriptor_index; // Initialize
                    if (((svc_info.system_flags & BIT_IN_3RD_PARTY_SCAN) > 0) &&
                        ((svc_info.system_flags & BIT_IN_3RD_PARTY_PERSIST_SERVICE) == 0))
                    {
                        EPGE_DBG(("Adding the service to ONS, triplet[%llu] lcn[%d]",
                            get_data.service_triplet, get_data.channel_number));
                        /* Add ONS delivery only for new scanned services */
                        AddServiceToONS(svc_info.descriptor_index, &descriptor_index);
                    }
                }

                /* Regenerating PCN for all the services based on client configuration */
                UpdatePCN(&svc_info, pcn_offsets, &pcn);

                /* Update the display order based on LCN */
                display_order = pcn + ONS_DISPLAY_ORDER_START;

                /* Update the display_order, LCN, delivery index if changed */
                if ((display_order != svc_info.display_order) ||
                    (pcn != svc_info.pseudo_ch) ||
                    (descriptor_index != svc_info.descriptor_index))
                {
                    system_status = DBS_DB_ONSUpdateInfo(get_data.service_triplet,
                                        (svc_info.system_flags | BIT_IN_3RD_PARTY_PERSIST_SERVICE),
                                        display_order,
                                        pcn,
                                        descriptor_index);
                    EPGE_DBG(("system_status[0x%X] system_flags[0x%X] triplet[%llu] "
                        "display_order[%d] pcn[%d] desc_index[%d] delivery_type[0x%X]",
                        system_status,
                        (svc_info.system_flags|BIT_IN_3RD_PARTY_PERSIST_SERVICE),
                        get_data.service_triplet, display_order,
                        pcn, descriptor_index, get_data.delivery_type));

                    FAVORITEQUERY_RebuildONSFavListForNVRAM(nvram_fav_list, mod_fav_list, svc_info.pseudo_ch, 
                        pcn, &fav_list_rebuilt_loop);
                    if(is_fav_list_rebuilt == FALSE)
                    {
                        is_fav_list_rebuilt = fav_list_rebuilt_loop;
                    }

                    BLOCKEDQUERY_RebuildONSBlockedListForNVRAM(nvram_blocked_list, mod_blocked_list, svc_info.pseudo_ch,
                        pcn, &blk_list_rebuilt_loop);
                    if(is_blockedlist_rebuilt == FALSE)
                    {
                        is_blockedlist_rebuilt = blk_list_rebuilt_loop;
                    }
                }
            }

            FreePCNOffsetArray(pcn_offsets);
        }

        status |= ENGAPIOnSimCommitOtherNetworkServiceList();
        EPGE_DBG(("CommitOtherNetworkStored: "
            "ENGAPIOnSimCommitOtherNetworkServiceList: status[%d]", status));

        /* Updating the cache service entries into actual db */
        DBS_DB_CommitTransaction(TRUE);

        EPGE_DBG(("CommitOtherNetworkStored: is_fav_list_refreshed = %d , is_fav_list_rebuilt = %d",
            is_fav_list_refreshed, is_fav_list_rebuilt));

        if (is_fav_list_refreshed || is_fav_list_rebuilt)
        {
            status = FAVORITEQUERY_UpdateFavouriteIntoDB(mod_fav_list);
            EPGE_DBG(("CommitOtherNetworkStored: "
                "FAVORITEQUERY_UpdateFavouriteIntoDB: status[%d]", status));
        }

        EPGE_DBG(("CommitOtherNetworkStored: is_blockedlist_refreshed = %d , is_blockedlist_rebuilt = %d",
            is_blockedlist_refreshed, is_blockedlist_rebuilt));

        if (is_blockedlist_refreshed || is_blockedlist_rebuilt)
        {
            int_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                        (void *) mod_blocked_list, DBS_DB_BLKDB);
            status = (DP_API_STATUS_OK == int_status) ? OK : ERROR;
            EPGE_DBG(("CommitOtherNetworkStored: DBS_API_CommitList"
                        "status[%d]", status));
        }
    }
    if(mod_fav_list != NULL)
    {
        DP_Free(mod_fav_list);
    }
    if(nvram_fav_list != NULL)
    {
        DP_Free(nvram_fav_list);
    }
    if(mod_blocked_list != NULL)
    {
        DP_Free(mod_blocked_list);
    }
    if(nvram_blocked_list != NULL)
    {
        DP_Free(nvram_blocked_list);
    }
    return status;
}

static sqlite3_stmt *GetMasterFavouritesPreparedStmts(void)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    sqlite3             *db_handle = NULL;
    static sqlite3_stmt *sql_stmt = NULL;
    BYTE                *sql_query = (BYTE *)SQL_SELECT FAVORITE_COL_LCN","FAVORITE_COL_USER_ID" FROM "TABLE_FAVORITE;

    if (NULL == sql_stmt)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            status = DP_SQLITE3_PREPARE_V2(db_handle,
                        (char *)sql_query, -1, &sql_stmt, 0);
            EPGE_DBG(("GetMasterFavouritesPreparedStmts: sqlite3_prepare_v2: "
                "status[%d] handle[0x%X] query[%s]", status, sql_stmt, sql_query));

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    return sql_stmt;
}

static STATUS UpdateAutoFavouriteList(_in_ const UBYTE list_id,
                                      _in_ const UBYTE user_id,
                                      _in_ NVRAM_FAVORITE_CHANNEL *fav_channels)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    sqlite3_stmt    *master_stmt = GetMasterFavouritesPreparedStmts();
    USHORT          nvram_index = 0;
    USHORT          master_fav_lcn = 0;
    USHORT          master_fav_user_id = 0;
    USHORT          cache_fav_lcn = 0;
    BOOLEAN         cache_has_no_more_rows = FALSE;
    BOOLEAN         move_to_next_cache_row = TRUE;
    SL_GET_DATA     get_data = {0};

    get_data.list_id = list_id;
    get_data.channel_number = SERVICE_LIST_GET_ALL_VALID_ENTRIES;

    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
    {
        for (nvram_index = 0; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
        {
            /* Getting the favourite lcn info from master table */
            status = sqlite3_step(master_stmt);
            if (SQLITE_ROW == status)
            {
                master_fav_lcn = sqlite3_column_int(master_stmt, 0);
                master_fav_user_id = sqlite3_column_int(master_stmt, 1);
                EPGE_DBG(("master_fav_lcn[%d] master_fav_user_id[%d]",
                    master_fav_lcn, master_fav_user_id));
            }

            /* Getting the favourite info from cache table */
            if ((TRUE == move_to_next_cache_row) &&
                    (FALSE == cache_has_no_more_rows))
            {
                if (OK == SERVICEQUERY_GetServiceInfo(
                        SL_STATEMENT_SELECT_ALL_ITEMS, &get_data))
                {
                    cache_fav_lcn = get_data.channel_number;
                    EPGE_DBG(("cache_fav_lcn[%d]", cache_fav_lcn));
                }
                else
                {
                    cache_has_no_more_rows = TRUE;
                    EPGE_DBG(("No more rows in cache"));
                }
            }

            if ((master_fav_user_id == user_id) || (ILLEGAL_USER_ID == master_fav_user_id))
            {
                // If cache matches then add it into NVRAM
                if (FALSE == cache_has_no_more_rows)
                {
                    fav_channels[nvram_index].pseudo_ch = cache_fav_lcn;
                    fav_channels[nvram_index].user_id = user_id;
                    move_to_next_cache_row = TRUE;
                    EPGE_DBG(("Setting new value at index[%d] pseudo_ch[%d] "
                        "user_id[%d]", nvram_index,
                        fav_channels[nvram_index].pseudo_ch,
                        fav_channels[nvram_index].user_id));
                }
                else // delete the master record since it could be deleted
                {
                    fav_channels[nvram_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    fav_channels[nvram_index].user_id = ILLEGAL_USER_ID;
                    move_to_next_cache_row = FALSE;
                    EPGE_DBG(("Setting ILLEGAL at index[%d] pseudo_ch[%d] "
                        "user_id[%d]", nvram_index,
                        fav_channels[nvram_index].pseudo_ch,
                        fav_channels[nvram_index].user_id));
                }
            }
            else // Retaining the master data
            {
                fav_channels[nvram_index].pseudo_ch = master_fav_lcn;
                fav_channels[nvram_index].user_id = master_fav_user_id;
                move_to_next_cache_row = FALSE;
                EPGE_DBG(("Retaining the old value at index[%d] pseudo_ch[%d] "
                        "user_id[%d]", nvram_index,
                        fav_channels[nvram_index].pseudo_ch,
                        fav_channels[nvram_index].user_id));
            }
        }
        if (nvram_index == EPGE_NV_MAX_FAV_SERVICES)
        {
            SERVICEQUERY_ResetServiceListStatementByType(
                            SL_STATEMENT_SELECT_ALL_ITEMS, list_id);
        }
        DP_SQLITE3_RESET(master_stmt);

        DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
    }
    return OK;
}

static STATUS UpdateManualFavouriteList(_in_ const UBYTE    list_id,
                                        _in_ const UBYTE   user_id,
                                        _in_ NVRAM_FAVORITE_CHANNEL *fav_channels)
{
    USHORT nvram_index = user_id * ENGAPIFavouritesUserMaxNumOfFavServices();
    USHORT nvram_end_index = (user_id +1) * ENGAPIFavouritesUserMaxNumOfFavServices();
    USHORT cache_fav_lcn = 0;
    UBYTE cache_user_id = user_id;
    BOOLEAN cache_has_no_more_rows = FALSE;
    SL_GET_DATA get_data = {0};

    get_data.list_id = list_id;
    get_data.channel_number = SERVICE_LIST_GET_ALL_VALID_ENTRIES;

    for (; nvram_index < nvram_end_index; nvram_index ++)
    {
        if (FALSE == cache_has_no_more_rows)
        {
            if (OK == SERVICEQUERY_GetServiceInfo(
                    SL_STATEMENT_SELECT_ALL_ITEMS, &get_data))
            {
                cache_fav_lcn = get_data.channel_number;
                EPGE_DBG(("index[%d] cache_fav_lcn[%d] triplet[%llu]",
                    nvram_index, cache_fav_lcn, get_data.service_triplet));
            }
            else
            {
                /* Setting ILLEGAL for the rest of rows */
                cache_has_no_more_rows = TRUE;
                cache_fav_lcn = ILLEGAL_CHANNEL_NUMBER;
                cache_user_id = (UBYTE)DBS_FAV_GetDefaultUserId(nvram_index);
            }
        }
        fav_channels[nvram_index].pseudo_ch = cache_fav_lcn;
        fav_channels[nvram_index].user_id = cache_user_id;
    }

    SERVICEQUERY_ResetServiceListStatementByType(
                    SL_STATEMENT_SELECT_ALL_ITEMS, list_id);

    return OK;
}

/* Static Functions section */
static STATUS PrepareServiceIndexListStatement(
            _in_ DBS_DB_SERVICE_TYPE db_service_type,
            _in_ EPG_SERVICE_LIST_FILTER *epg_serv_filter,
            _in_ LIST_SORT_CRITERIA *sort_criteria,
            _in_out_ UBYTE *sql_query)
{
    STATUS  status = ERROR;
    ULONG   service_system_flag = 0;
    ULONG   system_flags = 0U;
    UBYTE   *where = NULL;
    USHORT  query_length = 0;
    UBYTE   fav_user_id = 0;
    DB_TABLE_TYPE   table_type = DB_TABLE_TYPE_MAX;
    COLUMN_TYPE     sort_column = COLUMN_TYPE_INVALID;
    UBYTE           column_name[MAX_SELECT_COLUMNS_LENGTH] = {0};

    /* finalize the statement if valid */
    if (NULL != f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST])
    {
        DP_SQLITE3_FINALIZE(f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST]);
        f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST] = NULL;
    }

    where = DP_Malloc(MAX_WHERE_QUERY_LENGTH);
    if (NULL != where)
    {
        memset(where, 0x00, MAX_WHERE_QUERY_LENGTH);

        f_service_index_list_filter.serv_filter = *epg_serv_filter;
        f_service_index_list_filter.sort_criteria = *sort_criteria;

        ProcessServiceFilter(epg_serv_filter,
                DB_TABLE_TYPE_SERVICE,
                FALSE,
                where,
                &fav_user_id,
                &system_flags);

        query_length += snprintf((char *)sql_query, MAX_QUERY_STRING_LENGTH,
                    (char *)"SELECT "SERVICE_COL_DISPLAY_ORDER","SERVICE_COL_TRIPLET);

        GetSortColumn(EPG_SERVICE_LIST_CATEGORY_GENERAL,
                          sort_criteria,
                          &table_type,
                          &sort_column);

        /* Append the order field if required in the query field */
        GetColumnName(table_type, sort_column, column_name);
        if ('\0' != column_name[0])
        {
            query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length), (char *)", %s",
                (char *)column_name);
        }

        query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length),
                (char *)" FROM "TABLE_SERVICE" WHERE ");

        /* Append the where condition */
        if ('\0' != where[0])
        {
            query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length),
                    (char *)" %s %s", where, sqlAND);
        }

        /* Append the service flag to query */
        service_system_flag = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);
        query_length += snprintf((char *)sql_query + query_length,
            (MAX_QUERY_STRING_LENGTH - query_length),
                (char *)"("SERVICE_COL_FLAGS"&%lu)>0", service_system_flag);

        /* Append the system flag to query */
        if (system_flags > 0)
        {
            query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length),
                    (char *)"%s("SERVICE_COL_FLAGS"&%lu)=%lu", sqlAND,
                    system_flags, system_flags);
        }

        if (NULL != column_name)
        {
            query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length), (char *)" ORDER BY %s",
                column_name);
        }

        if (LIST_SORT_ORDER_DESCENDING == sort_criteria->order)
        {
            query_length += snprintf((char *)sql_query + query_length,
                (MAX_QUERY_STRING_LENGTH - query_length), (char *)" Desc");
        }

        /* Appending the Limit and Offset criteria */
        query_length += snprintf((char *)sql_query + query_length,
                            (MAX_QUERY_STRING_LENGTH - query_length),
                            (char *)" LIMIT :A,:B");

        status = DP_SQLITE3_PREPARE_V2(g_slm_db_handle,
                    (char *)sql_query, -1,
                    &f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST], 0);
        EPGE_DBG(("PrepareServiceIndexListStatement: sqlite3_prepare_v2: "
                "status[%d] sql_stmt[%x] sql_query[%s]", status,
                f_service_prepare_stmts[PREPARE_STM_CREATE_SERVICE_INDEX_LIST], sql_query));

        DP_Free(where);
    }
    return status;
}

static STATUS ResetServiceListStatements(void)
{
    UBYTE list_index = 0;
    UBYTE prepare_index = 0;
    for (; list_index < EPGE_MAX_EPG_SERVICE_LIST; list_index ++)
    {
        for (prepare_index = 0; prepare_index < SL_STATEMENT_SELECT_MAX; prepare_index ++)
        {
            if (TRUE == f_sl_select_stmts[list_index][prepare_index].is_valid_cache)
            {
                EPGE_DBG(("ResetServiceListStatements: list_index %d "
                    "statement_type: %d union_data: %d %d %llu", list_index, prepare_index,
                    f_sl_select_stmts[list_index][prepare_index].data.rec_pos,
                    f_sl_select_stmts[list_index][prepare_index].data.channel_number,
                    f_sl_select_stmts[list_index][prepare_index].data.service_triplet));

                if (NULL != f_sl_select_stmts[list_index][prepare_index].sqlite_statement)
                {
                    DP_SQLITE3_RESET(f_sl_select_stmts[list_index][prepare_index].sqlite_statement);
                }
                f_sl_select_stmts[list_index][prepare_index].is_valid_cache = FALSE;
            }
        }
    }
    return OK;
}

void SERVICEQUERY_ResetServiceListStatementByType(
                    SL_STATEMENT_SELECT_TYPE    statement_type,
                    UBYTE                       list_index)
{
    if ((statement_type < SL_STATEMENT_SELECT_MAX) &&
        (list_index < EPGE_MAX_EPG_SERVICE_LIST) &&
        (NULL != f_sl_select_stmts[list_index][statement_type].sqlite_statement))
    {
        EPGE_DBG(("ResetServiceListStatements: list_index %d "
            "statement_type: %d union_data: %d %d %llu", list_index, statement_type,
            f_sl_select_stmts[list_index][statement_type].data.rec_pos,
            f_sl_select_stmts[list_index][statement_type].data.channel_number,
            f_sl_select_stmts[list_index][statement_type].data.service_triplet));

        DP_SQLITE3_RESET(f_sl_select_stmts[list_index][statement_type].sqlite_statement);

        f_sl_select_stmts[list_index][statement_type].is_bind_done = FALSE;

        memset(&f_sl_select_stmts[list_index][statement_type].data,
            0x00, sizeof(f_sl_select_stmts[list_index][statement_type].data));
    }
}

static sqlite3_stmt *GetServiceListUpdateStatement(
                            UBYTE                       list_id,
                            SL_STATEMENT_UPDATE_TYPE    statement_type)
{
    STATUS  status = OK;
    UBYTE   sql_query[MAX_QUERY_SIZE] = {0};

    if (NULL == f_sl_update_stmts[list_id][statement_type])
    {
        switch (statement_type)
        {
            case SL_STATEMENT_UPDATE_TYPE_CREATE_LIST:
            {
                GET_SQL_STMT_CREATE_SERVICE_LIST(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_ADD_SERVICE:
            {
                GET_SQL_STMT_INSERT_INTO_SERVICE_LIST(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE:
            {
                GET_SQL_STMT_UPDATE_ITEM_IN_SERVICE_LIST(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_DELETE_SERVICE:
            {
                GET_SQL_STMT_DELETE_ITEM_IN_SERVICE_LIST(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_RESET_RECPOS:
            {
                GET_SQL_STMT_RESET_SERVICE_LIST_SEQUENCE(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS:
            {
                GET_SQL_STMT_DECREMENT_REC_POS(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS:
            {
                GET_SQL_STMT_UPDATE_REC_POS(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_REMOVE_ALL_ENTRY:
            {
                GET_SQL_STMT_DELETE_ALL_ITEMS_IN_SERVICE_LIST(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_UPDATE_TYPE_ADD_ALL_SERVICE:
            {
                GET_SQL_STMT_ADD_ALL_SCANNED_ITEMS_IN_SERVICE_LIST(sql_query, list_id);
            }
                break;

            default:
            {
                EPGE_DBG(("GetServiceListUpdateStatement: <ERROR> statement_type: %d", statement_type));
                status = ERROR;
            }
                break;
        }
        if (OK == status)
        {
            status = DP_SQLITE3_PREPARE_V2(g_slm_db_handle, (char *)sql_query, -1,
                            &f_sl_update_stmts[list_id][statement_type], 0);
            EPGE_DBG(("GetServiceListUpdateStatement: sqlite3_prepare_v2: status[%d] "
                    "statement_type[%d] sql_query[%s] handle[%x]", status,
                    statement_type, sql_query, f_sl_update_stmts[list_id][statement_type]));
        }
    }
    return f_sl_update_stmts[list_id][statement_type];
}

static void GetServiceListSelectStatement(UBYTE                     list_id,
                                          SL_STATEMENT_SELECT_TYPE  statement_type,
                                          SL_STATEMENTS             **sl_statement)
{
    STATUS  status = OK;
    UBYTE   sql_query[MAX_QUERY_SIZE] = {0};
    SL_STATEMENTS *sl_select_stmts = &(f_sl_select_stmts[list_id][statement_type]);

    if (NULL == sl_select_stmts->sqlite_statement)
    {
        switch (statement_type)
        {
            case SL_STATEMENT_SELECT_ITEM:
            {
                GET_SQL_STMT_GET_LIST_ITEM(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_SELECT_ALL_ITEMS:
            {
                GET_SQL_STMT_GET_LIST_ALL_ITEMS(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_SELECT_RECPOS_FROM_TRIPLET:
            {
                GET_SQL_STMT_GET_RECPOS_FROM_TRIPLET(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_SELECT_RECPOS_FROM_LCN:
            {
                GET_SQL_STMT_GET_RECPOS_FROM_LCN(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_SELECT_LIST_SIZE:
            {
                GET_SQL_STMT_GET_LIST_SIZE(sql_query, list_id);
            }
                break;

            case SL_STATEMENT_SELECT_MISSING_SERVICE:
            {
                GET_SQL_STMT_GET_MISSING_SERVICE(sql_query, list_id);
            }
                break;

            default:
            {
                EPGE_DBG(("GetServiceListSelectStatement: <ERROR> "
                        "statement_type[%d]", statement_type));
                status = ERROR;
            }
                break;
        }
        if (OK == status)
        {
            status = DP_SQLITE3_PREPARE_V2(g_slm_db_handle,
                                        (char *)sql_query,
                                        -1,
                                        &sl_select_stmts->sqlite_statement,
                                        0);
            EPGE_DBG(("GetServiceListSelectStatement: sqlite3_prepare_v2: "
                    "status[%d] statement_type[%d] sql_query[%s] sql_stmt[%x]",
                    status, statement_type, sql_query,
                    sl_select_stmts->sqlite_statement));
        }
    }
    if (NULL != sl_select_stmts->sqlite_statement)
    {
        *sl_statement = sl_select_stmts;
    }
    else
    {
        EPGE_DBG(("GetServiceListSelectStatement: <ERROR> "
                "statement_type[%d] not selected", statement_type));
    }
}

static STATUS OpenSLMDb(sqlite3 **db_handle, BOOLEAN attach_service_db)
{
    STATUS  status = ERROR;
    UBYTE   sql_query[MAX_QUERY_SIZE] = {0};
    UBYTE   *err_msg = 0;

    PREPARE_DB_NAME_QUERY(sql_query);

    status = sqlite3_open((char *)sql_query, db_handle);
    EPGE_DBG(("OpenSLMDb: sqlite3_open: status[%d] handle[0x%X] "
            "query[%s]", status, *db_handle, sql_query));
    if (SQLITE_OK != status)
    {
        EPGE_DBG(("Can't open database: %s", sqlite3_errmsg(*db_handle)));
        sqlite3_close(*db_handle);
    }
    else
    {
        if (attach_service_db)
        {
            PREPARE_SERVICE_TABLE_ATTACH_STMT(sql_query);
            status = sqlite3_exec(*db_handle,
                                  (char *)sql_query,
                                  NULL,
                                  NULL,
                                  (char **)&err_msg);
            EPGE_DBG(("OpenSLMDb: sqlite3_exec: status[%d] query[%s] "
                    "err_msg[%s]", status, sql_query, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }
        }
        status = ApplyDbProperties(db_handle, attach_service_db);
    }
    return status;
}

static STATUS ApplyDbProperties(sqlite3 **db_handle,
                                BOOLEAN service_db_attached)
{
    STATUS status = ERROR;
    UBYTE *err_msg = NULL;

    status = sqlite3_exec(*db_handle,
                          SQL_STMT_PRAGMA_READ_UNCOMMITTED,
                          NULL,
                          NULL,
                          (char **)&err_msg);
    EPGE_DBG(("ApplyDbProperties: sqlite3_exec: status[%d] query[%s] err_msg[%s]",
            status, SQL_STMT_PRAGMA_READ_UNCOMMITTED, err_msg));
    if (err_msg)
    {
        sqlite3_free(err_msg);
        err_msg = NULL;
    }

    if (TRUE == service_db_attached)
    {
        status = sqlite3_exec(*db_handle,
                              SQL_STMT_PRAGMA_READ_UNCOMMITTED_SERVICE_DB,
                              NULL,
                              NULL,
                              (char **)&err_msg);
        EPGE_DBG(("ApplyDbProperties: sqlite3_exec: status[%d] query[%s] err_msg[%s]",
                status, SQL_STMT_PRAGMA_READ_UNCOMMITTED_SERVICE_DB, err_msg));
        if (err_msg)
        {
            sqlite3_free(err_msg);
            err_msg = NULL;
        }
    }

    status = sqlite3_exec(*db_handle,
                          SQL_STMT_PRAGMA_CACHE_SIZE_DEFAULT,
                          NULL,
                          NULL,
                          NULL);
    EPGE_DBG(("ApplyDbProperties: sqlite3_exec: status[%d] query[%s] err_msg[%s]",
            status, SQL_STMT_PRAGMA_CACHE_SIZE_DEFAULT, err_msg));

    status = sqlite3_exec(*db_handle,
                          SQL_STMT_PRAGMA_JOURNAL_MODE_OFF,
                          NULL,
                          NULL,
                          NULL);
    EPGE_DBG(("ApplyDbProperties: sqlite3_exec: status[%d] query[%s] err_msg[%s]",
            status, SQL_STMT_PRAGMA_JOURNAL_MODE_OFF, err_msg));

    status = sqlite3_exec(*db_handle,
                          SQL_STMT_PRAGMA_SYNCHRONOUS_OFF,
                          NULL,
                          NULL,
                          NULL);
    EPGE_DBG(("ApplyDbProperties: sqlite3_exec: status[%d] query[%s] err_msg[%s]",
            status, SQL_STMT_PRAGMA_SYNCHRONOUS_OFF, err_msg));
    return status;
}

static STATUS AllocateQuery(_in_ UBYTE              filter_count,
                            _out_ COMPOSITE_FILTER  **comp_filter,
                            _out_ UBYTE             **filter_string)
{
    *comp_filter = (COMPOSITE_FILTER *)DP_Malloc(sizeof(COMPOSITE_FILTER));
    if (NULL == *comp_filter)
    {
        return ERROR;
    }

    memset(*comp_filter, 0x00, sizeof(COMPOSITE_FILTER));

    (*comp_filter)->sql_statment = (SQL_STATMENT *)DP_Malloc(
                                    filter_count * sizeof(SQL_STATMENT));
    if (NULL == (*comp_filter)->sql_statment)
    {
        DP_Free((*comp_filter));
        return ERROR;
    }

    memset((*comp_filter)->sql_statment, 0x00, filter_count * sizeof(SQL_STATMENT));

    *filter_string = (UBYTE *)DP_Malloc(MAX_QUERY_STRING_LENGTH);
    if (NULL == *filter_string)
    {
        DP_Free((*comp_filter)->sql_statment);
        DP_Free(*comp_filter);
        return ERROR;
    }
    memset(*filter_string, 0x00, MAX_QUERY_STRING_LENGTH);

    return OK;
}

static void DeAllocateQuery(_in_out_ COMPOSITE_FILTER **comp_filter,
                            _in_out_ UBYTE **filter_string)
{
    if (NULL != *comp_filter)
    {
        if (NULL != (*comp_filter)->sql_statment)
        {
            DP_Free((*comp_filter)->sql_statment);
            (*comp_filter)->sql_statment = NULL;
        }
        DP_Free(*comp_filter);
        *comp_filter = NULL;
    }
    if (NULL != *filter_string)
    {
        DP_Free(*filter_string);
        *filter_string = NULL;
    }
}

static void SatelliteTypeToSQL(_in_ NETWORK_ID_FILTER_INFO nw_id_info, _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);
    ULONG nw_id_indx = 0;

    EPGE_DBG(("SatelliteTypeToSQL SQL before %s", sql_query));

    query_index += sprintf((char *)&sql_query[query_index], "(s_DeliveryId ");

    if (nw_id_info.include_flag == TRUE)
    {
        query_index += sprintf((char *)&sql_query[query_index], "IN (");
    }
    else
    {
        query_index += sprintf((char *)&sql_query[query_index], "NOT IN (");
    }

    for (nw_id_indx = 0; nw_id_indx <= nw_id_info.nw_id_list_size; nw_id_indx++)
    {
        if(nw_id_indx >= 1)
        {
            query_index += sprintf((char *)&sql_query[query_index], ",");
        }
        query_index += sprintf((char *)&sql_query[query_index], "%d", nw_id_info.nw_id_list[nw_id_indx]);
    }

    query_index += sprintf((char *)&sql_query[query_index], "))%s", sqlAND);

    EPGE_DBG(("SatelliteTypeToSQL SQL after %s", sql_query));
}

static void ProcessServiceFilter(
                        _in_ EPG_SERVICE_LIST_FILTER *service_filter,
                        _in_ DB_TABLE_TYPE           from,
                        _in_ BOOLEAN                 genre_exclude,
                        _out_ UBYTE                  *where,
                        _out_ UBYTE                  *fav_user_id,
                        _out_ ULONG                  *system_flags)
{
    USHORT  hidden_ch = 0;

    *system_flags |= BIT_SERVICE_PRIMARY;

    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
                == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
    {
        ServiceMaskToSQL(service_filter->serv_type_mask, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_START_CHANNEL)
        == DVB_SERVICE_FILTER_MASK_START_CHANNEL)
    {
        ServiceStartNoToSQL(service_filter->start_chan_num, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_END_CHANNEL)
        == DVB_SERVICE_FILTER_MASK_END_CHANNEL)
    {
        ServiceEndNoToSQL(service_filter->end_chan_num, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
        == DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
    {
        GenreToSQL(&(service_filter->service_genre_info),
            from, genre_exclude, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_RADIO_GROUP)
        == DVB_SERVICE_FILTER_MASK_RADIO_GROUP)
    {
        RadioGroupToSQL(where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP)
        == DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP)
    {
        FAVOURITES_GetUserIDFromFavouriteUserIDMask(
            service_filter->fav_user_id_mask, fav_user_id);
        FavouriteGroupToSQL(fav_user_id, service_filter->list_type,
            service_filter->list_sub_type, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_EIT_INFO)
        == DVB_SERVICE_FILTER_MASK_EIT_INFO)
    {
        EITInfoToSQL(service_filter->eit_info, system_flags);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_EPG_INFO)
        == DVB_SERVICE_FILTER_MASK_EPG_INFO)
    {
        EPGInfoToSQL(service_filter->epg_info_bits, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE)
        == DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE)
    {
        EPGE_DBG(("\n\n**DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE Not Implemented**\n\n"));
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_STRING_TYPE)
        == DVB_SERVICE_FILTER_MASK_STRING_TYPE)
    {
        StringSearchToSQL(service_filter->string_search_criteria,
            service_filter->search_string[0], where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE)
        == DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE)
    {
        EPGE_DBG(("\n**DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE Not Implemented**\n"));
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_USER_LIST_SOURCE )
        == DVB_SERVICE_FILTER_MASK_USER_LIST_SOURCE)
    {
        UserListSourceToSQL(service_filter->user_list_source,
            service_filter->fav_user_id_mask, where);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_CA_TYPE)
        == DVB_SERVICE_FILTER_MASK_CA_TYPE)
    {
        CATypeToSQL(service_filter->ca_type_mask, where, system_flags);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_CRITERIA_FLAG)
        == DVB_SERVICE_FILTER_MASK_CRITERIA_FLAG)
    {
        CriteriaFlagToSQL(service_filter->service_criteria_flags, system_flags);
    }
    if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
        == DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
    {
        DeliveryTypeToSQL(service_filter->delivery_type_mask, where);
    }
    if((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE) == DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE)
    {
        SatelliteTypeToSQL(service_filter->nw_id_info, where);
    }
    if ((service_filter->filter_mask
                     & DVB_SERVICE_FILTER_MASK_BROADCASTER_DOWNLOAD_CHANNELS)
                     == DVB_SERVICE_FILTER_MASK_BROADCASTER_DOWNLOAD_CHANNELS)
    {
        ServiceMaskToSQL(service_filter->serv_type_mask, where);
    }

    /* Hidden channel number should not be given to EPG */
    if ((NETWORK_TYPE_MASK_BROADCASTER == service_filter->net_type) &&
        (OK == CLIENT_GetBroadcasterHiddenLCN(&hidden_ch)))
    {
        EPGE_DBG(("Appending the end channel number to avoid hidden LCN"));
        ServiceEndNoToSQL(hidden_ch, where);
    }
    /* Remove the last AND */
    DPUTIL_RemoveLastStr((char *)where, (char *)sqlAND);
}

static void FormTheBasicQuery(_in_ EPG_SERVICE_LIST_FILTER  *list_filter,
                              _in_ SQL_STATMENT             *sql_statment)
{
    if ((list_filter->filter_mask & DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP) > 0)
    {
        FavoriteToSQL(list_filter->net_type, list_filter->list_type,
            list_filter->list_sub_type, sql_statment);
    }
    else if ((list_filter->filter_mask & DVB_SERVICE_FILTER_MASK_BLOCK_SERVICE) > 0)
    {
        BlockedToSQL(list_filter->net_type, list_filter->list_type,
            list_filter->list_sub_type, sql_statment);
    }
    else if ((list_filter->filter_mask & DVB_SERVICE_FILTER_MASK_OTHER_NW_SOURCE) > 0)
    {
        OtherNWSourceToSQL(list_filter->other_nw_source_mask,
            list_filter->list_type, list_filter->list_sub_type, sql_statment);
    }
    else
    {
        GeneralToSQL(list_filter->net_type, sql_statment);
    }
}

static void FavoriteToSQL(_in_ ULONG            net_type,
                          _in_ ULONG            list_type,
                          _in_ ULONG            list_sub_type,
                          _out_ SQL_STATMENT    *sql_statment)
{
    sql_statment->from = DB_TABLE_TYPE_FAVORITE;
    sql_statment->on_query = DB_TABLE_TYPE_FAVORITE;
    sql_statment->join_table = DB_TABLE_TYPE_SERVICE;

    switch (list_type)
    {
        case EPG_SERVICE_LIST_TYPE_AUTO:
            FillAutoList(list_sub_type, net_type,
                    DB_TABLE_TYPE_FAVORITE, sql_statment);
        break;

        case EPG_SERVICE_LIST_TYPE_MANUAL:
            FillManualList(list_sub_type, net_type, sql_statment);
        break;

        case EPG_SERVICE_LIST_TYPE_UNIQUE:
            sql_statment->is_distinct = TRUE;
            FillUniqueList(list_sub_type, net_type, sql_statment);
        break;
    }

    /* Add AND at end of the filter */
    if (sql_statment->where[0] != '\0')
    {
        strcat((char *)sql_statment->where, sqlAND);
    }
    EPGE_DBG(("FavoriteToSQL: from[%d] on_query[%d] jojn_table[%d] join_type[%d]",
        sql_statment->from, sql_statment->on_query, sql_statment->join_table,
        sql_statment->join_type));
}

static void BlockedToSQL(_in_ ULONG         net_type,
                         _in_ ULONG         list_type,
                         _in_ ULONG         list_sub_type,
                         _out_ SQL_STATMENT *sql_statment)
{
    sql_statment->from = DB_TABLE_TYPE_BLOCKED;
    sql_statment->on_query = DB_TABLE_TYPE_BLOCKED;
    sql_statment->join_table = DB_TABLE_TYPE_SERVICE;

    FillAutoList(list_sub_type, net_type, DB_TABLE_TYPE_BLOCKED, sql_statment);

    /* Add AND at end of the filter */
    if (sql_statment->where[0] != '\0')
    {
        strcat((char *)sql_statment->where, sqlAND);
    }
}

static void GeneralToSQL(_in_ ULONG         net_type,
                         _out_ SQL_STATMENT *sql_statment)
{
    USHORT query_index = strlen((char *)sql_statment->where);

    sql_statment->from = DB_TABLE_TYPE_SERVICE;

    if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
    {
        sprintf((char *)&sql_statment->where[query_index],
                "("SERVICE_COL_FLAGS"&%u)>0"sqlAND,
                SYSTEMFLAGS_BITMASK_GENERAL_SERVICE);
    }
    else if (NETWORK_TYPE_MASK_OTHER == net_type)
    {
        sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
    }
    EPGE_DBG(("GeneralToSQL SQL after %s", sql_statment->where));
}

static void OtherNWSourceToSQL(_in_ ULONG           other_nw_source_mask,
                               _in_ ULONG           list_type,
                               _in_ ULONG           list_sub_type,
                               _out_ SQL_STATMENT   *sql_statment)
{
    sql_statment->from = DB_TABLE_TYPE_SERVICE;

    if (OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH == other_nw_source_mask)
    {
        sql_statment->system_flags |= BIT_IN_3RD_PARTY_SCAN;
    }
    else if (OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED == other_nw_source_mask)
    {
        if (EPG_SERVICE_LIST_SUB_TYPE_VALID == list_sub_type)
        {
            /* Note: Need to implement for valid services */
            sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
        }
        else
        {
            sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
        }
    }
    EPGE_DBG(("OtherNWSourceToSQL SQL after %s", sql_statment->where));
}


static void FillAutoList(_in_ ULONG         list_sub_type,
                         _in_ ULONG         net_type,
                         _in_ DB_TABLE_TYPE table_type,
                         _out_ SQL_STATMENT *sql_statment)
{
    USHORT  query_index = 0;
    char    *table_name = GetTableName(table_type);

    switch (list_sub_type)
    {
        case EPG_SERVICE_LIST_SUB_TYPE_VALID:
            sql_statment->join_type = TABLE_JOIN_TYPE_INNER;
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)sql_statment->where, "%s."SERVICE_COL_LCN" < %lu",
                    table_name, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                /* Note: Need to implement for valid services */
                sprintf((char *)sql_statment->where, "%s."SERVICE_COL_LCN" >= %lu",
                    table_name, rdPARTY_FAVORITE_START);

                sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
            }
        break;

        case EPG_SERVICE_LIST_SUB_TYPE_ALL:
            sql_statment->join_type = TABLE_JOIN_TYPE_LEFT;
            query_index = sprintf((char *)sql_statment->where,
                " %s."SERVICE_COL_LCN" NOT NULL ", table_name); /* do not select holes */
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%s%s."SERVICE_COL_LCN" < %lu", sqlAND, table_name, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%s%s."SERVICE_COL_LCN" >= %lu",
                    sqlAND, table_name, rdPARTY_FAVORITE_START);
                sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
            }
            break;

        case EPG_SERVICE_LIST_SUB_TYPE_INVALID:
            sql_statment->join_type = TABLE_JOIN_TYPE_LEFT;
            query_index = sprintf((char *)sql_statment->where,
                TABLE_SERVICE"."SERVICE_COL_LCN" IS NULL AND %s."SERVICE_COL_LCN" NOT NULL ", table_name);
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%s%s."SERVICE_COL_LCN" < %lu", sqlAND, table_name, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%s%s."SERVICE_COL_LCN" >= %lu", sqlAND, table_name, rdPARTY_FAVORITE_START);
            }
        break;

        default:
            break;
    }
}

static void FillManualList(_in_ ULONG           list_sub_type,
                           _in_ ULONG           net_type,
                           _out_ SQL_STATMENT   *sql_statment)
{
    switch (list_sub_type)
    {
        case EPG_SERVICE_LIST_SUB_TYPE_VALID:
            sql_statment->join_type = TABLE_JOIN_TYPE_INNER;
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)sql_statment->where, "Favorite.s_LCN < %lu",
                    rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                /* Note: Need to implement for valid services */
                sprintf((char *)sql_statment->where, "Favorite.s_LCN >= %lu",
                    rdPARTY_FAVORITE_START);

                sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
            }
        break;

        case EPG_SERVICE_LIST_SUB_TYPE_ALL:
            sql_statment->join_type = TABLE_JOIN_TYPE_LEFT;
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)sql_statment->where,
                    "(Favorite.s_LCN < %lu" sqlOR "Favorite.s_LCN = %lu) ", rdPARTY_FAVORITE_START,ILLEGAL_CHANNEL_NUMBER);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                sprintf((char *)sql_statment->where,
                    "(Favorite.s_LCN >= %lu" sqlAND "Favorite.s_LCN != %lu) ", rdPARTY_FAVORITE_START,ILLEGAL_CHANNEL_NUMBER);
            }
        break;

        /* Note: Need to implement INVALID subtype */
        case EPG_SERVICE_LIST_SUB_TYPE_INVALID:
            break;

        default:
            break;
    }
}

static void FillUniqueList(_in_ ULONG           list_sub_type,
                           _in_ ULONG           net_type,
                           _out_ SQL_STATMENT   *sql_statment)
{
    USHORT query_index = 0;

    switch (list_sub_type)
    {
        case EPG_SERVICE_LIST_SUB_TYPE_VALID:
            sql_statment->join_type = TABLE_JOIN_TYPE_INNER;
            query_index = sprintf((char *)sql_statment->where,
                " Favorite.s_LCN NOT NULL ");
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN < %lu", sqlAND, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                /* Note: Need to implement for valid services */
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN >= %lu",
                    sqlAND, rdPARTY_FAVORITE_START);

                sql_statment->system_flags |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
            }
        break;

        case EPG_SERVICE_LIST_SUB_TYPE_ALL:
            sql_statment->join_type = TABLE_JOIN_TYPE_LEFT;
            query_index = sprintf((char *)sql_statment->where,
                " Favorite.s_LCN NOT NULL ");
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN < %lu", sqlAND, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN >= %lu", sqlAND, rdPARTY_FAVORITE_START);
            }
        break;

        case EPG_SERVICE_LIST_SUB_TYPE_INVALID:
            sql_statment->join_type = TABLE_JOIN_TYPE_LEFT;
            query_index = sprintf((char *)sql_statment->where,
                TABLE_SERVICE".s_LCN IS NULL AND Favorite.s_LCN NOT NULL ");
            if (NETWORK_TYPE_MASK_BROADCASTER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN < %lu", sqlAND, rdPARTY_FAVORITE_START);
            }
            else if (NETWORK_TYPE_MASK_OTHER == net_type)
            {
                sprintf((char *)&sql_statment->where[query_index],
                    "%sFavorite.s_LCN >= %lu", sqlAND, rdPARTY_FAVORITE_START);
            }
        break;

        default:
            break;
    }
}

static void ProcessCommonServiceGenre(EPG_SERVICE_LIST_FILTER   *service_filter,
                                      SQL_STATMENT              *sql_statment,
                                      UBYTE                     *filter_string,
                                      USHORT                    *query_index,
                                      UBYTE                     *columns)
{
    ULONG   common_genre_value = SERV_GENRE_TYPE_COMMON;
    UBYTE   where_query[MAX_WHERE_QUERY_LENGTH] = {0};
    BOOLEAN common_genre_found = FALSE;
    UBYTE   genre_count = 0;
    UBYTE   fav_user_id = 0;

    EPGE_DBG(("ProcessCommonServiceGenre"));

    if (OK == CLIENT_GetCommonServiceGenreValue(&common_genre_value))
    {
        for (genre_count = 0; genre_count < service_filter->service_genre_info.genre_list_size; ++genre_count)
        {
            if (service_filter->service_genre_info.genre_list[genre_count] == common_genre_value)
            {
                EPGE_DBG(("ProcessCommonServiceGenre: Common Genre[%d] passed",
                    common_genre_value));

                common_genre_found = TRUE;
                break;
            }
        }

        if ((common_genre_found == TRUE) && (service_filter->service_genre_info.exclude == FALSE))
        {
            /* Form the service filter values with non-genre services */
            ProcessServiceFilter(service_filter,
                                  sql_statment->from,
                                  TRUE,
                                  where_query,
                                  &fav_user_id,
                                  &sql_statment->system_flags);

            *query_index += sprintf((char *)&filter_string[*query_index],
                "UNION SELECT %s %s FROM %s WHERE %s"sqlAND
                "("SERVICE_COL_FLAGS"&%lu)=%lu",
                (sql_statment->is_distinct == TRUE) ? "DISTINCT" : "",
                columns, GetTableName(sql_statment->from),
                where_query, sql_statment->system_flags,
                sql_statment->system_flags);
        }
    }
    else
    {
        EPGE_DBG(("ProcessCommonServiceGenre: Common Genre not defined"));
    }
}

static void ServiceMaskToSQL(_in_ ULONG serv_type_mask, _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);
    ULONG srv_type_mask = SERV_TYPE_MASK_DIGITAL_TV;
    ULONG service_type = 0;
    BOOLEAN is_added = FALSE;

    EPGE_DBG(("ServiceMaskToSQL SQL before %s %d, mask[%x]",
        sql_query,query_index,serv_type_mask));

    if (SERV_TYPE_MASK_ALL != serv_type_mask)
    {
        do
        {
            if (((serv_type_mask & srv_type_mask) > 0) &&
                ((service_type = DBS_API_GetServiceTypeFromMask(srv_type_mask)) > 0))
            {
                if (FALSE == is_added)
                {
                    query_index += sprintf((char *)&sql_query[query_index], "(");
                }

                query_index += sprintf((char *)&sql_query[query_index],
                    "s_Type = %lu%s", service_type, sqlOR);

                is_added = TRUE;
            }
            if (SERV_TYPE_MASK_LAST == srv_type_mask)
            {
                break;
            }
            srv_type_mask = srv_type_mask<<1;
        } while (srv_type_mask <= SERV_TYPE_MASK_LAST);

        if (TRUE == is_added)
        {
            /* Removing the last OR */
            query_index -= strlen((char *)sqlOR);

            sprintf((char *)&sql_query[query_index], ")%s", sqlAND);
        }
    }
    EPGE_DBG(("ServiceMaskToSQL SQL after %s",sql_query));
}

static void ServiceStartNoToSQL(_in_ ULONG start_chan_num,
        _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("ServiceStartNoToSQL SQL before %s", sql_query));

    if (start_chan_num > 0)
    {
        sprintf((char *)&sql_query[query_index],
            SQL_STMT_SERVICE_START_NUMBER sqlAND, start_chan_num);
    }
    EPGE_DBG(("ServiceStartNoToSQL SQL after %s",sql_query));
}

static void ServiceEndNoToSQL(_in_ ULONG end_chan_num, _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("ServiceEndNoToSQL SQL before %s", sql_query));

    if ((end_chan_num != rdPARTY_FAVORITE_START) && (end_chan_num != 0))
    {
        sprintf((char *)&sql_query[query_index],
            SQL_STMT_SERVICE_END_NUMBER sqlAND, end_chan_num);
    }
    EPGE_DBG(("ServiceEndNoToSQL SQL after %s",sql_query));
}

static void GenreToSQL(_in_ DVB_SERVICE_GENRE_INFO  *service_genre_info,
                       _in_ DB_TABLE_TYPE           table_type,
                       _in_ BOOLEAN                 exclude_flag,
                       _out_ UBYTE                  *sql_query)
{
    USHORT genre_index = 0;
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("GenreToSQL SQL before %s", sql_query));

    /* Pick non-genre services if exclude_flag is TRUE */
    if (TRUE == exclude_flag)
    {
        query_index += sprintf((char *)&sql_query[query_index],
            "%s.s_LCN NOT IN (SELECT s_LCN FROM GENRE)%s",
            GetTableName(table_type), sqlAND);
    }
    else if (service_genre_info->genre_list_size > 0)
    {
        query_index += sprintf((char *)&sql_query[query_index],
                "%s.s_LCN ", GetTableName(table_type));

        if (service_genre_info->exclude == TRUE)
        {
            query_index += sprintf((char *)&sql_query[query_index], "NOT IN (");
        }
        else
        {
            query_index += sprintf((char *)&sql_query[query_index], "IN (");
        }
        query_index += sprintf((char *)&sql_query[query_index],
            "SELECT s_LCN FROM Genre WHERE ");

        for (genre_index = 0; genre_index < service_genre_info->genre_list_size;
            genre_index ++)
        {
            query_index += sprintf((char *)&sql_query[query_index],
                "(s_Genre=%lu)%s", service_genre_info->genre_list[genre_index],
                sqlOR);
        }
        /* Removing the last OR */
        query_index -= strlen((char *)sqlOR);

        sprintf((char *)&sql_query[query_index], ")%s", sqlAND);
    }
    EPGE_DBG(("GenreToSQL SQL after %s",sql_query));
}

static void RadioGroupToSQL(_out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("RadioGroupToSQL SQL before %s",sql_query));

    sprintf((char *)&sql_query[query_index], "(s_Type = %u %s s_Type = %u)%s",
        SRVC_TYPE_DIGITAL_RADIO, sqlOR, SRVC_TYPE_FM_RADIO, sqlAND);

    EPGE_DBG(("RadioGroupToSQL SQL after %s",sql_query));
}

static void FavouriteGroupToSQL(_in_ UBYTE *fav_user_id,
        _in_ ULONG list_type, _in_ ULONG list_sub_type,
        _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);
    USHORT fav_start_index = 0;
    USHORT fav_end_index = 0;

    EPGE_DBG(("FavouriteGroupToSQL SQL before %s", sql_query));

    if (ALL_USER_ID != *fav_user_id)
    {
        query_index += sprintf((char *)&sql_query[query_index],
            "Favorite.s_UserID = %u", *fav_user_id);

        /* Appending the list range for manual mode */
        if ((EPG_SERVICE_LIST_TYPE_MANUAL == list_type)
            && (EPG_SERVICE_LIST_SUB_TYPE_ALL == list_sub_type))
        {
            fav_start_index = (*fav_user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
            fav_end_index = ((*fav_user_id + 1)  * ENGAPIFavouritesUserMaxNumOfFavServices());

            query_index += sprintf((char *)&sql_query[query_index],
                "%s "FAVORITE_COL_SEQ_NO">=%u %s "FAVORITE_COL_SEQ_NO"<%u",
                sqlAND, fav_start_index, sqlAND, fav_end_index);
        }
        strcpy((char *)&sql_query[query_index], sqlAND);
    }
    EPGE_DBG(("FavouriteGroupToSQL: user_id[%d] range[%d %d] SQL after %s",
        *fav_user_id, fav_start_index, fav_end_index, sql_query));
}

static void EITInfoToSQL(_in_ ULONG eit_info, _out_ ULONG *system_flags)
{
    if (EIT_INFO_SCH == eit_info)
    {
        *system_flags |= BIT_EIT_SCH_AVAIL;
    }
    else if (EIT_INFO_PF == eit_info)
    {
        *system_flags |= BIT_EIT_PF_AVAIL;
    }
}

static void EPGInfoToSQL(_in_ ULONG epg_info_bits, _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("EPGInfoToSQL SQL before %s", sql_query));
    if (epg_info_bits > 0)
    {
        query_index = sprintf((char *)&sql_query[query_index],
            "(s_EpgInfoBit & %lu)=%lu%s", epg_info_bits,
            epg_info_bits, sqlAND);
    }
    EPGE_DBG(("EPGInfoToSQL SQL after %s", sql_query));
}

static void StringSearchToSQL(_in_ USHORT string_search_criteria,
        _in_ UBYTE *search_string, _out_ UBYTE *sql_query)
{
    BOOLEAN query_added = TRUE;
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("StringSearchToSQL: String[%s] SQL before %s",
        search_string, sql_query));

    switch(string_search_criteria)
    {
        case START_WITH:
            query_index += sprintf((char *)&sql_query[query_index],
                STRING_SEARCH_FROM_START, search_string);
            break;
        case END_WITH:
            query_index += sprintf((char *)&sql_query[query_index],
                STRING_SEARCH_FROM_END, search_string);
            break;
        case CONTAINS:
            query_index += sprintf((char *)&sql_query[query_index],
                STRING_SEARCH_BETWEEN, search_string);
            break;
        default:
            query_added = FALSE;
            break;
    }

    if (TRUE == query_added)
    {
        strcat((char *)sql_query, sqlAND);
    }
    EPGE_DBG(("StringSearchToSQL SQL after %s", sql_query));
}

static void UserListSourceToSQL(_in_ ULONG user_list_source,
        _in_ ULONG user_mask, _out_ UBYTE *sql_query)
{
    BOOLEAN query_added = TRUE;
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("UserListSourceToSQL SQL before %s", sql_query));
    switch (user_list_source)
    {
        case USER_LIST_SOURCE_TYPE_BLOCK:
            query_index += sprintf((char *)&sql_query[query_index],
                "s_Blocked = 1");
            break;
        case USER_LIST_SOURCE_TYPE_FAVOURITE:
            query_index += sprintf((char *)&sql_query[query_index],
                "(Favorite.s_UserID & %lu)>0", user_mask);
            break;
        case USER_LIST_SOURCE_TYPE_PROFILE_SERVICE:
        case USER_LIST_SOURCE_TYPE_AUTO_FAV:
            query_added = FALSE;
            break;
    }
    if (TRUE == query_added)
    {
        strcat((char *)sql_query, sqlAND);
    }
    EPGE_DBG(("UserListSourceToSQL SQL after %s", sql_query));
}

static void CATypeToSQL(_in_ ULONG ca_type_mask,
                        _in_ UBYTE *sql_query,
                        _out_ ULONG *system_flags)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("CATypeToSQL SQL before %s", sql_query));
    switch (ca_type_mask)
    {
        case CA_TYPE_MASK_FTA:
            *system_flags |= BIT_FREE_CA_MODE;
            break;
        case CA_TYPE_MASK_SCRAMBLED:
            query_index += sprintf((char *)&sql_query[query_index],
                "("SERVICE_COL_FLAGS"&%u)=0" sqlAND, BIT_FREE_CA_MODE);
            break;
        case CA_TYPE_MASK_ALL:
        default:
            break;
    }
    EPGE_DBG(("CATypeToSQL SQL after %s", sql_query));
}

static void CriteriaFlagToSQL(_in_ ULONG service_criteria_flags,
                _out_ ULONG *system_flags)
{
    if (SERVICE_CRITERIA_FLAG_CATCHUP_AVAILABLE == service_criteria_flags)
    {
        *system_flags |= BIT_IS_CATCHUP;
    }
    else if (SERVICE_CRITERIA_FLAG_RESTART_AVAILABLE == service_criteria_flags)
    {
        *system_flags |= BIT_IS_RESTART;
    }
    else if (SERVICE_CRITERIA_FLAG_CDVR_AVAILABLE == service_criteria_flags)
    {
        *system_flags |= BIT_IS_NPVR;
    }
}

static void DeliveryTypeToSQL(_in_ ULONG    delivery_type_mask,
                              _in_ UBYTE    *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);

    EPGE_DBG(("DeliveryTypeToSQL SQL before %s, Mask 0x%X",
            sql_query, delivery_type_mask));

    if (SERVICE_DELIVERY_TYPE_TERRESTRIAL ==
            (delivery_type_mask & SERVICE_DELIVERY_TYPE_TERRESTRIAL))
    {
        sprintf((char *)&sql_query[query_index],"("
                SQL_STMT_DELIVERY_TYPE_CONDITION sqlOR
                SQL_STMT_DELIVERY_TYPE_CONDITION")",
                SERVICE_DELIVERY_TYPE_TERRESTRIAL, SERVICE_DELIVERY_TYPE_TERRESTRIAL,
                SERVICE_DELIVERY_TYPE_TERRESTRIAL2, SERVICE_DELIVERY_TYPE_TERRESTRIAL2);
    }
    else if (SERVICE_DELIVERY_TYPE_IP ==
        (delivery_type_mask & SERVICE_DELIVERY_TYPE_IP))
    {
        sprintf((char *)&sql_query[query_index],"("
                SQL_STMT_DELIVERY_TYPE_CONDITION sqlOR
                SQL_STMT_DELIVERY_TYPE_CONDITION")",
                SERVICE_DELIVERY_TYPE_IP, SERVICE_DELIVERY_TYPE_IP,
                SERVICE_DELIVERY_TYPE_IP_EX, SERVICE_DELIVERY_TYPE_IP_EX);
    }
    else
    {
        sprintf((char *)&sql_query[query_index],
                SQL_STMT_DELIVERY_TYPE_CONDITION,
                (int)delivery_type_mask, (int)delivery_type_mask);
    }
    strcat((char *)sql_query, sqlAND);
    EPGE_DBG(("DeliveryTypeToSQL SQL after %s", sql_query));
}

static void ValidateServiceList(_in_ EPG_SERVICE_LIST           *serv_list,
                                _in_out_ UBYTE                  *list_id,
                                _out_ EPG_SERVICE_LIST_STATUS   *list_status)
{
    STATUS      status = OK;
    SLM_RECORD  slm_record = {0};
    USHORT      num_fav_requested = 0;
    USHORT      num_broadcast_requested = 0;
    USHORT      num_ons_requested = 0;
    USHORT      num_entry = 0;
    UBYTE       filter_index = 0;

    EPGE_DBG(("ValidateServiceList: category[%d] filter_count[%d] *list_id[%d]",
        serv_list->list_category, serv_list->filter_count, *list_id));

    /* Getting the free list entry */
    if (INVALID_SERVICE_LIST_INDEX == *list_id)
    {
        slm_record.list_id = INVALID_SERVICE_LIST_INDEX;
        status = SERVICEQUERY_GetSLMInfo(
                        SLM_STATEMENT_SELECT_FREE_ENTRY, &slm_record);
        EPGE_DBG(("ValidateServiceList: status[%d] list_id[%d]",
                status, slm_record.list_id));
        if (OK == status)
        {
            *list_id = slm_record.list_id;
        }
    }
    if (OK == status)
    {
        switch (serv_list->list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_GENERAL:
            {
                while (filter_index < serv_list->filter_count)
                {
                    if (USER_INFO_NONE != serv_list->service_filter[filter_index].fav_user_id_mask)
                    {
                        /* General list for Favorite  */
                        num_fav_requested ++;

                        if (((filter_index + 1) < EPGE_MAX_FILTER_COUNT) &&
                            (USER_INFO_NONE != serv_list->service_filter[filter_index].fav_user_id_mask))
                        {
                            filter_index += 2; // Jump 2 filters (BAT+ONS)
                        }
                        else
                        {
                            filter_index += 1;
                        }
                    }
                    else if (serv_list->service_filter[filter_index].net_type == NETWORK_TYPE_MASK_BROADCASTER)
                    {
                        /* General list for Broadcaster service */
                        num_broadcast_requested ++;
                        ++filter_index;
                    }
                    else if (serv_list->service_filter[filter_index].net_type == NETWORK_TYPE_MASK_OTHER)
                    {
                        /* General list for Other network service */
                        num_ons_requested ++;
                        ++filter_index;
                    }
                }
                EPGE_DBG(("ValidateServiceList: GENERAL: num_fav_requested[%d], "
                    "num_broadcast_requested[%d], num_ons_requested[%d]",
                    num_fav_requested, num_broadcast_requested, num_ons_requested));

                if (num_fav_requested > 0)
                {
                    num_entry = 0;
                    num_entry = GetNumberOfFilteredListsAllocated(EPG_SERVICE_LIST_CATEGORY_FAVOURITE,
                        GENERAL_LIST_SUB_TYPE_MASK_FAV);

                    EPGE_DBG(("ValidateServiceList: status:%d FAV_size[%d]", status, num_entry));
                    if (num_fav_requested + num_entry > EPGE_MAX_FILTERED_FAVOURITE_LIST)
                    {
                        *list_id = INVALID_SERVICE_LIST_INDEX;
                    }
                }
                if ((num_ons_requested > 0) && (*list_id != INVALID_SERVICE_LIST_INDEX))
                {
                    num_entry = 0;
                    num_entry = GetNumberOfFilteredListsAllocated(EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,
                        GENERAL_LIST_SUB_TYPE_MASK_ONS_STORED);

                    EPGE_DBG(("ValidateServiceList: status:%d ONS_size[%d]", status, num_entry));
                    if (num_ons_requested + num_entry > EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED)
                    {
                        *list_id = INVALID_SERVICE_LIST_INDEX;
                    }
                }
                if ((num_broadcast_requested > 0) && (*list_id != INVALID_SERVICE_LIST_INDEX))
                {
                    num_entry = 0;
                    num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                        GENERAL_LIST_SUB_TYPE_MASK_BROADCASTER);

                    EPGE_DBG(("ValidateServiceList: status:%d BAT_size[%d]", status, num_entry));
                    if (num_broadcast_requested + num_entry > EPGE_MAX_FILTERED_BROADCASTER_LIST)
                    {
                        *list_id = INVALID_SERVICE_LIST_INDEX;
                    }
                }

                if (*list_id == INVALID_SERVICE_LIST_INDEX)
                {
                    *list_status = NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY;
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                num_entry = 0;
                num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                    GENERAL_LIST_SUB_TYPE_MASK_FAV);

                EPGE_DBG(("ValidateServiceList: status:%d FAV_size[%d]", status, num_entry));
                if (num_entry >= EPGE_MAX_FILTERED_FAVOURITE_LIST)
                {
                    *list_id = INVALID_SERVICE_LIST_INDEX;
                    *list_status = NUM_LIST_EXCEED_MAX_FAVOURITE_LIST_CAPACITY;
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            {
                num_entry = 0;
                num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                    GENERAL_LIST_SUB_TYPE_MASK_NONE);

                EPGE_DBG(("ValidateServiceList: status:%d BLOCK_size[%d]", status, num_entry));
                if (num_entry > 0)
                {
                    *list_id = INVALID_SERVICE_LIST_INDEX;
                    *list_status = NUM_LIST_EXCEED_MAX_BLOCK_LIST_CAPACITY;
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_SERVICE_GENRE:
            {
                num_entry = 0;
                num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                    GENERAL_LIST_SUB_TYPE_MASK_NONE);

                EPGE_DBG(("ValidateServiceList: status:%d GENRE_size[%d]", status, num_entry));
                if (num_entry > 0)
                {
                    *list_id = INVALID_SERVICE_LIST_INDEX;
                    *list_status = NUM_LIST_EXCEED_MAX_CATEGORY_LIST_CAPACITY;
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_SEARCH:
            {
                num_entry = 0;
                num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                    GENERAL_LIST_SUB_TYPE_MASK_NONE);

                EPGE_DBG(("ValidateServiceList: status:%d SEARCH_size[%d]", status, num_entry));
                if (num_entry >= EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED)
                {
                    *list_id = INVALID_SERVICE_LIST_INDEX;
                    *list_status = NUM_LIST_EXCEED_MAX_OTHER_NETWORK_SEARCH_LIST_CAPACITY;
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            {
                num_entry = 0;
                num_entry = GetNumberOfFilteredListsAllocated(serv_list->list_category,
                    GENERAL_LIST_SUB_TYPE_MASK_ONS_STORED);

                EPGE_DBG(("ValidateServiceList: status:%d ONS_size[%d]", status, num_entry));
                if (num_entry >= EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED)
                {
                    *list_id = INVALID_SERVICE_LIST_INDEX;
                    *list_status = NUM_LIST_EXCEED_MAX_OTHER_NETWORK_STORED_LIST_CAPACITY;
                }
            }
                break;

            default:
                break;
        }
    }
    EPGE_DBG(("ValidateServiceList: *list_id[%d] *list_status[%d]",
        *list_status, *list_id));
}

static STATUS InsertIntoServiceList(_in_ UBYTE          list_id,
                                    _in_ UBYTE          *filter_string,
                                    _in_ COLUMN_TYPE     sort_column)
{
    STATUS  status = ERROR;
    int     sql_status = SQLITE_ERROR;
    UBYTE   *sql_string = NULL;
    UBYTE   *err_msg = NULL;

    if (NULL != filter_string)
    {
        sql_string = DP_Malloc(MAX_QUERY_STRING_LENGTH);
        if (NULL != sql_string)
        {
            memset(sql_string, 0x00, MAX_QUERY_STRING_LENGTH);

            if ((sort_column == COLUMN_TYPE_TRIPLET) ||
                (sort_column == COLUMN_TYPE_LCN))
            {
                GET_SQL_STMT_INSERT_INTO_SERVICE_LIST_BY_FILTER(
                                        sql_string, list_id, filter_string);
            }
            else
            {
                GET_SQL_STMT_INSERT_INTO_SERVICE_LIST_SORTED_BY_FILTER(
                                        sql_string, list_id, filter_string);
            }
            sql_status = sqlite3_exec(g_slm_db_handle,
                                      (char *)sql_string,
                                      NULL,
                                      NULL,
                                      (char **)&err_msg);
            EPGE_DBG(("InsertIntoServiceList: sqlite3_exec: "
                "status[%d] err_msg[%s]sql_string[%s]", sql_status,
                err_msg, sql_string));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }
            DP_Free(sql_string);
        }
    }
    if (SQLITE_OK == sql_status)
    {
        status = OK;
    }
    return status;
}

static void FormInvalidFavQuery(
                            _in_ COLUMN_TYPE     sort_column,
                            _in_ SQL_STATMENT   *invalid_fav_sql_stmt,
                            _out_ UBYTE *        fav_filter_string)
{
    USHORT      query_index = 0U;
    UBYTE       columns[MAX_SELECT_COLUMNS_LENGTH] = {0};

    if( (NULL != fav_filter_string) && (NULL != invalid_fav_sql_stmt))
    {
        SelectColumns(invalid_fav_sql_stmt->from,
                      sort_column,
                      columns);

        query_index += sprintf((char *)&fav_filter_string[query_index],
            "SELECT %s %s FROM %s",
            (invalid_fav_sql_stmt->is_distinct == TRUE) ? "DISTINCT" : "",
            columns, GetTableName(invalid_fav_sql_stmt->from));

        if (invalid_fav_sql_stmt->join_type != TABLE_JOIN_TYPE_INVALID)
        {
            query_index += sprintf((char *)&fav_filter_string[query_index],
                " %s %s ON %s", GetJoinTypeString(invalid_fav_sql_stmt->join_type),
                GetTableName(invalid_fav_sql_stmt->join_table),
                GetOnQueryString(invalid_fav_sql_stmt->on_query));
            if (DB_TABLE_TYPE_SERVICE == invalid_fav_sql_stmt->join_table)
            {
                /* Append system flags */
                query_index += snprintf((char *)&fav_filter_string[query_index],
                        (MAX_QUERY_STRING_LENGTH - query_index),
                        (char *)"%s ("SERVICE_COL_FLAGS"&%lu)=%lu",
                        sqlAND, invalid_fav_sql_stmt->system_flags,
                        invalid_fav_sql_stmt->system_flags);
            }
        }
        if (invalid_fav_sql_stmt->where[0] != '\0')
        {
            query_index += sprintf((char *)&fav_filter_string[query_index],
                " WHERE %s", invalid_fav_sql_stmt->where);
        }

        columns[0]='\0';

        GetColumnName(DB_TABLE_TYPE_FAVORITE, sort_column, columns);

        if ('\0' != columns[0])
        {
            query_index += sprintf((char *)&fav_filter_string[query_index],
                               " ORDER BY %s", columns);
        }
    }
}

static STATUS UpdateServiceList(_in_ UBYTE          list_id,
                                _in_ UBYTE          *filter_string,
                                _in_ BOOLEAN        is_manual_list,
                                _out_ USHORT        *list_size,
                                _out_ USHORT        *list_valid_size,
                                _in_ COLUMN_TYPE     sort_column,
                                _in_ UBYTE          *invalid_fav_sql_stmt)
{
    STATUS status = ERROR;
    SL_GET_DATA get_data = {0};

    status = InsertIntoServiceList(list_id, filter_string, sort_column);

    /* insert all invalid favourite services into bottom of the list*/
    if((OK == status) && (NULL != invalid_fav_sql_stmt) && ((0 != invalid_fav_sql_stmt[0])))
    {
        status = InsertIntoServiceList(list_id, invalid_fav_sql_stmt, sort_column);
    }
    EPGE_DBG(("UpdateServiceList: InsertIntoServiceList: status: %d", status));

    if (OK == status)
    {
        get_data.list_id = list_id;
        get_data.channel_number = SERVICE_LIST_GET_ALL_VALID_ENTRIES;
        status = SERVICEQUERY_GetServiceInfo(
                    SL_STATEMENT_SELECT_LIST_SIZE, &get_data);
        if (OK == status)
        {
            *list_valid_size = get_data.list_size;

            if (TRUE == is_manual_list)
            {
                get_data.channel_number = SERVICE_LIST_GET_ALL_ENTRIES;
                status = SERVICEQUERY_GetServiceInfo(
                                SL_STATEMENT_SELECT_LIST_SIZE, &get_data);
                if (OK == status)
                {
                    *list_size = get_data.list_size;
                }
            }
            else
            {
                *list_size = *list_valid_size;
            }
        }
    }
    EPGE_DBG(("UpdateServiceList: list_id: %d list_size: %d list_valid_size: %d",
        list_id, *list_size, *list_valid_size));
    return status;
}

static STATUS UpdateSLM(_in_ UBYTE                      *filter_string,
                        _in_ UBYTE                      fav_user_id,
                        _in_out_ EPG_SERVICE_LIST       *serv_list,
                        _out_ EPG_SERVICE_LIST_STATUS   *list_status,
                        _in_ COLUMN_TYPE                sort_column,
                        _in_ UBYTE                      *fav_filter_string)
{
    STATUS          status = ERROR;
    SLM_RECORD      slm_record = {0};
    SL_UPDATE_DATA  update_data = {0};
    UBYTE           list_id = INVALID_SERVICE_LIST_INDEX;
    ULONG           org_filter_str_len =0U;

    EPGE_ENTRY_DBG(("UpdateSLM"));

    /* concat string to get correct service list id  */
    if( (NULL != filter_string) && (NULL != fav_filter_string))
    {
        org_filter_str_len = strlen((char *)filter_string);

        strncat((char *)filter_string,(char *)fav_filter_string,MAX_QUERY_STRING_LENGTH);
    }

	slm_record.filter_count = serv_list->filter_count;
    slm_record.service_filter = &serv_list->service_filter[0];
    status = SERVICEQUERY_GetSLMInfo(
                    SLM_STATEMENT_SELECT_ENTRY_BY_FILTER, &slm_record);
    EPGE_DBG(("UpdateSLM: GetEntry: status[%d] id[%d] ref_count[%d] size[%d] "
        "valid_size[%d] type[%d] sub_type[%d] category[0x%X] access_mode[%d] "
        "is_modified[%d] in_use[%d] general_list_type[%d] count[%d]", status,
        slm_record.list_id, slm_record.list_refcount, slm_record.list_size,
        slm_record.num_valid_service, slm_record.list_type,
        slm_record.list_sub_type, slm_record.list_category,
        slm_record.list_access_mode, slm_record.is_modified,
        slm_record.is_list_in_use, (SERVICEQUERY_GetFilteredGeneralListType(slm_record.list_id)),
        slm_record.filter_count));
    /* If entry already available then update the information */
    if ((OK == status) && (TRUE == slm_record.is_list_in_use))
    {
        serv_list->list_size = slm_record.list_size;
        serv_list->num_valid_service = slm_record.num_valid_service;
        serv_list->list_type = slm_record.list_type;
        serv_list->list_sub_type = slm_record.list_sub_type;
        serv_list->list_category = slm_record.list_category;
        serv_list->list_access_mode = slm_record.list_access_mode;
        serv_list->list_id = slm_record.list_id;

        EPGE_DBG(("UpdateSLM: Same List requested: filter_string[%s]",
            filter_string));

        /* Updating the refcount */
        slm_record.list_refcount += 1;
        status = SERVICEQUERY_UpdateSLMTable(&slm_record);
        EPGE_DBG(("UpdateSLM: Increment RefCount: status[%d]", status));

        /* Updating the list counter */
        serv_list->list_counter = slm_record.list_refcount;
    }
    /* Update the new entry in the filter slot */
    else if ((OK == status) && (FALSE == slm_record.is_list_in_use))
    {
        list_id = slm_record.list_id;
        EPGE_DBG(("UpdateSLM: Reusing the List id: %d", list_id));
    }

    if (FALSE == slm_record.is_list_in_use)
    {
        ValidateServiceList(serv_list, &list_id, list_status);
        if (INVALID_SERVICE_LIST_INDEX != list_id)
        {
            /* Create list if not exist */
            update_data.list_id = list_id;
            status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_CREATE_LIST, &update_data);
            EPGE_DBG(("UpdateSLM: Create List: status[%d]", status));
            if (OK == status)
            {
                if (0 != org_filter_str_len)
                {
                    /* remove "insert all invalid fav list at end" query string from filter_string */
                    filter_string[org_filter_str_len] = '\0';
                }
                status = UpdateServiceList(list_id,
                                           filter_string,
                                           IS_MANUAL_LIST(serv_list->list_type,
                                                serv_list->list_sub_type),
                                           &serv_list->list_size,
                                           &serv_list->num_valid_service,
                                           sort_column,
                                           fav_filter_string);
            }
            if (OK == status)
            {
                serv_list->list_id = list_id;
                serv_list->list_counter = 1;

                /* concat string while storing. so that we can take correct service list id */
                if ((NULL != filter_string) && (NULL != fav_filter_string))
                {
                    strncat((char *)filter_string,(char *)fav_filter_string,MAX_QUERY_STRING_LENGTH);
                }
                status = UpdateListEntry(serv_list, filter_string,
                    serv_list->list_counter, fav_user_id);
                EPGE_DBG(("UpdateSLM: UpdateListEntry: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("No Free List available"));
        }
    }
    EPGE_DBG(("UpdateSLM: status[%d]", status));
    EPGE_EXIT_DBG(("UpdateSLM"));
    return status;
}

static STATUS UpdateListEntry(_in_ EPG_SERVICE_LIST *serv_list,
        _in_ UBYTE *filter_string, _in_ UBYTE ref_count, _in_ UBYTE user_id)
{
    STATUS      status = ERROR;
    SLM_RECORD  slm_record = {0};

    slm_record.list_id = serv_list->list_id;
    slm_record.list_refcount = ref_count;
    slm_record.list_size = serv_list->list_size;
    slm_record.num_valid_service = serv_list->num_valid_service;
    slm_record.list_type = serv_list->list_type;
    slm_record.list_sub_type = serv_list->list_sub_type;
    slm_record.list_category = serv_list->list_category;
    slm_record.list_access_mode = serv_list->list_access_mode;
    slm_record.user_id = user_id;
    slm_record.is_modified = FALSE; // New Entry
    slm_record.is_list_in_use = TRUE;
    slm_record.filter_count = serv_list->filter_count;
    slm_record.service_filter = &serv_list->service_filter[0];
    slm_record.criteria = serv_list->criteria;

    status = SERVICEQUERY_UpdateSLMTable(&slm_record);
    EPGE_DBG(("UpdateListEntry: status[%d]", status));
    return status;
}

static void GetSortColumn(_in_ UBYTE                list_category,
                          _in_ LIST_SORT_CRITERIA   *criteria,
                          _out_ DB_TABLE_TYPE       *table_type,
                          _out_ COLUMN_TYPE         *col_type)
{
    switch (list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            /* Always ordering the Favourite service as NVRAM order */
            *table_type = DB_TABLE_TYPE_FAVORITE;
            *col_type = COLUMN_TYPE_SEQ_NUMBER;
        break;

        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            /*
             * During FTA scan, the display order field for the scan service
             * which is already part of stored service, will be overridden
             * to the scanned offset. So, we are using the unique field LCN
             * for ordering in case of ONS stored service filtering.
             */
            *table_type = DB_TABLE_TYPE_SERVICE;
            *col_type = COLUMN_TYPE_LCN;
        break;

        default:
            *table_type = DB_TABLE_TYPE_SERVICE;
            /*
             * NOTE: Only few sort types are supported. Rest will be supported
             * on need basis
             */
            /* Apply list criteria passed */
            switch (criteria->type)
            {
                case LIST_SORT_TYPE_ALPHABET:
                    *col_type = COLUMN_TYPE_NAME;
                break;

                case LIST_SORT_TYPE_CHANNEL_NUMBER:
                    *col_type = COLUMN_TYPE_LCN;
                break;

                /* Apply BAT order if no filtering passed */
                default:
                    *col_type = COLUMN_TYPE_DISPLAY_ORDER;
                break;
            }
        break;
    }
}

static char *GetTableName(_in_ DB_TABLE_TYPE table_type)
{
    char *table_name = NULL;
    switch (table_type)
    {
        case DB_TABLE_TYPE_SERVICE:
            table_name = TABLE_SERVICE;
            break;
        case DB_TABLE_TYPE_BLOCKED:
            table_name = TABLE_BLOCKED;
            break;
        case DB_TABLE_TYPE_FAVORITE:
            table_name = TABLE_FAVORITE;
            break;
        default:
            break;
    }
    return table_name;
}

static char *GetJoinTypeString(_in_ TABLE_JOIN_TYPE join_type)
{
    char *table_join_type = NULL;
    switch (join_type)
    {
        case TABLE_JOIN_TYPE_LEFT:
            table_join_type = "LEFT JOIN";
            break;
        case TABLE_JOIN_TYPE_INNER:
            table_join_type = "INNER JOIN";
            break;
        case TABLE_JOIN_TYPE_RIGHT:
            table_join_type = "RIGHT JOIN";
            break;
        default:
            break;
    }
    return table_join_type;
}

static char *GetOnQueryString(_in_ DB_TABLE_TYPE table_type)
{
    char *on_query = NULL;
    switch (table_type)
    {
        case DB_TABLE_TYPE_FAVORITE:
            on_query = (char *)TABLE_SERVICE"."SERVICE_COL_LCN"="TABLE_FAVORITE"."FAVORITE_COL_LCN;
            break;
        case DB_TABLE_TYPE_BLOCKED:
            on_query = (char *)TABLE_SERVICE"."SERVICE_COL_LCN"="TABLE_BLOCKED"."BLOCKED_COL_LCN;
            break;
        default:
            break;
    }
    return on_query;
}

static void GetColumnName(_in_ DB_TABLE_TYPE   table_type,
                          _in_ COLUMN_TYPE     col_type,
                          _out_ UBYTE          *column_name)
{
    char *table_name = NULL;
    switch (col_type)
    {
        case COLUMN_TYPE_TRIPLET:
        {
            strcat((char *)column_name, SERVICE_COL_TRIPLET);
        }
            break;
        case COLUMN_TYPE_NAME:
        {
            strcat((char *)column_name, SERVICE_COL_NAME);
        }
            break;
        case COLUMN_TYPE_SEQ_NUMBER:
        {
            strcat((char *)column_name, FAVORITE_COL_SEQ_NO);
        }
            break;
        case COLUMN_TYPE_DISPLAY_ORDER:
        {
            strcat((char *)column_name, SERVICE_COL_DISPLAY_ORDER);
        }
            break;
        case COLUMN_TYPE_LCN:
        {
            table_name = GetTableName(table_type);
            if (NULL != table_name)
            {
                sprintf((char *)column_name, "%s." SERVICE_COL_LCN, table_name);
            }
        }
            break;
        default:
            break;
    }
}

/* This function will return the columns to be used in SELECT query */
static void SelectColumns(_in_ DB_TABLE_TYPE    table_type,
                          _in_ COLUMN_TYPE      sort_column,
                          _out_ UBYTE           *columns)
{
    char *column_name = NULL;

    strcpy((char *)columns, SERVICE_COL_TRIPLET);

    /* Append LCN column */
    switch (table_type)
    {
        case DB_TABLE_TYPE_SERVICE:
            column_name = ","SERVICE_COL_LCN;
            break;

        case DB_TABLE_TYPE_BLOCKED:
            column_name = ","TABLE_BLOCKED"."BLOCKED_COL_LCN;
            break;

        case DB_TABLE_TYPE_FAVORITE:
            column_name = ","TABLE_FAVORITE"."FAVORITE_COL_LCN;
            break;

        default:
            column_name = NULL;
            break;
    }
    if (NULL != column_name)
    {
        strcat((char *)columns, column_name);
    }

    /* Append Sort type column */
    switch (sort_column)
    {
        case COLUMN_TYPE_SEQ_NUMBER:
            column_name = ","FAVORITE_COL_SEQ_NO;
            break;

        case COLUMN_TYPE_DISPLAY_ORDER:
            column_name = ","SERVICE_COL_DISPLAY_ORDER;
            break;

        case COLUMN_TYPE_NAME:
            column_name = ","SERVICE_COL_NAME;
            break;

        default:
            column_name = NULL;
            break;
    }
    if (NULL != column_name)
    {
        strcat((char *)columns, column_name);
    }
}

static int GetServiceTripletListCallback(DVB_SERVICE_REF_LIST *serv_list,
        int argc, char** argv, char** azColName)
{
    sqlite_int64 service_triplet = DB_UTIL_Atoll((UBYTE *)argv[0]);
    if (serv_list->current_index < serv_list->max_service)
    {
        DP_GET_SERVICE_REF(service_triplet,
            (&(serv_list->serv_ref_list[serv_list->current_index].serv_ref)));
        serv_list->current_index ++;
    }
    return 0;
}

static STATUS FormatFilterStr(_in_ EPG_SERVICE_LIST     *serv_list,
                                _in_ LIST_SORT_CRITERIA *criteria,
                                _out_ UBYTE             *filter,
                                _out_ UBYTE             *fav_filter_string,
                                _out_ COLUMN_TYPE       *sort_column,
                                _out_ UBYTE             *fav_user_id)
{
    STATUS                  status = OK;
    SQL_STATMENT            *sql_statment = NULL;
    SQL_STATMENT            *invalid_fav_sql_stmt = NULL;
    COMPOSITE_FILTER        *comp_filter = NULL;
    EPG_SERVICE_LIST_FILTER *service_filter = NULL;
    UBYTE                   *filter_string = NULL;
    USHORT                  filter_index = 0;
    USHORT                  query_index = 0;
    UBYTE                   columns[MAX_SELECT_COLUMNS_LENGTH] = {0};
    UBYTE                   user_id = 0;
    BOOLEAN                 is_valid_list_sub_type = FALSE;
    BOOLEAN                 is_fav_sub_type = FALSE;

    EPGE_ENTRY_DBG(("FormatFilterStr"));
    EPGE_DBG(("FormatFilterStr: "));

    /* 1. Allocating memory for,
     * a. composite filters based on 'filter_count' to form sql WHERE's seperately
     * b. final sql query
     */
    status = AllocateQuery(serv_list->filter_count, &comp_filter, &filter_string);

    if (OK == status)
    {
        /* 2. Looping the EPG service filters to form sql WHERE's and other sql stuffs
         * (like 'join table' and 'join type') for each of the filter seperately */
        for (filter_index = 0;
             filter_index < serv_list->filter_count;
             filter_index++)
        {
            sql_statment = &comp_filter->sql_statment[filter_index];
            service_filter = &(serv_list->service_filter[filter_index]);
            FormTheBasicQuery(service_filter, sql_statment);

            if(USER_INFO_NONE != serv_list->service_filter[filter_index].fav_user_id_mask)
            {
                is_fav_sub_type = TRUE;
            }
            if(service_filter->list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID)
            {
                is_valid_list_sub_type = TRUE;
            }
            else if(service_filter->list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)
            {
                invalid_fav_sql_stmt = sql_statment;
            }

            ProcessServiceFilter(service_filter,
                                  sql_statment->from,
                                  FALSE,
                                  sql_statment->where,
                                  &user_id,
                                  &sql_statment->system_flags);

            if ( (DB_TABLE_TYPE_SERVICE == sql_statment->from) ||
                 (DB_TABLE_TYPE_BLOCKED == sql_statment->from))
            {
                /* Append system flags */
                query_index = strlen((char *)sql_statment->where);
                snprintf((char *)&sql_statment->where[query_index],
                        (MAX_WHERE_QUERY_LENGTH - query_index),
                        (char *)"%s ("SERVICE_COL_FLAGS"&%lu)=%lu",
                        (query_index > 0) ? sqlAND:"",
                        sql_statment->system_flags, sql_statment->system_flags);
            }
        }

        GetSortColumn(serv_list->list_category,
                      criteria,
                      &comp_filter->sort_table,
                      &comp_filter->sort_column);

        query_index = 0;
        /* 3. Looping through the sql statements(formed above in the loop) to form single sql query to create service list */
        for (filter_index = 0; filter_index < serv_list->filter_count; filter_index ++)
        {
            sql_statment = &comp_filter->sql_statment[filter_index];
            service_filter = &(serv_list->service_filter[filter_index]);

            /*
             * skipping invalid sub type since application wants to list
             * all invalid favourite at bottom of valid list. so its handled
             * after inserting all valid list in UpdateServiceList()
             */
            if ((TRUE == is_valid_list_sub_type ) &&
                (service_filter->list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID) )
            {
                continue;
            }

            if (filter_index > 0)
            {
                query_index += sprintf((char *)&filter_string[query_index],
                                    " UNION ALL ");
            }
            SelectColumns(sql_statment->from,
                          comp_filter->sort_column,
                          columns);

            query_index += sprintf((char *)&filter_string[query_index],
                "SELECT %s %s FROM %s",
                (sql_statment->is_distinct == TRUE) ? "DISTINCT" : "",
                columns, GetTableName(sql_statment->from));

            if (sql_statment->join_type != TABLE_JOIN_TYPE_INVALID)
            {
                query_index += sprintf((char *)&filter_string[query_index],
                    " %s %s ON %s", GetJoinTypeString(sql_statment->join_type),
                    GetTableName(sql_statment->join_table),
                    GetOnQueryString(sql_statment->on_query));
                if (DB_TABLE_TYPE_SERVICE == sql_statment->join_table)
                {
                    /* Append system flags */
                    query_index += snprintf((char *)&filter_string[query_index],
                            (MAX_QUERY_STRING_LENGTH - query_index),
                            (char *)"%s ("SERVICE_COL_FLAGS"&%lu)=%lu",
                            sqlAND, sql_statment->system_flags,
                            sql_statment->system_flags);
                }
            }

            if (sql_statment->where[0] != '\0')
            {
                query_index += sprintf((char *)&filter_string[query_index],
                    " WHERE %s", sql_statment->where);

                /* For Genre based filtering if common genre value passed by Application
                 * then return the services which are not available in Genre table
                 */
                if ((service_filter->filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
                    == DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY)
                {
                    ProcessCommonServiceGenre(service_filter,
                                              sql_statment,
                                              filter_string,
                                              &query_index,
                                              columns);
                }
            }
        }

        columns[0] = '\0';
        GetColumnName(comp_filter->sort_table,
                      comp_filter->sort_column,
                      columns);

        /* 4. Adding sorting criteria at end */
        if ('\0' != columns[0])
        {
            query_index += sprintf((char *)&filter_string[query_index],
                               " ORDER BY %s %s", columns,
                               (LIST_SORT_ORDER_DESCENDING == criteria->order) ? "Desc" : "");
        }

        /* Since In Alphabetic Sorting , Channels are getting sorted based on Case Sensitive , Hence to make Case InSensitive */
        if (LIST_SORT_TYPE_ALPHABET == criteria->type)
        {
            query_index += snprintf((char *)filter_string + query_index,
                (MAX_QUERY_STRING_LENGTH - query_index), SQL_COLLATE_NOCASE);
        }
        EPGE_DBG(("FormatFilterStr :: SQL query length %d\n", query_index));

        /* 5. Forming seperate sql query for appending the invalid favorite services at bottom of the list */
        if ((NULL != invalid_fav_sql_stmt) &&
            (NULL != fav_filter_string) &&
            (TRUE == is_fav_sub_type) &&
            (EPG_SERVICE_LIST_CATEGORY_GENERAL == serv_list->list_category))
        {
            FormInvalidFavQuery(
                        comp_filter->sort_column,
                        invalid_fav_sql_stmt,
                        fav_filter_string);
        }

        if (NULL != sort_column)
            *sort_column = comp_filter->sort_column;

        if (NULL != fav_user_id)
            *fav_user_id = user_id;

        APIStrCpy(filter, filter_string);

        EPGE_DBG(("FormatFilterStr: filter_str[%s] sort[%d]",
            filter, comp_filter->sort_column));

        DeAllocateQuery(&comp_filter, &filter_string);
    }

    EPGE_EXIT_DBG(("FormatFilterStr"));
    return status;
}

/* To remove the language prefix from DVB string before applying search/sort */
static void removeDvbPref(sqlite3_context *context,
   int argc, sqlite3_value **argv)
{
    char *string_val = NULL;
    char out_str[MAX_DB_STRING_LENGTH] = {0};
    USHORT buffer_len = (MAX_DB_STRING_LENGTH - 2);

    if (argc != 1)
        return;

    string_val = sqlite3_value_text(argv[0]);

    if ((NULL != string_val) && ('\0' != string_val[0]))
    {
        DPUTIL_RemoveDvbCharacter(string_val, out_str, &buffer_len);
        /* Exposing result as a string to SQL query if 'removeDvbPref' used */
        sqlite3_result_text(context, out_str, -1, SQLITE_TRANSIENT);
    }
    else
    {
        (void)sqlite3_result_null(context);
    }

    return;
}

#ifdef __cplusplus
}
#endif

