/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : META DATA
*  Task/Module Name    : PVR
*  File Name           : pvr_query.c
*  Author              : Nitin Soni
*  Originated
*
*  Description         :PVR Query
*
******************************************************************************/
/* Std includes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

/* General Includes */
#include "type.h"
#include "sqlite3.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "locator.h"
#include "memman_api.h"
#include "systemconfig_common.h"

/* CMCF Inc */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "sqlite3.h"

/* Service includes */
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#include "db_client_api.h"
#endif

#include "pvr_init.h"
#include "pvr_log.h"
#include "pvr_cfg.h"
#include "pvr_internal.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#define PVR_DB_COMP_NAME                    ("PVR_DB")

static DBC_CLIENT_HANDLE    f_db_client_handle = DP_API_INVALID_HANDLE;
sqlite3 *event_db_handle = NULL;

#ifdef ENABLE_IBSI_SUPPORT
#define MAX_QUERY_LENGTH  (512)
#define MAX_PATH_LENGTH         (255)
#define MAX_FILENAME_LENGTH (64)
#define SEPERATOR_LENGTH (2)

static char *f_srv_logo_url_query =
    "select b0.s_base_media_url||s0.s_partial_url as url from Service_Logo s0 JOIN Service_Logo_Base_Url b0 where"
    "(s0.s_service_triplet=(:1)) AND b0.s_base_media_url_index=s0.s_base_media_url_index";
static char *f_enc_detail_query =
    "select b0.e_base_media_url||e0.e_partial_url as url from %s%sEnc e0 JOIN %s%sEnc_Base_Url b0"
    " ON e0.e_base_media_url_index=b0.e_base_media_url_index where (e0.e_content_id=(:1))";
static char *f_rmd_detail_query =
    "select rmd.e_production_year, rmd.e_season_number,rmd.e_episode_number from %s%sRich_Meta_Data rmd where (rmd.e_content_id=(:1))";

static char *f_rmd_num_string_handle_query =
    "SELECT COUNT(*)  FROM %s%sRich_Meta_Data_String_Index WHERE e_content_id =(:1) AND e_string_type=(:2)";
static char *f_rmd_string_handle_query =
    "SELECT e_string_handle  FROM %s%sRich_Meta_Data_String_Index WHERE e_content_id =(:1) AND e_string_type=(:2)";
static char *f_rmd_string_query =
"SELECT  e_string  FROM %s%sRich_Meta_Data_String WHERE e_string_handle =(:A)" ;

static sqlite3_stmt *f_sqlite_service_logo_stmt = NULL;
static sqlite3_stmt *f_sqlite_enc_stmt = NULL;
static sqlite3_stmt *f_sqlite_rmd_stmt = NULL;
static sqlite3_stmt *f_sqlite_rmd_string_stmt = NULL;
static sqlite3_stmt *f_sqlite_rmd_string_hdl_stmt = NULL;
static sqlite3_stmt *f_sqlite_rmd_num_string_hdl_stmt = NULL;

static SYSTEM_STATUS PVRDB_GetSegmentAliasName( DBC_IBSI_SOURCE_DB_MASK source_db,
                                                USHORT db_index,
                                                UBYTE *db_alias_name,
                                                UBYTE *db_alias_sep);

static SYSTEM_STATUS PVRDB_GetRMDStringForGivenType(
                                            _in_ int str_seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ UBYTE **rich_metadata_string);
static SYSTEM_STATUS PVRDB_GetNumOfRMDStringHandle(
                                            _in_ int seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ ULONG *count);
static SYSTEM_STATUS PVRDB_GetRMDStringHandle(
                                            _in_ int seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ sqlite_int64 *string_handle);
static SYSTEM_STATUS PVRDB_GetRMDString(
                                        _in_ sqlite_int64 str_handle,
                                        _in_ ULONG string_type,
                                        _out_ UBYTE *string_val  );

static void **PVRAllocateMemoryForSegmentNames(USHORT total_no_of_db);

static void PVRFreeMemoryForSegmentNames(USHORT total_no_of_db,
                                                 UBYTE **db_name_list);

static SYSTEM_STATUS PVRDB_PrepareENCQueryStatement(sqlite3 *db_handle, int segment_number);

static SYSTEM_STATUS PVRDB_PrepareRMDQueryStatement(sqlite3 *db_handle, int segment_number);

#else

static sqlite3_stmt         *sqlite_statement = NULL;
static char                 f_temp_stmt[1024] = "SELECT MY_ROWID, e_Media FROM event_table_0 WHERE MY_ROWID >= :A AND MY_ROWID <= :B AND e_event_id = :C UNION ALL SELECT MY_ROWID, e_Media FROM event_table_1 WHERE MY_ROWID >= :A AND MY_ROWID <= :B AND e_event_id = :C UNION ALL SELECT MY_ROWID, e_Media FROM event_table_2 WHERE MY_ROWID >= :A AND MY_ROWID <= :B AND e_event_id = :C UNION ALL SELECT MY_ROWID, e_Media FROM event_table_3 WHERE MY_ROWID >= :A AND MY_ROWID <= :B AND e_event_id = :C LIMIT 1";

static SYSTEM_STATUS PVRDB_PrepareStatement(sqlite3 *event_db_handle);
static SYSTEM_STATUS PVRDB_BindStatement(LOCATOR *locator);
#endif
static SYSTEM_STATUS PVRDB_DeRegisterWithDBC(void);
static void          PVRDB_Callback(DBC_CLIENT_HANDLE handle, uint32_t event, void *payload);

/* As part of refactoring, DBC_IBSI_INFO and DBC_MHSI_INFO will be merged*/
#ifdef ENABLE_IBSI_SUPPORT
typedef DBC_IBSI_INFO DBC_SI_INFO;

#define EVENT_DB_OPENED EVENT_IBSI_DB_OPENED
#define EVENT_DB_CLOSED EVENT_IBSI_DB_CLOSED
#define EVENT_DB_SCHEDULE_COMPLETED EVENT_IBSI_DB_SCHEDULE_COMPLETED
#else /*ENABLE_MHSI_SUPPORT*/
typedef DBC_MHSI_INFO DBC_SI_INFO;

#define EVENT_DB_OPENED EVENT_MHSI_DB_OPENED
#define EVENT_DB_CLOSED EVENT_MHSI_DB_CLOSED
#define EVENT_DB_SCHEDULE_COMPLETED EVENT_MHSI_DB_SCHEDULE_COMPLETED
#endif /*!ENABLE_IBSI_SUPPORT*/

static void PVRDB_Callback(DBC_CLIENT_HANDLE handle, uint32_t event, void *payload)
{
    DBC_NOTIFY_PL *l_payload = NULL;
    DBC_SI_INFO *si_info = NULL;

    PVR_DECLARE_FUNCTION(("PVRDB_Callback"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("event[0x%X]", event));

    switch (event)
    {
        case EVENT_DB_OPENED:
            l_payload = (DBC_NOTIFY_PL *)payload;
            si_info = (DBC_SI_INFO *)l_payload->pl;

            PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_DB_OPEN_NOTIFICATION, si_info, sizeof(DBC_SI_INFO));
            break;
        case EVENT_DB_CLOSED:
            l_payload = (DBC_NOTIFY_PL *)payload;
            si_info = (DBC_SI_INFO *)l_payload->pl;

            PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_DB_CLOSE_NOTIFICATION, si_info, sizeof(DBC_SI_INFO));
            break;
        case EVENT_DB_SCHEDULE_COMPLETED:
            l_payload = (DBC_NOTIFY_PL *)payload;
            si_info = (DBC_SI_INFO *)l_payload->pl;

            PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_DB_COMPLETE_NOTIFICATION, si_info, sizeof(DBC_SI_INFO));
            break;
        default:
            break;
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
}

SYSTEM_STATUS PVRDB_RegisterWithDBC(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    PVR_DECLARE_FUNCTION(("PVRDB_RegisterWithDBC"));
    PVR_LOG_FN_ENTRY();

    client_info.callback = (DBC_CallbackFunction)PVRDB_Callback;
    client_info.db_mask = DBC_DB_IBSI_MASK;
    strcpy(client_info.name, (const UBYTE*) PVR_DB_COMP_NAME);

    if (DP_API_STATUS_NOT_OK == (status =
            DBC_RegisterClient(&client_info, &f_db_client_handle)))
    {
        PVR_LOG_ERROR(("DBC_RegisterClient Failed.."));
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PVRDB_DeRegisterWithDBC(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("PVRDB_DeRegisterWithDBC"));
    PVR_LOG_FN_ENTRY();

    if (DP_API_STATUS_NOT_OK ==
        (status = DBC_DeRegisterClient(f_db_client_handle)))
    {
        PVR_LOG_ERROR(("DBC_DeRegisterClient Failed.."));
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_IBSI_SUPPORT
SYSTEM_STATUS PVRDB_HandleDBNotification(uint32_t event, void *payload)
{
    DBC_IBSI_INFO *ibsi_info  = {0};
    DBC_INFO dbc_info = {0};

    PVR_DECLARE_FUNCTION(("PVRDB_HandleDBNotification"));
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("PVRDB_HandleDBNotification: Entry"));

    if (f_db_client_handle == NULL)
    {
        PVR_LOG_ERROR(("Client is already de-registered..."));
        return DP_API_STATUS_OK;
    }

    switch (event)
    {
        case EMD_PLANNER_EVENT_DB_OPEN_NOTIFICATION:
            ibsi_info = (DBC_IBSI_INFO *)payload;
            DBC_IBSI_DB_OpenAcknowledgement(f_db_client_handle, ibsi_info);
        break;

        case EMD_PLANNER_EVENT_DB_CLOSE_NOTIFICATION:
            ibsi_info = (DBC_IBSI_INFO *)payload;

            dbc_info.source_db = DBC_SOURCE_DB_EVENT;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
#else
            memcpy(&(dbc_info.data),ibsi_info, sizeof(DBC_IBSI_INFO));
#endif
            DBC_CleanUpDBHandles(f_db_client_handle, &dbc_info);
        break;

        default:
        break;
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);

    return DP_API_STATUS_OK;
}

static void ClearBindings(sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}

static SYSTEM_STATUS PVRDB_BindAndFetchENCData(sqlite3 *db_handle, int content_id, UBYTE *media, USHORT *len)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    int             url_len = 0;
    char *          url = NULL;

    PVR_DECLARE_FUNCTION(("PVRDB_BindAndFetchENCData"));
    PVR_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sqlite_enc_stmt, 1, content_id)))
    {
        PVR_LOG_FATAL(("sqlite3_bind_int (contnt_id: %llu) failed with 0x%08X", content_id, sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    PVR_LOG_INFO1(("Statement bound successfully"));

    do
    {
        sqlite_status = sqlite3_step(f_sqlite_enc_stmt);
        if ((sqlite_status != SQLITE_DONE) && (sqlite_status != SQLITE_ROW))
        {
            PVR_LOG_ERROR(("Fetching Media Object failed"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        url_len = sqlite3_column_bytes(f_sqlite_enc_stmt, 0);
        url = (char *)sqlite3_column_text(f_sqlite_enc_stmt, 0);
        if (!url_len || !url)
        {
            return_status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("sqlite3_column_text() No Media Object Found"));
            break;
        }

        if (url_len >= *len)
        {
            return_status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("sqlite3_column_text() output buffer [%d] is less than fetched url len [%d]",
                *len, url_len));
            break;
        }

        strncpy_s(media, *len, url, url_len);
        *len = url_len;

        PVR_LOG_INFO1(("Media Object [%s]:[%d]", media, *len));
    } while (0);

Exit:
    ClearBindings(f_sqlite_enc_stmt);

    if (return_status != DP_API_STATUS_OK)
    {
        *len = 0;
        media[0] = '\0';
        PVR_LOG_ERROR(("Fetching Media URL Failed!!!!"));
    }

    PVR_LOG_FN_EXIT(return_status);

    return return_status;
}

static SYSTEM_STATUS PVRDB_BindAndFetchRichMetaData(sqlite3 *db_handle, int content_id, DP_TERTIARY_METADATA *tertiary_metadata)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION(("PVRDB_BindAndFetchRichMetaData"));
    PVR_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sqlite_rmd_stmt, 1, content_id)))
    {
        PVR_LOG_FATAL(("sqlite3_bind_int (contnt_id: %llu) failed with 0x%08X", content_id, sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    PVR_LOG_INFO1(("Statement bound successfully"));

    sqlite_status = sqlite3_step(f_sqlite_rmd_stmt);
    if ((SQLITE_OK != sqlite_status) && (SQLITE_ROW != sqlite_status) &&
        (SQLITE_DONE != sqlite_status))
    {
        PVR_LOG_ERROR(("sqlite3_step() failed with 0x%08X", sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    tertiary_metadata->production_year = sqlite3_column_int(f_sqlite_rmd_stmt, 0);
    tertiary_metadata->season_number = sqlite3_column_int(f_sqlite_rmd_stmt, 1);
    tertiary_metadata->episode_number = sqlite3_column_int(f_sqlite_rmd_stmt, 2);

    PVR_LOG_INFO1(("PVRDB_BindAndFetchRichMetaData:  production_year:[%d] \n", tertiary_metadata->production_year));
    PVR_LOG_INFO1(("PVRDB_BindAndFetchRichMetaData: season_number: [%d]\n", tertiary_metadata->season_number));
    PVR_LOG_INFO1(("PVRDB_BindAndFetchRichMetaData: episode_number: [%d]\n", tertiary_metadata->episode_number));

Exit:
    ClearBindings(f_sqlite_rmd_stmt);

    if (return_status != DP_API_STATUS_OK)
    {
        PVR_LOG_ERROR(("Fetching Rich Metadata Failed!!!!"));
    }

    PVR_LOG_FN_EXIT(return_status);

    return return_status;
}

static SYSTEM_STATUS PVRDB_BindAndFetchSerLogoData(sqlite3 *db_handle, LOCATOR *locator,
    UBYTE *media, USHORT *len)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    int             url_len = 0;
    char *          url = NULL;
    unsigned long long      service_triplet = 0;

    PVR_DECLARE_FUNCTION(("PVRDB_BindAndFetchSerLogoData"));
    PVR_LOG_FN_ENTRY();

    service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(locator->loc.evt_ref.original_network_id,
        locator->loc.evt_ref.transport_stream_id, locator->loc.evt_ref.service_id);

    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(f_sqlite_service_logo_stmt, 1, service_triplet)))
    {
        PVR_LOG_FATAL(("sqlite3_bind_int (service_triplet: %llu) failed with 0x%08X", service_triplet, sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }
    PVR_LOG_INFO1(("Statement bound successfully"));

    do
    {
        sqlite_status = sqlite3_step(f_sqlite_service_logo_stmt);

        if ((sqlite_status != SQLITE_DONE) && (sqlite_status != SQLITE_ROW))
        {
            PVR_LOG_ERROR(("Fetching Service Logo failed"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        url_len = sqlite3_column_bytes(f_sqlite_service_logo_stmt, 0);
        url = (char *)sqlite3_column_text(f_sqlite_service_logo_stmt, 0);

        if (!url_len || !url)
        {
            return_status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("sqlite3_column_text() No Media Object Found"));
            break;
        }
        if (url_len >= *len)
        {
            return_status = DP_API_STATUS_NOT_OK;
            PVR_LOG_ERROR(("sqlite3_column_text() output buffer [%d] is less than fetched url len [%d]",
                *len, url_len));
            break;
        }

        strncpy_s(media, *len, url, url_len);
        *len = url_len;

        PVR_LOG_INFO1(("Service logo object [%s]:[%d]", media, *len));
    }while(0);

Exit:
    ClearBindings(f_sqlite_service_logo_stmt);

    if (return_status != DP_API_STATUS_OK)
    {
        *len = 0;
        media[0] = '\0';
        PVR_LOG_ERROR(("Fetching Service Logo Failed!!!!"));
    }

    PVR_LOG_FN_EXIT(return_status);

    return return_status;
}

static SYSTEM_STATUS PVRDB_PrepareSerLogoQueryStatement(sqlite3 *db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message = NULL;

    PVR_DECLARE_FUNCTION(("PVRDB_PrepareSerLogoQueryStatement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        if (f_sqlite_service_logo_stmt == NULL)
        {
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(db_handle,
                f_srv_logo_url_query, -1, &f_sqlite_service_logo_stmt, (const char **)&sqlite_status_message)))
            {
                PVR_LOG_ERROR(( "sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                    sqlite_status, sqlite_status_message, f_srv_logo_url_query));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    }while(0);

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS PVRDB_PrepareRMDQueryStatement(sqlite3 *db_handle, int segment_number)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    UBYTE           alias_name[MAX_FILENAME_LENGTH] = "";
    UBYTE           alias_sep[SEPERATOR_LENGTH]="";
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message = NULL;
    UBYTE           sql_buff[1024] = {0};

    PVR_DECLARE_FUNCTION(("PVRDB_PrepareRMDQueryStatement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        memset(alias_name, 0x0, sizeof(alias_name));

        if (DP_API_STATUS_OK != PVRDB_GetSegmentAliasName(
                                                   DBC_IBSI_SOURCE_DB_RICH_METADATA,
                                                   (USHORT)segment_number,
                                                   alias_name,
                                                   alias_sep))
        {
           PVR_LOG_ERROR(("PVRDB_GetSegmentAliasName failed "));
           return_status = DP_API_STATUS_NOT_OK;
           break;
        }

        if (f_sqlite_rmd_stmt == NULL)
        {
            memset_s(sql_buff, 1024, 0, 1024);

            if (sprintf((char *)sql_buff, f_rmd_detail_query, alias_name, alias_sep) <= 0)
            {
                PVR_LOG_ERROR(("error in forming prepared statement in buffer."));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(db_handle,
                (char *)sql_buff, -1, &f_sqlite_rmd_stmt, (const char **)&sqlite_status_message)))
            {
                PVR_LOG_ERROR(( "sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                    sqlite_status, sqlite_status_message, sql_buff));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    } while(0);

    PVR_LOG_FN_EXIT(return_status);

    return return_status;
}
static SYSTEM_STATUS PVRDB_PrepareENCQueryStatement(sqlite3 *db_handle, int segment_number)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    UBYTE           alias_name[MAX_FILENAME_LENGTH] = "";
    UBYTE           alias_sep[SEPERATOR_LENGTH]="";
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message = NULL;
    UBYTE           sql_buff[1024] = {0};

    PVR_DECLARE_FUNCTION(("PVRDB_PrepareENCQueryStatement"));
    PVR_LOG_FN_ENTRY();

    do
    {
        memset(alias_name, 0x0, sizeof(alias_name));

        if (DP_API_STATUS_OK != PVRDB_GetSegmentAliasName(
                                                   DBC_IBSI_SOURCE_DB_ENC,
                                                   (USHORT)segment_number,
                                                   alias_name,
                                                   alias_sep))
        {
           PVR_LOG_ERROR(("PVRDB_GetSegmentAliasName failed "));
           return_status = DP_API_STATUS_NOT_OK;
           break;
        }
        if (f_sqlite_enc_stmt == NULL)
        {
            if (sprintf((char *)sql_buff, f_enc_detail_query, alias_name, alias_sep, alias_name, alias_sep) <= 0)
            {
                PVR_LOG_ERROR(("error in forming prepared statement in buffer."));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(db_handle,
                (char *)sql_buff, -1, &f_sqlite_enc_stmt, (const char **)&sqlite_status_message)))
            {
                PVR_LOG_ERROR(( "sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                    sqlite_status, sqlite_status_message, sql_buff));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
    } while(0);

    PVR_LOG_FN_EXIT(return_status);

    return return_status;
}
static void **PVRAllocateMemoryForSegmentNames(USHORT total_no_of_db)
{
    void **db_name_list = NULL;
    SHORT db_name_index = 0;

     PVR_DECLARE_FUNCTION("PVRAllocateMemoryForSegmentNames");

    db_name_list = (void **)PVRMalloc(total_no_of_db * sizeof(void *));
    if (db_name_list)
    {
        for(; db_name_index < total_no_of_db; db_name_index++)
        {
            db_name_list[db_name_index] = (void *)PVRMalloc(
                                        IBSI_MAX_FILE_NAME_LENGTH);
            if (NULL == db_name_list[db_name_index])
            {
                PVR_LOG_ERROR(("db_name_list for %d db index failed",
                                       db_name_index ));
                PVRFreeMemoryForSegmentNames(db_name_index, (UBYTE **)db_name_list);
                db_name_list = NULL;
                break;
            }
        }
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
    return db_name_list;
}

static void PVRFreeMemoryForSegmentNames(USHORT total_no_of_db,
                                                 UBYTE **db_name_list)
{
    SHORT db_name_idx = 0;

    if (!db_name_list)
        return;

    for(db_name_idx = 0; (db_name_list[db_name_idx]) &&
        (db_name_idx < total_no_of_db); db_name_idx++)
    {
        PVRFree(db_name_list[db_name_idx]);
        db_name_list[db_name_idx] = NULL;
    }

    PVRFree(db_name_list);
    db_name_list = NULL;
}

static SYSTEM_STATUS PVRDB_GetSegmentAliasName( DBC_IBSI_SOURCE_DB_MASK source_db,
                                                USHORT db_index,
                                                UBYTE *db_alias_name,
                                                UBYTE *db_alias_sep)
{
    char            db_name[MAX_PATH_LENGTH]={0};
    char            db_ext[MAX_PATH_LENGTH]={0};
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    USHORT          db_usage_type;
    UBYTE         **db_name_list = NULL;
    USHORT          total_no_of_db =0;
    USHORT          db_name_list_index = 0;
    int             seg_num = 0;

    PVR_DECLARE_FUNCTION("PVRDB_GetSegmentAliasName");
    PVR_LOG_FN_ENTRY();

    /* source_db is expected to be a single bit value here eventhough it is a mask value */
    do
    {
        status = DB_DIR_MapSourceDBValueToDBUsageType(source_db, &db_usage_type);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            break;
        }
        total_no_of_db = DB_DIR_GetSegmentCount(db_usage_type);
        if (!total_no_of_db)
        {
            PVR_LOG_ERROR(("DB_DIR_GetSegmentCount for %0X src db failed", source_db));
            break;
        }

        PVR_LOG_ERROR(("DB_DIR_GetSegmentCount %d", total_no_of_db));
        db_name_list = (UBYTE**) PVRAllocateMemoryForSegmentNames(total_no_of_db);
        if (!db_name_list)
        {
            PVR_LOG_ERROR(("Not able to allocate memory total_no_of_db %d..",
                total_no_of_db));
            break;
        }

        status = DB_DIR_GetSegmentNameList(db_usage_type, db_name_list);

         if (status != DP_API_STATUS_OK)
        {

        PVR_LOG_ERROR(("DB_DIR_GetSegmentNameList Failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        PVR_LOG_ERROR(("DB_DIR_GetSegmentNameList => First %s", db_name_list[db_name_list_index]));

        /*To get logical Index */
        if (2 == sscanf((const char *)db_name_list[db_name_list_index],"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
        {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
            sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&seg_num);
        }

        PVR_LOG_INFO1(("db_index:%d Segment Number: [%d]", db_index, seg_num));

        if(db_index == seg_num)
        {
            db_alias_name[0] = '\0';
            db_alias_sep[0] = '\0';
        }
        else
        {
            status = DB_DIR_GetSegmentAliasName(source_db, db_index,db_alias_name);
            if (status != DP_API_STATUS_OK) \
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            db_alias_sep[0]='.';
            db_alias_sep[1]='\0';

            PVR_LOG_ERROR(("DB_DIR_GetSegmentAliasName =>  %s", db_alias_name));
        }

    }while(false);
    if (db_name_list)
    {
        PVRFreeMemoryForSegmentNames(total_no_of_db, db_name_list);
        db_name_list = NULL;
    }

    PVR_LOG_FN_EXIT( status);
    return status;
}
static SYSTEM_STATUS PVRDB_GetRMDStringForGivenType(
                                            _in_ int str_seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ UBYTE **rich_metadata_string)
{
    SYSTEM_STATUS      status = DP_API_STATUS_NOT_OK;
    sqlite_int64 *crew_string_handle = NULL;
    ULONG count =0 ;
    USHORT indx = 0;
    UBYTE   string_val[DBP_RMD_PERSON_TITLE_LEN];
    PVR_DECLARE_FUNCTION("PVRDB_GetRMDStringForGivenType");

    if (DP_API_STATUS_OK == PVRDB_GetNumOfRMDStringHandle(str_seg_num, content_id, string_type, &count))
    {
        crew_string_handle = PVRMalloc(count * sizeof(sqlite_int64));
        *rich_metadata_string = PVRMalloc(count * DBP_RMD_PERSON_TITLE_LEN); /* This memory has to be freed from caller */
        if((crew_string_handle != NULL) && (*rich_metadata_string != NULL))
        {
            memset(crew_string_handle, 0x0, sizeof(crew_string_handle));
            if (DP_API_STATUS_OK != PVRDB_GetRMDStringHandle(str_seg_num, content_id, string_type, crew_string_handle))
            {
                PVR_LOG_ERROR(("PVRDB_GetRMDStringHandle for crew  Failed."));
                return status;
            }
            for(indx=0; indx < count; indx++)
            {
                memset(string_val, 0x0, sizeof(string_val));
                if (DP_API_STATUS_OK == PVRDB_GetRMDString(crew_string_handle[indx], string_type, string_val))
                {
                    if(indx + 1 < count)
                    {
                        sprintf((char *)*rich_metadata_string,"%s%s%s", *rich_metadata_string, string_val, ", ");
                    }
                    else
                    {
                        sprintf((char *)*rich_metadata_string, "%s%s", *rich_metadata_string, string_val);
                    }
                    status = DP_API_STATUS_OK;
                }
            }
            PVRFree(crew_string_handle);
        }
    }
    return status;
}
static SYSTEM_STATUS PVRDB_GetNumOfRMDStringHandle(
                                            _in_ int seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ ULONG *count)
{
    UBYTE                       alias_name[MAX_FILENAME_LENGTH] = "";
    UBYTE                       alias_sep[SEPERATOR_LENGTH]="";
    UBYTE                       query[MAX_QUERY_LENGTH] = "";
    SYSTEM_STATUS      status = DP_API_STATUS_NOT_OK;
    int32_t                      sqlite_status = SQLITE_ERROR;
    char                         *sqlite_status_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_GetRMDStringHandle");
    PVR_LOG_FN_ENTRY();

    memset(query, 0x0, sizeof(query));
    memset(alias_name, 0x0, sizeof(alias_name));
    if (DP_API_STATUS_OK != PVRDB_GetSegmentAliasName(
                                               DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING,
                                               seg_num,
                                               alias_name,
                                               alias_sep))
   {
       PVR_LOG_ERROR(("PVRDB_GetSegmentAliasName failed :: status[%x]", status));
       goto Exit;
   }
    sprintf((char *)query, f_rmd_num_string_handle_query,  alias_name, alias_sep);
    /* preparing statement */
    if (f_sqlite_rmd_num_string_hdl_stmt == NULL)
    {
       if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2( event_db_handle,
                                   (char *)query, -1, & f_sqlite_rmd_num_string_hdl_stmt,
                                   (const char **)&sqlite_status_message)))
       {
           PVR_LOG_ERROR(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
               sqlite_status, sqlite_status_message, query));
           goto Exit;
       }
    }
    if (SQLITE_OK != sqlite3_bind_int(f_sqlite_rmd_num_string_hdl_stmt, 1, content_id))
    {
        PVR_LOG_ERROR(("Bind index[1] Failed. content_id[%lu]",content_id));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (SQLITE_OK != sqlite3_bind_int(f_sqlite_rmd_num_string_hdl_stmt, 2, string_type))
    {
        PVR_LOG_ERROR(("Bind index[1] Failed. string_type[%lu]",string_type));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    /* excuting statement */
    sqlite_status = sqlite3_step(f_sqlite_rmd_num_string_hdl_stmt);
    if (SQLITE_ROW == sqlite_status)
    {
        *count = sqlite3_column_int64(f_sqlite_rmd_num_string_hdl_stmt, 0);
        status = DP_API_STATUS_OK;
    }

Exit:
    /* Clearing and Finalizing the statements. */
    if (f_sqlite_rmd_num_string_hdl_stmt)
    {
        DP_SQLITE3_RESET(f_sqlite_rmd_num_string_hdl_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(f_sqlite_rmd_num_string_hdl_stmt);
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_rmd_num_string_hdl_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize failed with \
                0x%08X", sqlite_status));
        }
        f_sqlite_rmd_num_string_hdl_stmt  = NULL;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PVRDB_GetRMDStringHandle(
                                            _in_ int seg_num,
                                            _in_ ULONG  content_id,
                                            _in_ ULONG string_type,
                                            _out_ sqlite_int64 *string_handle)
{
    UBYTE                       alias_name[MAX_FILENAME_LENGTH] = "";
    UBYTE                       alias_sep[SEPERATOR_LENGTH]="";
    UBYTE                       query[MAX_QUERY_LENGTH] = "";
    SYSTEM_STATUS      status = DP_API_STATUS_NOT_OK;
    int32_t                      sqlite_status = SQLITE_ERROR;
    char                         *sqlite_status_message = NULL;

    PVR_DECLARE_FUNCTION("PVRDB_GetRMDStringHandle");
    PVR_LOG_FN_ENTRY();

    memset(query, 0x0, sizeof(query));
    memset(alias_name, 0x0, sizeof(alias_name));

    if (DP_API_STATUS_OK != PVRDB_GetSegmentAliasName(
                                               DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING,
                                               seg_num,
                                               alias_name,
                                               alias_sep))
   {
       PVR_LOG_ERROR(("PVRDB_GetSegmentAliasName failed :: status[%x]", status));
       goto Exit;
   }
    sprintf((char *)query, f_rmd_string_handle_query,  alias_name, alias_sep);
    /* preparing statement */
    if (f_sqlite_rmd_string_hdl_stmt == NULL)
    {
       if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2( event_db_handle,
                                   (char *)query, -1, & f_sqlite_rmd_string_hdl_stmt,
                                   (const char **)&sqlite_status_message)))
       {
           PVR_LOG_ERROR(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
               sqlite_status, sqlite_status_message, query));
           goto Exit;
       }
    }
    if (SQLITE_OK != sqlite3_bind_int(f_sqlite_rmd_string_hdl_stmt, 1, content_id))
    {
        PVR_LOG_ERROR(("Bind index[1] Failed. content_id[%lu]",content_id));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (SQLITE_OK != sqlite3_bind_int(f_sqlite_rmd_string_hdl_stmt, 2, string_type))
    {
        PVR_LOG_ERROR(("Bind index[1] Failed. string_type[%lu]",string_type));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    /* excuting statement */
    sqlite_status = sqlite3_step(f_sqlite_rmd_string_hdl_stmt);
    do
    {
        if (SQLITE_ROW == sqlite_status)
        {
            *string_handle = sqlite3_column_int64(f_sqlite_rmd_string_hdl_stmt, 0);
            status = DP_API_STATUS_OK;
        }
        sqlite_status = sqlite3_step(f_sqlite_rmd_string_hdl_stmt);
        if (SQLITE_ROW == sqlite_status)
        {
            string_handle++;
        }
    } while (sqlite_status != SQLITE_DONE);

Exit:
    /* Clearing and Finalizing the statements. */
    if (f_sqlite_rmd_string_hdl_stmt)
    {
        DP_SQLITE3_RESET(f_sqlite_rmd_string_hdl_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(f_sqlite_rmd_string_hdl_stmt);
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_rmd_string_hdl_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize failed with \
                0x%08X", sqlite_status));
        }
        f_sqlite_rmd_string_hdl_stmt  = NULL;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS PVRDB_GetRMDString(
                                        _in_ sqlite_int64 str_handle,
                                        _in_ ULONG string_type,
                                        _out_ UBYTE *string_val  )
{
    DB_DIR_SEARCH_PARAMS  params = {0};
    DB_SEG_INFO                     str_seg_info = {0};
    UBYTE                                 query[MAX_QUERY_LENGTH] = "";
    UBYTE                                 alias_name[MAX_FILENAME_LENGTH] = "";
    UBYTE                                 alias_sep[SEPERATOR_LENGTH]="";
    char                                    db_name[MAX_PATH_LENGTH]={0};
    char                                    db_ext[MAX_PATH_LENGTH]={0};
    char                                    *sqlite_status_message = NULL;
    int                                        string_length = 0;
    UBYTE                                 *tmp_str = NULL;
    SYSTEM_STATUS                status = DP_API_STATUS_NOT_OK;
    int32_t                                sqlite_status = SQLITE_ERROR;
    int                                       str_seg_num = 0;

    PVR_DECLARE_FUNCTION("PVRDB_GetRMDString");
    PVR_LOG_FN_ENTRY();

    memset(query, 0x0, sizeof(query));
    memset(alias_name, 0x0, sizeof(alias_name));
    memset(&str_seg_info, 0x0, sizeof(str_seg_info));
    memset(&params, 0x0, sizeof(params));

    params.criteria = DB_DIR_SEARCH_BY_KEYHANDLE;
    params.db_seg_num = DB_DIR_SEARCH_ALL_SEGMENTS;
    params.db_type = DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB;
    params.search_input  = (uint32_t)str_handle;

    if (!SYSTEM_STATUS_IS_OK(DB_DIR_FindSegment(&params, &str_seg_info)))
    {
        PVR_LOG_WARN(("string handle[%llu] not available ",  str_handle));
        goto Exit;
    }

    if(!str_seg_info.downloaded)
    {
        PVR_LOG_WARN(("segment containing string handle[%llu] is not yet downloaded.", str_handle));
        goto Exit;
    }

    /*To get logical Index */
    if (2 == sscanf((const char *)str_seg_info.file_name,"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
    {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
        sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&str_seg_num);
    }
    if (DP_API_STATUS_OK != PVRDB_GetSegmentAliasName(
                                           DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING,
                                           str_seg_num,
                                           alias_name,
                                           alias_sep))
    {
       PVR_LOG_ERROR(("PVRDB_GetSegmentAliasName failed :: status[%x]", status));
       goto Exit;
    }

    sprintf((char *)query, f_rmd_string_query,  alias_name, alias_sep);

    if (f_sqlite_rmd_string_stmt == NULL)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2( event_db_handle,
                                    (char *)query, -1, &f_sqlite_rmd_string_stmt,
                                    (const char **)&sqlite_status_message)))
        {
            PVR_LOG_ERROR(("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                sqlite_status, sqlite_status_message, query));
            goto Exit;
        }
    }
     if (SQLITE_OK != sqlite3_bind_int64(f_sqlite_rmd_string_stmt, 1, str_handle))
    {
        PVR_LOG_ERROR(("Bind index[1] Failed. str_handle[%lu]",str_handle));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    /* excuting statement */
    sqlite_status = sqlite3_step(f_sqlite_rmd_string_stmt);
    if (SQLITE_ROW == sqlite_status)
    {
        tmp_str = (UBYTE*)sqlite3_column_text(f_sqlite_rmd_string_stmt,0);
        if((tmp_str != NULL) && (string_val !=NULL))
        {
            string_length = sqlite3_column_bytes(f_sqlite_rmd_string_stmt, 0);
            if((string_type == RMD_STRING_TYPE_LONG_SYNOPSIS) && (string_length > DBP_RMD_MAX_LONG_SYNOPSIS)    )
            {
                string_length = DBP_RMD_MAX_LONG_SYNOPSIS;
            }
            else if(( (string_type == RMD_STRING_TYPE_CAST_NAME) || (string_type == RMD_STRING_TYPE_DIRECTOR_NAME))
                && (string_length > DBP_RMD_PERSON_TITLE_LEN)  )
            {
                string_length = DBP_RMD_PERSON_TITLE_LEN;
            }
            memcpy((void *)string_val,
                        (const void *)tmp_str, string_length);
            string_val[string_length] = '\0';
            status = DP_API_STATUS_OK;
        }
    }
    else
    {
        PVR_LOG_ERROR((" String failed sqlite_status:%d for str_handle:%lu ",sqlite_status,str_handle));
    }

Exit:
    /* Clearing and Finalizing the statements. */
    if (f_sqlite_rmd_string_stmt)
    {
        DP_SQLITE3_RESET(f_sqlite_rmd_string_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(f_sqlite_rmd_string_stmt);
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_rmd_string_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize failed with \
                0x%08X", sqlite_status));
        }
        f_sqlite_rmd_string_stmt  = NULL;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
*  Function Name : PVRDB_GetServiceLogoEx
******************************************************************************/
/*!
*  \brief         This function is used to get service Media url from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetServiceLogoEx(UBYTE *media, USHORT *len, LOCATOR *locator)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int32_t sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION(("PVRDB_GetServiceLogoEx"));
    PVR_LOG_FN_ENTRY();

    memset_s(media, *len, 0, *len);

    if(!event_db_handle)
    {
        status = DBC_IBSI_AcquireDBAccess(f_db_client_handle,
            DBC_IBSI_SOURCE_DB_SERVICE_LOGO,
            DBC_DB_ACCESS_TYPE_READ,
            &event_db_handle);
    }

    if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        PVR_LOG_ERROR(("DBC_AcquireDBAccess Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("DB Handle: [0x%x]", event_db_handle));

    if (DP_API_STATUS_OK != (status = PVRDB_PrepareSerLogoQueryStatement(event_db_handle)))
    {
        PVR_LOG_ERROR(("PVRDB_PrepareStatement Failed..."));
        goto Exit;
    }
    status = PVRDB_BindAndFetchSerLogoData(event_db_handle, locator, media, len);

Exit:
    /* Finalize the statements. */
    if (f_sqlite_service_logo_stmt)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_service_logo_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize(f_sqlite_service_stmt) failed with 0x%08X", sqlite_status));
        }

        f_sqlite_service_logo_stmt = NULL;
    }

    if (event_db_handle)
    {
        DBC_IBSI_ReleaseDBAccess(f_db_client_handle, DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : PVRDB_GetMediaObjectEx
******************************************************************************/
/*!
*  \brief         This function is used to get Media object from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*                 __IN_ evt_start_time - start time of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetMediaObjectEx(UBYTE *media, USHORT *len, ULONG content_id, ULONG evt_start_time, ULONG evt_end_time)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int segment_number = 0;
    int32_t sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION(("PVRDB_GetMediaObjectEx"));
    PVR_LOG_FN_ENTRY();

    memset_s(media, *len, 0, *len);

    if(!event_db_handle)
    {
        status = DBC_IBSI_AcquireDBAccess(f_db_client_handle,
            DBC_IBSI_SOURCE_DB_ENC,
            DBC_DB_ACCESS_TYPE_READ,
            &event_db_handle);
    }

    if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        PVR_LOG_ERROR(("DBC_AcquireDBAccess Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("DB Handle: [0x%x]", event_db_handle));

    /* fetch the segment number using event start time from directory db cache. */
    status = DB_DIR_GetSegmentNumberUsingStartTime(evt_start_time, evt_end_time, DIRECTORY_DB_USAGE_TYPE_ENC, &segment_number);
    if (DP_API_STATUS_OK != status)
    {
        PVR_LOG_ERROR(("DB_DIR_GetSegmentNumberUsingStartTime Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("Segment Number: [%d]", segment_number));

    if (DP_API_STATUS_OK != (status = PVRDB_PrepareENCQueryStatement(event_db_handle, segment_number)))
    {
        PVR_LOG_ERROR(("PVRDB_PrepareStatement Failed..."));
        goto Exit;
    }

    status = PVRDB_BindAndFetchENCData(event_db_handle, content_id, media, len);

Exit:
    /* Finalize the statement. */
    if (f_sqlite_enc_stmt)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_enc_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize(f_sqlite_enc_stmt) failed with 0x%08X", sqlite_status));
        }

        f_sqlite_enc_stmt = NULL;
    }

    if (event_db_handle)
    {
        DBC_IBSI_ReleaseDBAccess(f_db_client_handle, DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : PVRDB_GetTertiaryMetadata
******************************************************************************/
/*!
*  \brief         This function is used to get Tertiary Metadata from Event DB.
*
* Parameters    : _in_ locator: Event locator for which metadata retrieved
*                 _in_ evt_start_time: start time of event pointed by locator
*                 _out_ tertiary_metadata: pointer for retrieved metadata
*
*  \return        DB_API_STATUS_OK - successful
******************************************************************************/
SYSTEM_STATUS PVRDB_GetTertiaryMetadata(ULONG content_id, ULONG evt_start_time, ULONG evt_end_time,
    DP_TERTIARY_METADATA *tertiary_metadata)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int segment_number = 0;
    int32_t sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION(("PVRDB_GetTertiaryMetadata"));
    PVR_LOG_FN_ENTRY();

    if(tertiary_metadata == NULL)
    {
        goto Exit;
    }

    if(!event_db_handle)
    {
        status = DBC_IBSI_AcquireDBAccess(f_db_client_handle,
            DBC_IBSI_SOURCE_DB_RICH_METADATA,
            DBC_DB_ACCESS_TYPE_READ,
            &event_db_handle);
    }

    if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        PVR_LOG_ERROR(("DBC_AcquireDBAccess Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("DB Handle: [0x%x]", event_db_handle));

    /* fetch the segment number using event start time from directory db cache. */
    status = DB_DIR_GetSegmentNumberUsingStartTime(evt_start_time, evt_end_time, DIRECTORY_DB_USAGE_TYPE_RMD_DB, &segment_number);
    if (DP_API_STATUS_OK != status)
    {
        PVR_LOG_ERROR(("DB_DIR_GetSegmentNumberUsingStartTime Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("Segment Number: [%d]", segment_number));

    if (DP_API_STATUS_OK != (status = PVRDB_PrepareRMDQueryStatement(event_db_handle, segment_number)))
    {
        PVR_LOG_ERROR(("PVRDB_PrepareStatement Failed..."));
        goto Exit;
    }

    status = PVRDB_BindAndFetchRichMetaData(event_db_handle, content_id, tertiary_metadata);

Exit:

    if (f_sqlite_rmd_stmt)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_rmd_stmt)))
        {
            PVR_LOG_ERROR(("sqlite3_finalize(f_sqlite_rmd_stmt) failed with 0x%08X", sqlite_status));
        }

        f_sqlite_rmd_stmt = NULL;
    }

    if (event_db_handle)
    {
        DBC_IBSI_ReleaseDBAccess(f_db_client_handle, DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS PVRDB_GetRichMetadata(ULONG content_id, ULONG evt_start_time, ULONG evt_end_time,
    DP_RICH_METADATA_STRING *rich_metadata)
{
    char                                db_name[MAX_PATH_LENGTH]={0};
    char                                db_ext[MAX_PATH_LENGTH]={0};
    DB_DIR_SEARCH_PARAMS                params = {0};
    DB_SEG_INFO                         str_seg_info = {0};
    SYSTEM_STATUS                       status = DP_API_STATUS_OK;
    sqlite_int64                        string_handle = 0;
    int                                 str_seg_num = 0;

    PVR_DECLARE_FUNCTION(("PVRDB_GetRichMetadata"));
    PVR_LOG_FN_ENTRY();

    if(rich_metadata == NULL)
    {
        goto Exit;
    }

    if(!event_db_handle)
    {
        status = DBC_IBSI_AcquireDBAccess(f_db_client_handle,
            DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING,
            DBC_DB_ACCESS_TYPE_READ,
            &event_db_handle);
    }

    if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        PVR_LOG_ERROR(("DBC_AcquireDBAccess Failed..."));
        goto Exit;
    }
    PVR_LOG_INFO1(("DB Handle: [0x%x]", event_db_handle));

    /* fetch the segment number using event start time from directory db cache. */
    params.db_type = DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB;
    params.criteria = DB_DIR_SEARCH_BY_DATE;
    params.search_input = evt_start_time;
    params.evt_end_time = evt_end_time;
    params.db_seg_num = DB_DIR_SEARCH_ALL_SEGMENTS;

     if (!SYSTEM_STATUS_IS_OK(DB_DIR_FindSegment(&params, &str_seg_info)))
    {
        PVR_LOG_ERROR(("DB_DIR_FindSegment Failed for starttime:%d ",evt_start_time));

        goto Exit;
    }

    if(!str_seg_info.downloaded)
    {
        PVR_LOG_ERROR(("DB_DIR_FindSegment DB not yet downloaded"));

        goto Exit;
    }
    /* Found the segment */
    status = DP_API_STATUS_OK;
   /*To get logical Index */
    if (2 == sscanf((const char *)str_seg_info.file_name,"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
    {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
        sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&str_seg_num);
    }

    PVR_LOG_INFO1(("Segment Number: [%d]", str_seg_num));


    if (DP_API_STATUS_OK !=  PVRDB_GetRMDStringHandle(str_seg_num, content_id, RMD_STRING_TYPE_LONG_SYNOPSIS, &string_handle))
    {
        PVR_LOG_ERROR(("PVRDB_GetRMDStringHandle Failed for long synopsis."));
    }
    if (DP_API_STATUS_OK !=  PVRDB_GetRMDString(string_handle, RMD_STRING_TYPE_LONG_SYNOPSIS, rich_metadata->long_synopsis))
    {
        PVR_LOG_ERROR(("PVRDB_GetRMDString Failed for long synopsis."));
    }
    if (DP_API_STATUS_OK !=  PVRDB_GetRMDStringForGivenType(str_seg_num, content_id, RMD_STRING_TYPE_CAST_NAME, &rich_metadata->cast_name))
    {
        PVR_LOG_ERROR(("PVRDB_GetRMDStringForGivenType Failed for cast."));
    }
    if (DP_API_STATUS_OK !=  PVRDB_GetRMDStringForGivenType(str_seg_num, content_id, RMD_STRING_TYPE_DIRECTOR_NAME, &rich_metadata->director_name))
    {
        PVR_LOG_ERROR(("PVRDB_GetRMDStringForGivenType Failed for Director."));
    }
Exit:
    if (event_db_handle)
    {
        DBC_IBSI_ReleaseDBAccess(f_db_client_handle, DBC_DB_ACCESS_TYPE_READ, &event_db_handle);
    }
    PVR_LOG_FN_EXIT(status);
    return status;
}

#else

static SYSTEM_STATUS PVRDB_PrepareStatement(sqlite3 *event_db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message;

    PVR_DECLARE_FUNCTION(("PVRDB_PrepareStatement"));
    PVR_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(event_db_handle,
        f_temp_stmt, -1, &sqlite_statement, (const char **)&sqlite_status_message)))
    {
        PVR_LOG_ERROR(( "sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
            sqlite_status, sqlite_status_message, f_temp_stmt));

        return_status = DP_API_STATUS_NOT_OK;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS PVRDB_BindStatement(LOCATOR *locator)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    unsigned long long      service_triplet = 0;
    unsigned long long      min_row_id = 0;
    unsigned long long      max_row_id = 0;
    int32_t                 sqlite_status = SQLITE_ERROR;

    PVR_DECLARE_FUNCTION(("PVRDB_BindStatement"));
    PVR_LOG_FN_ENTRY();

    service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(locator->loc.evt_ref.original_network_id,
        locator->loc.evt_ref.transport_stream_id, locator->loc.evt_ref.service_id);

    /* All events of the given service */
    min_row_id = service_triplet << 16;
    max_row_id = min_row_id | 0xFFFF;

    /*
     * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
     * in previous query
     */
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(sqlite_statement)))
    {
        PVR_LOG_WARN(("sqlite3_reset returns 0x%08X", sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
    }

    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sqlite_statement)))
    {
        PVR_LOG_WARN(("sqlite3_clear_bindings failed with 0x%08X", sqlite_status));
        return_status = DP_API_STATUS_NOT_OK;
    }

    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sqlite_statement, 1, min_row_id)))
    {
        PVR_LOG_FATAL(("sqlite3_bind_int64 (min_row_id: %llu) failed with 0x%08X", min_row_id, sqlite_status));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sqlite_statement, 2, max_row_id)))
    {
        PVR_LOG_FATAL(("sqlite3_bind_int64(max_row_id: %llu failed with 0x%08X", max_row_id, sqlite_status));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sqlite_statement, 3, (int)locator->loc.evt_ref.event_id)))
    {
        PVR_LOG_ERROR(("sqlite3_bind_int (event_id: %d) failed with 0x%08X", locator->loc.evt_ref.event_id, sqlite_status));
    }
    else
    {
        PVR_LOG_INFO1(("Statement bound successfully"));
        return_status = DP_API_STATUS_OK;
    }

Exit:

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}


/******************************************************************************
*  Function Name : PVRDB_GetMediaObject
******************************************************************************/
/*!
*  \brief         This function is used to get Media object from Event DB.
*
* Parameters    : __OUT__ media - Memory has to be allocated by caller.
*                 __IN_OUT__ len - Size of media as input and size of media as output
*                 __IN_ locator - locator of event whose media object needs to be fetched.
*
*  \return        DB_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS PVRDB_GetMediaObject(UBYTE *media, USHORT *len, LOCATOR *locator)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SHORT db_ret_status = SQLITE_OK;
    sqlite3 *event_db_handle = NULL;
    char *value = NULL;
    int value_len = 0;

    PVR_DECLARE_FUNCTION(("PVRDB_GetMediaObject"));
    PVR_LOG_FN_ENTRY();

    memset(media, 0, *len);

    status = DBC_AcquireDBAccess(f_db_client_handle, DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ,
        &event_db_handle);
    if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE))
    {
        PVR_LOG_ERROR(("DBC_AcquireDBAccess Failed..."));
        goto Exit;
    }

    if (sqlite_statement == NULL)
    {
        if (DP_API_STATUS_OK != (status = PVRDB_PrepareStatement(event_db_handle)))
        {
            PVR_LOG_ERROR(("PVRDB_PrepareStatement Failed..."));
            goto Exit;
        }
    }

    PVRDB_BindStatement(locator);

    db_ret_status = sqlite3_step(sqlite_statement);
    if ((SQLITE_OK != db_ret_status) && (SQLITE_ROW != db_ret_status) &&
        (SQLITE_DONE != db_ret_status))
    {
        PVR_LOG_ERROR(("sqlite3_step() failed with 0x%08X", db_ret_status));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    value_len = sqlite3_column_bytes(sqlite_statement, 1);
    value = (char *)sqlite3_column_text(sqlite_statement, 1);
    if (!value_len || !value)
    {
        *len = 0;
        PVR_LOG_INFO1(("sqlite3_column_text() No Media Object Found"));
        goto Exit;
    }

    *len = (*len < value_len) ? *len : value_len;
    strncpy(media, value, *len);
    PVR_LOG_INFO1(("Media Object[%d]:[%s]", value_len, value));

Exit:
    if (event_db_handle)
    {
        status = DBC_ReleaseDBAccess(f_db_client_handle, DBC_SOURCE_DB_EVENT, DBC_DB_ACCESS_TYPE_READ);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            PVR_LOG_ERROR(("Failed in DPA_JSON_ExecuteFacetQuery DBC_ReleaseDBAccess..."));
        }
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

#endif /* (defined ENABLE_IBSI_SUPPORT) */


