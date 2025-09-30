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
*  Project Name        : Data Provider
*  Task/Module Name    : mhw booking info
*  File Name           : dpa_json_mw_booking_info.c
*  Author              : REF team
*  Description         : getting the booking info from planner database
*
******************************************************************************/
#include <stdlib.h>

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apisienq.h"
#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

/* API includes */
 #include "apirtc.h"

/* LPS includes */
#include "lpsapi_common.h"

#include "pvr_db.h"

#include "dp_api.h"
#include "dpa_json.h"
#include "dp_log.h"
#include "signup_db.h"
#include "dp_db_util.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_util.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_content_instances.h"
#include "dpp_event_api.h"
#include "dpp_service_api.h"
#include "dpa_json_mw_booking_info.h"

#define MAX_SQL_STMT_LENGTH (1024)

typedef enum _PLANNER_PROP_FIELD_IDX_
{
    PLANNER_PROP_IDX_PROGRAMID,               /* EMD_PLANNER_PROP_PROGRAMID */
    PLANNER_PROP_IDX_STRATEGY_REMIND,         /* EMD_PLANNER_PROP_STRATEGY_REMIND */
    PLANNER_PROP_IDX_STRATEGY_RECORD,         /* EMD_PLANNER_PROP_STRATEGY_RECORD */
    PLANNER_PROP_IDX_BOOKING_TYPE,            /* EMD_PLANNER_PROP_BOOKING_TYPE */
    PLANNER_PROP_IDX_IS_FAILED,               /* EMD_PLANNER_PROP_IS_FAILED */
    PLANNER_PROP_IDX_RECORD_BOOKING_STATUS,   /* EMD_PLANNER_PROP_RECORD_BOOKING_STATUS */
    PLANNER_PROP_IDX_CONTENT_STATUS,          /* EMD_PLANNER_PROP_CONTENT_STATUS */
    PLANNER_PROP_IDX_SERIES_ID,               /* EMD_PLANNER_PROP_SERIES_ID */
    PLANNER_PROP_IDX_SIGNUP_HANDLE            /* EMD_PLANNER_PROP_SIGNUP_HDL_ID */
} PLANNER_PROP_FIELD_IDX;

/************* Static functions **********************************/
static BOOLEAN ValidateRequestParams(MHC_REQ_PARAMS *req_params);

static SYSTEM_STATUS ParseQueryParams(MHC_REQ_PARAMS *req_params);

static SYSTEM_STATUS FormSQLQuery(MHC_REQ_PARAMS *req_params);

static SYSTEM_STATUS GetCurrentUTCTimeInSecs(ULONG *time_in_secs);

static void FormSignupJSONResponse(MHC_REQ_PARAMS *params);

static SYSTEM_STATUS ValidateSeriesEntryInSignUp(MHC_REQ_PARAMS *params);

int FormJSONResponse(void* pArg, int argc, char** argv, char** azColName);

int IsSeriesExistsClbk(void* pArg, int argc, char** argv, char** azColName);

static SYSTEM_STATUS GetEventRef(MHC_REQ_PARAMS *req_params);

/************* External functions **********************************/
SYSTEM_STATUS DPA_JSON_GetBookingInfo(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    MHC_REQ_PARAMS req_resp_params = {0};

    DP_DECLARE_FUNCTION("DPA_JSON_GetBookingInfo");
    DP_LOG_FN_ENTRY();
    req_resp_params.request_params = request_params;
    req_resp_params.json_resp = &json_resp;
    req_resp_params.sql_stmt = DPA_JSON_Malloc(MAX_SQL_STMT_LENGTH);
    req_resp_params.data_available = FALSE;

    if (!ValidateRequestParams(&req_resp_params) || !req_resp_params.sql_stmt)
    {
        DP_LOG_ERROR(("failed while validating/allocating memory"));
    }
    else if(!SYSTEM_STATUS_IS_OK((status = DPA_JSON_REF_InitJSONResponse(
        req_resp_params.json_resp, request_params))))
    {
        DP_LOG_ERROR(("DPA_JSON_REF_InitJSONResponse failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = ParseQueryParams(&req_resp_params))))
    {
        DP_LOG_ERROR(("parseQueryParams failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = GetEventRef(&req_resp_params))))
    {
        DP_LOG_ERROR(("GetEventRef failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = FormSQLQuery(&req_resp_params))))
    {
        DP_LOG_ERROR(("formSQLQuery failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        DPA_JSON_REF_Planner_ExecuteQuery(req_resp_params.sql_stmt,
            (sqlite3_callback)FormJSONResponse, (void *)&req_resp_params)))
    {
        DP_LOG_ERROR(("DPA_JSON_REF_Planner_ExecuteQuery failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ValidateSeriesEntryInSignUp(&req_resp_params)))
    {
        DP_LOG_ERROR(("ValidateSeriesEntryInSignUp failed status[0x%x]", status));
    }
    else
    {
        status = DP_API_STATUS_OK;
        DP_LOG_INFO1(("success"));
    }

    if (status != DP_API_STATUS_OK)
    {
        req_resp_params.json_resp->http_status = 500;
        req_resp_params.json_resp->offset = sprintf(
            req_resp_params.json_resp->buffer, "%s", "{\"error\":\"Internal Server error\"}");
    }
    else if (req_resp_params.data_available)
    {
        req_resp_params.json_resp->http_status = 200;
    }
    else
    {
        req_resp_params.json_resp->http_status = 204;
        req_resp_params.json_resp->offset = sprintf(
            req_resp_params.json_resp->buffer, "%s", "{\"error\":\"No Content Found\"}");
    }

    DP_LOG_INFO1(("response buffer:\n[%s]", req_resp_params.json_resp->buffer));

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_TermJSONResponse(
                                req_resp_params.json_resp,
                                req_resp_params.sql_stmt)))
    {
        DP_LOG_ERROR(("failed status[0x%x]", status));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ValidateSeriesEntryInSignUp(MHC_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG event_start_time = 0;

    event_start_time = params->start_time;
    if ((params->param_type == MHC_REQUEST_PARAM_TYPE_SERVICE_ID)
            && (params->series_id == INVALID_SERIES_ID))
    {
        if (!SYSTEM_STATUS_IS_OK(status = DPPEvent_API_GetEventLocAndSeriesId(
                    params->channel_id, event_start_time, &(params->event_ref), &(params->series_id))))
        {
            status = DP_API_STATUS_NOT_OK;
            DP_LOG_ERROR(("DPPEvent_API_GetEventLocAndSeriesId failed status[0x%x]", status));
        }
        else if (DPA_JSON_IsSeriesExists(params->series_id))
        {
            FormSignupJSONResponse(params);
            DP_LOG_INFO1(("DPA_JSON_IsSeriesExists signup entry not there"));
        }
    }

    return status;
}

static BOOLEAN ValidateRequestParams(MHC_REQ_PARAMS *params)
{
    int ret_value = 0;
    BOOLEAN is_valid = FALSE;

    if(params && params->request_params
        && params->request_params->path
        && (params->request_params->path_length > 0)
        && params->request_params->response_callback
        && params->request_params->user_data
        && (ERR_IS_OK(strncmp_s((const char *) params->request_params->method,
             HTTP_REQUEST_METHOD_LENGTH, (const char*) HTTP_REQ_GET,
             HTTP_REQUEST_METHOD_LENGTH, &ret_value)) && (!ret_value)))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

static SYSTEM_STATUS ParseQueryParams(MHC_REQ_PARAMS *req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0, param_value_len = 0, query_offset = 0;
    int safec_ret_status = EOK;

    DP_DECLARE_FUNCTION("ParseQueryParams");
    DP_LOG_FN_ENTRY();

    if (!req_params->request_params->query ||
        !req_params->request_params->query_length)
    {
        DP_LOG_FATAL(("Query is NULL/Length is zero Leng:[%d]",
                        req_params->request_params->query_length));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    req_params->param_type = MHC_REQUEST_PARAM_TYPE_INVALID;

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(
                                req_params->request_params->query,
                                req_params->request_params->query_length,
                                &query_offset, &param_name,
                                &param_name_len, &param_value,
                                &param_value_len);

        DP_LOG_INFO1(("Process parameter len=%u, name=\"%s\", value_len=%u, value=\"%s\"",
                    param_name_len, param_name, param_value_len, param_value));

        if ( !param_value || !param_value_len || !param_name || !param_name_len)
        {
            DP_LOG_WARN(("Unsupported parameters name "));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_LCN,
                param_name_len, safec_ret_status))
        {
            /* get LCN */
            if(!GET_SHORT_INT_PARAMVALUE(param_value,&(req_params->lcn)))
            {
                DP_LOG_ERROR(("lcn not found..."));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            req_params->param_type = MHC_REQUEST_PARAM_TYPE_LCN;
        }

        if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_SERVICE_ID,
            param_name_len, safec_ret_status))
        {
            /* get channel id */
            if(!GET_SHORT_INT_PARAMVALUE(param_value,&(req_params->channel_id)))
            {
                DP_LOG_ERROR(("channel id not found..."));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            req_params->param_type = MHC_REQUEST_PARAM_TYPE_SERVICE_ID;
        }

        if (REF_IS_PARAM_PRESENT(param_name, JSON_STRING_START_TIME,
            param_name_len, safec_ret_status))
        {
            /* start time */
            if (!sscanf((char *)param_value, "%llu",
                                            &(req_params->start_time)))
            {
                DP_LOG_ERROR(("not able to read start time..."));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else if (req_params->start_time != 0)
            {
                req_params->start_time /= 1000;/* from milli seconds to seconds */
            }
        }
        else
        {
            DP_LOG_WARN(("invalid id param name[%s]...", param_name));
        }
    } while (query_offset + 1 < (req_params->request_params->query_length));

    if (req_params->param_type == MHC_REQUEST_PARAM_TYPE_INVALID)
    {
        DP_LOG_ERROR(("Mandatory Parameter missing"));
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetEventRef(MHC_REQ_PARAMS *req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("GetEventRef");
    DP_LOG_FN_ENTRY();

    if (req_params->param_type == MHC_REQUEST_PARAM_TYPE_SERVICE_ID)
    {
        if (!SYSTEM_STATUS_IS_OK(status = DPPService_API_GetDVBRefBySerivceKey(
                 req_params->channel_id, &(req_params->event_ref))))
        {
            DP_LOG_ERROR(("DPPService_API_GetDVBRefBySerivceKey failed status[0x%x]", status));
        }
    }
    else if (req_params->param_type == MHC_REQUEST_PARAM_TYPE_LCN)
    {
        if (!SYSTEM_STATUS_IS_OK(status = DPPService_API_GetDVBRefByLCN(
                 req_params->lcn, &(req_params->event_ref))))
        {
            DP_LOG_ERROR(("DPPService_API_GetDVBRefBySerivceKey failed status[0x%x]", status));
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DP_LOG_INFO1(("status[0x%X] EvtId[%d] SrvId[%d] TsId[%d] NwId[%d]",
            status, req_params->event_ref.event_id,
            req_params->event_ref.service_id,
            req_params->event_ref.transport_stream_id,
            req_params->event_ref.original_network_id));

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormSQLQuery(MHC_REQ_PARAMS *req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_count = 0;
    UBYTE *stmt = req_params->sql_stmt;
    unsigned long long triplet = 0;
    ULONG time_in_secs = 0;

    DP_DECLARE_FUNCTION("FormSQLQuery");
    DP_LOG_FN_ENTRY();

    query_count += sprintf((char*)stmt, "SELECT ");

    /* This select field index should be in sync with Clbk function switch case */
    query_count += sprintf((char*)(stmt + query_count), "%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SIGNUP_HDL_ID));

    query_count += sprintf((char*)(stmt + query_count), " FROM %s",
        (const char*)PLANNER_TABLE_NAME);

    query_count += sprintf((char*)(stmt + query_count), " WHERE (%s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(stmt + query_count), " OR %s=1)",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
    query_count += sprintf((char*)(stmt + query_count), " AND %s=0",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DELETED));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=0",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TEMP_BOOKED));

    /* triplet */
    triplet = ((unsigned long long)req_params->event_ref.original_network_id) |
              ((unsigned long long)req_params->event_ref.transport_stream_id << 16) |
              ((unsigned long long)req_params->event_ref.service_id << 32);

    query_count += sprintf((char*)(stmt + query_count),
        " AND ((%s)&0xFFFFFFFFFFFF) = %llu",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF),
        triplet);

    /*  getting current time if starttime is 0. as application expects
        current event booking info for specified service */
    if (req_params->start_time == 0)
    {
        if (DP_API_STATUS_OK == (status = GetCurrentUTCTimeInSecs(&time_in_secs)))
        {
            query_count += sprintf((char*)(stmt + query_count),
                " AND (%s <= %lu) AND ((%s + (%s/1000)) >= %lu) ",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
            time_in_secs,
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION), /* converting to SECS from MS */
            time_in_secs);
        }
    }
    else
    {
        query_count += sprintf((char*)(stmt + query_count), " AND %s = %lld",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
        req_params->start_time);
    }

    /* when event is booked as standalone and as well as series, planner db contains two entry with
    booking type explicit and series. so explicit has higher priority and user initiated
    the options(series booking options) should align with eplicit event. so adding below condition */
    query_count += sprintf((char*)(stmt + query_count), " ORDER BY %s ASC LIMIT 1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    DP_LOG_INFO1(("SQL query to get booking info from start time and service ref: \n[%s]", stmt));
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCurrentUTCTimeInSecs(ULONG *time_in_secs)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time = {};

    DP_DECLARE_FUNCTION("GetCurrentUTCTimeInSecs");
    DP_LOG_FN_ENTRY();

    if (OK != APIGetUtcNdsCurrentTime(&nds_time))
    {
        DP_LOG_ERROR(("getting time from APIGetUtcNdsCurrentTimeInMs failed.."));
    }
    else if (OK != APINdsTimeToAnsiTimeType(&nds_time, time_in_secs))
    {
        DP_LOG_ERROR(("failed while converting nds time to ansi time.."));
    }
    else
    {
        DP_LOG_INFO1(("Current time in SECS[%lu]", *time_in_secs));
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static void FormSignupJSONResponse(MHC_REQ_PARAMS *params)
{
    VWS_JSON_StartObject(params->json_resp);

    params->data_available = TRUE;
    VWS_Format_Bool_Property_To_JSON(params->json_resp,
        JSON_STRING_IS_SERIES_BOOKING, TRUE);

    VWS_JSON_EndObject(params->json_resp);
    return;
}

int FormJSONResponse(void* pArg, int argc, char** argv, char** azColName)
{
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    MHC_REQ_PARAMS *params = (MHC_REQ_PARAMS *)pArg;
    BOOLEAN rec_failed = FALSE;
    BOOLEAN rem_booked = FALSE;
    USHORT rec_state = DBP_BOOKING_STATUS_ILLEGAL;
    USHORT rec_cont_state = DBP_CONTENT_STATUS_ILLEGAL;
    USHORT b_type = DBP_BOOKING_TYPE_UNDEF;
    USHORT sgn_hdl = 0;

    DP_DECLARE_FUNCTION("FormJSONResponse");
    DP_LOG_FN_ENTRY();

    params->data_available = TRUE;
    content_ref.program_id = (unsigned long *)atoi(argv[PLANNER_PROP_IDX_PROGRAMID]);
    rec_failed = atoi(argv[PLANNER_PROP_IDX_IS_FAILED]);

    if (argv[PLANNER_PROP_IDX_CONTENT_STATUS])
    {
        rec_cont_state = atoi(argv[PLANNER_PROP_IDX_CONTENT_STATUS]);
    }

    if (argv[PLANNER_PROP_IDX_STRATEGY_REMIND])
    {
        rem_booked = atoi(argv[PLANNER_PROP_IDX_STRATEGY_REMIND]);
    }

    if (argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS])
    {
        rec_state = atoi(argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS]);
    }

    if (argv[PLANNER_PROP_IDX_BOOKING_TYPE])
    {
        b_type = atoi(argv[PLANNER_PROP_IDX_BOOKING_TYPE]);
    }

    if (argv[PLANNER_PROP_IDX_SIGNUP_HANDLE])
    {
        sgn_hdl = atoi(argv[PLANNER_PROP_IDX_SIGNUP_HANDLE]);
    }

    if (argv[PLANNER_PROP_IDX_SERIES_ID])
    {
        params->series_id = atoi(argv[PLANNER_PROP_IDX_SERIES_ID]);
    }


    VWS_JSON_StartObject(params->json_resp);

    /* 1. id field formation */
    if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                CU_CONTENT_TYPE_PVR, &content_ref,
                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        VWS_Format_String_Property_To_JSON(params->json_resp, JSON_STRING_ID,
            (const char*)content_identifier);
    }

    /* 2. booking type */
    DPA_JSON_AddEventBookingTypeToJSON(b_type, sgn_hdl, params);

    /* 3. recording state */
    if (FALSE == rem_booked)
    {
        if (rec_failed)
        {
            VWS_Format_String_Property_To_JSON(params->json_resp,
                                   JSON_STRING_REC_STATE, JSON_STRING_FAILED);
        }
        else
        {
            DPA_JSON_FillRecordingState(rec_state, params->json_resp);
        }

        /* 4. recording content state */
        DPA_JSON_REF_AddContentStateToJSON(rec_cont_state,
                                        JSON_STRING_REC_CONT_STATE,
                                        params->json_resp);
    }

    /* 5. Is Reminder Booked */
    VWS_Format_Bool_Property_To_JSON(params->json_resp,
                           JSON_STRING_IS_REMINDER, rem_booked);

    VWS_JSON_EndObject(params->json_resp);

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return SQLITE_OK;
}

void DPA_JSON_AddEventBookingTypeToJSON(USHORT booking_type, USHORT sgn_hdl, MHC_REQ_PARAMS *params)
{
    VWS_JSON_Context_t *json_resp = params->json_resp;

    if (params->series_id != INVALID_SERIES_ID)
    {
        if(DPA_JSON_IsSeriesExists(params->series_id))
        {
            VWS_Format_Bool_Property_To_JSON(params->json_resp,
                JSON_STRING_IS_SERIES_BOOKING, TRUE);
            //Event booked as series event
            if (booking_type == (DBP_BOOKING_TYPE_SERIES | DBP_BOOKING_TYPE_RECURRING))
            {
                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_BOOK_TYPE, JSON_STRING_SEASON);
            }
            else
            {
                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_BOOK_TYPE, JSON_STRING_EVENT);
            }
        }
        else
        {
            VWS_Format_Bool_Property_To_JSON(params->json_resp,
                JSON_STRING_IS_SERIES_BOOKING, FALSE);
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_STRING_BOOK_TYPE, JSON_STRING_EVENT);
        }
    }
    else if (DBP_BOOKING_TYPE_PUSH == (booking_type & DBP_BOOKING_TYPE_PUSH))
    {
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_STRING_BOOK_TYPE, JSON_STRING_VOD);
    }
    else
    {
        VWS_Format_Bool_Property_To_JSON(params->json_resp,
            JSON_STRING_IS_SERIES_BOOKING, FALSE);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_STRING_BOOK_TYPE, JSON_STRING_EVENT);
    }
}

BOOLEAN DPA_JSON_IsSeriesExists(ULONG series_id)
{
    PVRDB_SQL_HANDLE *pvr_signup_db_handle = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *sql_buff = NULL;
    BOOLEAN series_exists = FALSE;

    DP_DECLARE_FUNCTION("DPA_JSON_IsSeriesExists");
    DP_LOG_FN_ENTRY();

    status = DP_DB_AcquirePvrSignupReadHandle(&pvr_signup_db_handle);
    if (!SYSTEM_STATUS_IS_OK(status) ||
        NULL == pvr_signup_db_handle ||
        (NULL == pvr_signup_db_handle->db_read_handle))
    {
        DP_LOG_ERROR(("Planner/signUp db handle is not available [0x%x]",status));
    }
    else if (!(sql_buff = DPA_JSON_Malloc(MAX_SQL_STMT_LENGTH)))
    {
        DP_LOG_ERROR(("Malloc failed for SQL Query "));
    }
    else if (snprintf((char *)sql_buff, MAX_SQL_STMT_LENGTH, "SELECT %s FROM SIGNUP WHERE %s like '%s%lu' and %s = 0",
            PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_AUTO_ID),
            PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_CRID), DP_CRID_SERIES_START, series_id,
            PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PACK_PROP_DELETED)) <= 0)
    {
        DP_LOG_ERROR(("unable to write data to buffer"));
    }
    else if(SQLITE_OK != sqlite3_exec(pvr_signup_db_handle->db_read_handle,
                                        (const char *)sql_buff,
                                        IsSeriesExistsClbk,
                                        (void *)&series_exists,
                                        NULL))
    {
        DP_LOG_FATAL(("sqlite3_exec() Failed the database : reason [%s]",
                     sqlite3_errmsg(pvr_signup_db_handle->db_read_handle)));
    }

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, pvr_signup_db_handle);

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(sql_buff)))
    {
        sql_buff = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return series_exists;
}

int IsSeriesExistsClbk(void* pArg, int argc, char** argv, char** azColName)
{
    BOOLEAN *series_exists = pArg;
    *series_exists = TRUE;

    return 0;
}

void DPA_JSON_FillRecordingState(USHORT rec_state, VWS_JSON_Context_t *json_resp)
{
    switch(rec_state)
    {
        case DBP_BOOKING_STATUS_BOOKED:
        case DBP_BOOKING_STATUS_STARTING:
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_REC_STATE, JSON_STRING_NOT_STARTED);
        break;

        case DBP_BOOKING_STATUS_IN_PROGRESS:
        case DBP_BOOKING_STATUS_ENDING:
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_REC_STATE, JSON_STRING_IN_PROGRESS);
        break;

        case DBP_BOOKING_STATUS_ENDED:
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_REC_STATE, JSON_STRING_ENDED);
        break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_REC_STATE, JSON_STRING_SUSPENDED);
        break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_STRING_REC_STATE, JSON_STRING_FAILED);
    }
}
