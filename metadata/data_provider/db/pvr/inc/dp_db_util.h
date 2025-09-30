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
*  File Name            : dp_db_util.h
*  Author               :
*  Originated           :
*
*  Description          : This is to expose methods' prototypes which are
*                           common for both planner and signup
*
******************************************************************************/
#ifndef __INC_DP_DB_UTIL_H__

#define TRANSCODE_PROGRAM_HANDLE_IDENTIFIER        0xF000

DP_DB_INFO* DP_DB_GetDataBaseInfo(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode);
DP_DB_INFO* DataBaseInfoInit(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode);
void DP_DB_SetDBState(DBP_DB_TYPE db_type, PVRDB_STATE state);
SYSTEM_STATUS DP_DB_ApplyDbProperties(sqlite3 *db_handle);
SYSTEM_STATUS DP_DB_ApplyPragma(sqlite3 *db_handle);
SYSTEM_STATUS DP_DB_ApplyLockingModePragma(sqlite3 *db_handle);
void DP_DB_PrepareCreateTableStatement(char* statement, DP_DB_SCHEMA_PROP *prop,
                ULONG columns, UBYTE *table_name);
SYSTEM_STATUS DP_DB_PrepareInsertUpdateStmt(DBP_DB_TYPE type,
                        DVR_SYSTEM_MODE mode,
                        PVRDB_INDEX db_index);
DP_DB_SCHEMA_PROP *DP_DB_GetSchemaProp(DBP_DB_TYPE db_type);
ULONG DP_DB_GetSchemaPropCount(DBP_DB_TYPE db_type);
SYSTEM_STATUS DP_DB_CreateDatabase(DBP_DB_TYPE db_type, PVRDB_INDEX db_index);
ULONG DP_DB_GetSchemaVersion(DBP_DB_TYPE db_type);
PVRDB_SQL_DATATYPE DP_DB_GetSQLDataType(DBP_DB_TYPE db_type, ULONG indx);
PVRDB_XTV_DATATYPE DP_DB_GetXTVDataType(DBP_DB_TYPE db_type, ULONG indx);
LONG DP_DB_GetXTVPropertyID(DBP_DB_TYPE db_type, ULONG pvr_property_id);
UBYTE *DP_DB_GetPropertyName(DBP_DB_TYPE db_type, ULONG prop);
UBYTE *DP_DB_GetTableName(DBP_DB_TYPE db_type);
BOOLEAN DP_DB_IsXTVProperty(DBP_DB_TYPE db_type, ULONG property_id);
ULONG DP_DB_GetCommonDbProperties(DBP_DB_TYPE db_type, ULONG **prop_list);
BOOLEAN DP_DB_IsEventAvailableInXDB(_in_ DBP_DB_TYPE db_type, _in_ ULONG prog_id);
ULONG DP_DB_GetNumReadHandles(DBP_DB_TYPE db_type);
SYSTEM_STATUS DP_DB_CreatePVRDBReadHandle(DP_DB_INFO *db_info, UBYTE index);
SYSTEM_STATUS DP_DB_CreateIndexes(INDEXING_CFG *indexes, USHORT count, DBP_DB_TYPE db_type,sqlite3 *db_handle);

/*****************************************************************************
 *  Function Name : DP_DB_AcquireReadHandle
 *****************************************************************************/
 /*!
 *  \brief          Acquire PVRDB read handle from the pool of read handles.
 *                  This interface should be used along with PVRDB_ReleaseReadHandle().
 *  \parameters     mode        - Any one of (PVR/LIVE)system mode.
 *  \return         Returns PVRDB_SQL_HANDLE* - pvr db read handle.
 *
 *****************************************************************************/
PVRDB_SQL_HANDLE* DP_DB_AcquireReadHandle(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode);

/*****************************************************************************
 *  Function Name : DP_DB_ReleaseReadHandle
 *****************************************************************************/
 /*!
 *  \brief          Interface to release PVRDB read handle which is acquired.
 *                  by the method PVRDB_AcqireReadHandle().
 *  \parameters     PVRDB_SQL_HANDLE* - pvr db read handle to be released.
 *  \return         Returns -None
 *
 *****************************************************************************/
void DP_DB_ReleaseReadHandle(DBP_DB_TYPE db_type, PVRDB_SQL_HANDLE* pvrdb_sql_handle);

/*****************************************************************************
 *  Function Name : DP_DB_CreateFilterForProgID
 *****************************************************************************/
 /*!
 *  \brief          Interface to apply filter property.
 *  \return         Returns -SYSTEM_STATUS
 *
 *****************************************************************************/
 SYSTEM_STATUS DP_DB_CreateFilterForProgID(_in_ DBP_DB_TYPE db_type,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_PROPERTY *filter_prop,
                                _in_ ULONG program_id);

/*****************************************************************************
 *  Function Name : DP_DB_GetPropertyID
 *****************************************************************************/
 /*!
 *  \brief          Interface to get property ID.
 *  \return         Returns -ULONG
 *
 *****************************************************************************/
 ULONG DP_DB_GetPropertyID(_in_ DBP_DB_TYPE db_type, ULONG xtv_property_id);

/*****************************************************************************
 *  Function Name : DP_DB_UpdateContent
 *****************************************************************************/
 /*!
 *  \brief          Interface to update content.
 *  \return         Returns -ULONG
 *
 *****************************************************************************/
SYSTEM_STATUS DP_DB_UpdateContent(_in_ DBP_DB_TYPE db_type,
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);

/*****************************************************************************
 *  Function Name : DBP_UpdateTranscodeData
 *****************************************************************************/
 /*!
 *  \brief          Interface to update content.
 *  \return         Returns -ULONG
 *
 *****************************************************************************/
SYSTEM_STATUS DBP_UpdateTranscodeData(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents);

/*****************************************************************************
 *  Function Name : DP_DB_GetContent
 *****************************************************************************/
 /*!
 *  \brief          Interface to get content.
 *  \return         Returns -SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DP_DB_GetContent(DBP_DB_TYPE db_type,
                             _in_ DBP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result);

SYSTEM_STATUS DP_DB_GetPrimaryPropIDFromTableType(
                        DBP_DB_TYPE db_type,
                        ULONG prog_id,
                        ULONG *prop_id);



#if IS_DVRLITE_OR_PVR
SYSTEM_STATUS DP_DB_OpenDBAndApplyPragma(const char *file_name,
                                                sqlite3 **db_handle,
                                                int flags,
                                                const char *vfx_id);
SYSTEM_STATUS DP_DB_OpenDBs(DBP_DB_TYPE type,
                        BOOLEAN *is_primary_db_fine,
                        BOOLEAN *is_secondary_db_fine);
SYSTEM_STATUS DP_DB_FlushAndCreateDB(DBP_DB_TYPE type, PVRDB_INDEX db_index);
SYSTEM_STATUS DP_DB_FlushAndCreateDBs(DBP_DB_TYPE type);
SYSTEM_STATUS DP_DB_CopyDatabase(sqlite3 *db_handle_from, sqlite3 *db_handle_to);
SYSTEM_STATUS DP_DB_ApplyUserVersion(DBP_DB_TYPE db_type);
SYSTEM_STATUS HandleRollForward(DBP_DB_TYPE db_type);
SYSTEM_STATUS DP_DB_HandleRollForwardColumnAddition(
                        DBP_DB_TYPE db_type,
                        sqlite3 *db_handle,
                        ULONG col_cnt);
SYSTEM_STATUS DP_DB_GetUserVersion(sqlite3 *db_handle,
                        ULONG *user_version);
SYSTEM_STATUS DP_DB_PrepareStatementToGetColumns(
                        DBP_DB_TYPE db_type,
                        sqlite3 *db_handle,
                        sqlite3_stmt **pStmt);
SYSTEM_STATUS DP_DB_GetColumnCount(
                        DBP_DB_TYPE db_type,
                        sqlite3 *db_handle,
                        ULONG  *col_cnt);
SYSTEM_STATUS DP_DB_PrepareWriteStatementsForDBs(DBP_DB_TYPE db_type);

SYSTEM_STATUS DP_DB_ConvertSqlToXtvDataType(
                        _in_ PVRDB_SQL_DATATYPE sql_type,
                        _out_ PVRDB_XTV_DATATYPE *xtv_type);
#endif

SYSTEM_STATUS DP_UTIL_AddInt(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append);

SYSTEM_STATUS DP_UTIL_AddIntWithOperand(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *operand, char *append);

SYSTEM_STATUS DP_UTIL_AddInt64(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    sqlite3_int64 filter_value, char *append);

SYSTEM_STATUS DP_UTIL_AddStr(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
                char *filter_value, char *append);

SYSTEM_STATUS DP_UTIL_AddDVBLangCode(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    ISO639 code, char *append);

SYSTEM_STATUS DP_UTIL_AddMin(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append);

SYSTEM_STATUS DP_UTIL_AddMax(DBP_DB_TYPE db_type, UBYTE *sql_stmt, ULONG filter_type,
    LONG filter_value, char *append);

sqlite3* DP_DB_GetDBHandle(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX indx);

SYSTEM_STATUS DP_DB_FinalizeInsertUpdateStmt(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode);

/* Data Provider module calls XTV functios, so this conversion is required.
    To avoid XTV dependency, XSTATUS is typecasted as ULONG */
SYSTEM_STATUS DP_DB_MapXStatusToSystemStatus(_in_ ULONG xstatus);

/* Components which depend on XSTAUS, so this conversion is required.
    To avoid XTV dependency, XSTATUS is typecasted as ULONG */
ULONG DP_DB_MapSystemStatusToXstatus(_in_ SYSTEM_STATUS sys_status);

SYSTEM_STATUS DPA_DB_GetParentalRatingValues(uint32_t rating_value, char* rating_name);
SYSTEM_STATUS DPA_DB_GetAudioFormatValues(uint32_t audio_format_value, char* audio_format_name);
SYSTEM_STATUS DPA_DB_GetVideoFormatValues(uint32_t video_format_value, char* video_format_name);
SYSTEM_STATUS DPA_DB_GetGenreValues(uint32_t genre, uint32_t sub_genre, char* genre_string, char* sub_genre_string);
SYSTEM_STATUS DPA_DB_GetChannelTypeValues(uint32_t svc_type, char* svc_type_string);
SYSTEM_STATUS DPA_DB_GetGenreList(USHORT *max_num_genre, USHORT *genre_id,UBYTE** genre_name);
SYSTEM_STATUS DPA_DB_GetContentAdvisory(uint32_t content_discovery_value,char* content_discovery_name);
SYSTEM_STATUS DP_DB_UpdateDBProperties(DBP_DB_TYPE db_type, UBYTE *sql_query);
SYSTEM_STATUS DP_DB_UpdateDeleteTableProp(DBP_DB_TYPE db_type, UBYTE *sql_query);

/*****************************************************************************
 *  Function Name : DP_DB_AcquirePvrSignupReadHandle
 *****************************************************************************/
 /*!
 *  \brief:
              Opens planner DB, attaches Signup DB to it and returns
              this combined handle when the system is in 'DVR_SYSTEM_MODE_PVR'
              mode.
              Once the handle is created, it is re-used for subsequent calls.
              A maximum of 'PVR_DB_READ_HANDLE_SIZE',as defined in db_pvr.cfg,
              are created.

 *  \return   Returns DP_API_STATUS_OK when DB handle is acquired.
 */
SYSTEM_STATUS DP_DB_AcquirePvrSignupReadHandle(PVRDB_SQL_HANDLE **db_handle);

/**
 * Closes all combined DB handles and re-sets 'is_db_in_use' to FALSE.
 */
void DP_DB_CloseAllPvrSignupReadHandles();

/*****************************************************************************
 *  Function Name : DP_DB_AcquireReminderReadHandle
 *****************************************************************************/
 /*!
 *  \brief:
              Opens reminder DB and returns this combined handle when the

              system is in 'DVR_SYSTEM_MODE_LIVE' mode.
              Once the handle is created, it is re-used for subsequent calls.
              A maximum of 'PVR_DB_READ_HANDLE_SIZE',as defined in db_pvr.cfg,
              are created.

 *  \return   Returns DP_API_STATUS_OK when DB handle is acquired.
 */
SYSTEM_STATUS DP_DB_AcquireReminderReadHandle(PVRDB_SQL_HANDLE **db_handle);

#endif /* __INC_DP_DB_UTIL_H__ */

