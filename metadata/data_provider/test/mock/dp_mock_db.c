/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"

/* API includes */
#include "sqlite3.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "locator.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvr_util.h"

#include "locator.h"
#include "pseudo_tv_core.h"
#include "lpsapi_corestubs.h"

#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#include "db_static_strings_cache.h"
#endif

#define UPDATE_XTV_NO                   (0X00000000)
#define UPDATE_XTV_YES                  (0X00000001)

bool g_dbc_pvrdb_ready = false;

static PVRDB_SQL_HANDLE db_handle;
static int db_read_handle;
static PVRDB_SQL_HANDLE f_combined_db_read_handles;

DP_DB_INFO g_signup_db_info;



STATUS DBE_GetCurrentDBDayOffset(USHORT * db_day_offset)
{
    return 0;
}

STATUS DBE_GetEITStartDay(ULONG * eit_start_day)
{
    return 0;
}

SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_GetSegmentNumberUsingStartTime(uint32_t start_date_time, uint32_t evt_end_time, uint32_t file_type, int *seg_num)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_DeRegisterClient (
                        DBC_CLIENT_HANDLE client_handle)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_NotifyClient (
                    DBC_CLIENT_HANDLE       client_handle,
                    uint32_t                event,
                    void *                  payload)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXTVUTIL_InitializeBooking(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_Init(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBO_Init(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_Term(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_AcquireDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

uint32_t DBE_GetNumberOfDaysOfEI(void)
{
    return 1;
}

long long int DB_UTIL_Atoll(UBYTE *string)
{
    return 0x12;
}

void SignupInit(void)
{
}

SYSTEM_STATUS PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

#ifdef ENABLE_RCE_SUPPORT
SYSTEM_STATUS DBB_API_GetDBHandle(sqlite3** db_handle)
{
    return DP_API_STATUS_OK;
}
#endif

DP_DB_INFO* DP_DB_GetDataBaseInfo(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode)
{
    return 0;
}

DVR_SYSTEM_MODE DBP_GetCurrentSystemMode(void)
{
    return 0;
}

SYSTEM_STATUS DBS_AcquireDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBS_ReleaseDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

PVRDB_SQL_HANDLE* DP_DB_AcquireReadHandle(
                                        DBP_DB_TYPE     db_type,
                                        DVR_SYSTEM_MODE mode)
{
    db_handle.db_read_handle = &db_read_handle;
    db_handle.is_db_in_use = TRUE;

    return &db_handle;
}

SYSTEM_STATUS DP_DB_AcquirePvrSignupReadHandle(PVRDB_SQL_HANDLE **db_handle)
{
    f_combined_db_read_handles.db_read_handle = &db_read_handle;
    f_combined_db_read_handles.is_db_in_use = TRUE;

    *db_handle = &f_combined_db_read_handles;

    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DP_DB_AcquireReminderReadHandle(PVRDB_SQL_HANDLE **db_handle)
{
    return DP_API_STATUS_OK;
}

void DP_DB_CloseAllPvrSignupReadHandles()
{
}

void DP_DB_ReleaseReadHandle(DBP_DB_TYPE db_type, PVRDB_SQL_HANDLE* pvrdb_sql_handle)
{
    db_type = db_type;

    if(NULL != pvrdb_sql_handle)
    {
        pvrdb_sql_handle->is_db_in_use = FALSE;
    }
}

SYSTEM_STATUS DP_MemInit(void)
{
    return DP_API_STATUS_OK;
}

void *DP_Malloc(uint32_t size)
{
    return malloc(size);
}

void DP_Free(void *p)
{
    free(p);
}

SYSTEM_STATUS DPA_DB_GetGenreList(USHORT *max_num_genre, USHORT *genre_id,UBYTE** genre_name)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetParentalRatingValues(uint32_t rating_value, char* rating_name)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetContentAdvisory(uint32_t content_discovery_value,char* content_discovery_name)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetAudioFormatValues(uint32_t audio_format_value, char* audio_format_name)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetVideoFormatValues(uint32_t video_format_value, char* video_format_name)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetGenreValues(uint32_t genre, uint32_t sub_genre, char* genre_string, char* sub_genre_string)
{
    return 0;
}
SYSTEM_STATUS DPA_DB_GetChannelTypeValues(uint32_t svc_type, char* svc_type_string)
{
    return 0;
}

SYSTEM_STATUS DP_DB_ApplyDbProperties(sqlite3 *db_handle)
{
    return DP_API_STATUS_OK;
}

void DB_UTIL_HandleSpecialCharacters(UBYTE* string, UBYTE* format_string, USHORT *length_to_copy)
{
    return ;
}


SYSTEM_STATUS PVRXCTLG_DeleteItemFromCatalog(_in_ ULONG prog_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_DeleteEventFromCatalog(_in_ DP_DELETE_CONTENT_REQ_PARAM *req_param,
                                              _in_ ULONG sources)
{
    return DP_API_STATUS_OK;
}

UBYTE *DP_DB_GetPropertyName(DBP_DB_TYPE db_type, ULONG prop)
{
    return NULL;
}

UBYTE *DP_DB_GetTableName(DBP_DB_TYPE db_type)
{
    return NULL;
}

SYSTEM_STATUS PVRXCTLG_GetXTVProperty(_in_ ULONG program_id,_in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS PVRDB_Prepared_Stmt_GetResult(
                                DBP_DB_TYPE                 db_type,
                                void                        *res_hndl,
                                DBP_CONTENT_ELEMENT         *res_data)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_GetContentResult(_in_ ULONG prog_id,
                                            _in_out_ DBP_CONTENT_ELEMENT * result)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRDB_Prepared_Stmt_Execute(
                                DBP_DB_TYPE                 db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX  stmt_idx,
                                DBP_CONTENT_ELEMENT         *filter,
                                DBP_CONTENT_ELEMENT         *result)
{
    return DP_API_STATUS_OK;
}

PVRDB_SQL_DATATYPE DP_DB_GetSQLDataType(DBP_DB_TYPE db_type, ULONG indx)
{
    return SQL_DATATYPE_NONE;
}

SYSTEM_STATUS PVRXCTLG_HandleXTVPropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                               _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                               _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_AddIPEventToCatalog(
                    _in_ DBP_CONTENT_ELEMENT *update_content,
                    _in_ ULONG program_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_AddEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                         _in_ ULONG num_of_program_ids,
                                         _in_ ULONG *program_id,
                                         _in_ ULONG sources)

{
    return DP_API_STATUS_OK;
}

sqlite3* PVRDB_GetDBHandle(DVR_SYSTEM_MODE mode)
{
    return NULL;
}


ULONG DP_DB_GetSchemaPropCount(DBP_DB_TYPE db_type)
{
    return 0;
}


BOOLEAN DP_DB_IsXTVProperty(DBP_DB_TYPE db_type, ULONG property_id)
{
    return FALSE;
}

UBYTE *PVRDB_GetPropertyName(EMD_PLANNER_PROP indx)
{
    return NULL;
}

SYSTEM_STATUS DP_DB_AcquireDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DP_DB_GetPrimaryPropIDFromTableType(
                        DBP_DB_TYPE db_type,
                        ULONG prog_id,
                        ULONG *prop_id)
{
    return DP_API_STATUS_OK;
}

sqlite3* DP_DB_GetDBHandle(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX indx)
{
    return NULL;
}

SYSTEM_STATUS DP_DB_ReleaseDBAccess(DBP_DB_TYPE db_type, DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DP_DB_UpdatePlannerProp(UBYTE *sql_query)

{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DP_DB_InsertPlannerDeleteTableProp(UBYTE *sql_query)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRPREPAREDQUERY_UpdateProps(
                                DBP_DB_TYPE             db_type,
                                DBP_CONTENT_ELEMENT     *filter,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status)
{
    return DP_API_STATUS_OK;
}

XSTATUS DBP_GetPlannerProgramID(_out_ XULONG *id)
{
    return XSTATUS_OK;
}

SYSTEM_STATUS PVRPREPAREDQUERY_InsertProps(
                                DBP_DB_TYPE             db_type,
                                ULONG                   primary_key,
                                DBP_CONTENT_ELEMENT     *update_elements,
                                int                     *sql_step_status)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DP_DB_CreateFilterForProgID(_in_ DBP_DB_TYPE db_type,
                               _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                               _in_ DBP_CONTENT_PROPERTY *filter_prop,
                               _in_ ULONG program_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_Lock(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_Unlock(void)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_GetContentProperty(
                                            _in_ DBP_CONTENT_REQUEST *content_request,
                                            _out_ DBP_CONTENT_RESULT *content_result)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_FinishChangeProcess(_in_ ULONG prog_id, _in_ BOOLEAN commit)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_AddRBEventToCatalog(_in_ DBP_CONTENT_ELEMENT *update_content,
                                           _in_ ULONG num_of_program_ids,
                                           _in_ ULONG *program_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRXCTLG_StartChangeProcess(_in_ ULONG prog_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRDB_Prepared_Stmt_GetHandle(
                                DBP_DB_TYPE                     db_type,
                                PVRDB_SQL_PREPARE_STMT_IDX      stmt_idx,
                                void                            **res_hndl)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRDB_Prepared_Stmt_Bind(
                                DBP_DB_TYPE                     db_type,
                                DBP_CONTENT_ELEMENT             *filter,
                                void                            *res_hndl)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS PVRDB_Prepared_Stmt_Step(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl)
{
    return DP_API_STATUS_OK;
}


PVRDB_XTV_DATATYPE DP_DB_GetXTVDataType(DBP_DB_TYPE db_type, ULONG indx)
{
    return XTV_DATATYPE_INVALID;
}

SYSTEM_STATUS PVRDB_Prepared_Stmt_DestroyResultHndl(
                                DBP_DB_TYPE                     db_type,
                                void                            *res_hndl)
{
    return DP_API_STATUS_OK;
}

sqlite3* SIGNUPDB_GetBackupDBHandle(void)
{
    return NULL;
}
SYSTEM_STATUS DP_DB_ConvertSqlToXtvDataType(
                        _in_ PVRDB_SQL_DATATYPE sql_type,
                        _out_ PVRDB_XTV_DATATYPE *xtv_type)
{
    return DP_API_STATUS_OK;
}
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
SYSTEM_STATUS DBP_DeleteTranscodeContent(_in_ DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str)
{
    return DP_API_STATUS_OK;
}
void SIGNUPUTIL_SetLastTransSignupId(_in_ XULONG trans_signup_id)
{

}
#endif
#ifdef ENABLE_IBSI_SUPPORT
SYSTEM_STATUS DBC_IBSI_AcquireDBAccess(DBC_CLIENT_HANDLE client_handle,
                                            DBC_IBSI_SOURCE_DB_MASK src_db_mask,
                                            DBC_DB_ACCESS_TYPE access_type,
                                            sqlite3 **db_handle)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_FindSegment(DB_DIR_SEARCH_PARAMS *params, DB_SEG_INFO *db_seg_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_MapSourceDBValueToDBUsageType(
                                DBC_IBSI_SOURCE_DB_MASK source_db,
                                USHORT *db_usage_type)
{
    return DP_API_STATUS_OK;
}

USHORT DB_DIR_GetSegmentCountAll(USHORT db_usage_type)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_GetSegmentAliasName(
    DBC_IBSI_SOURCE_DB_MASK source_db, USHORT db_index, UBYTE *db_alias_name)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle,
                                                  DBC_IBSI_INFO *ibsi_info)
{
	return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_CleanUpLangDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_GetSegmentInfo(uint32_t start_time, uint32_t end_time, DB_SEG_INFO **db_seg_info_list)
{
    return DP_API_STATUS_OK;
}

void DB_DIR_DelSegList(void **list_head)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_IBSI_AttachAvailableDBs(DBC_CLIENT_HANDLE client_handle, sqlite3 **db_handle)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DB_STATIC_STR_GetCachedDBStringInfo(
                                   uint32_t in_string_type, USHORT max_str_len,
                                   DB_STATIC_STR_NAME_TYPE *out_string_name_type,
                                   UBYTE *out_static_string_name)
{
	return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_IBSI_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **db_handle)
{
	return DP_API_STATUS_OK;
}

SYSTEM_STATUS DB_DIR_GetSegmentInfoFromStartTime(uint32_t start_date_time,
                                            uint32_t file_type,
                                            int *seg_num,
                                            uint32_t *start_time)
{
    return DP_API_STATUS_OK;
}
#endif

