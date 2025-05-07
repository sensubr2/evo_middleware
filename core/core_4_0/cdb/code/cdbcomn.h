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
*  File Name           : cdbcomn.h
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#ifndef _CDB_COMMON_H_INCLUDED
#define _CDB_COMMON_H_INCLUDED

#define CDB_INVALID_HASH_ENTRY      (0xFFFF)
#define CDB_INVALID_NEXT_LINK       (0xFFFF)
#define CDB_INVALID_DBDAY           (0xFF)
#define CDB_INVALID_BYTE            (0xFF)
#define CDB_MAX_HASH_ENTRY          (0x0F)
#define CDB_DAY0                    (0x0)
#define CDB_DAY4                    (CDB_DAY0 + 4)

#define CDB_FILE_NAME_PREFIX                "day"
#define CDB_FILE_NAME_EXTN                  "db"
#define CDB_FLASH_FILE_PREFIX               "Eit_day"
#define CDB_FLASH_FILE_NAME_EXTN            "dbc"

#define CDB_FLASH_STORAGE_INFO_FILE_NAME    "EitSerRef.bin"

#define CDB_MAX_HASH_ENTRIES        (16)
#define CDB_MAX_EIT_SUBTABLES       (2)

/* Seacrh string prefix and suffix */
#define CDB_WILD_CARD_SEARCH_STRING_PRIMARY_PRFIX      "'%"
#define CDB_WILD_CARD_SEARCH_STRING_PRIMARY_SUFFIX     "%'"

#define CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_PRFIX     "'"
#define CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_SUFFIX    "%'"
#define CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_PRFIX   "'% "
#define CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_SUFFIX  "%'"

#define CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_PRFIX    "'"
#define CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_SUFFIX   "%'"

/*these macros are used to bind the values for Sqlite queries*/
#define FIRST_ELEMENT                       (1)
#define SECOND_ELEMENT                      (2)
#define THIRD_ELEMENT                       (3)
#define FOURTH_ELEMENT                      (4)
#define FIFTH_ELEMENT                       (5)
#define SIXTH_ELEMENT                       (6)
#define SEVENTH_ELEMENT                     (7)
#define EIGHTH_ELEMENT                      (8)
#define NINTH_ELEMENT                       (9)
#define TENTH_ELEMENT                       (10)
#define ELEVENTH_ELEMENT                    (11)
#define TWELVETH_ELEMENT                    (12)


#define CDB_START_DAY_SHIFT             (27)
#define CDB_START_TIME_SHIFT            (10)
#define CDB_S_INDEX_SHIFT               (0)
#define CDB_SERV_INDEX_MASK             (0x000003FF)
#define CDB_TIME_MASK                   (0x07FFFC00)
#define CDB_START_DAY_SHIFT_MASK        (0x78000000)

#define CDB_ROWID_DAY_START_MASK        (0x00000000)
#define CDB_ROWID_DAY_END_MASK          (0x7FFFFC00)

/*Value = last 2 bytes of the row : dayoffset:end time info*/
#define CDB_PG_THIRD_PARTY_ROW_RESET_MASK  ~(CDB_PG_SERV_INDEX_MASK|CDB_PG_STORAGE_BIT_MASK)

/* Genre,content,rating,epg_info */
#define CDB_GENRE_SHIFT       (24)
#define CDB_CONTENT_SHIFT     (16)
#define CDB_RATING_SHIFT      (8)

#define CDB_GENRE_MASK       (0xFF000000)
#define CDB_CONTENT_MASK     (0x00FF0000)
#define CDB_RATING_MASK      (0x0000FF00)
#define CDB_EPGINFO_MASK     (0x000000FF)

#define END_OF_DAY              (86400)
#define HOURS_IN_DAY            (24)
#define DEBUG_STRING_SIZE       (256)
#define REDUCED_SYNOPSIS_SIZE   (128)
#define KEY_SIZE                (20)
#define CDB_QUERY_MAX_LENGTH    (512)
#define CDB_SHORT_QUERY_LENGTH  (256)

/* CQ 681237 */
#define CDB_COMPRESSED_STRING_IDENTIFIER (0x1E)

#define CDB_MAX_SEARCH_ROUND    2

#define GRID_TABLE_QUERY_SIZE    (300)

#define IP_SERV_INDEX_UNUSED     (65535) /* 0xFFFF */

#define DBEERR_TO_CDBERR(status) (DBENGINE_API_STATUS_OK == status) ? OK : ERROR

#ifdef CDB_ENABLE_TMPFS_MOUNT
#define CDB_TRANSACTION_PROPERTY_QUERY_SIZE    (64)
#endif

#ifndef CUNIT_TEST_ENABLED
#ifndef ENABLE_LP64_SUPPORT
typedef unsigned long long uint64_t;
#endif /* ENABLE_LP64_SUPPORT */
#endif

#ifndef ENABLE_EMD_SUPPORT
typedef enum _cdb_load_stage
{
    CDB_LD_NONE = 0,
    CDB_LD_INITIAL,
    CDB_LD_VERSION_UPDATE_IN_PROGRESS,
    CDB_LD_SUBTABLE_COMPLETE,
    CDB_LD_PF_INITIAL
}CDB_LOAD_STAGE;
#endif

typedef enum _cdb_search_result_fields
{
    CDB_ROWID                    = 0,
    CDB_EVENT_ID,
    CDB_EVENT_NAME,
    CDB_EVENT_GCRE,
    CDB_EVENT_START_DAY,
    CDB_EVENT_DURATION,
    CDB_EVENT_SYNOPSIS
}CDB_SEARCH_RESULT_FIELDS;

typedef enum tagCdbStatments
{
    ES_CREATE_TABLE,
    ES_INSERT_INTO_TABLE,
    ES_SELECT_FROM_TABLE,
    ES_DELETE_FROM_TABLE,
    ES_DELETE_ALL_FROM_TABLE,
    ES_VACCUM,
    ES_DROP_SYNOPSIS,
    ES_SELECT_FROM_TIME,
    ES_SELECT_EVENT_ID_STMT,
    ES_STORE_IN_FLASH_STMT,
#ifdef ENHANCED_DB_CRID_SEARCH
    ES_SELECT_CRID_ID_STMT,
#ifdef XPUSH_USED
    ES_SELECT_PUSH_EVE_STMT,
#endif
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    ES_SELECT_CSERV_EVENT_STMT,
#endif
#endif
    ES_NONE

}EIT_SCHEMA_INDICES;

/*
** call back function wrapped over sqlite3_callback
*/
typedef int (*CallBackFunction)(void*, int, char**, char**);


/*
** callback function to get values of column types which as INTEGER & CHAR.
*/
typedef int (*cdb_ct_callback)(void*,int,char**, int*, int*, int*);


typedef enum _cdb_eit_backup_schema_indices
{
    EIT_BACKUP_CREATE_TABLE,
    EIT_BACKUP_INSERT_INTO_BACKUP_TABLE,
    EIT_BACKUP_INSERT_INTO_RAM_TABLE,
    EIT_BACKUP_NONE

}EIT_BACKUP_SCHEMA_INDICES;

typedef struct _cdb_config
{
    UBYTE       days_of_ei_to_store;
    ULONG       max_memory;

}CDB_CONFIG;

/* this enum is used only on selecting event by ID as of now */
/* this could be futher extended to support more query fields in future for generalization
of queries*/
typedef enum
{
    CDB_Q_EVT_SYN = 0x01,
    CDB_Q_EVT_EXTSYN = 0x02
}CDB_QUERY_FIELDS;

#ifdef ENABLE_EMD_SUPPORT
typedef enum EMDE_GROUP_TYPE_TAG
{
    EMDE_GROUP_UPID   = 0x01,
    EMDE_GROUP_SERIES = 0x02,
    EMDE_GROUP_PUSH   = 0x04
} EMDE_GROUP_TYPE;
#endif

#ifndef ENABLE_EMD_SUPPORT
typedef struct tagCdbEventTableData
{
    USHORT service_ref_index;
    USHORT event_id;
    ULONG start_day;
    ULONG start_time;
    ULONG duration;
    ULONG event_gcre;    /* genre,content,rating,epg_info */
    char event_name[CDB_MAX_EVENT_NAME_LENGTH+1];
    USHORT event_name_length;
    char synopsis[CDB_MAX_EVENT_SYNOPSIS_LENGTH+1];
    USHORT event_synopsis_length;
#ifdef ENABLE_SARFT_SUPPORT
    UBYTE free_ca_mode;
    UBYTE content_nibbles;
    UBYTE user_nibbles;
#endif /* ENABLE_SARFT_SUPPORT */
#ifdef OPPV_IDENTIFIER
    UBYTE content_type;
    UBYTE oppv_content_identifier[5];
#endif /* OPPV_IDENTIFIER */

    UBYTE event_type;
    UBYTE event_typedata[CDB_MAX_EVENT_SYNOPSIS_LENGTH];
    USHORT typedata_length;

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
#ifdef FEATURE_VWS_SUPPORT
    UBYTE  extended_synp[CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH+1];
    USHORT extended_info_length;
#else
    UBYTE  *extended_synp;
    USHORT extended_info_length;
#endif /* FEATURE_VWS_SUPPORT */
#endif

}CDB_EVENT_TABLE_DATA;

#else /* !ENABLE_EMD_SUPPORT */
typedef struct tagCdbEventTableData
{
    USHORT service_ref_index;
    USHORT event_id;
    ULONG start_day;
    ULONG start_time;
    ULONG duration;
    ULONG event_gcre;    /* genre,content,rating,epg_info */
    char event_name[CDB_MAX_EVENT_NAME_LENGTH+1];
    USHORT event_name_length;
    char synopsis[CDB_MAX_EVENT_SYNOPSIS_LENGTH+1];
    USHORT event_synopsis_length;
    ULONG flags;
    UBYTE *media_obj;
    USHORT media_obj_length;
    UBYTE  content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE  instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
#ifdef OPPV_IDENTIFIER
    UBYTE content_type;
    UBYTE oppv_content_identifier[5];
#endif /* OPPV_IDENTIFIER */

    EMDE_GROUP_TYPE event_group_type;
    ULONG upid;
    uint64_t upid_exp_date;
    ULONG group_id;
    uint64_t group_exp_date;
#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
#ifdef FEATURE_VWS_SUPPORT
    UBYTE  extended_synp[CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH+1];
    USHORT extended_info_length;
#else
    UBYTE  *extended_synp;
    USHORT extended_info_length;
#endif /* FEATURE_VWS_SUPPORT */

#endif
    UBYTE table_type;
    EIT_SCHED_DAYS sub_table;
    SERVICE_REF * db_service_ref;
    METADATA_SOURCE source;
}CDB_EVENT_TABLE_DATA;

#endif /* ENABLE_EMD_SUPPORT */

typedef struct tagCdbPgEventSearch
{
    UBYTE                   storage_bit[CDB_MAX_EIT_SUBTABLES];
    USHORT                  serv_index;
    USHORT                  start_date;
    ULONG                   start_time;
    ULONG                   num_events;
    void                    *result;
    cdb_ct_callback         callback;
}CDB_PG_EVENT_SEARCH;


typedef struct tagCdbPgEventIdSearch
{
    UBYTE storage_bit[CDB_MAX_EIT_SUBTABLES];
    USHORT serv_index;
    USHORT event_id;
    void   *result;
    CDB_QUERY_FIELDS   query_fields;
    cdb_ct_callback   callback;

}CDB_PG_EVENT_ID_SEARCH;

typedef struct tagCdbPgRecReplayDescInfo
{
    UBYTE   *access_info;
    UBYTE   num_bytes;
}CDB_PG_REC_REPLAY_DESC_INFO;

typedef struct tagCdbContentSearch
{
    CONTENT_IDENTIFIER_TYPE identifier_type;
    void* result;
}CDB_CONTENT_IDENTIFIER_SEARCH;

typedef struct tagEventByTimeSearch
{
    BOOLEAN prev_event_time_check;
    void* result;
    ULONG prev_event_time;
}CDB_EVENT_BY_TIME_SEARCH;


typedef struct tagCdbSchemaClass
{
    STATUS (*CDB_Init)(CDB_CONFIG *cdb_conf);
    STATUS (*CDB_Shutdown)(void);
    STATUS (*CDB_StoreEvent)(USHORT subtable_start_date, UBYTE storage_bit, UBYTE event_day, CDB_EVENT_TABLE_DATA* edata);
    USHORT (*CDB_GetDBDay)(UBYTE event_day, USHORT subtable_start_date, CDB_EVENT_TABLE_DATA *data, USHORT* db_id);
#ifdef ENABLE_EMD_SUPPORT
    STATUS (*CDB_DeleteData)(SERVICE_REF *service_ref, UBYTE bit, UBYTE start_day, UBYTE end_day);
#else
    STATUS (*CDB_DeleteData)(USHORT sindx, UBYTE bit, UBYTE start_day, UBYTE end_day);
#endif
    STATUS (*CDB_GetDBSize)(USHORT db_no, unsigned int *db_size);
    STATUS (*CDB_InitSearchResultBuffer)(USHORT max_search_results, void** res_buf);
    void   (*CDB_FreeSearchResultBuffer)(void** res_buf);
    void   (*CDB_CancelSearch)(void);
    STATUS (*CDB_SearchEvents)(CDB_SEARCH_PARAMS_EX *param, void* result_buf, USHORT *num_row_ids);
    STATUS (*CDB_GetSearchResults)(void *result_buffer, USHORT cur_row, USHORT *get_n_items, void *search_results, cdb_ct_callback callBack);
    int    (*CDBSearchResultsCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    void   (*CDB_DoVacuum)(USHORT num_of_serv);
    STATUS (*CDBDropSynopsis)(USHORT num_of_serv, USHORT day_index);
    STATUS (*CDBDropDay)(USHORT day_index);
#ifdef EITSC_FLASH_STORAGE
    STATUS (*CDB_PrepareDBToStoreInFlash)(UBYTE day_index, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char *comp_file, ULONG *comp_db_size);
    STATUS (*CDB_UpdateDBFile)(UBYTE db_indx, char* out_file);
#ifdef THIRD_PARTY
    STATUS (*CDB_PrepareDBToStoreThirdPartyInFlash)(SERVICE_REF* service_list, ULONG size,UBYTE day_index, UBYTE storage_bit[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES],char *comp_file, ULONG *comp_db_size);
#endif
#endif
    /* Data retrieval queries are valid only if CDB storage is used */
#ifdef STORE_EITSC_ONLY_IN_CDB
    STATUS (*CDB_SelectEvent)(CDB_PG_EVENT_SEARCH* event_search);
    STATUS (*CDB_SelectEventByID)(CDB_PG_EVENT_ID_SEARCH* event_desc);
    int    (*CDB_GridWindowInBandEventsCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_GridEventCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_EventDescriptionCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_ExtendedEventInfoCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_ExtendedCRIDInfoCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_PgEpgInformationCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);

#if defined(OPPV_IDENTIFIER)
    int    (*CDB_ContentIdentifierCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif
#ifdef SERIES_LINK
    int    (*CDB_EventInfoCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_SeriesCridInfoCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
    int    (*CDB_EventRecordReplayAccessInfoCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    int    (*CDB_ExtendedEventDescriptionCB)(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);
#endif
    void (*CDB_GetMemoryStatus)( ULONG* free_mem, ULONG *overhead_memory, UBYTE max_num_days );
#ifdef ENHANCED_DB_CRID_SEARCH
    STATUS (*CDB_ImmediateSearchSeries)(IMM_SERIES_CDB_REQUEST_ITEM *request_item);
    STATUS (*CDB_PeriodicSearchSeries)(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_item);
#ifdef XPUSH_USED
    STATUS (*CDB_SearchPushEvent)(PUSH_CDB_REQUEST_ITEM *request_item);
#endif /*END #ifdef XPUSH_USED*/
#endif /*End #ifdef ENHANCED_DB_CRID_SEARCH*/
#endif /* End #ifdef STORE_EITSC_ONLY_IN_CDB*/
#ifdef ENABLE_EMD_SUPPORT
    STATUS (*CDB_DeleteSectionEvents)(SERVICE_REF * service_ref, UBYTE sub_table_number, UBYTE section_number, ULONG start_time, ULONG end_time);
    STATUS (*CDB_RenameAllDBs)(void);
    STATUS (*CDB_DeleteAllEventDBs)(void);
    STATUS (*CDB_UpdateCRC_Section_Number)(void);
#endif
}CDB_SCHEMA_CLASS;

typedef struct tagCdbSelectRowIdPayload
{
    USHORT  num_row_ids;
    int     *row_id_list;
}CDB_SELECT_ROWID_PAYLOAD;

typedef enum _cdb_error_value
{
    E_CDB_DATABASE_OPEN_ERROR       = 0xCDBF,
    E_CDB_SCHEMA_CREATE_FAILED      = 0xCDBE,
    E_CDB_INTERNAL_ERROR            = 0xCDBD,
    E_CDB_BAD_HANDLE                = 0xCDBC,
    E_CDB_BAD_PARAMETER             = 0xCDBB,
    E_CDB_NO_MEMORY                 = 0xCDBA,
    E_CDB_IO_ERROR                  = 0xCDB9,
    E_CDB_BUSY                      = 0xCDB8,
    E_CDB_INVALID_SEARCH_SESSION    = 0xCDB7,
    E_CDB_NO_MORE_SEARCH_SESSIONS   = 0xCDB6,
    E_CDB_ACCESS_NOT_ALLOWED        = 0XCDB5,
    E_CDB_SERVICE_NOT_ADDED         = 0XCDB4,
    E_CDB_INVALID_PARAM             = 0XCDB3,
    E_CDB_INVALID_FEATURE           = 0xCDB2,
    E_CDB_UNRECOVERABLE_ERR         = 0xCDB1,
    E_CDB_NOT_AVAILABLE             = 0xCDB0
}CDB_ERROR_VALUE;


typedef struct tagCdbGridWindow
{
    GRID_WINDOW_REQ     *grid_req;
    GRID_WINDOW_RESP    *grid_resp;
    GRID_SERVICE_INFO   *grid_serv;
    ULONG               request_end_time;
}CDB_GRID_WINDOW;

/* Schedule GRID event */
typedef struct tagCdbSchGridEvent
{
    GENRE_SCH_GRID_EVENT *grid_event;   /* buffer to store the event information */
    UBYTE   num_events;                 /* max no of events to be retrieved */
    UBYTE   max_event_name_length;      /* event name max length */

}CDB_SCH_GRID_EVENT;

/* Schedule event description */
typedef struct tagCdbSchEventDesc
{
    UBYTE   *event_description;     /* event description */
    USHORT   max_length;               /* max event desc length */

}CDB_SCH_EVENT_DESC;

#ifndef ENABLE_EMD_SUPPORT
STATUS CDB_Lock(void);
STATUS CDB_Unlock(void);
#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CDBMalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *
 *  Changes       : If a bucket is used, the subblock list will change, otherwise
 *                : the standard heap will change to reflect the new memory.
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/
void* CDBMalloc(size_t size);

/*******************************************************************************
 *
 *  Function Name : CDBFree
 *
 *  Description   : Function to free a chunk of memory previously allocated with
 *                : APIMalloc().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : 'ptr' becomes an invalid pointer
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void CDBFree(void* ptr);

/*******************************************************************************
 *
 *  Function Name : CDBMemsize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with APIMemsize().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
size_t CDBMemsize(void* ptr);

/*******************************************************************************
 *
 *  Function Name : CDBRealloc
 *
 *  Description   : Function to resize a chunk of memory previously allocated with
 *                : APIMalloc().  Memory will most likely be physically moved during
 *                : operation
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *                : newsize - Desired size of memory in bytes
 *
 *  Changes       : Location of memory block.
 *                : 'ptr' will no longer be a valid pointer
 *
 *  Returns       : void* pointer to resized memory block
 *
 ******************************************************************************/
void* CDBRealloc(void* ptr, size_t newsize);
void CDB_HeapGetMemStats(ULONG *current_free_mem, ULONG *largest_block_size);

void CDBGenerateRowId(USHORT service_ref_index, ULONG st_time, ULONG sday, int *key);

#ifndef ENABLE_EMD_SUPPORT
SYSTEM_STATUS CDBQueryExecute(
        DBENGINE_API_Stmt *stmt,
        void *pArg,
        int *result,
        cdb_ct_callback xCallBack);
#endif /* ENABLE_EMD_SUPPORT */

void CDBBuildSearchStmt(CDB_SEARCH_PARAMS *search_params, UBYTE search_round, char *stmt);
int CDBSelectRowIDCB(void *pArg, int argc, char **argv, char **azColName);

void CDB_BFSStats(char *msg);
void ActionCDBEventSearch(void *payload);
#ifdef STORE_EITSC_ONLY_IN_CDB
void ActionCDBEitScAcquisitionStopped(void *payload);
#endif
void* ZLibMalloc(size_t size);
void *ZLibCalloc(size_t nelem, size_t elem_size);
void ZLibFree(void* ptr);
STATUS CDB_InitSearchResultBuffer(USHORT max_search_results, void** res_buf);
void CDB_FreeSearchResultBuffer(void** res_buf);
int CDBSearchResultsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results);


/* CQ 681237 */
/*functions that compress and decompress the dvb string */
UBYTE* DVBStringCompress(UBYTE *source, UBYTE *compressedstring , USHORT *length);
UBYTE* DVBStringUnCompress(UBYTE *compressedstring, UBYTE *constructedstring , USHORT *length);


void CDB_CCI_GetStorageBit(UBYTE storage_bit_array[][CDB_MAX_EIT_SUBTABLES], USHORT* num_of_serv);

#ifndef STORE_EITSC_ONLY_IN_CDB
void CDB_EI_ExtractEventsFromCMM (void);
void ActionEitScSubtableComplete (void *payload);
#endif

#ifdef EITSC_FLASH_STORAGE

STATUS CDB_CompressFile(UBYTE *in_file, UBYTE *out_file, ULONG *comp_size);
STATUS CDB_UncompressFile(UBYTE *in_file, UBYTE *out_file, ULONG *uncomp_size);
STATUS CDB_CalculateChecksum(UBYTE *buff, ULONG length, ULONG *checksum);
STATUS CDB_WriteFlashFile(UBYTE *in_filename, UBYTE *out_filename);
STATUS CDB_ReadFlashFile(UBYTE *in_filename, UBYTE *out_filename);
STATUS CDB_CalculateChecksumForBFSFile(UBYTE * filename, ULONG *checksum);
STATUS CDB_FC_RemoveEitDataFromFlash(void);
void ActionCDBRetrieveEventInfoFromFlash(CDB_PL_EITSC_RETRIEVE_DATA *payload);
STATUS CDBSendEitscAcqStopRequest(CDB_PL_EITSC_AQUISITION_STOPPED *payload);
#endif /* EITSC_FLASH_STORAGE */

BOOLEAN CDBGetDBAccessState(void);
void CDB_CC_GetPrimaryDataBit(USHORT sindx, EIT_SCHED_DAYS subtable_days, UBYTE* bit);
void CDB_CCI_GetServiceRefForServIndex(USHORT servindex, SERVICE_REF* serv_ref);
BOOLEAN CDB_CC_GetServiceIndex(SERVICE_REF* serv_ref, USHORT *service_index);

#ifdef ENABLE_CDB_DIAG
/* Diags seperated out of schema; In case, schema needs to update controller of some data,
    respective identifier needs to be passed along with the identofier data*/
typedef enum _cdb_diag_param
{
    /* More of the diagnostics ifo could be added later on */
    VACUUM_PROCESS = 0,
    DELETE_PROCESS
}CDB_DIAG_PARAM;

STATUS CDB_DumpFile(UBYTE *in_file, UBYTE *dump_path);
#endif /* ENABLE_CDB_DIAG */

#ifdef ENABLE_EMD_SUPPORT
UBYTE CDBGetDaysOfEitToStore(void);
#endif

#endif  /* _CDB_COMMON_H_INCLUDED */


