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
*  Task/Module Name     : Service
*  File Name            : service_query.h
*  Author               : Devendhiran S
*  Originated           : 05-May-2015
*
*  Description          : Interfaces to the EMD Module
*                         to provide Service read interfaces.
*
******************************************************************************/
#ifndef _SERVICE__QUERY_H_
#define _SERVICE__QUERY_H_

#define SLM_DB_NAME                 "slm"
#define TABLE_SERVICE_LIST          "ServiceList"

#define INVALID_SERVICE_LIST_INDEX      (0xFF)
#define INVALID_SERVICE_TRIPLET         (0LLU)

/* Invalid Favorite/Blocked entries gets stored in Favorite/Blocked table as
 * ILLEGAL_CHANNEL_NUMBER.
 * On ALL valid entries, we are ignoring ILLEGAL_CHANNEL_NUMBER.
 * On ALL entries, we are selecting INVALID also.
 */
#define SERVICE_LIST_GET_ALL_VALID_ENTRIES  (ILLEGAL_CHANNEL_NUMBER)
#define SERVICE_LIST_GET_ALL_ENTRIES        (ILLEGAL_CHANNEL_NUMBER + 1)

#define IS_MANUAL_LIST(type, subtype) \
            ((EPG_SERVICE_LIST_TYPE_MANUAL == type) \
                && (EPG_SERVICE_LIST_SUB_TYPE_ALL == subtype)) ? TRUE : FALSE

#define MAX_QUERY_STRING_LENGTH             (1536)
#define MAX_WHERE_QUERY_LENGTH              (1024)
#define MAX_SELECT_COLUMNS_LENGTH           (60)

/* MAX service entries to be committed in a transaction */
#define NO_OF_TRANSACTION_TO_BE_COMMITED    (500)

/* Can be used inside packer native and should be in AppTask context */
extern sqlite3 *g_slm_db_handle;


typedef enum _SLM_STATEMENT_SELECT_TYPE
{
/*00*/  SLM_STATEMENT_SELECT_FREE_ENTRY,
/*01*/  SLM_STATEMENT_SELECT_ENTRY_BY_ID,
/*02*/  SLM_STATEMENT_SELECT_ENTRY_BY_FILTER,
/*03*/  SLM_STATEMENT_SELECT_ENTRY_BY_CATEGORY, // Get results one by one

/*04*/  SLM_STATEMENT_SELECT_TYPE_MAX
} SLM_STATEMENT_SELECT_TYPE;

typedef enum _SLM_STATEMENT_UPDATE_TYPE
{
/*00*/  SLM_STATEMENT_UPDATE_ENTRY,
/*01*/  SLM_STATEMENT_UPDATE_FILTER,

/*02*/  SLM_STATEMENT_UPDATE_MAX
} SLM_STATEMENT_UPDATE_TYPE;

typedef enum _SL_STATEMENT_SELECT_TYPE
{
/*00*/  SL_STATEMENT_SELECT_LIST_SIZE,
/*01*/  SL_STATEMENT_SELECT_ITEM,
/*02*/  SL_STATEMENT_SELECT_ALL_ITEMS, // Get results one by one
/*03*/  SL_STATEMENT_SELECT_RECPOS_FROM_TRIPLET,
/*04*/  SL_STATEMENT_SELECT_RECPOS_FROM_LCN,

/* Below are valid only on ONS Modifiable list */
/*05*/  SL_STATEMENT_SELECT_MISSING_SERVICE,

/*06*/  SL_STATEMENT_SELECT_MAX
} SL_STATEMENT_SELECT_TYPE;

typedef enum _SL_STATEMENT_UPDATE_TYPE
{
/*00*/  SL_STATEMENT_UPDATE_TYPE_CREATE_LIST,
/*01*/  SL_STATEMENT_UPDATE_TYPE_REMOVE_ALL_ENTRY,

/* Below are valid only for Fav/Blocked Modifiable list */
/*02*/  SL_STATEMENT_UPDATE_TYPE_ADD_SERVICE,
/*03*/  SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
/*04*/  SL_STATEMENT_UPDATE_TYPE_DELETE_SERVICE,
/*05*/  SL_STATEMENT_UPDATE_TYPE_RESET_RECPOS,
/*06*/  SL_STATEMENT_UPDATE_TYPE_ADD_ALL_SERVICE,

/* Below are valid only Mov/Swap functionality on Fav/Blocked Modifiable list */
/*07*/  SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS,
/*08*/  SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS,

/*09*/  SL_STATEMENT_UPDATE_TYPE_MAX
} SL_STATEMENT_UPDATE_TYPE;

typedef struct _SL_UPDATE_DATA
{
    UBYTE           list_id;
    USHORT          rec_pos_from;
    USHORT          rec_pos_to;
    USHORT          channel_number;
    sqlite_int64    service_triplet;
    USHORT          descriptor_index;
} SL_UPDATE_DATA;

typedef struct _SL_GET_DATA
{
    UBYTE           list_id;

    USHORT          rec_pos;
    USHORT          service_index;
    USHORT          list_size;
    USHORT          channel_number;
    sqlite_int64    service_triplet;
    ULONG           system_flags;
    USHORT          display_order;
    SERVICE_DELIVERY_TYPE delivery_type;
} SL_GET_DATA;

typedef enum _GENERAL_LIST_SUB_TYPE_MASK
{
    GENERAL_LIST_SUB_TYPE_MASK_NONE         = 0x00,
    GENERAL_LIST_SUB_TYPE_MASK_BROADCASTER  = 0x01,
    GENERAL_LIST_SUB_TYPE_MASK_ONS_STORED   = 0x02,
    GENERAL_LIST_SUB_TYPE_MASK_FAV          = 0x04
} GENERAL_LIST_SUB_TYPE_MASK;

typedef enum _TABLE_JOIN_TYPE
{
    TABLE_JOIN_TYPE_INVALID,
    TABLE_JOIN_TYPE_INNER,
    TABLE_JOIN_TYPE_LEFT,
    TABLE_JOIN_TYPE_RIGHT
} TABLE_JOIN_TYPE;

typedef enum _COLUMN_TYPE
{
    COLUMN_TYPE_INVALID,
    COLUMN_TYPE_TRIPLET,
    COLUMN_TYPE_LCN,
    COLUMN_TYPE_NAME,
    COLUMN_TYPE_SEQ_NUMBER,
    COLUMN_TYPE_DISPLAY_ORDER
} COLUMN_TYPE;

typedef struct _SQL_STATMENT
{
    DB_TABLE_TYPE   from;
    DB_TABLE_TYPE   on_query;
    DB_TABLE_TYPE   join_table;
    TABLE_JOIN_TYPE join_type;
    ULONG           system_flags;
    BOOLEAN         is_distinct;
    UBYTE           where[MAX_WHERE_QUERY_LENGTH];
} SQL_STATMENT;

typedef struct _COMPOSITE_FILTER
{
    SQL_STATMENT    *sql_statment;
    DB_TABLE_TYPE   sort_table;
    COLUMN_TYPE     sort_column;
} COMPOSITE_FILTER;

typedef struct _SLM_RECORD
{
    UBYTE           is_list_in_use;     /* Is the list index is in use 1 else 0 */
    UBYTE           list_id;            /* list id to be returned to EPG */
    UBYTE           list_category;      /* list category represents category of List */
    UBYTE           list_type;          /* Type of the list. value belongs to enum EPG_SERVICE_LIST_TYPE */
    UBYTE           list_sub_type;      /* Type of the list. value belongs to enum EPG_SERVICE_LIST_SUB_TYPE */
    UBYTE           list_refcount;      /* Reference count of the list created by EPG */
    UBYTE           user_id;            /* User id */
    USHORT          list_size;          /* Size of the list */
    USHORT          num_valid_service;  /* Number of valid services in the list */
    UBYTE           is_modified;        /* tells whether the table got modified */
    UBYTE           list_access_mode;   /* read only/ read and write (LIST_ACCESS_MODE) */
    UBYTE           filter_count;       /* Represents number of filter in composite filter used to creat the list*/
    EPG_SERVICE_LIST_FILTER *service_filter; /* Represents array of composite filter*/
    LIST_SORT_CRITERIA   criteria;      /* Sort Criteria */
} SLM_RECORD;

STATUS SERVICEQUERY_InitServiceListManager(void);

STATUS SERVICEQUERY_GetSLMInfo(SLM_STATEMENT_SELECT_TYPE   statement_type,
                               SLM_RECORD                  *slm_record);

STATUS SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_TYPE statement_type,
                                   SL_GET_DATA              *get_data);

STATUS SERVICEQUERY_UpdateSLMTable(SLM_RECORD   *slm_record);

STATUS SERVICEQUERY_UpdateSLTable(SL_STATEMENT_UPDATE_TYPE    statement_type,
                                  SL_UPDATE_DATA              *update_data);

STATUS SERVICEQUERY_GetEPGServiceList(_in_out_ EPG_SERVICE_LIST     *serv_list,
                                      _out_ EPG_SERVICE_LIST_STATUS *list_status,
                                      _in_ LIST_SORT_CRITERIA       *criteria);

STATUS SERVICEQUERY_GetServiceRefList(
            _in_ DVB_SERVICE_FILTER *serv_list_filter,
            _in_ DVB_SERVICE_REF    *serv_ref_list,
            _in_out_ USHORT         *serv_ref_list_size);

STATUS SERVICEQUERY_GetServiceIndexList(
            _in_ DBS_DB_SERVICE_TYPE        db_service_type,
            _in_ EPG_SERVICE_LIST_FILTER    *epg_serv_filter,
            _in_ LIST_SORT_CRITERIA         *sort_criteria,
            _in_out_ DBS_FILTERED_LIST      *filtered_list);

STATUS SERVICEQUERY_RollbackServiceList(_in_ UBYTE list_category);

void SERVICEQUERY_ResetServiceListStatementByType(
                    SL_STATEMENT_SELECT_TYPE    statement_type,
                    UBYTE                       list_index);

STATUS SERVICEQUERY_CommitServiceList(UBYTE list_category);

STATUS SERVICEQUERY_BeginTransaction(void);

STATUS SERVICEQUERY_CommitTransaction(BOOLEAN forced);

/* Checks whether the given psuedo channel number belongs to user's filtered service list */
BOOLEAN SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList(_in_ USHORT pseudo_ch, _in_ UBYTE list_id,
    _out_ USHORT *client_pcn_map_index);

/* Returns the number of services gets removed in between Base FTA PCN and user given PCN,
 * This function being called only in case of refreshing FAVORITE/BLOCKED on FTA service updates
 */
USHORT SERVICEQUERY_GetNumberOfMissingFtaPCNs(USHORT end_pseudo_ch, UBYTE list_id,
    USHORT client_pcn_map_index);

GENERAL_LIST_SUB_TYPE_MASK SERVICEQUERY_GetFilteredGeneralListType(UBYTE list_id);
#endif /* _SERVICE__QUERY_H_ */

