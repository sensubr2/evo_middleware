/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           : proggrid.h
*  Author              :
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#ifndef _CDB_PROGRAM_GRID_H_INCLUDED
#define _CDB_PROGRAM_GRID_H_INCLUDED


#define CDB_MAX_SEARCH_COMMON_STRING  5

typedef enum _FILE_TABLE
{
    TABLE1 = 0,
    NUM_OF_TABLES
}TABLES_IN_FILE;


typedef enum _TABLE_ID_
{
    MAIN_DATA_TABLE         = 0
}TABLE_IDENTIFIER;


#define SEARCH_DATABASE     "searchbuffer.db"
#define SEARCH_TABLE        "search_results"
#define SEARCH_TABLE_COLTYPES           \
"(db_indx INTEGER,db_id INTEGER,e_id INTEGER,e_name TEXT,e_gcre INTEGER,e_sday INTEGER,e_duration INTEGER,e_synp TEXT,extended_synp TEXT)"

#ifdef STORE_EITSC_ONLY_IN_CDB
#ifdef SERIES_LINK
#define CDB_UBYTES_TO_USHORT(_BYTE_0_,_BYTE_1_)                       (USHORT)((((USHORT)(_BYTE_0_)) << 8) | ((USHORT)(_BYTE_1_)))
#define CDB_UBYTES_TO_ULONG(_BYTE_0_, _BYTE_1_, _BYTE_2_, _BYTE_3_)   (((_BYTE_0_) << 24) | ((_BYTE_1_) << 16) | ((_BYTE_2_) << 8) | (_BYTE_3_))
#endif
#endif

typedef enum _SEARCH_TABLE_FIELDS
{
    CDB_S_ROWID                    = 0,
    CDB_S_DBINDX,
    CDB_S_DBID,
    CDB_S_EVENT_ID,
    CDB_S_EVENT_NAME,
    CDB_S_EVENT_GCRE,
    CDB_S_EVENT_START_DAY,
    CDB_S_EVENT_DURATION,
    CDB_S_EVENT_SYNOPSIS,
#if defined(OPPV_IDENTIFIER)
    CDB_S_EVENT_CONTENT_TYPE,
    CDB_S_EVENT_CONTENT_IDENTIFER,
#endif
#if defined(SERIES_LINK)
    CDB_S_EVENT_TYPE,
    CDB_S_EVENT_TYPEDATA,
#endif
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
    CDB_S_EVENT_EXT_SYNOPSIS,
#endif
#ifdef ENHANCED_DB_CRID_SEARCH
    CDB_S_EVENT_UCRID_ID,
    CDB_S_EVENT_UCRID_ID_EXP,
    CDB_S_EVENT_CRID_ID,
    CDB_S_EVENT_CRID_ID_EXP,
#endif
    CDB_SEARCH_TABLE_NUMBER_OF_COLS
}SEARCH_TABLE_FIELDS;

typedef enum _SEARCH_RESULT_FIELDS
{
    SEARCH_RESULT_FIELD_ROWID                    = 0,
    SEARCH_RESULT_FIELD_EVENT_ID,
    SEARCH_RESULT_FIELD_EVENT_START_DAY,
    SEARCH_RESULT_FIELD_SORT_PARAM = 3
}SEARCH_RESULT_FIELDS;

#define TABLE1_NAME    "evttbl_0"

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
#define EXT_INFO_COLTYPES    ",extended_synp TEXT"
#define    EXT_INFO_COLS        ",extended_synp"
#else
#define EXT_INFO_COLTYPES
#define    EXT_INFO_COLS
#endif

#ifdef OPPV_IDENTIFIER
#define OPPV_COLTYPES    ",content_type INTEGER,oppv_identifier TEXT"
#define OPPV_COLS        ",content_type,oppv_identifier"
#else
#define OPPV_COLTYPES
#define OPPV_COLS
#endif

#ifdef SERIES_LINK
#define SERIES_COLTYPES    ",e_type INTEGER,e_typedata TEXT"
#define    SERIES_COLS        ",e_type,e_typedata"
#else
#define SERIES_COLTYPES
#define    SERIES_COLS
#endif

#ifdef ENHANCED_DB_CRID_SEARCH
#define EXTENDED_SERIES_COLTYPES    ",e_ucrid_id INTEGER,e_ucrid_exp INTEGER,e_crid_id INTEGER,e_crid_exp INTEGER "
#define EXTENDED_SERIES_COLS        ",e_ucrid_id,e_ucrid_exp,e_crid_id,e_crid_exp"
#else
#define EXTENDED_SERIES_COLTYPES
#define EXTENDED_SERIES_COLS
#endif

#ifdef ENABLE_SARFT_SUPPORT
#define SCRAMBLING_STATUS_COLTYPES  ",e_free_ca_mode INTEGER"
#define CONTENT_INFO_COLTYPES       ",e_content_nibbles INTEGER,e_user_nibbles INTEGER"
#define CHARACTER_CODE_COLTYPES     ",e_character_code INTEGER"

#define SCRAMBLING_STATUS_COLS      ",e_free_ca_mode"
#define CONTENT_INFO_COLS           ",e_content_nibbles,e_user_nibbles"
#define CHARACTER_CODE_COLS         ",e_character_code"
#else
#define SCRAMBLING_STATUS_COLTYPES
#define CONTENT_INFO_COLTYPES
#define CHARACTER_CODE_COLTYPES

#define SCRAMBLING_STATUS_COLS
#define CONTENT_INFO_COLS
#define CHARACTER_CODE_COLS
#endif /* ENABLE_SARFT_SUPPORT */


#define TABLE1_COLTYPES           \
"(e_id INTEGER,e_name TEXT,e_gcre INTEGER,e_sday INTEGER,e_duration INTEGER,e_synp TEXT" EXT_INFO_COLTYPES OPPV_COLTYPES SERIES_COLTYPES SCRAMBLING_STATUS_COLTYPES CONTENT_INFO_COLTYPES CHARACTER_CODE_COLTYPES EXTENDED_SERIES_COLTYPES ")"

#define TABLE1_COLS    \
"(ROWID,e_id,e_name,e_gcre,e_sday,e_duration,e_synp" EXT_INFO_COLS OPPV_COLS SERIES_COLS SCRAMBLING_STATUS_COLS CONTENT_INFO_COLS CHARACTER_CODE_COLS EXTENDED_SERIES_COLS ")"

#define    TABLE1_SYNOPDROPPED_COLS \
"ROWID, e_id, e_name, e_gcre, e_sday, e_duration" OPPV_COLS SERIES_COLS SCRAMBLING_STATUS_COLS CONTENT_INFO_COLS CHARACTER_CODE_COLS


typedef enum _TABLE1_FIELDS
{
    CDB_SR_ROWID                    = 0,
    CDB_SR_EVENT_ID,
    CDB_SR_EVENT_NAME,
    CDB_SR_EVENT_GCRE,
    CDB_SR_EVENT_START_DAY,
    CDB_SR_EVENT_DURATION,
    CDB_SR_EVENT_SYNOPSIS,
#if defined(DVB_EXTENDED_INFO_SUPPORT)
    CDB_SR_EVENT_EXT_SYNOPSIS,
#endif
#if defined(OPPV_IDENTIFIER)
    CDB_SR_EVENT_CONTENT_TYPE,
    CDB_SR_EVENT_CONTENT_IDENTIFER,
#endif
#if defined(SERIES_LINK)
    CDB_SR_EVENT_TYPE,
    CDB_SR_EVENT_TYPEDATA,
#endif
#ifdef ENABLE_SARFT_SUPPORT
    CDB_SR_FREE_CA_MODE,
    CDB_SR_CONTENT_NIBBLES,
    CDB_SR_USER_NIBBLES,
    CDB_SR_CHARACTER_CODE,
#endif /* ENABLE_SARFT_SUPPORT */
#if defined(ENHANCED_DB_CRID_SEARCH)
    CDB_SR_EVENT_UCRID_ID,
    CDB_SR_EVENT_UCRID_EXP,
    CDB_SR_EVENT_CRID_ID,
    CDB_SR_EVENT_CRID_EXP,
#endif
    CDB_TABLE1_NUMBER_OF_COLS,
    CDB_SR_NONE                     = -1
}TABLE1_FIELDS;


#ifdef ENHANCED_DB_CRID_SEARCH
typedef enum _CRID_SEARCH_TABLE_FIELDS
{
    CDB_CR_ROWID                    = 0,
    CDB_CR_EVENT_ID,
    CDB_CR_EVENT_START_DAY,
    CDB_CR_EVENT_DURATION,
    CDB_CR_EVENT_UCRID_ID,
    CDB_CR_EVENT_UCRID_ID_EXP,
    CDB_CR_EVENT_CRID_ID,
    CDB_CR_EVENT_CRID_ID_EXP,
    CDB_CR_SEARCH_TABLE_NUMBER_OF_COLS
}CRID_SEARCH_TABLE_FIELDS;

#define EXTENDED_SERIES_SEARCH_RESULT_COLUMN "ROWID,e_id,e_sday,e_duration,e_ucrid_id,e_ucrid_exp,e_crid_id,e_crid_exp"
#ifdef XPUSH_USED
typedef enum _PUSH_CRID_SEARCH_TABLE_FIELDS
{
    CDB_CR_PUSH_ROWID                    = 0,
    CDB_CR_PUSH_EVENT_ID,
    CDB_CR_PUSH_EVENT_START_DAY,
    CDB_CR_PUSH_EVENT_DURATION,
    CDB_CR_PUSH_EVENT_TYPE,
    CDB_CR_PUSH_EVENT_TYPEDATA,
    CDB_CR_PUSH_EVENT_UCRID_ID,
    CDB_CR_PUSH_EVENT_UCRID_ID_EXP,
    CDB_CR_PUSH_SEARCH_TABLE_NUMBER_OF_COLS
}PUSH_CRID_SEARCH_TABLE_FIELDS;

#define EXTENDED_PUSH_SEARCH_RESULT_COLUMN "ROWID,e_id,e_sday,e_duration,e_type,e_typedata,e_ucrid_id,e_ucrid_exp"

#endif /*#ifdef XPUSH_USED*/
#endif /*#ifdef ENHANCED_DB_CRID_SEARCH*/


typedef struct tagTableAttributes
{
    char*               table_name;
    USHORT              num_of_cols;
    const char**        table_stmts;

}CDB_TABLE_ATTRIBUTES;


/* 1 bit unused, 10 bits service index, 1 bit storage , 3 bits day offset, 17 bits end time */
#define CDB_PG_SERVICE_INDEX_SHIFT      (21)
#define CDB_PG_DAY_OFFSET_SHIFT         (18)
#define CDB_PG_STORAGE_BIT_SHIFT        (17)
#define CDB_PG_END_TIME_SHIFT           (0)

#ifdef CDB_EXTENDED_SERVICES_SUPPORT
#define CDB_PG_SERV_INDEX_MASK          (0xFFE00000)
#else
#define CDB_PG_SERV_INDEX_MASK          (0x7FE00000)
#endif
#define CDB_PG_DAY_OFFSET_MASK          (0x001C0000)
#define CDB_PG_STORAGE_BIT_MASK         (0x00020000)
#define CDB_PG_TIME_MASK                (0x0001FFFF)


#define CDB_PG_SEARCH_TIME_MASK  (0X0001FFFF)
#define CDB_PG_SEARCH_DBID_MASK  (0x001E0000)
#define CDB_PG_SEARCH_DBID_SHIFT 17


#define CDB_PG_DAYOFFSET_STOREBIT_MASK            (0x001E0000)


#define CDB_PG_MINIMUM_DAY_OFFSET      (0)
#define CDB_PG_MAXIMUM_DAY_OFFSET      (6)
#define CDB_LAST_DAY_EVENT_OFFSET      (7)

/*This is the DBID to be used for the event that ends later then the maximum number of days supported*/
/*Last day crossover event*/
#define LDCO_EVENT_DBID                     7

/*This is the DBID to be used for the event that starts in one EIT subtable but ends in the day range of other
EIT subtable*/
/*Subtable crossover event*/
#define STCO_EVENT_DBID                     0

#define CDB_DAYS_IN_SUBTABLE        4



#define CDB_PG_MAX_NUM_DAYS             (16)
#define CDB_PG_START_DAY_MASK           (0xF)

#define CDB_PG_OFFSET_SUBTABLE_END_DAY  (3)

#define ASCII_UPPER_START               (65)
#define ASCII_UPPER_END                 (90)

typedef struct tagSearchResultBuffer
{
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
    int64_t         row_id;           /* resultant row ids for the current search */
#else
    int         row_id;           /* resultant row ids for the current search */
#endif
    USHORT      db_index;
    USHORT      event_id;
}CDB_SEARCH_RESULT_BUFFER;

typedef struct tagPGCdbSelectRowIdPayload
{
    CDB_SEARCH_RESULT_BUFFER    *row_id_list;
    USHORT                      num_row_ids;
}CDB_PG_SELECT_ROWID_PAYLOAD;

typedef struct tagrowidmatch
{
    USHORT      db_indx;
    UBYTE       storage_bits[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES];
    SORTFIELD   sort_field;
    char        sortfield[100];
    USHORT      num_of_sort_fields;
    USHORT      num_of_results;
}CDB_PG_VALID_ROWID_PAYLOAD ;

typedef struct tagLastEventSearch
{
    USHORT  req_date;
    ULONG   req_time;
    void*   result;
    cdb_ct_callback     cbfn;
    int*    num_results;
    int     num_results_reqd;
}CDB_PG_EVT_SEARCH_PAYLOAD;

typedef struct tagCompareInfo
{
    UBYTE matchAll;
    UBYTE matchOne;
    UBYTE matchSet;
    UBYTE noCase;
}CDB_PG_COMPARE_INFO;

typedef struct tagCompareStringInfo
{
    const UBYTE *Pattern;
    const UBYTE *String;
}CDB_PG_COMPARE_STRING_INFO;

#ifndef ENABLE_EMD_SUPPORT
STATUS CDB_PG_DiscardSubtableEvents( DBENGINE_API_Stmt* pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES], 
                                            USHORT start_day,
                                            USHORT end_day, USHORT serv_index, UBYTE storage_bit);
#endif
USHORT CDB_PG_GetDBDay(UBYTE event_day, USHORT subtable_start_date, CDB_EVENT_TABLE_DATA *data,
                           USHORT* db_id);
#ifdef CDB_EXTENDED_SERVICES_SUPPORT
void CDB_PG_GenerateRowId(UBYTE storage_bit, USHORT service_ref_index, ULONG etime,
                       USHORT day_offset, int64_t *key);
#else
void CDB_PG_GenerateRowId(UBYTE storage_bit, USHORT service_ref_index, ULONG etime,
                       USHORT day_offset, int *key);
#endif
#ifdef ENABLE_SARFT_SUPPORT
void CDB_PG_NGB_GetSchemaMethods(CDB_SCHEMA_CLASS** methods);
#ifdef ENABLE_CDB_DIAG
void CDB_PG_NGB_DumpDB(UBYTE *dump_path);
#endif
#else 
void CDB_PG_GetSchemaMethods(CDB_SCHEMA_CLASS** methods);
#ifdef ENABLE_CDB_DIAG
void CDB_PG_DumpDB(UBYTE *dump_path);
#endif

#endif
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
STATUS CDB_PG_DropDBOnRequest(ULONG size);
#endif

#ifdef ENABLE_CDB_DIAG
int CDBEventPrintCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
void CDB_PG_PrintDayEvents (UBYTE day_index, void *argv, cdb_ct_callback callBack);
#endif  

#endif  /* _CDB_PROGRAM_GRID_H_INCLUDED */

