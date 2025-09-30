/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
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
*  File Name           : dpa_json_pps_resp.c
*  Author              : muralim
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
#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("PPS: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("PPS: "); printf y; printf("\n")
#define DIAG_LOG_WARN(x, y)         printf("PPS: WARN "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("PPS: ERROR "); printf y; printf("\n")
#define DIAG_LOG_FATAL(x, y)        printf("PPS: FATAL "); printf y; printf("\n")

#else

/* CMCF Includes */
#include "diag_log.h"
#include <stdarg.h>
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "system_common.h"
#include "stdbool.h"
#include "systemconfig_common.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_transcoder.h"

#include "locator.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"

/* Inter module includes */
#include "sqlite3.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dpa_json_pps.h"
#include "content_util.h"

#ifdef ENABLE_RCE_SUPPORT
#include "bookmark_db.h"
#include "ceb_api.h"
#endif

/* XTV includes */
#include "x37_ctlg.h"

/* LPS includes */
#include "lpsapi_common.h"

#endif /* METADATA_SIMULATOR */

static BOOLEAN facet_execute = false;

/* This structure should be in sync with DPA_PPS_REQUEST_STATE */
static char * f_booking_state[] = {
    "UNDEFINED",
    "BOOKED",
    "RECORDING",
    "RECORDED",
    "DOWNLOADING",
    "DOWNLOADED",
    "FAILED",
    "DELETED",
    "EXPIRED",
    "ACTIVE"
};

/**********************JSON forming apis *******************************/

static int GetPPSDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName);

static int GetCatalogItemViewedDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName);

static int GetSeriesRecurrenceDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName);

static void GetStateStringFromBookingStatusForJSON( ULONG bookingStatus, USHORT *book_state_idx);

static void GetStateStringFromReminderForJSON( ULONG reminderStatus, UBYTE* typeStr);

static void GetStateStringFromPDLStatusForJSON( ULONG bookingStatus, USHORT *book_state_idx);

#if 0
/*Not needed for now. Comemnting out now as caller anyways commented now and this function anyways needs
changes as modifying the macros used by this function*/
static void GetRecurrenceStringForJSON( ULONG bookingFlag, UBYTE* typeStr);
#endif

static void GetBookingTypeStringForJSON( ULONG bookingFlag, UBYTE* typeStr);

static void GetChannelIDStringForJSON(UBYTE* channelID, UBYTE* typeStr);

static SYSTEM_STATUS ComposePPSBookingStateJsonResponse(VWS_JSON_Context_t *json_resp,
            USHORT pps_request_type,
            ULONG booking_status,
            USHORT *booking_state_index);

#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS GetBookmarkUriStringForJSON ( UBYTE *str , UBYTE * content_id, UBYTE *bookmarkUri,USHORT *bookmarkUri_len);
static void GetBookmarkTypeStringForJSON(UBYTE *str,UBYTE *bookmarkTypeUri);
static SYSTEM_STATUS FrameBookmarkMediaObject( UBYTE *media_uri,
                                               uint16_t media_height,
                                               uint16_t media_width,
                                               VWS_JSON_Context_t *json_resp);
static int GetBookmarkDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName);
#endif

static int GetPPSFacetDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName);

static SYSTEM_STATUS GetGroupIdentifierFromSeriesID(ULONG *srs_id,
                                                    UBYTE *content_identifier);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ExecuteAndGetTranscodeData(PPS_JSON_RESPONSE_CB *resp_cbk);

static int GetTranscodeDataCbk(void* pArg, int argc, char** argv, char** azColName);
static SYSTEM_STATUS MapTranscodeBookingStatus (ULONG column_value, char *transcode_booking_state);
#endif

/******************************************************************************
 *  Function Name : DPA_JSON_ExecutePPSSQLQuery
 *****************************************************************************/
 /*!
 *  \brief          Executes the PPS SQL Query response
 *
 *  \param[IN]       json_resp, sql_stmt
 *
 *
 *  \param[OUT]         error_msg
 *
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            .
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecutePPSSQLQuery(VWS_JSON_Context_t *json_resp,UBYTE *sql_stmt,
                                          PPS_REQUEST_PARAMS *pps_req_params, UBYTE *error_msg )
{
    PPS_JSON_RESPONSE_CB json_cbk = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    sqlite3_callback sqlite_clbk = NULL;
    PVRDB_SQL_HANDLE* sql_handle = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_ExecutePPSSQLQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    json_cbk.json_response = json_resp;
    json_cbk.pps_req_params = pps_req_params;

#ifdef ENABLE_RCE_SUPPORT
    if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKMARK))
    {
        sql_handle->db_read_handle = DPA_JSON_DB_GetBookmarkDBHandle();
        sqlite_clbk = GetBookmarkDataAsJsonClbk;
    }
    else
#endif
    {
        sql_handle = DP_DB_AcquireReadHandle(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());

        if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("pvr db handle is null"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            return status;
        }
        json_cbk.sql_handle = sql_handle;

        if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_FACET))
        {
            sqlite_clbk = GetPPSFacetDataAsJsonClbk;
        }
        else if (CHECK_BIT(pps_req_params->pps_type, DPA_REQUEST_TYPE_PPS_CATALOG_ITEM_VIEWED))
        {
            sqlite_clbk = GetCatalogItemViewedDataAsJsonClbk;
        }
        else if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_SERIES_RECURRENCE))
        {
            sqlite_clbk = GetSeriesRecurrenceDataAsJsonClbk;
        }
        else
        {
            sqlite_clbk = GetPPSDataAsJsonClbk;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_FACET))
        {
            facet_execute = false;
            VWS_JSON_AddItem(json_resp,FACETS_IDENTIFIER);
            VWS_JSON_StartObject(json_resp);

            if(SQLITE_OK != sqlite3_exec(sql_handle->db_read_handle,
                                            (UBYTE *)sql_stmt,
                                            sqlite_clbk,
                                            (void *)&json_cbk,
                                            NULL))
                {
                    DIAG_LOG_FATAL(g_dp_diag_segment_id,
                        ("sqlite3_exec() Failed the database : reason [%s]",
                                   sqlite3_errmsg(sql_handle->db_read_handle)));
                    strcpy(error_msg, "Failed the database");
                    status = DP_API_STATUS_NOT_OK;
                }
            if (facet_execute)
                {
                    VWS_JSON_EndArray(json_resp);
                }
            VWS_JSON_EndObject(json_resp);
        }
        else if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_SERIES_RECURRENCE))
        {
            VWS_JSON_StartObject(json_resp);
            if(SQLITE_OK != (sqlite3_exec(sql_handle->db_read_handle,
                                        (UBYTE *)sql_stmt, sqlite_clbk,
                                        (void *)&json_cbk, NULL)))
            {
                DIAG_LOG_FATAL(g_dp_diag_segment_id,
                          ("sqlite3_exec() Failed the database : reason [%s]",
                                sqlite3_errmsg(sql_handle->db_read_handle)));

                strcpy(error_msg, "Failed the database");
                status = DP_API_STATUS_NOT_OK;
            }
            VWS_JSON_EndObject(json_resp);
        }
        else
        {
            if (!IS_PPS_ITEM_QUERY(pps_req_params->pps_type))
            {
                /*Normal content query*/
                VWS_JSON_AddItem(json_resp,BODY_IDENTIFIER);
                if(VWS_JSON_StartArray(json_resp) != VWS_STATUS_OK)
                {
                    strcpy(error_msg, "Error in VWS_JSON_StartArray");
                    status = DP_API_STATUS_NOT_OK;
                }
            }

            if (DP_API_STATUS_OK == status)
            {
                if(SQLITE_OK != sqlite3_exec(sql_handle->db_read_handle,
                                            (UBYTE *)sql_stmt,
                                            sqlite_clbk,
                                            (void *)&json_cbk,
                                            NULL))
                {
                    DIAG_LOG_FATAL(g_dp_diag_segment_id,
                        ("sqlite3_exec() Failed the database : reason [%s]",
                                 sqlite3_errmsg(sql_handle->db_read_handle)));
                    strcpy(error_msg, "Failed the database");
                    status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    if (!IS_PPS_ITEM_QUERY(pps_req_params->pps_type))
                    {
                        if(VWS_JSON_EndArray(json_resp) != VWS_STATUS_OK)
                        {
                            strcpy(error_msg, "Error in VWS_JSON_EndArray");
                            status = DP_API_STATUS_NOT_OK;
                        }
                    }
                }
            }
        }
        if(!CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKMARK))
        {
            DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, sql_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_Set_Http_Status( json_resp, HTTP_CODE_SUCCESS);

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_RCE_SUPPORT
/******************************************************************************
 *  Function Name : DPA_JSON_FramePPSUri
 *****************************************************************************/
 /*!
 *  \brief          This function frames bookmark pps uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE.
 *
 *  \param[IN]      p_content_id,pointer to content id.
 *
 *  \param[IN]      p_uri ,pointer to bookmark id.
 *
 *  \param[OUT]     p_dp_uri,formed bokmark uri
 *
 *  \param[IN_OUT]  p_dp_uri_len
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_FramePPSUri (DPA_JSON_URI_TYPE uri_type, UBYTE* content_id, UBYTE *p_uri,
                                    UBYTE *p_pps_uri, USHORT *p_pps_uri_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION(("DPA_JSON_FramePPSUri"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (uri_type == DPA_JSON_URI_TYPE_PPS_BOOKMARK)
    {
        status = GetBookmarkUriStringForJSON(p_uri, content_id, p_pps_uri,p_pps_uri_len);
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_ExtractPPSUri
 *****************************************************************************/
 /*!
 *  \brief          This function extracts bookamrk id from pps uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE
 *
 *  \param[IN]      p_dp_uri,contains json uri.
 *
 *  \param[IN_OUT]  p_uri_len
 *
 *  \param[OUT]     p_uri,bookmark id
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExtractPPSUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_pps_uri, UBYTE *p_uri, UBYTE *p_uri_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    int count = 0;
    char *match_str = NULL;
    char *bookmark_id = NULL;

    if (uri_type == DPA_JSON_URI_TYPE_PPS_BOOKMARK)
    {
        bookmark_id = strrchr(p_pps_uri, '/');
        bookmark_id++;
        strncpy(p_uri, bookmark_id, strlen(bookmark_id));
        *p_uri_len = strlen(p_uri);
        p_uri[*p_uri_len] = '\0';
        status = DP_API_STATUS_OK;
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    return status;
}
#endif

/*****************************************************************************
* Function Name : GetCatalogItemViewedDataAsJsonClbk()
* Description   : Gets the catalog viwed property as json
* Returns       : success/failure
*****************************************************************************/
static int GetCatalogItemViewedDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName)
{
    PPS_JSON_RESPONSE_CB       *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->json_response;
    USHORT                  column_index = 0;
    unsigned long long      column_value_64 = 0;
    UBYTE                   last_played_position[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    UBYTE                   last_played_time[JSON_PVR_FIELD_MAX_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("GetCatalogItemViewedDataAsJsonClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            if (STRCMP(azColName[column_index], (char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_POSITION)))
            {
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt((uint8_t*)argv[column_index]);
                DPA_JSON_UTIL_GetDurationStringForJSON(column_value_64, last_played_position, TRUE);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_LAST_PLAYED_POSITION, (const char*)last_played_position);
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid property:%s",azColName[column_index]));
            }
        }
    }

    /* Adding last played time as is as of now.. Once the field is set from xtv, this needs to be properly taken from the db value */
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_LAST_PLAYED_TIME, (const char*)last_played_time);

    VWS_JSON_EndObject(json_resp);

    ++(resp_cbk->count);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);
    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : GetSeriesRecurrenceDataAsJsonClbk()
* Description   : Gets the Series info as json
* Returns       : success/failure
*****************************************************************************/
static int GetSeriesRecurrenceDataAsJsonClbk(void* pArg, int argc,
                                                char** argv, char** azColName)
{
    UBYTE                   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   temp_str[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    PPS_JSON_RESPONSE_CB       *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->json_response;
    ULONG                   srs_id = 0;
    USHORT                  column_index = 0;
    UBYTE                   last_played_position[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    UBYTE                   last_played_time[JSON_PVR_FIELD_MAX_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("GetSeriesRecurrenceDataAsJsonClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            switch(column_index)
            {
            /* Creating URI from srsid */
            case SERIES_REC_DB_FLD_IDX_SRSID:
                srs_id = atoi(argv[column_index]);
                if (SYSTEM_STATUS_IS_OK(GetGroupIdentifierFromSeriesID(&srs_id,
                                                          content_identifier)))
                {
                    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_FIELD_PVR_URI, content_identifier);
                }

                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_FIELD_PVR_SERIES_ID, argv[column_index]);
                break;

            case SERIES_REC_DB_FLD_IDX_BOOKINGTYPE:
                GetBookingTypeStringForJSON(atoi(argv[column_index]), temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_BOOKING_TYPE, temp_str);
                if ((atoi(argv[column_index]) & F_XBOOKING_TYPE_RECURRING)
                    && (atoi(argv[column_index]) & F_XBOOKING_TYPE_SERIES))
                {
                    VWS_Format_String_Property_To_JSON(json_resp, "recurrence", "SERIES");
                }
                break;

            default:
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                    "Invalid Case COLUMN[%s]\n", azColName[column_index]));
                break;
            }
        }
    }

    /*Adding empty content object, we are not supporting metadata flag*/
    VWS_JSON_AddItem(json_resp, "content");
    VWS_JSON_StartObject(json_resp);
    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, SQLITE_OK);
    return SQLITE_OK;
}

/*****************************************************************************
* Function Name : GetPPSDataAsJsonClbk()
* Description   : Gets the PPS data JSON call back
* Returns       : success/failure
*****************************************************************************/
static int GetPPSDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName)
{
    PPS_JSON_RESPONSE_CB       *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->json_response;
    USHORT                  column_index = 0;
    ULONG                   column_value = 0;
    unsigned long long column_value_64 = 0;
    DPA_REQUEST_TYPE pps_request_type = DPA_REQUEST_TYPE_INVALID;
    DBP_BOOKING_TYPE pps_booking_type = DBP_BOOKING_TYPE_UNDEF;
    UBYTE                   temp_str[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    UBYTE                   last_played_time[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    UBYTE                   last_played_position[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    UBYTE                   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};/* content identifier of source item */
    CU_PVR_CONTENT_REF      content_ref = {0};
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    USHORT                  booking_state_index = DPA_REQUEST_STATE_UNDEF ;
    UBYTE                   instance_id[MAX_INSTANCE_ID_LENGTH] = {0};
    unsigned long long      event_ref = 0;
    bool                    is_failed = FALSE;
#ifdef ENABLE_SYNC_AND_GO
    VWSS_TRANSCODER_CONFIG   *transcoder_config = NULL;
    USHORT                  transcode_profile_count = 0;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    UBYTE folder_name[PPS_MAX_FOLDER_NAME_LENGTH]= {0};
    UBYTE stream_uri[PPS_STREAM_URI_MAX_LENGTH] = {0};
#endif

    DIAG_DECLARE_FUNCTION(("GetPPSDataAsJsonClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);

    for(; column_index < argc; column_index++)
    {
        memset(temp_str, 0, JSON_PVR_FIELD_MAX_LENGTH);
        if(argv[column_index] != NULL)
        {
            /*********************** WARNING ****************************
            Below switch case index order should not change, few columns dependents
            on others.
            */
            switch(column_index)
            {
            /*Creating URI from PrgID */
            case JSON_PVR_FIELD_INDEX_URI:
#ifdef ENABLE_SYNC_AND_GO
                sprintf(folder_name,"%X",atoi(argv[column_index]));
#endif
                memset(content_identifier, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                content_ref.program_id = (UBYTE*)atoi(argv[JSON_PVR_FIELD_INDEX_URI]);
                status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_PVR, &content_ref,
                            content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                if(status == OK)
                {
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_URI, content_identifier);
                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_URI, argv[JSON_PVR_FIELD_INDEX_URI]);
                }
#ifdef ENABLE_SYNC_AND_GO
                if (resp_cbk->pps_req_params->transcode_req_params.include_transcode_items)
                {
                    resp_cbk->prgId = atoi(argv[column_index]);
                    ExecuteAndGetTranscodeData(resp_cbk);
                }
                break;
#endif
            /* Fetching EVENTREF(QUADRUPLETS) to form dvb triplet and dvb duadruplets */
            case JSON_PVR_FIELD_INDEX_EVENT_REF:
                /* Converting sqlcallback string field to unsigned long long and forming dvb url */
                event_ref = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                sprintf(temp_str, "dvb://%x.%x.%x", EXTRACT_CHANNEL_URI(event_ref));
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_CHANNEL_ID, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_STRATEGY_REMIND:
                /* Getting booking type from strategy remind field */
                column_value = atoi(argv[column_index]);
                if (column_value == (ULONG)TRUE)
                {
                    pps_request_type = DPA_REQUEST_TYPE_PPS_REMINDERS;
                    strcpy((char *)temp_str, "REMINDER");
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_TYPE, temp_str);
                }
                break;

            case JSON_PVR_FIELD_INDEX_BOOKING_TYPE:
                pps_booking_type = (atoi(argv[column_index]) & DBP_BOOKING_TYPE_PUSH) ? DBP_BOOKING_TYPE_PUSH : DBP_BOOKING_TYPE_UNDEF;
                GetBookingTypeStringForJSON(atoi(argv[column_index]), temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_BOOKING_TYPE, temp_str);
                if ((atoi(argv[column_index]) & DBP_BOOKING_TYPE_RECURRING)
                    && (atoi(argv[column_index]) & DBP_BOOKING_TYPE_SERIES))
                {
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_RECURRENCE, "SERIES");
                }
                break;

            case JSON_PVR_FIELD_INDEX_PDL_EVENT:
                column_value = atoi(argv[column_index]);
                if (column_value == (ULONG)TRUE)
                {
                    pps_request_type = DPA_REQUEST_TYPE_PPS_PDL;
                }
                break;

            case JSON_PVR_FIELD_INDEX_STRATEGY_RECORD:
                /* Getting booking type from strategy record field */
                column_value = atoi(argv[column_index]);
                if (column_value == (ULONG)TRUE)
                {
                    if(pps_booking_type == DBP_BOOKING_TYPE_PUSH)
                    {
                        pps_request_type = DPA_REQUEST_TYPE_PPS_PUSH;
                        strcpy((char *)temp_str, "PUSH-RECORDING");
                    }
                    else if(pps_request_type == DPA_REQUEST_TYPE_PPS_PDL)
                    {
                        pps_request_type = DPA_REQUEST_TYPE_PPS_PDL;
                        strcpy((char *)temp_str, "PDL");
                    }
                    else
                    {
                        pps_request_type = DPA_REQUEST_TYPE_PPS_RECORDING;
                        strcpy((char *)temp_str, "LINEAR-RECORDING");
                    }
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_TYPE, temp_str);
                }
                break;

            case JSON_PVR_FIELD_INDEX_KEEP:
                /* Getting keep flag from keep field*/
                column_value = atoi(argv[column_index]);
                VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_PVR_KEEP, (column_value ? true : false));
                break;

            case JSON_PVR_FIELD_INDEX_FAILED:
                /* Checking FAILED field, if its SET */
                is_failed = atoi(argv[column_index]);
                if(is_failed)
                {
                    VWS_Format_String_Property_To_JSON(json_resp,
                        JSON_FIELD_PVR_STATE, f_booking_state[DPA_REQUEST_STATE_FAILED]);
                }
                break;

            case JSON_PVR_FIELD_INDEX_BOOKING_STATE:
                column_value = atoi(argv[column_index]);
                /* Need to validate Failed field before going for Booking State */
                if(is_failed)
                {
                    /* No Need to do anything, already taken care in case : JSON_PVR_FIELD_INDEX_FAILED */
                }
                else if(pps_request_type == DPA_REQUEST_TYPE_PPS_RECORDING
                    || pps_request_type == DPA_REQUEST_TYPE_PPS_PUSH)
                {
                    status = ComposePPSBookingStateJsonResponse(json_resp, pps_request_type, column_value, &booking_state_index);
                }
                break;

            case JSON_PVR_FIELD_INDEX_DOWNLOAD_STATE:
                column_value = atoi(argv[column_index]);
                /* Need to validate Failed field before going for Download Booking State */
                if(is_failed)
                {
                    /* No Need to do anything, already taken care in case : JSON_PVR_FIELD_INDEX_FAILED */
                }
                else if(pps_request_type == DPA_REQUEST_TYPE_PPS_PDL)
                {
                    status = ComposePPSBookingStateJsonResponse(json_resp, pps_request_type, column_value, &booking_state_index);
                }
                break;

            case JSON_PVR_FIELD_INDEX_TITLE:
                    /* Forming title */
                VWS_Handle_Conversions(json_resp, JSON_FIELD_PVR_TITLE, argv[column_index], CONVERSION_TYPE_DVB_STRING_TO_JSON);
                break;

            case JSON_PVR_FIELD_INDEX_INSTANCE_ID:
                /* Holding instance id locally because we need at content id */
                sprintf(instance_id, "%s", argv[column_index]);
                break;

            case JSON_PVR_FIELD_INDEX_CONTENT_ID:
                /* forming schedule instance from conten id and instance id */
                if (strlen(argv[column_index]))
                {
                    if (strlen(instance_id))
                    {
                        sprintf(temp_str, "%s~%s", argv[column_index], instance_id);
                    }
                    else
                    {
                        sprintf(temp_str, "%s~%s", argv[column_index], argv[column_index]);
                    }
                }
                else
                {
                    sprintf(temp_str, "dvb://%x.%x.%x;%x~dvb://%x.%x.%x;%x",
                                        EXTRACT_EVENT_URI(event_ref),
                                        EXTRACT_EVENT_URI(event_ref));
                }
                VWS_Format_String_Property_To_JSON(json_resp,
                        JSON_FIELD_PVR_SCHEDULE_INSTANCE, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_BOOKING_START_TIME:
                /* converting time from epoch to readable format and sending in resp */
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_CREATED, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_EVT_START_TIME:
                /* converting time from epoch to readable format and sending in resp */
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                /* Incase of BOOKED/REMINDER sending startTime as event starttime */
                if (booking_state_index == DPA_REQUEST_STATE_BOOKED
                    || pps_request_type == DPA_REQUEST_TYPE_PPS_REMINDERS)
                {
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_START_TIME, temp_str);
                }
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_BOOKING_START_TIME, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_REC_START_TIME:
                /* Incase of recording/recorded/downloading/downloaded sending stateTime as event recorded time */
                if (booking_state_index >= DPA_REQUEST_STATE_RECORDING &&
                    booking_state_index <= DPA_REQUEST_STATE_DOWNLOADED)
                {
                    column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                    DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                    VWS_Format_String_Property_To_JSON(json_resp,JSON_FIELD_PVR_START_TIME, temp_str);
                }
            break;

            case JSON_PVR_FIELD_INDEX_DURATION:
                /* Incase of BOOKED/REMINDER sending stateTime as event starttime duration */
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetDurationStringForJSON(column_value_64, temp_str, TRUE);
                if (booking_state_index == DPA_REQUEST_STATE_BOOKED
                    || pps_request_type == DPA_REQUEST_TYPE_PPS_REMINDERS)
                {
                    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_DURATION, temp_str);
                }
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_BOOKING_DURATION, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_REC_DURATION:
                /* Incase of recording/recorded/downloading/downloaded sending duration as record duration */
                if (booking_state_index >= DPA_REQUEST_STATE_RECORDING &&
                    booking_state_index <= DPA_REQUEST_STATE_DOWNLOADED)
                {
                   column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                   DPA_JSON_UTIL_GetDurationStringForJSON(column_value_64, temp_str, TRUE);
                   VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_DURATION, temp_str);
                }
                break;

            case JSON_PVR_FIELD_INDEX_SERIES_ID:
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_SERIES_ID, argv[column_index]);
                break;

            case JSON_PVR_FIELD_INDEX_RECORDING_ID:
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_RECORDING_ID, argv[column_index]);
                break;

            case JSON_PVR_FIELD_INDEX_ASSET_EXPIRATION:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, temp_str);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_ASSET_EXPIRATION, temp_str);
                break;

            case JSON_PVR_FIELD_INDEX_LAST_PLAYED_POSITION:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetDurationStringForJSON(column_value_64, last_played_position, TRUE);
                break;

            case JSON_PVR_FIELD_INDEX_LAST_PLAYED_TIME:
                column_value_64 = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
                DPA_JSON_UTIL_GetTimeStringForJSON(column_value_64, last_played_time);
                break;

            case JSON_PVR_FIELD_INDEX_MEDIA_INFO:
                VWS_JSON_AddItem(json_resp, JSON_FIELD_PVR_CONTENT);
                VWS_JSON_StartObject(json_resp);
                status = VWS_Format_JSON_Property_To_JSON(json_resp, JSON_FIELD_MEDIA, argv[column_index] );
                VWS_JSON_EndObject(json_resp);
                break;

            case JSON_PVR_FIELD_INDEX_SIZE_ON_DISK:
                /*Event size on disk converting to bytes from KBs*/
                column_value_64 = atoi(argv[column_index])*NO_OF_BYTES_FOR_KB;
                VWS_Format_64Bits_Property_To_JSON(json_resp, JSON_FIELD_PVR_SIZE_ON_DISK, column_value_64);
                break;

            case JSON_PVR_FIELD_INDEX_PARTIAL_CONTENT:
                VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_PVR_PARTIAL_CONTENT, atoi(argv[column_index])?true:false);
                break;
            case JSON_PVR_FIELD_INDEX_FOLDER_NAME:
#ifdef ENABLE_SYNC_AND_GO
                //strcpy(folder_name, argv[column_index]);
#endif
                break;

            case JSON_PVR_FIELD_INDEX_AUDIO_LANGUAGES:
                DPA_JSON_UTIL_ConvertAudioLanguagesPropertyToJSONFormat(json_resp,(UBYTE *)argv[column_index]);
                break;

            default:
                DIAG_LOG_INFO(g_dp_diag_segment_id,(
                    "Invalid Case COLUMN[%s]\n", azColName[column_index]));
            }
       }
        /* In case content id is null we are sending dvb triplet
           in schecduleinstance */
        else if (column_index == JSON_PVR_FIELD_INDEX_CONTENT_ID)
        {
            sprintf(temp_str, "dvb://%x.%x.%x;%x~dvb://%x.%x.%x;%x",
                EXTRACT_EVENT_URI(event_ref), EXTRACT_EVENT_URI(event_ref));
            VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_SCHEDULE_INSTANCE, temp_str);
        }
        else if ((column_index == JSON_PVR_FIELD_INDEX_BOOKING_STATE) &&
                                (pps_request_type == DPA_REQUEST_TYPE_PPS_REMINDERS))
        {
            /*
            TODO: This value is hardcoded now because getting NULL from DB.
            Once DB populates this field needs to be changed.
            */
            VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_STATE, "ACTIVE");
        }
    }

#ifdef ENABLE_SYNC_AND_GO
    if ( (booking_state_index == DPA_REQUEST_STATE_RECORDED) || (booking_state_index == DPA_REQUEST_STATE_DOWNLOADED) )
    {
        transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();
        if((transcoder_config != NULL) && (transcoder_config->num_profiles > 0))
        {
            if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
            {
                if (version == IP_VERSION_IPV4)
                {
                    sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                    VWS_JSON_AddItem(json_resp, JSON_FIELD_CONTENT_STREAM);
                    VWS_JSON_StartArray(json_resp);
                    for(transcode_profile_count = 0; transcode_profile_count < transcoder_config->num_profiles; transcode_profile_count++)
                    {
                        if(transcode_profile_count)
                        {
                            VWS_JSON_AddItem(json_resp, NULL);
                        }
                        VWS_JSON_StartObject(json_resp);
                        VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSCODE_PROFILE, transcoder_config->profiles[transcode_profile_count].profile_name);
                        snprintf((char *)stream_uri,
                                PPS_STREAM_URI_MAX_LENGTH,
                                VWS_PPS_CONTENT_STREAMING_URL_SCHEME"%s:%u/%s/pvr:%s:%s.ts",
                                ip_address,
                                (unsigned int)transcoder_config->content_streaming.port_no,
                                transcoder_config->content_streaming.uri_prefix,
                                folder_name,
                                transcoder_config->profiles[transcode_profile_count].profile_name);

                        VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_STREAM_URI, stream_uri);
                        VWS_JSON_EndObject(json_resp);
                    }
                    VWS_JSON_EndArray(json_resp);
                }
                else
                {
                    /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                                    starts supporting IPV6 */
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("IPv6 IP address not supported for now !!!"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch IP information !!!"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch transcoder config information !!!"));
        }
    }
#endif

    VWS_JSON_AddItem(json_resp, JSON_FIELD_VIEWED);
    VWS_JSON_StartObject(json_resp);

    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_LAST_PLAYED_POSITION, last_played_position);
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_LAST_PLAYED_TIME, last_played_time);

    VWS_JSON_EndObject(json_resp);

    VWS_JSON_EndObject(json_resp);

    ++(resp_cbk->count);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);
    return SQLITE_OK;
}

static int GetPPSFacetDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName)
{
    PPS_JSON_RESPONSE_CB       *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->json_response;

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SQLITE_STATUS sqlite_cb_status = SQLITE_OK;

    DIAG_DECLARE_FUNCTION(("GetPPSFacetDataAsJsonClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    static ULONG first_element= 0;
    ULONG column_index = 0;
    UBYTE str[256] = "";
    if (resp_cbk->count)
    {
        VWS_JSON_AddDelimiter(json_resp);
        VWS_JSON_StartObject(json_resp);
    }

    while (column_index < argc)
    {

        if (argv[column_index] != NULL)
        {
            if (STRCMP(azColName[column_index],"Genre"))
            {
                if (!(resp_cbk->count))
                {
                    VWS_JSON_AddItem(json_resp, JSON_FIELD_GENRE);
                    first_element = 1;
                    VWS_JSON_StartArray(json_resp);
                    VWS_JSON_StartObject(json_resp);
                    facet_execute = true;
                }
                    strcpy(str,argv[column_index]);
            }
            column_index++;
            if (STRCMP(azColName[column_index],JSON_FIELD_COUNT))
            {
                VWS_Format_Uint32_Property_To_JSON(json_resp,str,atoi (argv[column_index]));
                VWS_JSON_EndObject(json_resp);
            }
        }
        else
        {
            break;
        }

    }
    ++(resp_cbk->count);
    return SQLITE_OK;

}
#ifdef ENABLE_RCE_SUPPORT
static int GetBookmarkDataAsJsonClbk(void* pArg, int argc, char** argv, char** azColName)
{
    PPS_JSON_RESPONSE_CB       *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    VWS_JSON_Context_t     *json_resp = resp_cbk->json_response;
    USHORT column_index = 0;
    UBYTE temp_str[JSON_PVR_FIELD_MAX_LENGTH];
    USHORT temp_str_len = JSON_PVR_FIELD_MAX_LENGTH;
    UBYTE content_identifier[2*JSON_PVR_FIELD_MAX_LENGTH];   /* Ensure that the buffer length is atleast as defined by content utility */
    UBYTE bookmark_id_str[CEB_MAX_BOOKMARK_ID_LEN];
    ULONG program_id = 0;
    ULONG position_in_ms = 0;
    uint16_t height = 0;
    uint16_t width = 0;
    STATUS mw_status = ERROR ;
    DIAG_DECLARE_FUNCTION(("GetBookmarkDataAsJsonClbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    SQLITE_STATUS sqlite_cb_status = SQLITE_OK;

    memset(temp_str,0,JSON_PVR_FIELD_MAX_LENGTH);

    if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL))
       && SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        for(; column_index < argc; column_index++)
        {
            if(argv[column_index] != NULL)
            {
                if (column_index == BOOKMARK_FIELD_INDEX_ROW_ID)
                {
                    strcpy(bookmark_id_str, argv[column_index]);
                }
                else if(column_index == BOOKMARK_FIELD_INDEX_TYPE)
                {
                    GetBookmarkTypeStringForJSON(argv[column_index],temp_str);

                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_TYPE, temp_str );

                    if( status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_TYPE"));
                        break;
                    }

                    memset(temp_str,0,JSON_PVR_FIELD_MAX_LENGTH);
                }
                else if( column_index == BOOKMARK_FIELD_INDEX_PROG_ID)
                {
                    program_id = atoi(argv[column_index]);
                    content_identifier[0] = '\0';
                    mw_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                                           CU_CONTENT_TYPE_PVR ,
                                                           (void*)&program_id,
                                                           content_identifier,
                                                           (2*JSON_PVR_FIELD_MAX_LENGTH));

                    if( mw_status != OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
                        break;
                    }

                    status = GetBookmarkUriStringForJSON(bookmark_id_str, content_identifier, temp_str, &temp_str_len);

                    if(status != DP_API_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetBookmarkUriStringForJSON failed"));
                        break;
                    }

                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_URI, (char*) temp_str);

                    if( status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_URI"));
                        break;
                    }

                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_CONTENT_ID, (char*)content_identifier);

                    if( status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_CONTENT_ID"));
                        break;
                    }

                    memset(temp_str,0,JSON_PVR_FIELD_MAX_LENGTH);

                }
                else if(column_index == BOOKMARK_FIELD_INDEX_ANNOTATION)
                {
                    status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_ANNOTATION, (char*)argv[column_index]);

                    if(status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_ANNOTATION"));
                        break;
                    }
                }
                else if(column_index == BOOKMARK_FIELD_INDEX_MEDIA_IMG_HEIGHT)
                {
                    height = atoi(argv[column_index]);
                }
                else if(column_index == BOOKMARK_FIELD_INDEX_MEDIA_IMG_WIDTH)
                {
                    width = atoi(argv[column_index]);
                }
                else if(column_index == BOOKMARK_FIELD_INDEX_POSITION)
                {
                    position_in_ms = atoi(argv[column_index]);

                    status = VWS_Format_Uint32_Property_To_JSON(json_resp,JSON_FIELD_BOOKMARK_POSITION,position_in_ms);

                    if(status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_ANNOTATION"));
                        break;
                    }
                }
                else if(column_index == BOOKMARK_FIELD_INDEX_MEDIA_URI)
                {
                    status = FrameBookmarkMediaObject(argv[column_index],height,width,json_resp);

                    if(status != DP_API_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("FrameBookmarkMediaObject failed"));
                        break;
                    }
                }
            }
        }
     }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        sprintf(temp_str,"pvr:%d",DEFAULT_DEVICE_ID);  /* TEMPORARY: Actual pvr id must be set here */

        status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_PVR, temp_str);

        if( status == VWS_STATUS_OK)
        {
            status = VWS_JSON_EndObject(json_resp);

            if(status != VWS_STATUS_OK)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
                sqlite_cb_status = SQLITE_ABORT;
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for JSON_FIELD_BOOKMARK_PVR"));
            sqlite_cb_status = SQLITE_ABORT;
        }

        ++(resp_cbk->count);
    }
    else
    {
        sqlite_cb_status = SQLITE_ABORT;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetBookmarkDataAsJsonClbk Failed"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return sqlite_cb_status;
}
#endif

/*****************************************************************************
* Function Name : GetStateStringFromBookingStatusForJSON()
* Description   : Gets the state string from the booking status for the JSON
* Returns       :
*****************************************************************************/
static void GetStateStringFromBookingStatusForJSON( ULONG bookingStatus,
                                                        USHORT *book_state_idx)
{
    DIAG_DECLARE_FUNCTION(("GetStateStringFromBookingStatusForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(bookingStatus)
    {
        case DBP_BOOKING_STATUS_BOOKED:
            *book_state_idx = DPA_REQUEST_STATE_BOOKED;
        break;

        case DBP_BOOKING_STATUS_STARTING:
        case DBP_BOOKING_STATUS_IN_PROGRESS:
        case DBP_BOOKING_STATUS_ENDING:
            *book_state_idx = DPA_REQUEST_STATE_RECORDING;
        break;

        case DBP_BOOKING_STATUS_ENDED:
            *book_state_idx = DPA_REQUEST_STATE_RECORDED;
        break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            *book_state_idx = DPA_REQUEST_STATE_FAILED;
        break;
        default:
            *book_state_idx = DPA_REQUEST_STATE_UNDEF;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : GetStateStringFromReminderForJSON()
* Description   : gets the state from the reminders for JSON
* Returns       :
*****************************************************************************/
static void GetStateStringFromReminderForJSON( ULONG reminderStatus, UBYTE* typeStr)
{
    DIAG_DECLARE_FUNCTION(("GetStateStringFromReminderForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(reminderStatus)
    {
        case E_XREMINDER_BOOKING_STATUS_TO_REMIND:
        case E_XREMINDER_BOOKING_STATUS_REMINDED:
        {
            strcpy(typeStr, "ACTIVE");
        }
        break;
        default:
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Reminder Index[%d]",
                                                            reminderStatus));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : GetStateStringFromPDLStatusForJSON()
* Description   : Gets the PDL state string from the booking status for the JSON
* Returns       :
*****************************************************************************/
static void GetStateStringFromPDLStatusForJSON( ULONG bookingStatus,
                                                        USHORT *book_state_idx)
{
    DIAG_DECLARE_FUNCTION(("GetStateStringFromPDLStatusForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(bookingStatus)
    {
        case DBP_BOOKING_STATUS_BOOKED:
            *book_state_idx = DPA_REQUEST_STATE_BOOKED;
        break;

        case DBP_BOOKING_STATUS_STARTING:
        case DBP_BOOKING_STATUS_IN_PROGRESS:
        case DBP_BOOKING_STATUS_ENDING:
            *book_state_idx = DPA_REQUEST_STATE_DOWNLOADING;
        break;

        case DBP_BOOKING_STATUS_ENDED:
            *book_state_idx = DPA_REQUEST_STATE_DOWNLOADED;
        break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            *book_state_idx = DPA_REQUEST_STATE_FAILED;
        break;
        default:
            *book_state_idx = DPA_REQUEST_STATE_UNDEF;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

#if 0
/*Not needed for now. Comemnting out now as caller anyways commented now and this function anyways needs
changes as modifying the macros used by this function*/
/*****************************************************************************
* Function Name : GetRecurrenceStringForJSON()
* Description   : gets the recurrence string
* Returns       :
*****************************************************************************/
static void GetRecurrenceStringForJSON( ULONG bookingFlag, UBYTE* typeStr)
{
    DIAG_DECLARE_FUNCTION(("GetRecurrenceStringForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* single */
    if (CHECK_BIT(bookingFlag, 0))
    {
        strcpy(typeStr, "NONE");
    }
    /* recurrence */
    else if (CHECK_BIT(bookingFlag, 1))
    {
        /* Booking Type event */
        if (0 == GET_BITS_VALUE(bookingFlag, 4,2))
        {
            strcpy(typeStr, "SERIES");
        }
        else
        {
            strcpy(typeStr, "SHOW");
        }
    }
    else
    {
        /* Booking Type Time */
        switch (GET_BITS_VALUE(bookingFlag, 8,2))
        {
            case 0:
            {
                strcpy(typeStr, "DAILY");
            }
            break;

            case 1:
            {
               strcpy(typeStr, "WEEKLY");
            }
            break;

            case 2:
            {
               strcpy(typeStr, "WEEKEND");
            }
            break;

            case 3:
            {
               strcpy(typeStr, "WEEKDAY");
            }
            break;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}
#endif

/*****************************************************************************
* Function Name : GetBookingTypeStringForJSON()
* Description   : Gets the type of booking for JSON
* Returns       :
*****************************************************************************/
static void GetBookingTypeStringForJSON( ULONG bookingFlag, UBYTE* typeStr)
{
    DIAG_DECLARE_FUNCTION(("GetBookingTypeStringForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((bookingFlag & DBP_BOOKING_TYPE_SERIES)
        || (bookingFlag & DBP_BOOKING_TYPE_EXPLICIT)
        || (bookingFlag & DBP_BOOKING_TYPE_PUSH))
    {
        strcpy(typeStr, "EVENT");
    }
    else
    {
        strcpy(typeStr, "TIME");
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : GetChannelIDStringForJSON()
* Description   : Gets the channelId in string for JSON
* Returns       :
*****************************************************************************/
static void GetChannelIDStringForJSON(UBYTE *channelID, UBYTE *typeStr)
{
    unsigned long long event_locator = 0;
    USHORT on_id = 0,ts_id = 0,srv_id = 0,lcn = 0;

    DIAG_DECLARE_FUNCTION(("GetChannelIDStringForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset(typeStr, 0, JSON_PVR_FIELD_MAX_LENGTH);

    if(sscanf(channelID, "%lld:%d", &event_locator, &lcn) == 2)
    {
        on_id = event_locator & 0xFFFF;
        ts_id = (event_locator >> 16) & 0xFFFF;
        srv_id = (event_locator >> 32) & 0xFFFF;

        sprintf(typeStr,"dvb://%X.%X.%X?chid=%u",on_id,ts_id,srv_id,lcn);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return ;
}

#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS GetBookmarkUriStringForJSON ( UBYTE *str , UBYTE *content_id, UBYTE *bookmarkUri, USHORT *bookmarkUri_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    DIAG_DECLARE_FUNCTION(("GetBookmarkUriStringForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if( (str != NULL) && (content_id != NULL) && (bookmarkUri != NULL) && (bookmarkUri_len != NULL))
    {
        /* bookmarkUri is of type : <pps root path>/<household id>/<content id>/bookmarks/<bookmark id> */
        sprintf (bookmarkUri, "%s/%d/%s/%s/%s",
                 PPS_ROOT_PATH, DEFAULT_HOUSEHOLD_ID,content_id,PPS_BOOKMARKS,str);/* Temporary: Actual Household ID must be set here */
        (*bookmarkUri_len) = strlen(bookmarkUri);
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);

    return status;
}

static SYSTEM_STATUS FrameBookmarkMediaObject( UBYTE *media_uri , uint16_t media_height , uint16_t media_width , VWS_JSON_Context_t *json_resp )
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE   remote_uri[JSON_PVR_FIELD_MAX_LENGTH] = {};
    uint16_t remote_uri_len = JSON_PVR_FIELD_MAX_LENGTH;
    UBYTE mime_type[JSON_PVR_FIELD_MAX_LENGTH] = {};

    DIAG_DECLARE_FUNCTION(("FrameBookmarkMediaObject"));

    if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_FIELD_MEDIA))
       && SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {

        (void)CEB_API_GenerateRemoteUri (media_uri,CEB_REMOTE_URI_TYPE_BOOKMARK,remote_uri,&remote_uri_len);

        DPA_JSON_UTIL_GetMimeTypeOfMediaRes(media_uri,&mime_type);

        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_BOOKMARK_MEDIA_URI, (char*)remote_uri)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_BOOKMARK_MEDIA_URI failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(json_resp,
                                                                        JSON_FIELD_CLASSIFICATION,
                                                                        JSON_FIELD_MEDIA_CLASSIFICATION_VALUE)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_CLASSIFICATION failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_MIME_TYPE, (char*)mime_type)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_MIME_TYPE failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Bool_Property_To_JSON(json_resp, JSON_FIELD_ADULT_TYPE, 0)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_ADULT_TYPE failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_MEDIA_RES_HEIGHT, media_height)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_MEDIA_RES_HEIGHT failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_MEDIA_RES_WIDTH, media_width)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_String_Property_To_JSON for JSON_FIELD_MEDIA_RES_WIDTH failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndObject failed"));
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
    }

    return status;
}

static void GetBookmarkTypeStringForJSON ( UBYTE *str , UBYTE *bookmarkTypeUri )
{
    DBB_BOOKMARK_TYPE bookmark_type = DBB_BOOKMARK_TYPE_UNDEF;
    DIAG_DECLARE_FUNCTION(("GetBookmarkTypeUriStringForJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    bookmark_type = atoi(str);
    if ( bookmark_type == DBB_BOOKMARK_TYPE_USER )
    {
        strcpy(bookmarkTypeUri,"user");
    }
    else if ( bookmark_type == DBB_BOOKMARK_TYPE_SYSTEM)
    {
        strcpy( bookmarkTypeUri,"system");
    }
    else
    {
        strcpy( bookmarkTypeUri,"undefined");
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);

}
#endif

/*****************************************************************************
* Function Name : ComposePPSBookingStateJsonResponse()
* Description   : Compose JSON response for Booking State field
* Returns       :
*****************************************************************************/
static SYSTEM_STATUS ComposePPSBookingStateJsonResponse(VWS_JSON_Context_t *json_resp,
                            USHORT pps_request_type,
                            ULONG booking_status,
                            USHORT *booking_state_index)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE temp_str[JSON_PVR_FIELD_MAX_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("ComposePPSBookingStateJsonResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Forming Booking state from booking type */
    if(( pps_request_type == DPA_REQUEST_TYPE_PPS_RECORDING )
        || ( pps_request_type == DPA_REQUEST_TYPE_PPS_PUSH ))
    {
        GetStateStringFromBookingStatusForJSON(booking_status,
                                            booking_state_index);
        if (*booking_state_index > DPA_REQUEST_STATE_UNDEF &&
            *booking_state_index < DPA_REQUEST_STATE_LASTVALUE)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_PVR_STATE, f_booking_state[*booking_state_index]);
        }
    }
    /* Forming PDL state from booking type */
    else if(pps_request_type == DPA_REQUEST_TYPE_PPS_PDL)
    {
        GetStateStringFromPDLStatusForJSON(booking_status,
                                            booking_state_index);
        if (*booking_state_index > DPA_REQUEST_STATE_UNDEF &&
            *booking_state_index < DPA_REQUEST_STATE_LASTVALUE)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_PVR_STATE, f_booking_state[*booking_state_index]);
        }
    }
    /* Forming Reminder state from booking type */
    else if(pps_request_type == DPA_REQUEST_TYPE_PPS_REMINDERS)
    {
        GetStateStringFromReminderForJSON(booking_status, temp_str);
        if (temp_str[0])
    {
            VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_PVR_STATE, (const char *)temp_str);
        }
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,(
            "Invalid pps_request_type [%d]\n", pps_request_type));
        status = DP_API_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetGroupIdentifierFromSeriesID(ULONG *srs_id,
                                                    UBYTE *content_identifier)
{
    CU_GROUP_CONTENT_REF    grp_cont_ref = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG signup_id = 0;

    DIAG_DECLARE_FUNCTION(("GetGroupIdentifierFromSeriesID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_OK == DPPPVR_API_GetSignUpIDFromGroupID(
                                            XTV_COLLECTION_TYPE_SERIES,
                                            *srs_id, &signup_id))
    {
        grp_cont_ref.series_id = srs_id;
        grp_cont_ref.signup_id = &signup_id;

        if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                     CU_CONTENT_TYPE_GROUP, &grp_cont_ref,content_identifier,
                     MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
        {
            status = DP_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Failed to create CI from srsid[%d] grpid[%d]",
                        grp_cont_ref.series_id,grp_cont_ref.series_id ));
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error while fetching sign up id."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS ExecuteAndGetTranscodeData(PPS_JSON_RESPONSE_CB *resp_cbk)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *sql_stmt = NULL;
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("ExecuteAndGetTranscodeData"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_JSON_AddItem(resp_cbk->json_response, "transcodeItem");
    VWS_JSON_StartArray(resp_cbk->json_response);

    if ((sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)) == NULL)
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,  ("Failed to do malloc"));
    }
    else
    {
        query_count = PrepareSelectQueryForTranscodeItems(sql_stmt, resp_cbk->prgId);

        if(SQLITE_OK != sqlite3_exec(resp_cbk->sql_handle->db_read_handle,
                                        (UBYTE *)sql_stmt,
                                        GetTranscodeDataCbk,
                                        (void *)resp_cbk,
                                        NULL))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                        ("sqlite3_exec() Failed the database : reason [%s]",
                        sqlite3_errmsg(resp_cbk->sql_handle->db_read_handle)));
        }
        else
        {
            status = DP_API_STATUS_OK;
        }

        DPA_JSON_Free(sql_stmt);
    }

    VWS_JSON_EndArray(resp_cbk->json_response);

    return status;
}

static int GetTranscodeDataCbk(void* pArg, int argc, char** argv, char** azColName)
{
    PPS_JSON_RESPONSE_CB *resp_cbk = (PPS_JSON_RESPONSE_CB *)pArg;
    USHORT column_index = 0;
    ULONG  column_value = 0;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};/* content identifier of source item */
    CU_PVR_CONTENT_REF content_ref = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};
    char transcode_booking_state[MAX_DEF_STRING_LENGTH] = {0};
    UBYTE trans_err = TRANSCODE_ERR_OK;
    VWSS_TRANSCODER_CONFIG   *transcoder_config = NULL;
    USHORT                  transcode_profile_count = 0;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    UBYTE stream_uri[PPS_STREAM_URI_MAX_LENGTH] = {0};
    USHORT trans_booking_status_index = 0;

    DIAG_DECLARE_FUNCTION(("GetTranscodeDataCbk"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    for(; column_index < argc; column_index++)
    {
        if(argv[column_index] != NULL)
        {
            /*********************** WARNING ****************************
            Below switch case index order should not change, few columns dependents
            on others.
            */

            switch(column_index)
            {
                case DB_FIELD_INDEX_TRANSCODE_ID:
                    memset(content_identifier, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    content_ref.program_id = (UBYTE*)atoll(argv[column_index]);
                    status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                CU_CONTENT_TYPE_PVR, &content_ref,
                                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    if(status == OK)
                    {
                        VWS_JSON_AddItem(resp_cbk->json_response, NULL);
                        VWS_JSON_StartObject(resp_cbk->json_response);
                        VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSCODE_ID, content_identifier);
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_CreateContentIdentifier failed"));
                        return SQLITE_ABORT;
                    }
                break;

                case DB_FIELD_INDEX_TRANS_ERR:
                    /* Checking TransErr field */
                    trans_err = atoi(argv[column_index]);
                    if (trans_err)
                    {
                        VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSCODE_STATE, "FAILED");
                    }
                    break;

                case DB_FIELD_INDEX_TRANSCODE_STATE:
                    trans_booking_status_index = atoi(argv[column_index]);
                    if ((!trans_err) && (DP_API_STATUS_OK == MapTranscodeBookingStatus (trans_booking_status_index, transcode_booking_state)))
                    {
                        VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSCODE_STATE, transcode_booking_state);
                    }
                    break;

                case DB_FIELD_INDEX_TRANSCODE_PROFILE:
                    column_value = atoi(argv[column_index]);
                    if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetTranscodeProfileName(column_value, profile_name )))
                    {
                        VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSCODE_PROFILE, profile_name);
                    }
                    break;

                case DB_FIELD_INDEX_PARTIAL_CONTENT:
                    if (atoi(argv[column_index]) == E_XCONTENT_STATUS_PARTIAL)
                    {
                        VWS_Format_Bool_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_PARTIAL_CONTENT, true);
                    }
                    else
                    {
                        VWS_Format_Bool_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_PARTIAL_CONTENT, false);
                    }
                break;

                case DB_FIELD_INDEX_QUEUE_POSITION:
                    VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_QUEUE_POSITION, atoi(argv[column_index]));
                break;

                case DB_FIELD_INDEX_SIZE_ON_DISK:
                    /*Event size on disk converting to bytes from KBs*/
                    column_value = atoi(argv[column_index])*NO_OF_BYTES_FOR_KB;
                    VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_SIZE_ON_DISK, column_value);
                break;

                case DB_FIELD_INDEX_TRANSFORM_PERCENTAGE:
                    VWS_Format_Uint32_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_TRANSFORM_PERCENTAGE, atoi(argv[column_index]));
                break;

                case DB_FIELD_INDEX_DOWNLOAD_URI:
                    if((!trans_err) &&((trans_booking_status_index >= E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE) &&
                            (trans_booking_status_index <= E_XTRANSCODE_BOOKING_STATUS_ENDED)))
                    {
                        transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();
                        if((transcoder_config != NULL) && (transcoder_config->num_profiles > 0))
                        {
                            if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version) == OK)
                            {
                                if (version == IP_VERSION_IPV4)
                                {
                                    sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                                    snprintf((char *)stream_uri,
                                            PPS_STREAM_URI_MAX_LENGTH,
                                            VWS_PPS_CONTENT_STREAMING_URL_SCHEME"%s:%u/%s/pvr:%s:%s.ts",
                                            ip_address,
                                            (unsigned int)transcoder_config->content_transfer.port_no,
                                            transcoder_config->content_transfer.uri_prefix,
                                            argv[column_index], profile_name);

                                    VWS_Format_String_Property_To_JSON(resp_cbk->json_response, JSON_FIELD_TRANSCODE_DOWNLOAD_URI, stream_uri);
                                }
                                else
                                {
                                    /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                                                    starts supporting IPV6 */
                                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("IPv6 IP address not supported for now !!!"));
                                }
                            }
                            else
                            {
                                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch IP information !!!"));
                            }
                        }
                        else
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to fetch transcoder config information !!!"));
                        }
                    }
                    else
                    {
                        DIAG_LOG_INFO(g_dp_diag_segment_id,
                            ("Transcode State is not in Transcoding state or Transcoded State. State = [%d] ",trans_booking_status_index));
                    }
                    break;

            }

        }

    }
    VWS_JSON_EndObject(resp_cbk->json_response);

    return SQLITE_OK;
}

static SYSTEM_STATUS MapTranscodeBookingStatus (ULONG column_value, char *transcode_booking_state)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("MapTranscodeBookingStatus"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(column_value)
    {
        case E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE:
            strncpy(transcode_booking_state, "BOOKED", strlen("BOOKED"));
            break;
        case E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE:
        case E_XTRANSCODE_BOOKING_STATUS_TRANSCODING :
        case E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE:
            strncpy(transcode_booking_state, "TRANSCODING", strlen("TRANSCODING"));
            break;
        case E_XTRANSCODE_BOOKING_STATUS_ENDED :
            strncpy(transcode_booking_state, "TRANSCODED", strlen("TRANSCODED"));
            break;
        case E_XTRANSCODE_BOOKING_STATUS_SUSPENDED:
            strncpy(transcode_booking_state, "SUSPENDED", strlen("SUSPENDED"));
            break;
        default:
            status = DP_API_STATUS_NOT_OK;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Unknown Booking Type"));
            break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

