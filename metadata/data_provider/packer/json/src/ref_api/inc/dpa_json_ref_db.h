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
*  Task/Module Name    : DB Functionalities
*  File Name           : dpa_json_ref_db.h
*  Author              : REF Users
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

#ifndef DPA_JSON_REF_DB_H_
#define DPA_JSON_REF_DB_H_

/******************************************************************************
#                             Defines                                         #
******************************************************************************/

#include "pvr_db.h"

#define DPA_REF_COMP_NAME               "REF_DP"
#define REF_MAX_NUM_DB_DAYS             CDB_EI_MAX_NUMBER_OF_DAYS

#ifndef ENABLE_MEDIA_GATEWAY
    #define REF_MAX_PREPARE_STATEMENT_SETS  (5)
#else
    #define REF_MAX_PREPARE_STATEMENT_SETS  (11)
#endif

#define REF_MAX_PREP_QUERY_LEN          (2048)
#define REF_MAX_PLANNER_PREP_QUERY_LEN  (5120)

#define REF_INVALID_HANDLE              -1

#define REF_IS_HANDLE_NOT_VALID(stmt_handle)  (stmt_handle == REF_INVALID_HANDLE)
#define REF_IS_DB_STMTS_PREPARED(stmt_handle) (stmt_handle.is_stmts_prepared == true)
#define REF_DB_STMTS_PREPARED(stmt_handle)    (stmt_handle.is_stmts_prepared = true)
#define REF_DB_STMTS_RELEASED(stmt_handle)    (stmt_handle.is_stmts_prepared = false)

#define REF_IS_DB_HANDLE_USED(stmt_handle)    (stmt_handle.is_used == true)
#define REF_LOCK_FREE_HANDLE(stmt_handle)     (stmt_handle.is_used = true)
#define REF_RELASE_LOCKED_HANDLE(stmt_handle) (stmt_handle.is_used = false)

#define SQLITE_BIND_IDX_FLD_1                       (1)
/*
 * SQLITE_BIND_IDX_LCN depends on MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE. On adding new enum values
 * after MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE, please modify SQLITE_BIND_IDX_LCN as well
 */
#define SQLITE_BIND_IDX_LCN                         (MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE + 1)

/******************************************************************************
#                       Enumerations Section.                                 #
******************************************************************************/

/* DB handle index */
typedef enum _REF_DB_HANDLE_TYPE_
{
    REF_INVALID_DB_HANDLE,
    REF_CONTENT_DB_HANDLE,
    REF_SERVICE_DB_HANDLE,
    REF_PVR_SIGNUP_DB_HANDLE,
    REF_REMINDER_DB_HANDLE,

    /* Add new handle above this line */
    REF_DB_HANDLE_LAST
} REF_DB_HANDLE_TYPE;

/* This enum should be aligned with REF_CONTENT_INSTANCE_FIELDS */
typedef enum _REF_CONTENT_INSTANCE_SELECT_FLD_INDEX_
{
    EVENT_COL_IDX_MY_ROW_ID = 0,
    EVENT_COL_IDX_E_EVENT_ID,
    EVENT_COL_IDX_E_DURATION,
    EVENT_COL_IDX_E_FLAGS,
#ifdef OPPV_IDENTIFIER
    EVENT_COL_IDX_E_OPPV,
#endif
#ifdef SERIES_LINK
    EVENT_COL_IDX_E_GROUP_ID,
#ifndef ENABLE_IBSI_SUPPORT
    EVENT_COL_IDX_E_UPID,
#endif
#endif
    EVENT_COL_IDX_E_PARENTALRATING,
    EVENT_COL_IDX_E_GENRE,
    EVENT_COL_IDX_E_SUBGENRE,
#ifndef ENABLE_IBSI_SUPPORT
    EVENT_COL_IDX_E_TITLE,
    EVENT_COL_IDX_E_SYNOPSIS,
#else
    EVENT_COL_IDX_E_KEYHANDLE,
    EVENT_COL_IDX_E_CONTENT_ID,
#endif
    EVENT_COL_IDX_E_LAST_VALUE
} REF_CONTENT_INSTANCE_SELECT_FLD_INDEX;

/* This enum should be aligned with REF_SERVICE_FIELDS */
typedef enum _REF_SERVICE_SELECT_FLD_INDEX_
{
    SERVICE_COL_IDX_S_SERVICETRIPLET = 0,
    SERVICE_COL_IDX_S_TYPE,
    SERVICE_COL_IDX_S_NAME,
    SERVICE_COL_IDX_S_LCN,
    SERVICE_COL_IDX_S_GENRE,
    SERVICE_COL_IDX_S_SYSTEMFLAGS,
    SERVICE_COL_IDX_S_BLOCKED,
    SERVICE_COL_IDX_S_FAVORITE,
    SERVICE_COL_IDX_S_MEDIA,
    SERVICE_COL_IDX_S_LAST_VALUE
} REF_SERVICE_SELECT_FLD_INDEX;

/* This enum should be aligned with Channels Prepared Query */
typedef enum _REF_SERVICE_QUERY_BIND_INDEX_
{
    SERVICE_QUERY_BIND_IDX_USERID = 1,
    SERVICE_QUERY_BIND_IDX_SERVICETRIPLET = 2,
    SERVICE_QUERY_BIND_IDX_NON_GENRE = 3,
    SERVICE_QUERY_BIND_IDX_GENRE_1 = 4,
    SERVICE_QUERY_BIND_IDX_GENRE_2 = 5,
    SERVICE_QUERY_BIND_IDX_GENRE_3 = 6,
    SERVICE_QUERY_BIND_IDX_GENRE_4 = 7,
    SERVICE_QUERY_BIND_IDX_GENRE_5 = 8,
    SERVICE_QUERY_BIND_IDX_GENRE_6 = 9,
    SERVICE_QUERY_BIND_IDX_GENRE_7 = 10,
    SERVICE_QUERY_BIND_IDX_GENRE_8 = 11,
    SERVICE_QUERY_BIND_IDX_GENRE_9 = 12,
    SERVICE_QUERY_BIND_IDX_GENRE_10 = 13,
    SERVICE_QUERY_BIND_IDX_NON_CHANNELTYPE = 14,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_1 = 15,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_2 = 16,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_3 = 17,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_4 = 18,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_5 = 19,
    SERVICE_QUERY_BIND_IDX_CHANNELTYPE_6 = 20,

    SERVICE_QUERY_BIND_IDX_OFFSET,
    SERVICE_QUERY_BIND_IDX_LIMIT,
} REF_SERVICE_QUERY_BIND_INDEX;

/* This enum should be aligned with Content Prepared Query */
typedef enum _REF_CONTENT_QUERY_BIND_INDEX_
{
    CONTENT_QUERY_BIND_IDX_START_ROWID = 1,
    CONTENT_QUERY_BIND_IDX_MAX_ROWID = 2,
    CONTENT_QUERY_BIND_IDX_END_ROWID,
} REF_CONTENT_QUERY_BIND_INDEX;

typedef enum _REF_SVC_SEQ_QUERY_BIND_INDEX_
{
    SVC_SEQ_QUERY_BIND_IDX_ON_ID = 1,
    SVC_SEQ_QUERY_BIND_IDX_TS_ID = 2,
    SVC_SEQ_QUERY_BIND_IDX_SVC_ID,
} REF_SVC_SEQ_QUERY_BIND_INDEX;

typedef enum _REF_CONTENT_SEARCH_QUERY_BIND_INDEX_
{
    CONTENT_SEARCH_QUERY_BIND_IDX_1 = 1,
    CONTENT_SEARCH_QUERY_BIND_IDX_2
} REF_CONTENT_SEARCH_QUERY_BIND_INDEX;

typedef enum _REF_CONTENT_PREP_QUERY_INDEX_
{
    REF_QUERY_INDEX_GET_CONTENT_FOR_CONTENT_INSTANCE = 0,
    REF_QUERY_INDEX_GET_CONTENT_FOR_CONTENT_SCHEDULE,

    REF_QUERY_INDEX_MAX_QUERIES
} REF_CONTENT_PREP_QUERY_INDEX;

/* All content prepared queries */
typedef enum _REF_CONTENT_PREP_STMT_INDEX_
{
    REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_INSTANCE = (REF_MAX_NUM_DB_DAYS *0),
    REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_SCHEDULE = (REF_MAX_NUM_DB_DAYS *1),

    /* Add new prepared statements above this line */
    REF_PREP_STMT_MAX_CONTENT_QUERY = (REF_MAX_NUM_DB_DAYS *2)
} REF_CONTENT_PREP_STMT_INDEX;

/* All service prepared queries */
typedef enum _REF_SERVICE_PREP_STMT_INDEX_
{
    REF_PREP_STMT_IDX_GET_SERVICE_COUNT = 0,
    REF_PREP_STMT_IDX_GET_SERVICE_INFO = 1,
    REF_PREP_STMT_IDX_GET_FAVORITE_STATUS = 2,
    REF_PREP_STMT_IDX_GET_BLOCKED_STATUS = 3,

    REF_PREP_STMT_MAX_SERVICE_QUERY
} REF_SERVICE_PREP_STMT_INDEX;

/* All pvr signup prepared queries */
typedef enum _REF_PVR_SIGNUP_PREP_STMT_INDEX_
{
    REF_PREP_STMT_IDX_GET_PLANNER_ITEM_FROM_ID = 0,
    REF_PREP_STMT_IDX_GET_BOOKING_INFO_FROM_ID,
    REF_PREP_STMT_IDX_GET_SIGNUP_ITEM_FROM_SIGNUP_ID,
    REF_PREP_STMT_IDX_GET_PLANNER_SIGNUP_ITEMS_COUNT,
    REF_PREP_STMT_IDX_GET_PLANNER_SIGNUP_ITEMS_DATA,
    REF_PREP_STMT_IDX_GET_EPISODE_COUNT_FROM_FILTER_PARAMS,
#ifdef ENABLE_SYNC_AND_GO
    REF_PREP_STMT_IDX_GET_PLANNER_TRANSCODE_ITEMS_DATA,
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    REF_PREP_STMT_IDX_GET_PLANNER_TRANS_SIGNUP_ITEMS_DATA,
#endif
#endif
#ifdef FEATURE_ENHANCED_PLANNER_SEARCH
    REF_PREP_STMT_IDX_GET_PLANNER_ENHANCED_SEARCH_ITEMS_COUNT,
    REF_PREP_STMT_IDX_GET_PLANNER_ENHANCED_SEARCH_ITEMS_DATA,
#endif
    REF_PREP_STMT_MAX_PVR_SIGNUP_QUERY
} REF_PVR_SIGNUP_PREP_STMT_INDEX;
/* All reminder prepared queries */
typedef enum _REF_REMINDER_PREP_STMT_INDEX_
{
    REF_PREP_STMT_IDX_GET_REMINDER_ITEM_COUNT = 0,
    REF_PREP_STMT_IDX_GET_REMINDER_INFO_FROM_ID,

    REF_PREP_STMT_MAX_REMINDER_QUERY
} REF_REMINDER_PREP_STMT_INDEX;

/* All service prepared queries */
typedef enum _REF_CONTENT_SEARCH_TYPE_
{
    REF_CONTENT_SEARCH_TYPE_INVALID = 0,
    REF_CONTENT_SEARCH_TYPE_TITLE,
    REF_CONTENT_SEARCH_TYPE_SYNOPSIS,
} REF_CONTENT_SEARCH_TYPE;

typedef enum _MW_CHANNELS_QUERY_BIND_INDEX_
{
    MW_CHANNELS_QUERY_BIND_IDX_NON_CHANNELTYPE = 1,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_1 = 2,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_2 = 3,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_3 = 4,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_4 = 5,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_5 = 6,
    MW_CHANNELS_QUERY_BIND_IDX_CHANNELTYPE_6 = 7,
    MW_CHANNELS_QUERY_BIND_IDX_FILTER_LCN_RANGE = 8,
    MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE = 9,
    /*
     * SQLITE_BIND_IDX_LCN depends on MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE. On adding new enum values
     * after MW_CHANNELS_QUERY_BIND_IDX_SERVICE_IN_ACTIVE_PROFILE, please modify SQLITE_BIND_IDX_LCN as well
     */
    MW_CHANNELS_QUERY_BIND_IDX_OFFSET,
    MW_CHANNELS_QUERY_BIND_IDX_LIMIT,
} MW_CHANNELS_QUERY_BIND_INDEX;

typedef enum _MW_CHANNELS_SELECT_FLD_INDEX_
{
    MW_CHANNELS_COL_IDX_S_SERVICETRIPLET = 0,
    MW_CHANNELS_COL_IDX_S_TYPE,
    MW_CHANNELS_COL_IDX_S_NAME,
    MW_CHANNELS_COL_IDX_S_APPINFO,
    MW_CHANNELS_COL_IDX_S_LCN,
    MW_CHANNELS_COL_IDX_S_MEDIA,
    MW_CHANNELS_COL_IDX_S_LAST_VALUE
} MW_CHANNELS_SELECT_FLD_INDEX;


/******************************************************************************
#                               Structure Section.                            #
******************************************************************************/
typedef struct _REF_DPA_CONFIG_PARAMS_
{
    /* Holds max no of prepared statemetns which read from dpa.cfg file */
    USHORT ref_max_prepare_statement_sets;
} REF_DPA_CONFIG_PARAMS;

/* Structure which will hold all Content prepare statements used in DP REF component */
typedef struct _REF_CONTENT_PREP_STMT_HANDLES_
{
    bool is_used;               /* This flag will tell whether this set of stmts are in use */
    bool is_stmts_prepared;     /* This flag will tell whether this set of stmts are prepared */
    sqlite3_stmt *ref_cont_prep_stmt_list[REF_PREP_STMT_MAX_CONTENT_QUERY];  /* Content prepare statement handles */

} REF_CONTENT_PREP_STMT_HANDLES;

/* Structure which will hold all Service statements used in DP REF component */
typedef struct _REF_SERVICE_PREP_STMT_HANDLES_
{
    bool is_used;               /* This flag will tell whether this set of stmts are in use */
    bool is_stmts_prepared;     /* This flag will tell whether this set of stmts are prepared */
    sqlite3_stmt *ref_serv_prep_stmt_list[REF_PREP_STMT_MAX_SERVICE_QUERY];  /* Service prepare statement handles */
} REF_SERVICE_PREP_STMT_HANDLES;

/* Structure which will hold all PVR Signup statements used in DP REF component */
typedef struct _REF_PVR_SIGNUP_PREP_STMT_HANDLES_
{
    bool is_used;               /* This flag will tell whether this set of stmts are in use */
    bool is_stmts_prepared;     /* This flag will tell whether this set of stmts are prepared */
    PVRDB_SQL_HANDLE *pvr_signup_db_handle; /* db handle */
    sqlite3_stmt *ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_MAX_PVR_SIGNUP_QUERY];  /* PVR Signup prepare statement handles */
} REF_PVR_SIGNUP_PREP_STMT_HANDLES;

/* Structure which will hold all Reminder statements used in DP REF component */
typedef struct _REF_REMINDER_PREP_STMT_HANDLES_
{
    bool is_used;               /* This flag will tell whether this set of stmts are in use */
    bool is_stmts_prepared;     /* This flag will tell whether this set of stmts are prepared */
    sqlite3_stmt *ref_reminder_prep_stmt_list[REF_PREP_STMT_MAX_REMINDER_QUERY];  /* Reminder prepare statement handles */
} REF_REMINDER_PREP_STMT_HANDLES;

/*****************************************************************************
* Function Name : DPA_JSON_REF_RegisterWithEMD
* Description   : Register with EMD
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_RegisterWithEMD(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_DeRegisterWithEMD
* Description   : De Register with EMD
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_DeRegisterWithEMD(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareContentQueries
* Description   : An interface to prepare the content SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PrepareStaticQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareContentQueries
* Description   : An interface to prepare the content SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PrepareContentQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleaseContentQueries
* Description   : An interface to releasing prepared content SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ReleaseContentQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareServiceQueries
* Description   : An interface to prepare the service SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PrepareServiceQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleaseServiceQueries
* Description   : An interface to releasing prepared service SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ReleaseServiceQueries(void);

#ifdef PPVR_SERIES_SUPPORTED
/*****************************************************************************
* Function Name : DPA_JSON_REF_PreparePVRSignUpQueries
* Description   : An interface to prepare the planner & signup SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PreparePVRSignUpQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleasePVRSignUpQueries
* Description   : An interface to releasing prepared planner & signup SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ReleasePVRSignUpQueries(void);
#endif /* PPVR_SERIES_SUPPORTED */

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetDBClientHandle
* Description   : Returns the Client DB Handle
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
DBC_CLIENT_HANDLE DPA_JSON_REF_GetDBClientHandle(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleaseContentQueries
* Description   : An interface to releasing prepared content SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_LockAndGetFreeDBHandle(
               REF_DB_HANDLE_TYPE type, void **stmt_handle, SHORT *handle_index);


/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleaseContentQueries
* Description   : An interface to releasing prepared content SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ReleaseLockedDBHandle( REF_DB_HANDLE_TYPE type,
                                            SHORT handle_index);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareNewServiceQuery
* Description   : An interface to prepare service query.
* Parameters    : void
* Returns       : sqlite3_stmt
*****************************************************************************/
sqlite3_stmt *DPA_JSON_REF_PrepareNewServiceQuery(
                                        REF_SERVICE_PREP_STMT_INDEX stmt_index);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareNewContentQuery
* Description   : An interface to prepare content query.
* Parameters    : void
* Returns       : sqlite3_stmt
*****************************************************************************/
sqlite3_stmt *DPA_JSON_REF_PrepareNewContentQuery(
                   REF_CONTENT_PREP_STMT_INDEX stmt_index, USHORT db_index);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleasePreparedQuery
* Description   : An interface to releasing prepared SQL Query.
* Parameters    : void
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_ReleasePreparedQuery(sqlite3_stmt *sql_stmt);

/*****************************************************************************
* Function Name : DPA_JSON_REF_PrepareReminderQueries
* Description   : An interface to prepare the reminder SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_PrepareReminderQueries(void);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ReleaseReminderQueries
* Description   : An interface to releasing prepared reminder SQL Queries.
* Parameters    : void
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ReleaseReminderQueries(void);



#endif /* !DPA_JSON_REF_DB_H_ */

