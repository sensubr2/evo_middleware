/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvr_db.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVR_DB_H_
#define _PVR_DB_H_

#include "pvr_cfg.h"
#include "sqlite3.h"
#include "dp_db_planner.h"

#define PVR_DB_SCHEMA_USER_VERSION      (0x00000020)/* Don't decrement */

#define DP_PLANNER_DB_NAME              "planner"
#define DP_BKP_PLANNER_DB_NAME          "planner2"
#define DP_REMINDER_DB_NAME             "reminder"

#define TABLE_PLANNER                   "PLANNER"
#define VFX_ID_LEN                      (10)

#define TABLE_TRANSCODE                 "TRANSCODE"

#define TABLE_DELETED                   "DELETED"
#define TABLE_POSTER                    "POSTER"

#define DEFAULT_READ_HANDLE_INDEX               0
#define DEFAULT_READ_STATEMENT_INDEX            0
#define DEFAULT_PLANNER_DB_HANDLE_POOL_SIZE     (4)

#define DBP_TRANSCODE_PROGRAM_ID_OFFSET         (0xC0000000)

/*********** Enum Definitions **************/

/*!
 *   SQL date types
 */
typedef enum _pvrdb_sql_datatype_
{
    SQL_DATATYPE_NONE       = 0,
    SQL_DATATYPE_INTEGER    = 1,
    SQL_DATATYPE_INT        = 2,
    SQL_DATATYPE_INT64      = 3,
    SQL_DATATYPE_BIGINT     = 4,
    SQL_DATATYPE_CHAR       = 5,
    SQL_DATATYPE_VARCHAR    = 6,
    SQL_DATATYPE_BLOB       = 7,
    SQL_DATATYPE_BOOLEAN    = 8,
    SQL_DATATYPE_MAX
} PVRDB_SQL_DATATYPE;


/*!
 *   XTV date types Refer:E_XPROP_TYPE_
 */
typedef enum _pvrdb_xtv_datatype_
{
    XTV_DATATYPE_INVALID,
    XTV_DATATYPE_LONG,
    XTV_DATATYPE_NUMBER,
    XTV_DATATYPE_SHORT,
    XTV_DATATYPE_BOOL,
    XTV_DATATYPE_CHAR,
    XTV_DATATYPE_STRING,
    XTV_DATATYPE_DATA,
    XTV_DATATYPE_XI64
} PVRDB_XTV_DATATYPE;


/*!
 *   PVRDB state types
 */
typedef enum _pvrdb_state_
{
    PVRDB_STATE_NONE,
    PVRDB_STATE_UNINITIALIZED,
    PVRDB_STATE_INITIALIZED,
    PVRDB_STATE_SYNCHRONIZED,
    PVRDB_STATE_LAST
} PVRDB_STATE;

typedef enum _pvrdb_index_
{
    PVRDB_INDEX_PRIMARY = 0,
    PVRDB_INDEX_BACKUP,
#ifdef ENABLE_PPVR_DB_COPY_IN_RAM
    PVRDB_INDEX_RAM_COPY, /* Denotes the RAM copy of the DBs created when IVP is enabled without EXT2 support */
#endif
    PVRDB_INDEX_MAX
} PVRDB_INDEX;

/*********** Struct Definitions **************/

/*!
 *   Schema properties
 */
typedef struct _pvr_db_schema_prop_
{
    char    *column_name;           /* Schema Name i.e.,Title, PrgId, Synps... */
    UBYTE   sql_datatype;           /* SQL Type Ref:PVRDB_SQL_DATATYPE */
    UBYTE   is_xtv_prop;            /* Required to update XTV */
    UBYTE   xtv_datatype;           /* PVR Type Ref:PVRDB_XTV_DATATYPE */
    UBYTE   has_def_value;          /* Indicator to show default value is defined */
    LONG    xtv_property_index; /* E_XCATALOG_PROP_ */
    void    *constraint; /*this constraint is applicable on column when creating DB*/
} DP_DB_SCHEMA_PROP;

/*
 * Enhanced sql prepare statment for PVR.
 */
typedef struct _PVRDB_SQL_PREPARE_STMT_
{
    sqlite3_stmt    *prepare_statement; /* sql prepare statement */
    UBYTE           type;               /* statement type */
} PVRDB_SQL_PREPARE_STMT;

/*
 * Enhanced SQL database handle, associated with
 * prepare statment handles.
 */

typedef struct _PVRDB_SQL_HANDLE_
{
    sqlite3                 *db_read_handle;    /* db handle only for read */
    PVRDB_SQL_PREPARE_STMT  pvrdb_sql_stmnt[PVRDB_SQL_PREPARE_STMT_SIZE];    /* PVR DB sql statment */
    UBYTE                   is_db_in_use;       /* Indiates whether the db handle is in use or not */
} PVRDB_SQL_HANDLE;

typedef struct _DP_DB_INFO_
{
    sqlite3 *db_handle[PVRDB_INDEX_MAX];
    PVRDB_SQL_PREPARE_STMT  insert_stmt[PVRDB_INDEX_MAX];
    PVRDB_SQL_PREPARE_STMT  update_stmt[PVRDB_INDEX_MAX];
#ifdef ENABLE_SYNC_AND_GO
    PVRDB_SQL_PREPARE_STMT  trans_insert_stmt[PVRDB_INDEX_MAX];
    PVRDB_SQL_PREPARE_STMT  trans_update_stmt[PVRDB_INDEX_MAX];
#endif
    PVRDB_SQL_PREPARE_STMT  poster_tbl_insert_stmt[PVRDB_INDEX_MAX];
    PVRDB_SQL_PREPARE_STMT  poster_tbl_update_stmt[PVRDB_INDEX_MAX];
#ifdef RETAIN_DELETED_PLANNER_ENTRIES_FOR_SYNC
    PVRDB_SQL_PREPARE_STMT  deleted_tbl_insert_stmt[PVRDB_INDEX_MAX];
    PVRDB_SQL_PREPARE_STMT  deleted_tbl_update_stmt[PVRDB_INDEX_MAX];
#endif
    PVRDB_SQL_PREPARE_STMT  update_series_episode_stmt[PVRDB_INDEX_MAX];
    PVRDB_SQL_HANDLE        *read_handle; /* Enhanced SQL Pool handle for read */
    PVRDB_STATE             db_state;
    char    file_name[PVRDB_INDEX_MAX][DBP_FILE_NAME_LENGTH];
    char    vfx_id[VFX_ID_LEN];
    ULONG   xtv_user_handle;
    ULONG   xtv_devman_handle;
    ULONG   db_type;
} DP_DB_INFO;

extern DP_DB_SCHEMA_PROP g_pvr_db_schema_prop[];
extern ULONG g_pvr_db_schema_prop_size;
extern DP_DB_SCHEMA_PROP g_trans_db_schema_prop[];
extern ULONG g_trans_db_schema_prop_size;

extern DP_DB_SCHEMA_PROP g_deleted_db_schema_prop[];
extern ULONG g_deleted_db_schema_prop_size;

extern DP_DB_SCHEMA_PROP g_poster_db_schema_prop[];
extern ULONG g_poster_db_schema_prop_size;

#ifdef PPVR_SERIES_SUPPORTED
extern DP_DB_INFO g_signup_db_info;
extern DP_DB_SCHEMA_PROP g_signup_db_schema_prop[];
extern ULONG g_signup_db_schema_prop_size;
extern DP_DB_SCHEMA_PROP g_trans_signup_table_schema_prop[];
extern ULONG g_trans_signup_table_schema_prop_size;
extern DP_DB_SCHEMA_PROP g_signup_delete_table_schema_prop[];
extern ULONG g_signup_delete_table_schema_prop_size;
#endif /* PPVR_SERIES_SUPPORTED */

#define PVRDB_PROPERTY_NAME(ID) ((UBYTE *)g_pvr_db_schema_prop[ID].column_name)           /*Get schema name*/
#define PVRDB_SQL_PROP_TYPE(ID) ((PVRDB_SQL_DATATYPE)g_pvr_db_schema_prop[ID].sql_datatype) /*Get sql datatype*/
#define PVRDB_XTV_PROP_TYPE(ID) ((PVRDB_XTV_DATATYPE)g_pvr_db_schema_prop[ID].xtv_datatype) /*Get xtv datatype*/
#define PVRDB_XTV_PROP_ID(ID)   (g_pvr_db_schema_prop[ID].xtv_property_index)          /*Get schema name*/

#ifdef ENABLE_SYNC_AND_GO
#define PVRDB_TRANSCODE_PROPERTY_NAME(ID)  ((UBYTE *)g_trans_db_schema_prop[ID].column_name)           /*Get schema name*/
#define PVRDB_TRANSCODE_SQL_PROP_TYPE(ID)  ((PVRDB_SQL_DATATYPE)g_trans_db_schema_prop[ID].sql_datatype) /*Get sql datatype*/
#define PVRDB_TRANSCODE_XTV_PROP_TYPE(ID)  ((PVRDB_XTV_DATATYPE)g_trans_db_schema_prop[ID].xtv_datatype) /*Get xtv datatype*/
#define PVRDB_TRANSCODE_XTV_PROP_ID(ID)    (g_trans_db_schema_prop[ID].xtv_property_index)          /*Get schema name*/
#endif

/*
 *****************************************************************************
 *  Function Name : DP_SQL_EXEC_RESULTS_CALLBACK_FN
 *****************************************************************************
 *
 *  brief          SQlite callback function on any sqlite execution statement.
 *
 *  return         Returns status
 *
 *****************************************************************************/

/*!
 *   SQLite callback param
 */
typedef struct _dp_sql_exec_param_
{
    void *buffer;
    USHORT index;
    USHORT max;
    USHORT offset;
    DP_SQL_EXEC_RESULTS_CALLBACK_FN resultCB;
} DP_SQL_EXEC_PARAM;

/*****************************************************************************
 *  Function Name : PVRDB_PlannerInit
 *****************************************************************************/
 /*!
 *  \brief          This interface will Init PVR module
 *  \parameters     void
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRDB_PlannerInit(DVR_SYSTEM_MODE mode);

/*****************************************************************************
 *  Function Name : PVRDB_PlannerShutdown
 *****************************************************************************/
 /*!
 *  \brief          This interface will shut down planner DB.
 *  \parameters     void
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRDB_PlannerShutdown(DVR_SYSTEM_MODE mode);

/*****************************************************************************
 *  Function Name : PVRDB_AddInt
 *****************************************************************************/
 /*!
 *  \brief          Interface to add integer value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddInt(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddInt64
 *****************************************************************************/
 /*!
 *  \brief          Interface to add 64 bit integer value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddInt64(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, sqlite3_int64 filter_value, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddIntWithOperand
 *****************************************************************************/
 /*!
 *  \brief          Interface to add integer value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  operand - "!=", ">", "<", "&"
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddIntWithOperand(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type,
                                        LONG filter_value, char *operand, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddStr
 *****************************************************************************/
 /*!
 *  \brief          Interface to add string values to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddStr(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, char *filter_value, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddDVBLangCode
 *****************************************************************************/
 /*!
 *  \brief          Interface to add dvb language code to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  code         - ISO639 code value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddDVBLangCode(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, ISO639 code, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddMin
 *****************************************************************************/
 /*!
 *  \brief          Interface to set min value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddMin(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_AddMax
 *****************************************************************************/
 /*!
 *  \brief          Interface to set max value to the sql query statement.
 *  \parameters     sql_stmt     - sqlite statement
 *                  filter_type  - Filter Type
 *                  filter_value - Filter Value
 *                  append       - char value to append or not.
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  possible values are
 *                  DP_API_STATUS_OK - Request executed successfully.
 *                  DP_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

SYSTEM_STATUS PVRDB_AddMax(UBYTE *sql_stmt, EMD_PLANNER_PROP filter_type, LONG filter_value, char *append);

/*****************************************************************************
 *  Function Name : PVRDB_IsXTVPropertyUpdateSupported
 *****************************************************************************/
 /*!
 *  \brief          Interface to check given XTV Catalog property being there in
 *                  Planner DB.
 *
 *  \parameters     property_id        - xtv property id
 *  \return         Returns TRUE if the given XTV property mapped with
 *                      EMD property else FALSE.
 *
 *****************************************************************************/

BOOLEAN PVRDB_IsXTVPropertyUpdateSupported(ULONG prop);

/*****************************************************************************
 *  Function Name : PVRDB_GetPvrPropertyID
 *****************************************************************************/
 /*!
 *  \brief          Interface to convert and return pvr property type for
                    the given xtv property id.
 *  \parameters     property_id        - property id
 *  \return         Returns EMD_PLANNER_PROP for all valid xtv property indexes,
 *                  EMD_PLANNER_PROP_MAX otherwise.
 *
 *****************************************************************************/

EMD_PLANNER_PROP PVRDB_GetPvrPropertyID(ULONG property_id);

ULONG PVRDB_GetPlannerDBPropCount(void);

ULONG PVRDB_GetDeletedTblDBPropCount(void);

ULONG PVRDB_GetPosterTblDBPropCount(void);

UBYTE *PVRDB_GetPropertyName(EMD_PLANNER_PROP indx);

PVRDB_SQL_DATATYPE PVRDB_GetSQLDataType(EMD_PLANNER_PROP indx);

DP_DB_INFO* PVRDB_GetDataBaseInfo(DVR_SYSTEM_MODE mode);

ULONG PVRDB_GetTranscodeDBPropCount(void);
#ifdef ENABLE_SYNC_AND_GO
ULONG PVRDB_GetTransPropertyID(ULONG xtv_property_id);
#endif

/*****************************************************************************
 *  Function Name : PVRDB_GetDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get PVRDB write handle.
 *                  To read PVR DB, use PVRDB_AcqireReadHandle() method.
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - PVRDB Write handle.
 *
 *
 *****************************************************************************/

sqlite3* PVRDB_GetDBHandle(DVR_SYSTEM_MODE mode);

/*****************************************************************************
 *  Function Name : PVRDB_GetBackupDBHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to get backup PVRDB write handle.
 *                  To read PVR DB, use PVRDB_AcqireReadHandle() method.
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns sqlite3* - backup PVRDB Write handle.
 *
 *
 *****************************************************************************/

sqlite3* PVRDB_GetBackupDBHandle(DVR_SYSTEM_MODE mode);

/*****************************************************************************
 *  Function Name : PVRDB_GetCommonXDBProperties
 *****************************************************************************/
 /*!
 *  \brief          Interface to get common properties between XDB and Planner DB
 *
 *  \parameters     **prop_list - base of property list
 *  \return         Returns - list ize
 *
 *****************************************************************************/

ULONG PVRDB_GetCommonXDBProperties(EMD_PLANNER_PROP **prop_list);

SYSTEM_STATUS PVRXTVUTIL_InitializeBooking(void);
SYSTEM_STATUS PVRXTVUTIL_UninitializeBooking(void);

SYSTEM_STATUS PVRXTVUTIL_UninitializeBooking(void);

ULONG PVRXTVUTIL_GetXTVClientID(void);
SYSTEM_STATUS PVRDB_CreateDatabase(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS PVRDB_PlannerCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS PVRDB_TranscodeCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS PVRDB_DeletedTblCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS PVRDB_PosterTblCreateTable(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);
#endif /* _PVR_DB_H_ */

