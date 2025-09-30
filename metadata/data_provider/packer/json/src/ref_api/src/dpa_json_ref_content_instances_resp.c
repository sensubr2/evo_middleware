/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_content_instances_resp.c
*  Author              : IB-REF Users team
*
*  Description         :
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apicagen.h"
#include "locator.h"
#include "content_util.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"

#include "dp_internal.h"
#include "dp_db_planner.h"
#include "dp_db_util.h"
#include "event_db.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "db_client_api.h"
#include "dpa_json_util.h"
#include "dpa_json_internal.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_lib.h"
#include "dpa_json_ref_content_instances.h"
#ifdef ENABLE_FEATURE_ENC
#include "enc.h"
#endif

#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#include "db_static_strings_cache.h"
#include "dpa_json_ref_ibsi_qc.h"
#endif

/************* Static function declarations **********************************/
static int FillInstanceFromPlannerData(int argc, char** argv, char** azColName,
                                                VWS_JSON_Context_t* json_resp);


static int FillContentFromPlannerData(int argc, char** argv,
                              char** azColName, VWS_JSON_Context_t* json_resp);

static int FillChannelFromPlannerData(int argc, char** argv,
                                char** azColName, VWS_JSON_Context_t* json_resp);

static void AddBookingLinks(VWS_JSON_Context_t *json_resp, char * content_id,
                                                           char * instance_id);

#ifdef ENABLE_SYNC_AND_GO
static int FillTranscodingInfoFromTrancodeData(int argc, char** argv, char** azColName,
                                                        VWS_JSON_Context_t* json_resp);
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_IBSI_SUPPORT
typedef struct _IBSI_STRING_LOCATOR_
{
    USHORT       string_seg_num; /* search upto this segment*/
    sqlite3_stmt **string_seg_list; /*event-string-seg or rich-metadata-string-seg*/
    USHORT       usage_type;       /*event or rich metadata*/
    sqlite_int64 handle;           /*String handle*/
}IBSI_STRING_LOCATOR;

static SYSTEM_STATUS AddIBSIStringData(
                    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                    ULONG event_row_id, ULONG content_id);

static SYSTEM_STATUS GetIBEventStringHandles(REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                                        ULONG event_row_id, sqlite_int64 *name_handle, sqlite_int64 *synopsis_handle,USHORT index);

static SYSTEM_STATUS FillIBSIEventStrings(REF_IBSI_PREP_STMTS_HANDLE *string_db_handles, sqlite_int64 name_handle,
                                              sqlite_int64 synopsis_handle,REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                              UBYTE *long_synopsis_val);

static SYSTEM_STATUS GetIBSIString(IBSI_STRING_LOCATOR *string_locator, UBYTE *str_value, USHORT max_str_len);

static void ClearBindings(sqlite3_stmt *prep_stmt);

static SYSTEM_STATUS ExtractIBSIRMDLang(UBYTE *in_str,
                                         USHORT max_len, UBYTE *out_str);

static SYSTEM_STATUS FillIBSIRmdRow(
                     REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                     ULONG content_id, ULONG *episode_no);

static SYSTEM_STATUS FillMediaInfo(
                     REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                     unsigned long long content_start_time,
                     unsigned long long content_end_time,
                     ULONG content_id);

static SYSTEM_STATUS FillIBSIRmdStrings(
                    REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                    ULONG content_id,
                    UBYTE **long_synopsis_val);

static SYSTEM_STATUS GetIBSIRmdString(
                    IBSI_STRING_LOCATOR *string_locator,
                    UBYTE **str_value,uint32_t *str_type,
                    USHORT *str_len);

#endif /*ENABLE_IBSI_SUPPORT*/
/************************* External functions ********************************/

SYSTEM_STATUS DPA_JSON_REF_ContentInstanceExecSQLQuery(
            REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
            sqlite3_stmt *prepared_stmt)
{
    USHORT sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ContentInstanceExecSQLQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!content_instance_req_info) && (!prepared_stmt))
    {
        return DP_API_STATUS_NOT_OK;
    }

    sqlite_status = sqlite3_step(prepared_stmt);
    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_ContentInstanceExecSQLQuery: No data Available"));
            status = DP_API_STATUS_NO_DATA;
            break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("filling content instance"));

            if (DP_API_STATUS_OK != (status = DPA_JSON_REF_FillContentInstanceJSONData(
                content_instance_req_info, prepared_stmt)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error from DPA_JSON_REF_FillContentInstanceJSONData STATUS[0x%x]", status));
            }
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_ContentInstanceExecSQLQuery : Step Failed "));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);
    } while (sqlite_status != SQLITE_DONE);

    return status;
}

int DPA_JSON_REF_PlannerContInstInfoClbk(void* pArg, int argc, char** argv, char** azColName)
{
    REF_CONTENT_INSTANCE_REQ_INFO   *resp_cbk = (REF_CONTENT_INSTANCE_REQ_INFO *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->params->json_resp;
#ifdef ENABLE_INFINITE_UX_SUPPORT
    DPA_JSON_REF_SERVICE_INFO service_info = {0};
    unsigned long long sqlite_column_64 = 0;
#endif
    int           status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_PlannerContInstInfoClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = FillInstanceFromPlannerData(argc, argv, azColName, json_resp);
    status = FillContentFromPlannerData(argc, argv, azColName, json_resp);
    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD] &&
        atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD])
        != (ULONG)TRUE)
    {
#ifdef ENABLE_INFINITE_UX_SUPPORT /* forming channel object (channel.schema) from service db */
        if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF])
        {
            sqlite_column_64 = DPA_JSON_UTIL_StringToLongLongInt(
                (unsigned char *)argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF]);
            sqlite_column_64 = (sqlite_column_64 & (0xFFFFFFFFFFFF));
            service_info.triplet = sqlite_column_64;
            service_info.json_resp = json_resp;
            if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_ServiceGetInfo(&service_info)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("DPA_JSON_REF_PlannerContInstInfoClbk : not able to get service info for triplet[%llu]\n",
                        service_info.triplet));

                /* forming channel object (channel.schema) from planner db */
                status = FillChannelFromPlannerData(argc, argv, azColName, json_resp);
            }
        }
#else /* forming channel object (channel.schema) from planner db */
        status = FillChannelFromPlannerData(argc, argv, azColName, json_resp);
#endif
    }

#ifdef ENABLE_SYNC_AND_GO
    status = FillTranscodingInfoFromTrancodeData(argc, argv, azColName, json_resp);
#endif /* ENABLE_SYNC_AND_GO */

    ++(resp_cbk->content_available);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddPlannerContFlagsToJSON()
* Description   : Add Planner Content Flags to Json
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddPlannerContFlagsToJSON(
        REF_PLANNER_CONTENT_FLAGS *planner_cont_flags , VWS_JSON_Context_t *json_resp)
{
    if(NULL != planner_cont_flags)
    {
        VWS_JSON_AddItem(json_resp, REF_JSON_FLD_CONTENT_FLAGS);
        VWS_JSON_StartArray(json_resp);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            REF_JSON_FLD_CONTENT_FLAG, REF_JSON_VALUE_CATCHUP_AVAILABLE);
        VWS_Format_Bool_Property_To_JSON(json_resp,
            REF_JSON_FLD_VALUE, planner_cont_flags->is_catchup);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
#ifdef OPPV_IDENTIFIER
        VWS_Format_String_Property_To_JSON(json_resp,
            REF_JSON_FLD_CONTENT_FLAG, REF_JSON_VALUE_OPPV_AVAILABLE);
        VWS_Format_Bool_Property_To_JSON(json_resp,
            REF_JSON_FLD_VALUE, planner_cont_flags->is_oppv);
#endif
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            REF_JSON_FLD_CONTENT_FLAG, REF_JSON_VALUE_IPPV_AVAILABLE);
        VWS_Format_Bool_Property_To_JSON(json_resp,
            REF_JSON_FLD_VALUE, planner_cont_flags->is_ippv);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            REF_JSON_FLD_CONTENT_FLAG, REF_JSON_VALUE_STREAMABLE);
        VWS_Format_Bool_Property_To_JSON(json_resp,
            REF_JSON_FLD_VALUE,planner_cont_flags->is_streamable);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            REF_JSON_FLD_CONTENT_FLAG, REF_JSON_VALUE_SIDELOADABLE);
        VWS_Format_Bool_Property_To_JSON(json_resp,
            REF_JSON_FLD_VALUE, planner_cont_flags->is_sideloadable);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_EndArray(json_resp);
    }
}


SYSTEM_STATUS DPA_JSON_REF_FillContentInstanceJSONData(
                    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                    sqlite3_stmt *prepared_stmt)
{
    UBYTE temp_str[REF_MAX_TEMP_STR_LENGTH] = {0};
    UBYTE sub_genre_str[REF_MAX_TEMP_STR_LENGTH] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    unsigned long long row_id = 0;
    ULONG event_id = 0;
    unsigned long long int_value_64 = 0;
    UBYTE *buff = NULL;
    ULONG col_value_32 = 0;
    ULONG start_day_offset = 0;
    ULONG sub_genre = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
#ifdef ENABLE_IBSI_SUPPORT
    ULONG content_id = 0U;
#endif
    unsigned long long int_content_start_time_64 = 0;
    unsigned long long int_content_end_time_64   = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_DPA_JSON_REF_FillContentInstanceJSONData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!content_instance_req_info || !prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_DURATION); /* E_DURATION */
        row_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_MY_ROW_ID); /* MY_ROWID or e_row_id*/
#ifdef ENABLE_IBSI_SUPPORT
        start_day_offset = content_instance_req_info->params->start_date_time - col_value_32;
        int_value_64 = (row_id & 524287) + start_day_offset;
#else
        if (OK != DBE_GetEITStartDay(&start_day_offset))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_DPA_JSON_REF_FillContentInstanceJSONData : DBE_GetEITStartDay failed.."));
            break;
        }
        int_value_64 = ((start_day_offset - 40587) * 86400) + (((row_id)&65535)*60);
#endif
        int_content_start_time_64 = int_value_64;
        int_content_end_time_64   = int_value_64+col_value_32;

        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("DPA_JSON_REF_DPA_JSON_REF_FillContentInstanceJSONData : Content_start_time, end [%lld][%lld]",
                                            int_content_start_time_64, int_content_end_time_64));

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENTINSTANCE);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_SOURCE, (const char *)REF_JSON_VALUE_SOURCE);

        DPA_JSON_UTIL_GetGMTTimeStringForJSON(int_value_64, temp_str);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_STARTDATETIME, (const char *)temp_str);

        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
        VWS_JSON_URI_Encode((char*)content_instance_req_info->content_instance,
            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);

        memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);
        FORM_CONTENT_INSTANCE_ID_URL(temp_str, encoded_str);
        VWS_Format_Link_To_JSON(content_instance_req_info->params->json_resp,
            JSON_FIELD_LINK_SELF, (const char *)temp_str, HTTP_REQ_GET, FALSE);
        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);

        /*content object json formation */
        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_CONTENT);
        VWS_JSON_StartObject(content_instance_req_info->params->json_resp);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENT);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_CONTENTTYPE, (const char *)REF_JSON_VALUE_STANDALONE);

        VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
            REF_JSON_FLD_DURATION, col_value_32);

        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_FLAGS); /* E_FLAGS */
        buff = NULL;
#ifdef OPPV_IDENTIFIER
        buff = (UBYTE *)sqlite3_column_text(prepared_stmt, EVENT_COL_IDX_E_OPPV);/* E_OPPV */
#endif
        if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_UTIL_AddContentFlagsToJSON(
                col_value_32, buff, content_instance_req_info->params->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_UTIL_AddContentFlagsToJSON : Failed/No info found "));
        }

        memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);

#ifdef SERIES_LINK
        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_GROUP_ID); /* E_GROUP_ID */
        snprintf((char *)temp_str, REF_MAX_TEMP_STR_LENGTH, "%d", (int)col_value_32);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_SEASONID, (const char *)temp_str);
#endif

        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_PARENTALRATING); /* E_PARENTALRATING */
        if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_UTIL_AddParentalRatingToJSON(
            col_value_32, content_instance_req_info->params->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("DPA_JSON_REF_UTIL_AddParentalRatingToJSON : Failed/No info found "));
        }

        memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);
        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_GENRE); /* E_GENRE */
        sub_genre = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_SUBGENRE); /* E_SUBGENRE */
        if (SYSTEM_STATUS_IS_OK(DPA_DB_GetGenreValues((uint32_t)col_value_32, (uint32_t)sub_genre,
                            (char *)temp_str, (char *)sub_genre_str)))
        {
            VWS_JSON_AddItem(content_instance_req_info->params->json_resp,
                                    (const char*)JSON_REF_KEYWORD_GENRES);
            VWS_JSON_StartArray(content_instance_req_info->params->json_resp);
            VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
            VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
                    (const char *)JSON_REF_KEYWORD_NAME, (const char *)temp_str);
            VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
            VWS_JSON_EndArray(content_instance_req_info->params->json_resp);
        }

        if (content_instance_req_info->booking_id[0])
        {
            memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);
            VWS_JSON_AddItem(content_instance_req_info->params->json_resp, JSON_FIELD_LINKS);
            VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
            memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            VWS_JSON_URI_Encode((char*)content_instance_req_info->booking_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
            FORM_BOOKING_ID_URL(temp_str, encoded_str);
            VWS_Format_Link_To_JSON(content_instance_req_info->params->json_resp,
                REF_JSON_FLD_EVENT_BOOKING, (const char *)temp_str, HTTP_REQ_GET, false);
            VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
        }

/*In IBSI event name and synopsis are in String table so they have to be read seperately
 * episode number is available in RMD table.*/
#ifdef ENABLE_IBSI_SUPPORT
        content_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_CONTENT_ID);
        col_value_32 = 0U;

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("content_id [0x%x]",content_id));

        /* Need to form content id based on event id and service handle
           if content id does not exist from the event segment database */
        if(content_id == 0)
        {
            event_id = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_EVENT_ID);

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("row_id [0x%x] event_id [0x%x]",row_id, event_id));

            /* its basically s_handle |  event_id. we take the s_handle from row_id.
             * If e_content_id is not present then need to form via above logic
             */
            content_id = ((((row_id & 0xFFFFFFFF) >> 19) << 19)| (event_id & 0xFFFF) ) ;

            DIAG_LOG_INFO(g_dp_diag_segment_id, ("content id from eventid and service handle [0x%x]",content_id));
        }

        if(content_id)
        {
            if(!SYSTEM_STATUS_IS_OK(status = FillMediaInfo(
                                content_instance_req_info,
                                int_content_start_time_64,
                                int_content_end_time_64,
                                content_id)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("FillMediaInfo Failed status[0x%x]",status));
            }
            /*Need to display RMD information if RMD directory db is available
             *otherwise basic information should be displayed in grid schedule
             *so only indicating warning instead of returning error when RMD
             *information not available case*/
            if(!SYSTEM_STATUS_IS_OK(status = FillIBSIRmdRow(
                                content_instance_req_info,
                                content_id,&col_value_32)))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,
                    ("FillIBSIRmdRow Failed status[0x%x]",status));
            }
        }

        if(!SYSTEM_STATUS_IS_OK(status = AddIBSIStringData(
                                content_instance_req_info,
                                (ULONG)row_id,
                                content_id)))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,
                ("AddIBSIStringData Failed status[0x%x]",status));
        }
#else
        buff = (UBYTE *)sqlite3_column_text(prepared_stmt, EVENT_COL_IDX_E_TITLE);
        if (buff) /* E_TITLE */
        {
            VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                (const char *)REF_JSON_FLD_TITLE, (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
        }

        buff = (UBYTE *)sqlite3_column_text(prepared_stmt, EVENT_COL_IDX_E_SYNOPSIS);
        if (buff) /* E_SYNOPSIS */
        {
            VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_SYNOPSIS);
            VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
            VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                (const char *)REF_JSON_FLD_SHORT, (const char *)buff, CONVERSION_TYPE_DVB_STRING_TO_JSON);
            VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
        }

#ifdef SERIES_LINK
        col_value_32 = sqlite3_column_int(prepared_stmt, EVENT_COL_IDX_E_UPID); /* E_UPID */
#endif
#endif

#ifdef SERIES_LINK
        memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);
        snprintf((char *)temp_str, REF_MAX_TEMP_STR_LENGTH, "%d", (int)col_value_32);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_EPISODENUMBER, (const char *)temp_str);
#endif

        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
        /*content object json formation */

        ++(content_instance_req_info->content_available);
        status = DP_API_STATUS_OK;
    } while(FALSE);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_IBSI_SUPPORT

/*
* expected in_str examples:
*
*{"SL":["eng","tam","kad","tel"]}
*{"AL":["eng","tam","kad","tel"]}
*
*out_str:
*
*["eng","tam","kad","tel"]
*/
static SYSTEM_STATUS ExtractIBSIRMDLang(UBYTE *in_str,
                                         USHORT max_len, UBYTE *out_str)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    char *start = NULL, *end = NULL;
    USHORT count = 0U;

    DIAG_DECLARE_FUNCTION(("ExtractIBSIRMDLang"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((EOK == strfirstchar_s ((char *)in_str,max_len,'[', &start)) &&
        (EOK == strfirstchar_s ((char *)start,max_len,']', &end)))
    {
        count = end - start +1;
        if (EOK == strncpy_s((char *)out_str,max_len,(const char*)start,count))
        {
            status = DP_API_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FillMediaInfo(
                     REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                     unsigned long long content_start_time,
                     unsigned long long content_end_time,
                     ULONG content_id)

{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *enc_db_handles = NULL;
    char     file_path_buffer[DPA_TEMP_STRING_LENGTH_256B] = { 0 };
    UBYTE  *sql_buff = NULL;
    UBYTE  *url_buff = NULL;
    sqlite3_stmt *f_sqlite_enc_stmt = NULL;
    int segment_number = 0;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message = NULL;
    int             url_len = 0;
    char *          url = NULL;

    DIAG_DECLARE_FUNCTION(("FillMediaInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("FillMediaInfo : Content_start_time, end [%lld][%lld]",
                                        content_start_time, content_end_time));
    do
    {
        if (NULL == (sql_buff = DPA_JSON_Malloc(MAX_PREP_QUERY_LEN)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during Prepare Static Query "));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (NULL == (url_buff = DPA_JSON_Malloc(DPA_TEMP_STRING_LENGTH_512B)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Malloc failed during creating url buffer"));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        status = DBC_IBSI_AcquireDBAccess(DPA_JSON_REF_GetDBClientHandle(),
                                    DBC_IBSI_SOURCE_DB_SERVICE_SEQ | DBC_IBSI_SOURCE_DB_ENC,
                                    DBC_DB_ACCESS_TYPE_READ,
                                    &enc_db_handles);

        if (!(status == DP_API_STATUS_OK || status == DP_API_STATUS_NEW_DB_HANDLE || enc_db_handles != NULL))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DBC_AcquireDBAccess Failed..."));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("DB Handle: [0x%x]", enc_db_handles));

        status = DB_DIR_GetSegmentNumberUsingStartTime(content_start_time, content_end_time, DIRECTORY_DB_USAGE_TYPE_ENC, &segment_number);
        if (DP_API_STATUS_OK != status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DB_DIR_GetSegmentNumberUsingStartTime Failed..."));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Segment Number: [%d]", segment_number));

        if (sprintf((char *)sql_buff, "select b0.e_base_media_url||e0.e_partial_url as url from ENC_SEG_%d.Enc e0 JOIN ENC_SEG_%d.Enc_Base_Url b0 ON e0.e_base_media_url_index=b0.e_base_media_url_index where (e0.e_content_id=(:1))", segment_number, segment_number) <= 0)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("error in forming prepared statement in buffer."));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(enc_db_handles,
            (char *)sql_buff, -1, &f_sqlite_enc_stmt, (const char **)&sqlite_status_message)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_prepare_v2() failed with 0x%08X [%s] query: [%s]",
                                    sqlite_status,
                                    sqlite3_errmsg(enc_db_handles),
                                    sql_buff));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(f_sqlite_enc_stmt, 1, content_id)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_bind_int (contnt_id: %llu) failed with 0x%08X", content_id, sqlite_status));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Statement bound successfully"));

        sqlite_status = sqlite3_step(f_sqlite_enc_stmt);
        if ((sqlite_status != SQLITE_DONE) && (sqlite_status != SQLITE_ROW))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Fetching Media Object failed"));
            status = DP_API_STATUS_NOT_OK;
            break;
        }

        url_len = sqlite3_column_bytes(f_sqlite_enc_stmt, 0);
        url = (char *)sqlite3_column_text(f_sqlite_enc_stmt, 0);
        if (!url_len || !url)
        {
            status = DP_API_STATUS_NOT_OK;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_column_text() No Media Object Found"));
            break;
        }

#ifdef ENABLE_FEATURE_ENC
        ENC_GetStoragePathOfChannelLogoDB(file_path_buffer);
#endif
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Poster Floder Path:[%s]:", file_path_buffer));

        file_path_buffer[strlen(file_path_buffer)-1]='\0';

        sprintf((char *)url_buff, "%s%s", file_path_buffer, url);
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Poster Floder Path:[%s]:", url_buff));

        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, (const char *)REF_JSON_FLD_MEDIA_INFO);
        VWS_JSON_StartArray(content_instance_req_info->params->json_resp);
        VWS_JSON_StartObject(content_instance_req_info->params->json_resp);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
                (const char *)"url", (const char *)url_buff);

        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);

        VWS_JSON_EndArray(content_instance_req_info->params->json_resp);

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Media Object [%s]:[%d]", url,url_len));
    }while(0);

    ClearBindings(f_sqlite_enc_stmt);

    if (f_sqlite_enc_stmt)
    {
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_FINALIZE(f_sqlite_enc_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("sqlite3_finalize(f_sqlite_enc_stmt) failed with 0x%08X", sqlite_status));
        }

        f_sqlite_enc_stmt = NULL;
    }

    if (enc_db_handles)
    {
        DBC_IBSI_ReleaseDBAccess(DPA_JSON_REF_GetDBClientHandle(),
                            DBC_DB_ACCESS_TYPE_READ, &enc_db_handles);
    }

    if (sql_buff)
    {
        DPA_JSON_Free(sql_buff);
        sql_buff = NULL;
    }

    if (url_buff)
    {
        DPA_JSON_Free(url_buff);
        url_buff = NULL;
    }

    if (status != DP_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Fetching Media URL Failed!!!!"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

static SYSTEM_STATUS FillIBSIRmdRow(
                     REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                     ULONG content_id, ULONG *episode_no)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    UBYTE         temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE         out_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE         *buff = NULL;
    USHORT        sqlite_status = SQLITE_ERROR;
    sqlite3_stmt  *seg_prep_stmt = NULL;
    ULONG         production_year = 0, season_number = 0;
    REF_IBSI_PREP_STMTS_HANDLE *prep_stmt_hdl = NULL;

    DIAG_DECLARE_FUNCTION(("FillIBSIRmdRow"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!content_instance_req_info->params->stmt_handle)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("error getting free service,event, rmd db handle"));
        return status;
    }

    /* Using cached prep stmt handle */
    prep_stmt_hdl = (REF_IBSI_PREP_STMTS_HANDLE *)content_instance_req_info->params->stmt_handle;

    do
    {
        if(content_instance_req_info->params->event_seg_num >=
            REF_IBSI_GET_DB_SEG_COUNT(prep_stmt_hdl,REF_IBSI_HDL_RMD_NUM_DB_RMD))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("String segment unavailable at index [%d]",
                content_instance_req_info->params->event_seg_num));
            break;
        }

        seg_prep_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(prep_stmt_hdl,REF_IBSI_HDL_RMD_NUM_DB_RMD,REF_IBSI_HDL_NUM_DB_RMD_QRY_GET_RMD)[content_instance_req_info->params->event_seg_num];
        if(!seg_prep_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at index [%d]",content_instance_req_info->params->event_seg_num));
            break;
        }

        if (SQLITE_OK != sqlite3_bind_int(seg_prep_stmt, 1, content_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        sqlite_status = sqlite3_step(seg_prep_stmt);
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("string handles not found for event row id [%lu]",content_id));
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            status = DP_API_STATUS_OK;
            /* production Year */
            production_year = sqlite3_column_int(seg_prep_stmt, 0);
            sprintf((char*) temp_str, "%lu",production_year);
            VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
              (const char *)REF_JSON_FLD_PRODUCTION_YEAR, (const char*)temp_str);

            /* Season number */
            season_number = sqlite3_column_int(seg_prep_stmt, 1);
            sprintf((char*) temp_str, "%lu",season_number);
            VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
              (const char *)REF_JSON_FLD_SEASON_NUM, (const char*)temp_str);

            /* Episode number */
            *episode_no = sqlite3_column_int(seg_prep_stmt, 2);

            /* Audio languages */
            if (NULL != (buff = (UBYTE *)sqlite3_column_text(seg_prep_stmt, 3)))
            {
                status = ExtractIBSIRMDLang(buff,DPA_TEMP_STRING_LENGTH_256B,out_str);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                      ("Error in parsing the string[%s]",buff));
                    break;
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                                  ("aud lan [%s]",out_str));
                VWS_Format_JSON_Property_To_JSON(content_instance_req_info->params->json_resp,
                  (const char *)REF_JSON_FLD_AUD_LANG, (const char *)out_str);
            }

            /* Subtitle languages */
            if (NULL != (buff = (UBYTE *)sqlite3_column_text(seg_prep_stmt, 4)))
            {
                status = ExtractIBSIRMDLang(buff,DPA_TEMP_STRING_LENGTH_256B,out_str);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                      ("Error in parsing the string[%s]",buff));
                    break;
                }
                VWS_Format_JSON_Property_To_JSON(content_instance_req_info->params->json_resp,
                (const char *)REF_JSON_FLD_SUBTITLE_LANG, (const char *)out_str);
            }
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        ClearBindings(seg_prep_stmt);
    }while(0);

     DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
     return status;
}

static SYSTEM_STATUS AddIBSIStringData(
                    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                    ULONG event_row_id, ULONG content_id)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite_int64 name_handle = 0U;
    sqlite_int64 synopsis_handle = 0U;
    REF_IBSI_PREP_STMTS_HANDLE *string_db_handles = NULL;
    UBYTE *long_synopsis_val = NULL;

    DIAG_DECLARE_FUNCTION(("AddIBSIStringData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL_STR,
                            &string_db_handles);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string db handle [0x%x]",status));
            break;
        }
        /*1. get string handles for 'name' and 'synopsis'
             from eng-strings-eve_str_seg_%d.StringIndex table
             in the same segment number event was found
         */
        status = GetIBEventStringHandles(string_db_handles,event_row_id, &name_handle, &synopsis_handle,
                                         content_instance_req_info->params->event_seg_num);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string handles[0x%x]",status));
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(string_db_handles);
            break;
        }
         /*2. get string names and string types from %%RICH_META_DATA_STRING tables.
              It can be in any string segment.*/
#ifdef FEATURE_RICH_METADATA
        if (content_id)
        {
            status = FillIBSIRmdStrings(string_db_handles,content_instance_req_info,
                                       content_id,&long_synopsis_val);
            if(!SYSTEM_STATUS_IS_OK(status) && DP_API_STATUS_NO_DATA != status)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                ("Error in filling rmd strings [%d]",status));
            }
        }
#endif
        /*3. get string names from eve_str_seg_%%.String tables.
             It can be in any string segment.*/
         status = FillIBSIEventStrings(string_db_handles,name_handle,
                                       synopsis_handle,content_instance_req_info,long_synopsis_val);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in getting string rows[0x%x]",status));
        }
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(string_db_handles);
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBEventStringHandles(REF_IBSI_PREP_STMTS_HANDLE *string_db_handles,
                                        ULONG event_row_id, sqlite_int64 *name_handle, sqlite_int64 *synopsis_handle,
                                        USHORT index)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *seg_prep_stmt = NULL;

    DIAG_DECLARE_FUNCTION(("GetIBEventStringHandles"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    do
    {
        if (index >= REF_IBSI_GET_DB_SEG_COUNT(string_db_handles,REF_IBSI_HDL_STR_DB_EVE))
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("String segment unavailable at index [%d]",index));
            break;
        }

        seg_prep_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,REF_IBSI_HDL_STR_DB_EVE,REF_IBSI_HDL_STR_DB_EVE_QRY_HDL_RID)[index];
        if (!seg_prep_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at index [%d]",index));
            break;
        }

        if (SQLITE_OK != sqlite3_bind_int(seg_prep_stmt, 1, event_row_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed. event_row_id[%lu]",event_row_id));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        sqlite_status = sqlite3_step(seg_prep_stmt);
        if (sqlite_status == SQLITE_DONE)
         {
             DIAG_LOG_ERROR(g_dp_diag_segment_id,("string handles not found for event row id [%lu]",event_row_id));
         }
         else if (sqlite_status == SQLITE_ROW)
         {
             status = DP_API_STATUS_OK;
             *name_handle = sqlite3_column_int64(seg_prep_stmt, 1);
             *synopsis_handle = sqlite3_column_int64(seg_prep_stmt, 2);
             DIAG_LOG_INFO(g_dp_diag_segment_id,("found string handles[%llu,%llu] for event row id[%lu]",
                *name_handle,*synopsis_handle,event_row_id));
         }
         else
         {
             /* Aborted due to other SQLite errors. */
             DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
             status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
         }
         ClearBindings(seg_prep_stmt);
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FillIBSIRmdStrings(
                            REF_IBSI_PREP_STMTS_HANDLE *prm_string_db_handles,
                            REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                            ULONG content_id,
                            UBYTE **long_synopsis_val)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    USHORT sqlite_status = SQLITE_ERROR;
    UBYTE *str_val= NULL;
    uint32_t str_type = 0;
    USHORT str_len = 0, event_index = content_instance_req_info->params->event_seg_num;
    sqlite3_stmt *seg_prep_stmt = NULL;
    UBYTE static_string_name[DPA_TEMP_STRING_LENGTH_32B] = {0};
    IBSI_STRING_LOCATOR string_locator = {0};
    DB_STATIC_STR_NAME_TYPE actual_str_type = STATIC_STR_UNKNOWN_TYPE;
    REF_IBSI_PREP_STMTS_HANDLE *string_db_handles = NULL;

    DIAG_DECLARE_FUNCTION(("FillIBSIRmdStrings"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                            REF_IBSI_HDL_RMD_STR,
                            &string_db_handles);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in getting string db handle [0x%x]",status));
        return status;
    }

    if (event_index >= REF_IBSI_GET_DB_SEG_COUNT(string_db_handles,REF_IBSI_HDL_RMD_STR_DB_RMD))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("String segment unavailable at index [%d]",event_index));
        return status;
    }

    seg_prep_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,
                               REF_IBSI_HDL_RMD_STR_DB_RMD,REF_IBSI_HDL_STR_DB_RMD_QRY_HDL_RID)[event_index];
    if (!seg_prep_stmt)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at index [%d]",event_index));
        return status;
    }
    else if (SQLITE_OK != sqlite3_bind_int(seg_prep_stmt, 1, content_id))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        return status;
    }

    sqlite_status = sqlite3_step(seg_prep_stmt);
    if (sqlite_status == SQLITE_ROW)
    {
        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_CREDITS);
        VWS_JSON_StartArray(content_instance_req_info->params->json_resp);

        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("string handles not found for content id [%lu]",content_id));
                status = DP_API_STATUS_NO_DATA;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                string_locator.handle = sqlite3_column_int64(seg_prep_stmt, 0);
                string_locator.usage_type = DIRECTORY_DB_USAGE_TYPE_RMD_STRING_DB;
                string_locator.string_seg_list = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,
                REF_IBSI_HDL_RMD_STR_DB_RMD,REF_IBSI_HDL_STR_DB_RMD_QRY_STR_HDL);
                string_locator.string_seg_num = event_index;
                if (!SYSTEM_STATUS_IS_OK(status = GetIBSIRmdString(&string_locator,&str_val,&str_type,&str_len)))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetIBSIRmdString failed for string handle [%llu] status [0x%x]",
                        string_locator.handle,status));
                    if (DP_API_STATUS_NO_DATA != status)
                    {
                        if (str_val)
                        {
                            DPA_JSON_Free(str_val);
                            str_val = NULL;
                        }
                        break;
                    }
                }
                else if (str_val)
                {
                    if (!SYSTEM_STATUS_IS_OK(status = DB_STATIC_STR_GetCachedDBStringInfo(
                                                        str_type,DPA_TEMP_STRING_LENGTH_32B,
                                                        &actual_str_type,
                                                        static_string_name))
                        && DP_API_STATUS_NO_DATA != status)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DB_STATIC_STR_GetCachedDBStringInfo failed for string type [%d]",str_type));
                        break;
                    }
                    switch(actual_str_type)
                    {
                    case STATIC_STR_EVE_LONG_SYN_TYPE:
                        /*Should be freed by the last function using this pointer. (FillIBSIEventStrings).*/
                        if (NULL == (*long_synopsis_val = DPA_JSON_Malloc(str_len+1)))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                       ("Malloc failed during Rmd strings query "));
                        }
                        else
                        {
                            status = (ERR_IS_OK(strncpy_s((char *)*long_synopsis_val,str_len+1,
                            (const char *)str_val,strnlen_s((const char*)str_val,str_len)))?
                            DP_API_STATUS_OK:DP_API_STATUS_INTERNAL_SERVER_ERROR);
                        }
                        break;
                    case STATIC_STR_ACT_TYPE:
                    case STATIC_STR_DIR_TYPE:
                    case STATIC_STR_WRT_TYPE:
                        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, NULL);
                        VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
                        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
                        (const char *)REF_JSON_FLD_CREDIT_NAME, (const char *)str_val);
                        if (static_string_name[0])
                        {
                            VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
                            (const char *)REF_JSON_FLD_CREDIT_TYPE, (const char *)static_string_name);
                        }
                        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
                        break;
                    default:
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("Unkown Static String type [%d]",actual_str_type));
                        break;
                    }
                    DPA_JSON_Free(str_val);
                    str_val = NULL;
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(seg_prep_stmt);
        }while (sqlite_status != SQLITE_DONE);

        if (sqlite_status == SQLITE_DONE)
        {
            VWS_JSON_EndArray(content_instance_req_info->params->json_resp);
        }
    }

    ClearBindings(seg_prep_stmt);
    DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(string_db_handles);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FillIBSIEventStrings(REF_IBSI_PREP_STMTS_HANDLE *string_db_handles, sqlite_int64 name_handle,
                                              sqlite_int64 synopsis_handle,REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                              UBYTE *long_synopsis_val)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE str_val[DPA_TEMP_STRING_LENGTH_256B] = {0};
    IBSI_STRING_LOCATOR string_locator = {0};

    DIAG_DECLARE_FUNCTION(("FillIBSIEventStrings"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("namehandle [%llu], synopsis handle [%llu]",name_handle,synopsis_handle));

    do
    {
        string_locator.handle = name_handle;
        string_locator.usage_type = DIRECTORY_DB_USAGE_TYPE_EVENT_STRING_DB;
        string_locator.string_seg_list = REF_IBSI_GET_PREPARED_STATEMENTS(string_db_handles,REF_IBSI_HDL_STR_DB_EVE,REF_IBSI_HDL_STR_DB_EVE_QRY_STR_HDL);
        string_locator.string_seg_num =REF_IBSI_GET_DB_SEG_COUNT(string_db_handles,REF_IBSI_HDL_STR_DB_EVE);

        if(SYSTEM_STATUS_IS_OK(status = GetIBSIString(&string_locator, str_val,DPA_TEMP_STRING_LENGTH_256B)))
        {
            VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
               (const char *)REF_JSON_FLD_TITLE, (const char *)str_val, CONVERSION_TYPE_DVB_STRING_TO_JSON);
        }
        else if(DP_API_STATUS_NO_DATA != status)
        {
            break;
        }

        str_val[0] = 0;
        string_locator.handle = synopsis_handle;
        if (SYSTEM_STATUS_IS_OK(status = GetIBSIString(&string_locator, str_val,DPA_TEMP_STRING_LENGTH_256B)))
        {
            VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_SYNOPSIS);
            VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
            VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                (const char *)REF_JSON_FLD_SYNOPSIS_SHORT, (const char *)str_val, CONVERSION_TYPE_DVB_STRING_TO_JSON);
            if (long_synopsis_val)
            {
                VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
                (const char *)REF_JSON_FLD_SYNOPSIS_LONG, (const char *)long_synopsis_val, CONVERSION_TYPE_DVB_STRING_TO_JSON);
            }
            VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
        }

    }while(0);

    if (long_synopsis_val)
    {/*It was allocated in (FillIBSIRmdStrings)*/
        DPA_JSON_Free(long_synopsis_val);
        long_synopsis_val = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIRmdString(
                                        IBSI_STRING_LOCATOR *string_locator,
                                        UBYTE **str_value,uint32_t *str_type,
                                        USHORT *str_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *string_stmt = NULL;
    UBYTE *tmp_str = NULL;
    DB_DIR_SEARCH_PARAMS params = {0};
    DB_SEG_INFO string_seg_info = {0};

    DIAG_DECLARE_FUNCTION(("GetIBSIRmdString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("string handle [%llu]",string_locator->handle));
    params.criteria = DB_DIR_SEARCH_BY_KEYHANDLE;
    params.search_input = (uint32_t)string_locator->handle;
    params.db_type = (uint32_t)string_locator->usage_type;
    params.db_seg_num = string_locator->string_seg_num;
    if (!SYSTEM_STATUS_IS_OK(DB_DIR_FindSegment(&params,&string_seg_info)))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("string handle[%llu] not available for DB type[%u].",
                            string_locator->handle,string_locator->usage_type));
    }
    else if(!string_seg_info.downloaded)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("segment containing string handle[%llu] is not yet downloaded.",
                            string_locator->handle,string_locator->usage_type));
    }
    else if(!(string_stmt = string_locator->string_seg_list[string_seg_info.seg_num]))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at index [%d]",string_seg_info.seg_num));
    }
    else if (SQLITE_OK != sqlite3_bind_int64(string_stmt, 1, string_locator->handle))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        sqlite_status = sqlite3_step(string_stmt);
        if (sqlite_status == SQLITE_DONE)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("string value not available in segment[%d]",string_seg_info.seg_num));
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            *str_len = sqlite3_column_bytes(string_stmt,0);
            tmp_str = (UBYTE*)sqlite3_column_text(string_stmt,0);
            /*should be freed by caller.*/
            if (NULL == (*str_value = DPA_JSON_Malloc(*str_len+1)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                                   ("Malloc failed during Rmd strings query "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                status = (ERR_IS_OK(strncpy_s((char *)*str_value,*str_len+1,
                (const char *)tmp_str,strnlen_s((const char*)tmp_str,*str_len)))?
                DP_API_STATUS_OK:DP_API_STATUS_INTERNAL_SERVER_ERROR);
            }
            *str_type = sqlite3_column_int(string_stmt,1);
        }
        else
        {
            /* Aborted due to other SQLite errors. */
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    ClearBindings(string_stmt);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIString(IBSI_STRING_LOCATOR *string_locator, UBYTE *str_value, USHORT max_str_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt *string_stmt = NULL;
    UBYTE *tmp_str = NULL;
    DB_DIR_SEARCH_PARAMS params = {0};
    DB_SEG_INFO string_seg_info = {0};
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    char db_ext[IBSI_MAX_FILE_NAME_LENGTH] = { 0 };
    int log_index = 0;

    DIAG_DECLARE_FUNCTION(("GetIBSIString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("string handle [%llu]",string_locator->handle));
    params.criteria = DB_DIR_SEARCH_BY_KEYHANDLE;
    params.search_input = (uint32_t)string_locator->handle;
    params.db_type = (uint32_t)string_locator->usage_type;
    params.db_seg_num = string_locator->string_seg_num;
    if (!SYSTEM_STATUS_IS_OK(DB_DIR_FindSegment(&params,&string_seg_info)))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("string handle[%llu] not available in any segment for DB type[%u].",
            string_locator->handle,string_locator->usage_type));
    }
    else if(!string_seg_info.downloaded)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("segment containing string handle[%llu] is not yet downloaded.",
            string_locator->handle,string_locator->usage_type));
    }
    else
    {
        /*To get logical Index */

        if (2 == sscanf((const char *)string_seg_info.file_name,"%[A-Za-z(_-)0-9].%[db]", db_name,db_ext))
        {/*valid pattern: [xxx1.db-v00009.zlib, xxx.db-v00001.zlib, xxx4.db, xxx.db]*/
            sscanf((const char *)db_name,"%[^0-9]%d", db_ext,&log_index);

            if(!(string_stmt = string_locator->string_seg_list[log_index]))
            {
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Statement is not prepared, DB \
                                is probably not attached yet at index [%d]",log_index));
            }
            else if (SQLITE_OK != sqlite3_bind_int64(string_stmt, 1, string_locator->handle))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
                  status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                sqlite_status = sqlite3_step(string_stmt);
                if (sqlite_status == SQLITE_DONE)
                {
                    DIAG_LOG_WARN(g_dp_diag_segment_id,("string value not available in segment[%d].\
                          Directory DB is not in sync.",string_seg_info.seg_num));
                }
                else if (sqlite_status == SQLITE_ROW)
                {
                    tmp_str = (UBYTE*)sqlite3_column_text(string_stmt,0);
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("handle[%llu], string[%s]",string_locator->handle,tmp_str));
                    status = (ERR_IS_OK(strncpy_s((char *)str_value,max_str_len,(const char *)tmp_str,
                                    strnlen_s((const char*)tmp_str,max_str_len-1)))?
                                DP_API_STATUS_OK:
                                DP_API_STATUS_INTERNAL_SERVER_ERROR);
                }
                else
                {
                    /* Aborted due to other SQLite errors. */
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
        }
        else
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("Unrecognised DB name [%s]. Valid DB name pattern is : [A-Za-z(_-)0-9].\%[db]",
                string_seg_info.file_name));
        }
    }

    ClearBindings(string_stmt);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void ClearBindings(sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}

#endif

/*****************************************************************************
* Function Name : FillInstanceFromPlannerData()
* Description   : Fills the data from Planner as per Instance Schema.
                  This function also fills the data for Booking Schema.
* Returns       : SQLITE_OK
*****************************************************************************/
static int FillInstanceFromPlannerData(int argc, char** argv, char** azColName, VWS_JSON_Context_t* json_resp)
{
    UBYTE                       content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};/* content identifier of source item */
    UBYTE                       encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                       href [VWS_MAX_URI_LEN] = {0};
    UBYTE                       title[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE                       temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE                       device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    unsigned long long          column_value_64 = 0;
    unsigned long long          event_ref = 0;
    unsigned long long          date_time = 0;
    unsigned long long          duration = 0;
    STATUS                      cu_status = ERROR;
    ULONG                       column_value = 0;
    ULONG                       program_id = 0;
    BOOLEAN                     recording_failed = FALSE;
    BOOLEAN                     is_download = FALSE;
    USHORT                      book_type = 0;
    USHORT                      column_index = 0;
    BOOLEAN                     is_viewed = FALSE;
    BOOLEAN                     is_keep = FALSE;
    BOOLEAN                     is_manual_record = FALSE;
    BOOLEAN                     is_remind = FALSE;

    DIAG_DECLARE_FUNCTION(("FillInstanceFromPlannerData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(; column_index < argc; column_index++)
    {
        memset_s(temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
        if(argv[column_index] != NULL)
        {
           /****************************** WARNING *******************************************
            Below switch case index order should not change, few columns dependents on others.
           ***********************************************************************************/
            switch(column_index)
            {
            /* Creating id from PrgID... Append resource field too */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PRGID:
                memset_s(content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                program_id = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PRGID]);
                cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_PVR, &program_id,
                            content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if(OK == cu_status)
                {
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_ID, (const char*)content_identifier);
                    /* Hardcoding resource to contentInstance */
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_RESOURCE,REF_JSON_VALUE_CONTENTINSTANCE);
                }
            break;

            /* Store the title and use it in booking data */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE:
                if (!strncpy_s((char *)title, DPA_TEMP_STRING_LENGTH_64B, argv[column_index], DPA_TEMP_STRING_LENGTH_64B - 1))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("String copy failed!!! for title"));
                }
            break;

            /* Strategy Remind used for validation */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STRATEGY_REMIND:
                is_remind = (BOOLEAN) atoi(argv[column_index]);
            break;

            /* Creating source - VOD */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD:
                is_download = (BOOLEAN)atoi(argv[column_index]);
                if (is_download)
                {
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_SOURCE, REF_JSON_VALUE_VOD);
                }
            break;

            /* Creating source - PVR*/
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STRATEGY_RECORD:
                column_value = atoi(argv[column_index]);
                if ((column_value == (ULONG)TRUE) && (!is_download))
                {
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_SOURCE, REF_JSON_VALUE_PVR);
                }
            break;

            /* Creating startDateTime */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_START_TIME:
                /* converting time from epoch to readable format and sending in resp */
                date_time = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(date_time, temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_STARTDATETIME, (const char*)temp_str);
            break;

            /* Creating expDateTime */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXP_DATE_TIME:
                /* converting time from epoch to readable format and sending in resp */
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_EXP_DATE_TIME, (const char*)temp_str);
            break;

            /* Creating last play position */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_LAST_PLAY_POS:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                /* Convert value (stored in msecs) to seconds */
                VWS_Format_64Bits_Property_To_JSON(json_resp, REF_JSON_FLD_LAST_PLAY_POS, (column_value_64/1000));
            break;

            /* Recorded duration*/
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_REC_DURATION:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                /* Convert value (stored in msecs) to seconds */
                VWS_Format_64Bits_Property_To_JSON(json_resp, REF_JSON_FLD_DURATION, (column_value_64/1000));
            break;

            /* Store the value if its manual record  and use to fill manual recording schema */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_MANUAL_RECORD:
                is_manual_record= (BOOLEAN)atoi(argv[column_index]);
            break;

            /* Store the duration and use it in filling manual recording schema */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_DURATION:
                duration=DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
            break;

            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_ISVIEWED:
                is_viewed = atol((const char*)argv[column_index]) ? TRUE : FALSE;
                VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_VIEWED, is_viewed);
            break;

            /******************* Booking schema start**************************/
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF:
                 /* Add bookings field */
                VWS_JSON_AddItem(json_resp, REF_JSON_VALUE_BOOKING);
                VWS_JSON_StartObject(json_resp);
                /* Add title, contentInstanceId and Id */
                if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                {
                    VWS_Handle_Conversions(json_resp, REF_JSON_FLD_TITLE,
                            (const char *)title, CONVERSION_TYPE_STRING_TO_JSON);
                }
                else
                {
                    VWS_Handle_Conversions(json_resp, REF_JSON_FLD_TITLE,
                            (const char *)title, CONVERSION_TYPE_DVB_STRING_TO_JSON);
                }

                VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_ID, (const char*)content_identifier);
                /* Target devices - Hardcoded to cDVR */
                if(VWSS_UTIL_GetDeviceId(device_id))
                {
                    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_TARGET_DEVICES);
                    VWS_JSON_StartArray(json_resp);
                    VWS_JSON_AddString(json_resp, (const char*)device_id);
                    VWS_JSON_EndArray(json_resp);
                }
                else
                {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("VWSS_UTIL_GetDeviceId failed"));
                }
                event_ref = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[column_index]);
            break;

            /* Add the record failed status */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_FAILED:
                recording_failed = atoi(argv[column_index]);
            break;

            /* Add the recording status */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_RECORD_BOOKING_STATUS:
            /* Flag "recording_failed" will be TRUE only in the case of failed recordings,
               for future recordings and all other cases "recording_failed" will be FALSE */
                if(recording_failed)
                {
                    VWS_Format_String_Property_To_JSON(json_resp,
                                REF_JSON_FLD_REC_STATE, REF_JSON_VALUE_FAILED);
                }
                else
                {
                    DPA_JSON_REF_AddRecordDownloadStateToJSON
                        (atoi(argv[column_index]), REF_JSON_FLD_REC_STATE, json_resp);
                }
            break;

            /* Add the content status */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CONTENT_STATUS:
                DPA_JSON_REF_AddContentStateToJSON(atoi(argv[column_index]),
                    REF_JSON_FLD_REC_CNT_STATE, json_resp);
                /* In order to fill manual recording schema inside booking object ,filling the stored data here*/
                if(is_manual_record)
                {
                    VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_MANUAL_VALUE);
                    /* Fill manualrecording schema */
                    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_MANUAL_RECORDING_INFO);
                    VWS_JSON_StartObject(json_resp);
                    DPA_JSON_UTIL_GetTimeStringForJSON(date_time, temp_str);
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_STARTDATETIME, (const char*)temp_str);
                    date_time += (duration)/1000;
                    DPA_JSON_UTIL_GetTimeStringForJSON(date_time, temp_str);
                    VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_ENDDATETIME, (const char*)temp_str);
                    sprintf((char *)temp_str, "dvb://%hx.%hx.%hx",
                                    REF_EXTRACT_CHANNEL_URI(event_ref));
                    VWS_Format_String_Property_To_JSON(json_resp,
                        REF_JSON_FLD_CHANNEL_ID, (const char*)temp_str);
                    VWS_JSON_EndObject(json_resp);
                    AddBookingLinks(json_resp, (char *)temp_str, (char *)content_identifier);
                }
            break;

            /* Add the record failure reason */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_RECORD_REASON:
                if (recording_failed) /* Stored in the previous case */
                {
                    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_REC_STOP_REASON);
                    VWS_JSON_StartObject(json_resp);
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_ID, (const char*)argv[column_index]);
                    VWS_JSON_AddItem(json_resp, JSON_FIELD_ERRORS);
                    VWS_JSON_StartArray(json_resp);
                    DPA_JSON_REF_AddRecordStopReasonCode(json_resp, atoi(argv[column_index]));
                    VWS_JSON_EndArray(json_resp);
                    VWS_JSON_AddItem(json_resp, JSON_FIELD_ERROR_DISPLAY_MESSAGE);
                    DPA_JSON_REF_AddRecordStopReasonMessage(json_resp, atoi(argv[column_index]));
                    VWS_JSON_EndObject(json_resp);
                }
            break;

            /* Store booking type and use it in the next case */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_TYPE:
                book_type = atoi(argv[column_index]);
            break;

            /* Add contentInstanceId */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_INSTANCE_ID:
                /* Add cached booking type to JSON */
                DPA_JSON_REF_AddEventBookingTypeToJSON(book_type, json_resp);

           /* below code has to be un commented once PPM populates data in Hex for instanceID field*/
#if 0
                if (strlen(argv[column_index]))
                {
                    sprintf((char *)temp_str, "%s", argv[column_index]);
                }
                else
                {
                    sprintf((char *)temp_str, "dvb://%hx.%x.%hx;%hx",
                                REF_EXTRACT_EVENT_URI(column_value_64));
                }
#endif
                if(is_download)
                {
                    sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                }
                else
                {
                    sprintf((char *)temp_str, "dvb://%hx.%hx.%hx;%hx",
                                    REF_EXTRACT_EVENT_URI(event_ref));
                }

                VWS_Format_String_Property_To_JSON(json_resp,
                        REF_JSON_FLD_CNT_INST_ID, (const char*)temp_str);
                AddBookingLinks(json_resp, (char *)temp_str, (char *)content_identifier);
            break;

            /* Add the recording start time */
            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_START_TIME:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_CREATED,
                                                   (char *)temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_LAST_MODIFIED,
                                                   (char *)temp_str);
            break;

            case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_ISKEEP:
                is_keep = atoi((const char*)argv[column_index]) ? TRUE : FALSE;
                VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_KEEP, is_keep);
                VWS_JSON_EndObject(json_resp); /* Started at JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF */
                break;
            /******************* Booking schema end ***************************/

            default:
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                    "Invalid Case COLUMN[%s]\n", azColName[column_index]));
            break;
            }  /* end switch */
        } /* if(argv[column_index] != NULL) */
    }

    /* Create the _links field per instance*/
    VWS_JSON_AddItem(json_resp, (const char*)JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);

    /*Update the self link*/
    VWS_JSON_URI_Encode((char*)content_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
    FORM_CONTENT_INSTANCE_ID_URL (href, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
                     (const char*) href, (const char *)HTTP_REQ_GET, false);
    VWSS_UTIL_GetPlaySessionURL(href, (UBYTE *)"instanceId",encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PLAY_SESSION_URL,
                                   (const char*) href, HTTP_REQ_POST, false);

    /*Complete the Link object*/
    VWS_JSON_EndObject(json_resp);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);
    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : FillContentFromPlannerData()
* Description   : Fills the data as per content schema
* Returns       : SQLITE_OK
*****************************************************************************/
static int FillContentFromPlannerData(int argc, char** argv, char** azColName, VWS_JSON_Context_t* json_resp)
{
    unsigned long long      column_value_64 = 0;
    USHORT                  column_index = 0;
    UBYTE                   temp_str[REF_MAX_TEMP_STR_LENGTH] = {0};
    UBYTE                   sub_genre_string[MAX_STR_LEN] = {0};
    static bool             is_Synopsis_started = false;
    ULONG                   column_value = 0;
    ULONG                   sub_genre = 0;
    REF_PLANNER_CONTENT_FLAGS   planner_cont_flags = {0};
    BOOLEAN                 is_download = FALSE;

    DIAG_DECLARE_FUNCTION(("FillContentFromPlannerData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp,REF_JSON_FLD_CONTENT);
    VWS_JSON_StartObject(json_resp);

    for(; column_index < argc; column_index++)
    {
        memset_s(temp_str, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
        if(argv[column_index] != NULL)
        {
         /*********************** WARNING ****************************
          Below switch case index order should not change,
          few columns dependents on others.                          */
            switch(column_index)
            {

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD:
                    is_download = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IS_DOWNLOAD]);
                break;

                /* Creating id from Event ref... Append resource field too */
                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF:

                    /* Hardcoding resource to content */
                    VWS_Format_String_Property_To_JSON(json_resp,
                        REF_JSON_FLD_RESOURCE, REF_JSON_VALUE_CONTENT);

                    if((is_download) && (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_INSTANCE_ID] != NULL))
                    {
                        sprintf((char*) temp_str, "%s", (const char*) argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_INSTANCE_ID]);
                    }
                    else
                    {
                        column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[column_index]);

                        /* TODO: This info has to be fetched from insid field once PPM populates in HEX(issue has tobe fixed)*/
                        sprintf((char *)temp_str, REF_DVB_HEX_FORMAT_SPECIFIER,
                                    REF_EXTRACT_EVENT_URI(column_value_64));
                    }
                    VWS_Format_String_Property_To_JSON(json_resp,
                                (const char *)REF_JSON_FLD_ID, (const char *)temp_str);

                  /* Content Type is a mandatory filed, so filling it here along with ProgId */
                    if(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_LINKED])
                    {
                        VWS_Format_String_Property_To_JSON(json_resp,
                          REF_JSON_FLD_CONTENTTYPE, REF_JSON_VALUE_EPISODE);
                    }
                    else
                    {
                        VWS_Format_String_Property_To_JSON(json_resp,
                          REF_JSON_FLD_CONTENTTYPE, REF_JSON_VALUE_STANDALONE);
                    }
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE:
                     if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                     {
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_TITLE,
                            argv[column_index], CONVERSION_TYPE_STRING_TO_JSON);
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_EPISODE_TITLE,
                            argv[column_index], CONVERSION_TYPE_STRING_TO_JSON);
                     }
                     else
                     {
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_TITLE,
                            argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_EPISODE_TITLE,
                            argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                     }

                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_YEAR_OF_RELEASE:
                    sprintf((char*) temp_str, "%s", (const char*) argv[column_index]);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_PRODUCTION_YEAR, (const char*)temp_str);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SYNOPSIS:
                    /* The "synopsis" field consists of short & long synopsis. Only StartObject is called here.
                       EndObject will be called either if (1) ExtInf is available in below case OR outside the if loop
                       after verifying that EctInf is NULL */
                    VWS_JSON_AddItem(json_resp,REF_JSON_FLD_SYNOPSIS);
                    VWS_JSON_StartObject(json_resp);
                    if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                    {
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_SHORT,
                           (const char*)argv[column_index], CONVERSION_TYPE_STRING_TO_JSON);
                    }
                    else
                    {
                        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_SHORT,
                           (const char*)argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                    }
                    is_Synopsis_started = true;
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXT_INFO:
                    /* JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SYNOPSIS & JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXT_INFO should be bundled into single object
                       SQL query should have these fields together & in the same order. EndObject is always called here if value is present. */
                    if(is_Synopsis_started)
                    {
                        if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                        {
                            VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_LONG,
                                (const char*)argv[column_index], CONVERSION_TYPE_STRING_TO_JSON);
                        }
                        else
                        {
                            VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_LONG,
                                (const char*)argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                        }
                    }
                    else
                    {
                        VWS_JSON_AddItem(json_resp,REF_JSON_FLD_SYNOPSIS);
                        VWS_JSON_StartObject(json_resp);
                        if (DP_API_STRING_FORMAT_UTF8 == g_dp_configurations.db_string_format)
                        {
                            VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_LONG,
                                    (const char*)argv[column_index], CONVERSION_TYPE_STRING_TO_JSON);
                        }
                        else
                        {
                            VWS_Handle_Conversions(json_resp, REF_JSON_FLD_SYNOPSIS_LONG,
                                    (const char*)argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);

                        }
                    }
                    VWS_JSON_EndObject(json_resp);
                break;

                /* Creating duration */
                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_DURATION:
                    column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((unsigned char*)argv[column_index]);
                    /* Convert value (stored in msecs) to seconds */
                    VWS_Format_64Bits_Property_To_JSON(json_resp, REF_JSON_FLD_DURATION, (column_value_64/1000));
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CATCHUP:
                    column_value = atoi(argv[column_index]);
                    if (column_value == (ULONG)TRUE)
                    {
                        planner_cont_flags.is_catchup=TRUE;
                    }
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_OPPV:
                    column_value = atoi(argv[column_index]);
                    if (column_value == (ULONG)TRUE)
                    {
                        planner_cont_flags.is_oppv = TRUE;
                    }
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_IPPV:
                    column_value = atoi(argv[column_index]);
                    if (column_value == (ULONG)TRUE)
                    {
                        planner_cont_flags.is_ippv = TRUE;
                    }
                break;

                /* Creating contentFlags  planner_cont_flags should get updated before this case*/
                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CONTENT_FLAG:
                    /* How to use this column_value. */
                    column_value = atoi(argv[column_index]);

                    /* This filed is mandatory, so we are filling the content flags here */
                    DPA_JSON_REF_AddPlannerContFlagsToJSON(&planner_cont_flags,json_resp);
                 break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PARENTAL_RATING:
                    column_value = atoi(argv[column_index]);
                    DPA_DB_GetParentalRatingValues((uint32_t)column_value, (char *)temp_str);
                    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_PARENTALRATING);
                    VWS_JSON_StartObject(json_resp);
                    VWS_Format_String_Property_To_JSON(json_resp, "name", (const char*)temp_str);
                    VWS_Format_Uint32_Property_To_JSON(json_resp, "value", (uint32_t)column_value);
                    VWS_JSON_EndObject(json_resp);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SEASON_NUM:
                    sprintf((char*) temp_str, "%s", (const char*)argv[column_index]);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_SEASON_NUM, (const char *)temp_str);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EPISODE_NUM:
                    sprintf((char*) temp_str, "%s", (const char*)argv[column_index]);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_EPISODENUMBER, (const char *)temp_str);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_STAR_RATING:
                    VWS_Format_Uint32_Property_To_JSON(json_resp,
                            REF_JSON_FLD_STAR_RATING, (uint32_t)argv[column_index]);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_AUDIO_TYPE:
                    /* Stored as integer in DB. Convert to appropriate string */
                    column_value = atoi(argv[column_index]);
                    DPA_DB_GetAudioFormatValues((uint32_t)column_value, (char *)temp_str);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_AUD_FORMAT, (const char*)temp_str);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_RES_TYPE:
                    /* Stored as integer in DB. Convert to appropriate string */
                    column_value = atoi(argv[column_index]);
                    DPA_DB_GetVideoFormatValues((uint32_t)column_value, (char *)temp_str);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_VIDEO_FORMAT, (const char*)temp_str);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_AUDIO_LANG:
                    DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat(json_resp,(UBYTE *)argv[column_index]);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_LANG:
                    DPA_JSON_UTIL_ConvertSubtitleLanguagesPropertyToJSONFormat(json_resp,(UBYTE *)argv[column_index]);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_GENRE:
                    sub_genre = atoi(argv[column_index]);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_GENRE:
                    column_value = atoi(argv[column_index]);
                    memset_s(sub_genre_string, DPA_TEMP_STRING_LENGTH_64B, 0, DPA_TEMP_STRING_LENGTH_64B);
                    DPA_DB_GetGenreValues((uint32_t)column_value,
                        (uint32_t)sub_genre, (char *)temp_str, (char *)sub_genre_string);
                    VWS_JSON_AddItem(json_resp, (const char*)REF_JSON_FLD_GENRES);
                    VWS_JSON_StartArray(json_resp);
                    VWS_JSON_StartObject(json_resp);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            REF_JSON_FLD_GENRE_NAME, (const char*)temp_str);
                    VWS_JSON_EndObject(json_resp);
                    VWS_JSON_EndArray(json_resp);
                break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_MEDIA_INFO:
                    VWS_Format_JSON_Property_To_JSON(json_resp, REF_JSON_FLD_MEDIA_INFO,(const char *)argv[column_index]);
                    break;

                case JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SERIES_ID:
                    memset_s(temp_str, REF_MAX_TEMP_STR_LENGTH, 0, REF_MAX_TEMP_STR_LENGTH);
                    sprintf((char*) temp_str, "%s", (const char*)argv[column_index]);
                    VWS_Format_String_Property_To_JSON(json_resp,
                            (const char *)REF_JSON_FLD_SEASONID, (const char *)temp_str);
                    break;

                default:
                    DIAG_LOG_INFO(g_dp_diag_segment_id,(
                        "Invalid Case COLUMN[%s]\n", azColName[column_index]));
                break;
            }
        }
        /* Check if short synopsis is filled & Extended Info field is NULL. EndObject should be called */
        else if(is_Synopsis_started && (column_index == JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EXT_INFO))
        {
            VWS_JSON_EndObject(json_resp);
        }
    }
    VWS_JSON_EndObject(json_resp);
    is_Synopsis_started = false;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);
    return SQLITE_OK;
}

static int FillChannelFromPlannerData(int argc, char** argv,
                                char** azColName, VWS_JSON_Context_t* json_resp)
{
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE sub_genre_string[DPA_TEMP_STRING_LENGTH_64B] = {0};
    unsigned long long column_value_64 = 0;
    UBYTE genre = 0;
    UBYTE sub_genre = 0;
    ULONG serv_type = 0;
    ULONG resolution = 0;
    USHORT lcn = 0;
    BOOLEAN is_favorite = FALSE;
    BOOLEAN is_locked = FALSE;

    VWS_JSON_AddItem(json_resp, REF_JSON_FLD_CHANNEL);
    VWS_JSON_StartObject(json_resp);

    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NAME])
    {
        VWS_Handle_Conversions(json_resp, REF_JSON_FLD_CHANNEL_NAME,
                 argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NAME],
                 CONVERSION_TYPE_DVB_STRING_TO_JSON);
    }

    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NUMBER])
    {
        VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_CHANNEL_NUMBER,
            argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NUMBER]);

        lcn = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_CHANNEL_NUMBER]);
#ifdef ENABLE_IBSI_SUPPORT
        /* Add Favorite status */
        is_favorite = DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_IS_FAVORITE, lcn);
        VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_FAVORITE, is_favorite);

        /* Add Blocked status */
        is_locked = DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_IS_LOCKED, lcn);
        VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_LOCKED, is_locked);
#else
        /* Add Favorite status */
        is_favorite = DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_IS_FAVORITE, lcn);
        VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_FAVORITE, is_favorite);

        /* Add Blocked status */
        is_locked = DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_IS_LOCKED, lcn);
        VWS_Format_Bool_Property_To_JSON(json_resp, REF_JSON_FLD_IS_LOCKED, is_locked);
#endif

    }

    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SERVICE_TYPE])
    {
        serv_type = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SERVICE_TYPE]);
        if (SYSTEM_STATUS_IS_OK(DPA_DB_GetChannelTypeValues(serv_type, (char *) temp_str)))
        {
            VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_CHANNEL_TYPE,
                (const char *) temp_str);
        }
    }

    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_RES_TYPE])
    {
        resolution = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_RES_TYPE]);
    }

    if (DP_API_STATUS_OK == DPA_JSON_REF_GetVideoFormat((USHORT)serv_type,
                                        (USHORT)resolution, temp_str))
    {
        VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_VIDEO_FORMAT,
                    (const char *) temp_str);
    }

    /* REF supports array of genres(no sub genres), so in db we have only 1
        genre. so forming one genre object */
    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_GENRE])
    {
        genre = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_GENRE]);
        if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_GENRE])
        {
            sub_genre = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_SUB_GENRE]);
        }
        DPA_DB_GetGenreValues((uint32_t)genre,
            (uint32_t)sub_genre, (char *)temp_str, (char *)sub_genre_string);
        VWS_JSON_AddItem(json_resp, (const char*)REF_JSON_FLD_GENRES);
        VWS_JSON_StartArray(json_resp);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
                REF_JSON_FLD_GENRE_NAME, (const char*)temp_str);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_EndArray(json_resp);
    }

    if (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF])
    {
        column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(
                 (unsigned char *)argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_EVENT_REF]);
        sprintf((char *)temp_str, "dvb://%x.%x.%x",
                             REF_EXTRACT_CHANNEL_URI(column_value_64));
        VWS_Format_String_Property_To_JSON(json_resp, REF_JSON_FLD_ID,
                            (const char *)temp_str);

        VWS_JSON_URI_Encode((char*)temp_str,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str);

        VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);/* links formation */
        VWS_JSON_StartObject(json_resp);

        FORM_CHANNEL_ID_URL (temp_str, encoded_str);
        VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_SELF,
            (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
        VWSS_UTIL_GetPlaySessionURL(temp_str, (UBYTE*)
                        REF_JSON_FLD_CHANNEL_ID,(UBYTE*)encoded_str);
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_PLAY_SESSION_URL,
            (const char*) temp_str, HTTP_REQ_POST, false);

        /* favorite and locked links formation */
        DPA_JSON_REF_UTIL_FormFavBlckLinks(json_resp, encoded_str, is_favorite,
            is_locked);

        VWS_JSON_EndObject(json_resp); /* end links formation */
    }

    VWS_JSON_EndObject(json_resp);

    return SQLITE_OK;
}

static void AddBookingLinks(VWS_JSON_Context_t *json_resp, char * content_id, char * instance_id)
{
    char temp_str[VWS_MAX_URI_LEN] = {0};
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);
    VWS_JSON_URI_Encode((char*)content_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
    FORM_CONTENT_INSTANCE_ID_URL(temp_str, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_PLANNER_EVT,
                    (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
    memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    VWS_JSON_URI_Encode((char*)instance_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
    FORM_BOOKING_ID_URL(temp_str, encoded_str);
    VWS_Format_Link_To_JSON (json_resp, (const char *)JSON_FIELD_LINK_EVT_BOOKING,
                    (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
    VWS_JSON_EndObject(json_resp);
}

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
* Function Name : FillTranscodingInfoFromTrancodeData()
* Description   : Fills the trancode booking details from Trancode data.
* Returns       : SQLITE_OK
*****************************************************************************/
static int FillTranscodingInfoFromTrancodeData(int argc, char** argv, char** azColName, VWS_JSON_Context_t* json_resp)
{
    REF_LIB_JSON_RESPONSE_CB    json_resp_cbk = {0};
    REF_LIB_REQUEST_PARAMS      ref_lib_req_params = {{0}};
    SYSTEM_STATUS               status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("FillTranscodingInfoFromTrancodeData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if((argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_TYPE]!=NULL) && (argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE]!=NULL))
    {
        json_resp_cbk.json_response      = json_resp;
        json_resp_cbk.sql_handle         = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
        json_resp_cbk.ref_lib_req_params = &ref_lib_req_params;

        if((NULL == json_resp_cbk.sql_handle) || (NULL == json_resp_cbk.sql_handle->db_read_handle))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("pvr db handle is null"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            /*Populate program Id, title and booking type from planner query response*/
            json_resp_cbk.prgId = (ULONG)atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_PRGID]);
            strncpy_s((char *)json_resp_cbk.evt_title, DPA_TEMP_STRING_LENGTH_64B, argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE],strlen(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_TITLE]));
            json_resp_cbk.booking_type = atoi(argv[JSON_REF_CONTENT_INSTANCE_PLANNER_FIELD_INDEX_BOOKING_TYPE]);
            json_resp_cbk.transcode_booking_available= FALSE;
            status = DPA_JSON_ExecuteRefLibTranscodeBookingDataSQLQuery(&json_resp_cbk, EMD_TRANSCODE_PROP_PROGRAMID);
            DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, json_resp_cbk.sql_handle);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return ((SYSTEM_STATUS_IS_OK(status)) ?  SQLITE_OK : SQLITE_ERROR);
}
#endif /* ENABLE_SYNC_AND_GO */


