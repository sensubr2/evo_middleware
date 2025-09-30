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
*  Task/Module Name    : mw bookings info list
*  File Name           : dpa_json_mw_booking_info_list.c
*  Author              : REF team
*  Description         : getting the booking info from planner database
*
******************************************************************************/

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

/* Inter module includes */
#include "sqlite3.h"
#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemutil_json.h"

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
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_util.h"

/* LPS includes */
#include "lpsapi_common.h"

#include "pvr_db.h"
#include "signup_db.h"

#include "dp_api.h"
#include "dpa_json.h"
#include "dp_log.h"

/* Ref Api Includes */
#include "db_client_api.h"
#include "dpa_json_ref.h"
#include "dpa_json_util.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_content_instances.h"
#include "dpp_service_api.h"
#include "dp_internal.h"
#include "dpp_event_api.h"
#include "dpa_json_mw_booking_info.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#endif /* ENABLE_IBSI_SUPPORT */
#include "pkr_db.h"

#define MAX_BOOKINGS_SQL_QUERY_SELECT_FIELDS_SIZE   (512)
#define MAX_EACH_BOOKING_EVENT_SQL_QUERY_SIZE       (100)
#define  MAX_SERVICE_TRIPLET_FROM_SERVICE_KEY_QUERY (4096)
#define SERVICE_TRIPLET_MASK                        (0xFFFFFFFFFFFF)

#define JSON_PAYLOAD_SERVICE_KEY        "serviceId"
#define JSON_PAYLOAD_CHANNEL_IDX        "channelIndex"
#define JSON_PAYLOAD_START_TIME         "startTime"
#define JSON_PAYLOAD_LCN                "lcn"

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
    PLANNER_PROP_IDX_EVENT_REF,               /* EMD_PLANNER_PROP_EVENT_REF */
    PLANNER_PROP_IDX_EVENT_START_TIME,         /* EMD_PLANNER_PROP_EVENT_START_TIME */
    PLANNER_PROP_IDX_SIGNUP_PACK_PROP_DELETED,  /* EMD_SIGNUP_PACK_PROP_DELETED */
    PLANNER_PROP_IDX_SIGNUP_PROP_CRID        /*EMD_SIGNUP_PROP_CRID */
} PLANNER_PROP_FIELD_IDX;

/************* Static functions declarations *********************************/

static BOOLEAN ValidateRequestParams(
                            MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

static SYSTEM_STATUS ParsePayload(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

static SYSTEM_STATUS FramePlannerSQLQuery(
                            MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

static SYSTEM_STATUS GetServiceTriplets(
                            MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

static SYSTEM_STATUS GetServiceTripletsFromLCN(
                            MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

static SYSTEM_STATUS GetServiceTripletsFromServiceKeys(
                            MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params);

int FrameJSONResponse(void* pArg, int argc, char** argv, char** azColName);

static int GetServiceTripletFromServiceKeyClbk(void *pArg, int argc,
                                            char **argv, char **azColName);

static int GetServiceTripletFromLCNClbk(void *pArg, int argc,
                                            char **argv, char **azColName);

static SYSTEM_STATUS ExecuteServiceSQLQuery(char *sql_stmt,
                                            sqlite3_callback sqlite_clbk,
                                            void *clbk_params);
static  void AddIsSeriesExists(USHORT booking_type,VWS_JSON_Context_t *json_resp,ULONG crid_id,USHORT signup_prop_del);

/************* Global functions definitions **********************************/
SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetBookingsInfoList(
                                        DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS booking_list_params = {};
    USHORT max_sql_query_length = 0;

    DP_DECLARE_FUNCTION("DPA_JSON_MiddlewareApi_GetBookingsInfoList");
    DP_LOG_FN_ENTRY();

    booking_list_params.request_params = request_params;
    booking_list_params.json_resp = &json_resp;
    booking_list_params.is_data_available = FALSE;
    booking_list_params.sql_stmt = NULL;

    if (!ValidateRequestParams(&booking_list_params))
    {
        DP_LOG_ERROR(("ValidateRequestParams failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK((status = DPA_JSON_REF_InitJSONResponse(
        booking_list_params.json_resp, request_params))))
    {
        DP_LOG_ERROR(("DPA_JSON_REF_InitJSONResponse failed status[0x%x]",
                                                status));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = ParsePayload(&booking_list_params))))
    {
        DP_LOG_ERROR(("ParsePayload failed status[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK((status = GetServiceTriplets(&booking_list_params))))
    {
        DP_LOG_ERROR(("GetServiceTriplets failed status[0x%x]", status));
    }
    /* Verify if Dvb Triplet was found for associated Service Keys */
    else if(booking_list_params.is_data_available == TRUE)
    {
        /* Making it false, as it would be used future to check if booking items were found */
        booking_list_params.is_data_available = FALSE;

        /* max sql query length is decided, based on number of events passed in request */
        max_sql_query_length = MAX_BOOKINGS_SQL_QUERY_SELECT_FIELDS_SIZE +
                (MAX_EACH_BOOKING_EVENT_SQL_QUERY_SIZE * booking_list_params.bookings_list_count);
        DP_LOG_INFO1((" http_payload_len[%u] no_of_events[%u] max_sql_length[%u] \n",
            request_params->payload_length, booking_list_params.bookings_list_count, max_sql_query_length));

        if(NULL == (booking_list_params.sql_stmt = DPA_JSON_Malloc(max_sql_query_length)))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("malloc failed status[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK((status = FramePlannerSQLQuery(&booking_list_params))))
        {
            DP_LOG_ERROR(("FramePlannerSQLQuery failed status[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartArray(booking_list_params.json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_StartArray failed status[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_Planner_ExecuteQuery(booking_list_params.sql_stmt,
                (sqlite3_callback)FrameJSONResponse, (void *)&booking_list_params)))
        {
            DP_LOG_ERROR(("DPA_JSON_REF_Planner_ExecuteQuery failed status[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndArray(booking_list_params.json_resp)))
        {
            DP_LOG_ERROR(("VWS_JSON_EndArray failed status[0x%x]", status));
        }
        else
        {
            status = DP_API_STATUS_OK;
            DP_LOG_INFO1(("success"));
        }
    }

    if (status != DP_API_STATUS_OK)
    {
        booking_list_params.json_resp->http_status = 500;
        booking_list_params.json_resp->offset =
        sprintf(booking_list_params.json_resp->buffer, "%s",
                                "{\"error\":\"Internal server error\"}");
        DP_LOG_INFO1((" response buffer:\n[%s]",
            booking_list_params.json_resp->buffer));
    }
    else if (booking_list_params.is_data_available)
    {
        booking_list_params.json_resp->http_status = 200;
    }
    else
    {
        booking_list_params.json_resp->http_status = 204;
        booking_list_params.json_resp->offset =
        sprintf(booking_list_params.json_resp->buffer, "%s",
            "{\"error\":\"No Content Found\"}");
        DP_LOG_INFO1((" response buffer:\n[%s]",
                booking_list_params.json_resp->buffer));
    }
    DP_LOG_INFO1(("DPA_JSON_MiddlewareApi_GetBookingsInfoList status [0x%x] \
        http_status[%d]", status, booking_list_params.json_resp->http_status));

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_TermJSONResponse(
                                booking_list_params.json_resp,
                                booking_list_params.sql_stmt)))
    {
        DP_LOG_ERROR(("failed status[0x%x]", status));
    }

    if (booking_list_params.bookings_info_list)
    {
        DPA_JSON_Free(booking_list_params.bookings_info_list);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/************* Static functions definitions **********************************/
static BOOLEAN ValidateRequestParams(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    BOOLEAN is_valid = FALSE;

    if(params && params->request_params
        && params->request_params->path
        && (params->request_params->path_length > 0)
        && params->request_params->response_callback
        && params->request_params->user_data)
    {
        is_valid = TRUE;
    }

    return is_valid;
}

static SYSTEM_STATUS ParsePayload(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    SYSTEM_STATUS sys_status = OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item json_array = NULL;
    SYSTEMUTIL_JSON_Item_Type json_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    uint32_t arr_idx = 0;
    MW_BOOKINGS_INFO_LIST *each_booking_item = NULL;
    UBYTE event_start_time_str[DPA_TEMP_STRING_LENGTH_32B] = "";

    DP_DECLARE_FUNCTION("ParsePayload");
    DP_LOG_FN_ENTRY();

    do
    {
        json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                (char*)params->request_params->payload);
        if (!json_root)
        {
            DP_LOG_ERROR(("json root is empty status[0x%x]", status));
            break;
        }

        json_type = SYSTEMUTIL_JSON_Item_GetType(json_root);
        if (json_type != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            DP_LOG_ERROR(("payload array parse fail status[0x%x]", status));
            break;
        }

        params->bookings_list_count = SYSTEMUTIL_JSON_Array_GetSize(json_root);
        DP_LOG_INFO1(("Number of services in request : %u", params->bookings_list_count));
        if (params->bookings_list_count <= 0)
        {
            DP_LOG_ERROR(("Got EMPTY Service Array object !"));
            break;
        }

        if (NULL == (params->bookings_info_list =
            (MW_BOOKINGS_INFO_LIST *)DPA_JSON_Malloc(
            params->bookings_list_count * sizeof(MW_BOOKINGS_INFO_LIST))))
        {
            DP_LOG_ERROR(("not able to allcate memory for size : %d",
                (params->bookings_list_count * sizeof(MW_BOOKINGS_INFO_LIST))));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        params->param_type = MHC_REQUEST_PARAM_TYPE_INVALID;

        for(arr_idx = 0; arr_idx < params->bookings_list_count; arr_idx++)
        {
        /* initialize status with error, to avoid setting error status everytime there is an error */
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;

            each_booking_item = &params->bookings_info_list[arr_idx];

            if (NULL == (json_array = SYSTEMUTIL_JSON_Array_GetItem(json_root, arr_idx)))
            {
                DP_LOG_ERROR(("payload array item parse fail status[0x%x]", status));
                break;
            }

            /* getting empty service form CTAP, so ignoring from MW */
            if(!SYSTEM_STATUS_IS_OK(sys_status = VWSS_UTIL_GetItemValueFromJSON(
                json_array, JSON_PAYLOAD_SERVICE_KEY,
                (void *)&each_booking_item->service_key)))
            {
                DP_LOG_INFO1(("PARAM \"serviceId\" is not passed sys_status[0x%x] checking if \"lcn\" is passed ",sys_status));
                /* getting empty service from CTAP, so ignoring from MW */
                each_booking_item->service_key = 0;
                if(!SYSTEM_STATUS_IS_OK(sys_status = VWSS_UTIL_GetItemValueFromJSON(
                json_array, JSON_PAYLOAD_LCN,
                    (void *)&each_booking_item->lcn)))
                {
                    DP_LOG_ERROR(("PARAM both \"serviceId\" and \"lcn\" are not passed sys_status[0x%x] ",sys_status));
                    /* getting empty service from CTAP, so ignoring from MW */
                    each_booking_item->lcn = 0;
                }
                else
                {
                    params->param_type = MHC_REQUEST_PARAM_TYPE_LCN;
                }
            }
            else
            {
                params->param_type = MHC_REQUEST_PARAM_TYPE_SERVICE_ID;
            }

            if(!SYSTEM_STATUS_IS_OK(sys_status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array, JSON_PAYLOAD_CHANNEL_IDX,
                    (void *)&each_booking_item->channel_seq)))
            {
                DP_LOG_ERROR(("PARAM \"channelIndex\" is not passed sys_status[0x%x] ",sys_status));
            }

            if(!SYSTEM_STATUS_IS_OK(sys_status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array, JSON_PAYLOAD_START_TIME,
                    (void *)event_start_time_str)))
            {
                DP_LOG_ERROR(("PARAM \"startTime\" is not passed sys_status[0x%x] ",sys_status));
                break;
            }
            else
            {
                each_booking_item->event_start_time =
                DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)event_start_time_str);

                /* convert millisecs to secs */
                each_booking_item->event_start_time = each_booking_item->event_start_time/1000;

                each_booking_item = NULL;
                status = DP_API_STATUS_OK;

                DP_LOG_INFO1(("array items : idx[%u] key[%u] lcn[%u] Local[%llu] seq[%u] \n",
                    arr_idx,
                    params->bookings_info_list[arr_idx].service_key,
                    params->bookings_info_list[arr_idx].lcn,
                    params->bookings_info_list[arr_idx].event_start_time,
                    params->bookings_info_list[arr_idx].channel_seq));
            }
        }

    } while(FALSE);

    DP_LOG_INFO1(("param_type[%d] \n", params->param_type));

    if(!SYSTEM_STATUS_IS_OK(status) && params->bookings_info_list)
    {
        DPA_JSON_Free(params->bookings_info_list);
    }

    /* Destroy JSON items */
    if (json_root)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        if (sysutil_ctx != NULL)
        {
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
            sysutil_ctx = NULL;
        }
        json_root = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetServiceTriplets(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("GetServiceTriplets");
    DP_LOG_FN_ENTRY();

    if (params->param_type == MHC_REQUEST_PARAM_TYPE_SERVICE_ID)
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetServiceTripletsFromServiceKeys(params)))
        {
            DP_LOG_ERROR(("GetServiceTripletsFromServiceKeys failed status[0x%x]", status));
        }
    }
    else if (params->param_type == MHC_REQUEST_PARAM_TYPE_LCN)
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetServiceTripletsFromLCN(params)))
        {
            DP_LOG_ERROR(("GetServiceTripletsFromLCN failed status[0x%x]", status));
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetServiceTripletsFromServiceKeys(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *sql_stmt = NULL;
    USHORT  query_offset = 0;
    USHORT booking_index=0;

    DP_DECLARE_FUNCTION("GetServiceTripletsFromServiceKeys");
    DP_LOG_FN_ENTRY();

    do
    {
        if ((!params) || (!params->bookings_list_count))
        {
            DP_LOG_ERROR(("GetServiceTripletsFromServiceKeys invalid params.."));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        if (NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_SERVICE_TRIPLET_FROM_SERVICE_KEY_QUERY)))
        {
            DP_LOG_ERROR(("not able to allcate memory for size : %d",
                    MAX_SERVICE_TRIPLET_FROM_SERVICE_KEY_QUERY));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* service sql query formation */
        query_offset += sprintf((char *)(sql_stmt + query_offset),
            "SELECT S_SERVICETRIPLET, S_SERVICEKEY FROM SERVICE WHERE S_SERVICEKEY IN ( ");

        for(booking_index=0;
            booking_index < params->bookings_list_count;
            booking_index++)
        {
            /* resetting service triplet to 0 as it is going to be queried again */
            params->bookings_info_list[booking_index].service_triplet = 0;
            params->bookings_info_list[booking_index].is_service_data_available = FALSE;
            if (booking_index)
            {
                query_offset += sprintf((char *)(sql_stmt + query_offset), ", %d ",
                    params->bookings_info_list[booking_index].service_key);
            }
            else
            {
                query_offset += sprintf((char *)(sql_stmt + query_offset), " %d ",
                    params->bookings_info_list[booking_index].service_key);
            }
        }

        query_offset += sprintf((char *)(sql_stmt + query_offset), " ) ");
        DP_LOG_INFO1(("formed service sql_query: \n[%s]", sql_stmt));

        if (!SYSTEM_STATUS_IS_OK((status = ExecuteServiceSQLQuery( (char *)sql_stmt,
                                            GetServiceTripletFromServiceKeyClbk,
                                            params))))
        {
            DP_LOG_ERROR(("failed status[0x%x]", status));
        }
    } while(FALSE);

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(sql_stmt)))
    {
        sql_stmt = NULL;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static int GetServiceTripletFromServiceKeyClbk(void *pArg, int argc,
                                            char **argv, char **azColName)
{
    MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params =
                                (MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *)pArg;
    unsigned long long triplet = 0ULL;
    USHORT db_service_key = 0;
    USHORT booking_index = 0;

    DP_DECLARE_FUNCTION("GetServiceTripletFromServiceKeyClbk");
    DP_LOG_FN_ENTRY();

    /* call back to get data from service db from service key
    argv[0] : triplet, argv[1] : serviceKey
    query : SELECT S_SERVICETRIPLET, S_SERVICEKEY FROM SERVICE
            WHERE S_SERVICEKEY IN ( ... )
    */
    if(argv[0] && argv[1])
    {
        params->is_data_available = TRUE;

        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[0]);
        db_service_key = atoi(argv[1]);
        DP_LOG_INFO1(("GetServiceTripletFromServiceKeyClbk triplet[0x%llx] serv_key[%d]",
            triplet, db_service_key));

        for(booking_index=0;
            booking_index < params->bookings_list_count;
            booking_index++)
        {
           if(params->bookings_info_list[booking_index].service_key == db_service_key)
            {
                params->bookings_info_list[booking_index].service_triplet = triplet;
                params->bookings_info_list[booking_index].is_service_data_available = TRUE;
            }
        }
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static SYSTEM_STATUS GetServiceTripletsFromLCN(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *sql_stmt = NULL;
    USHORT  query_offset = 0;
    USHORT booking_index=0;

    DP_DECLARE_FUNCTION("GetServiceTripletsFromLCN");
    DP_LOG_FN_ENTRY();

    do
    {
        if ((!params) || (!params->bookings_list_count))
        {
            DP_LOG_ERROR(("GetServiceTripletsFromLCN: invalid params.."));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        if (NULL == (sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_SERVICE_TRIPLET_FROM_SERVICE_KEY_QUERY)))
        {
            DP_LOG_ERROR(("not able to allcate memory for size : %d",
                    MAX_SERVICE_TRIPLET_FROM_SERVICE_KEY_QUERY));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /* service sql query formation */
        query_offset += sprintf((char *)(sql_stmt + query_offset),
            "SELECT S_SERVICETRIPLET, S_LCN FROM SERVICE WHERE S_LCN IN ( ");

        for(booking_index=0;
            booking_index < params->bookings_list_count;
            booking_index++)
        {
            /* resetting service triplet to 0 as it is going to be queried again */
            params->bookings_info_list[booking_index].service_triplet = 0;
            params->bookings_info_list[booking_index].is_service_data_available = FALSE;
            if (booking_index)
            {
                query_offset += sprintf((char *)(sql_stmt + query_offset), ", %d ",
                    params->bookings_info_list[booking_index].lcn);
            }
            else
            {
                query_offset += sprintf((char *)(sql_stmt + query_offset), " %d ",
                    params->bookings_info_list[booking_index].lcn);
            }
        }

        query_offset += sprintf((char *)(sql_stmt + query_offset), " ) ");
        DP_LOG_INFO1(("formed service sql_query: \n[%s]", sql_stmt));

        if (!SYSTEM_STATUS_IS_OK((status = ExecuteServiceSQLQuery( (char *)sql_stmt,
                                            GetServiceTripletFromLCNClbk,
                                            params))))
        {
            DP_LOG_ERROR(("failed status[0x%x]", status));
        }
    } while(FALSE);

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(sql_stmt)))
    {
        sql_stmt = NULL;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static int GetServiceTripletFromLCNClbk(void *pArg, int argc,
                                            char **argv, char **azColName)
{
    MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params =
                                (MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *)pArg;
    unsigned long long triplet = 0ULL;
    USHORT db_lcn = 0;
    USHORT booking_index = 0;

    DP_DECLARE_FUNCTION("GetServiceTripletFromLCNClbk");
    DP_LOG_FN_ENTRY();

    /* call back to get data from service db from service key
    argv[0] : triplet, argv[1] : lcn
    query : SELECT S_SERVICETRIPLET, S_LCN FROM SERVICE
            WHERE S_LCN IN ( ... )
    */
    if(argv[0] && argv[1])
    {
        params->is_data_available = TRUE;

        triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[0]);
        db_lcn = atoi(argv[1]);
        DP_LOG_INFO1(("GetServiceTripletFromLCNClbk triplet[0x%llx] lcn[%d]",
            triplet, db_lcn));

        for(booking_index=0;
            booking_index < params->bookings_list_count;
            booking_index++)
        {
           if(params->bookings_info_list[booking_index].lcn == db_lcn)
            {
                params->bookings_info_list[booking_index].service_triplet = triplet;
                params->bookings_info_list[booking_index].is_service_data_available = TRUE;
            }
        }
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return 0;
}

static SYSTEM_STATUS FramePlannerSQLQuery(MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_count = 0;
    UBYTE *stmt = params->sql_stmt;
    USHORT booking_index = 0;
    USHORT booking_count = 0;
    BOOLEAN flag = FALSE;

    DP_DECLARE_FUNCTION("FramePlannerSQLQuery");
    DP_LOG_FN_ENTRY();

    booking_count = params->bookings_list_count;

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

    query_count += sprintf((char*)(stmt + query_count), ",%s&%llu",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF),
        SERVICE_TRIPLET_MASK);

    query_count += sprintf((char*)(stmt + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));

    if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
    {
        query_count += sprintf((char*)(stmt + query_count), ",%s",
            (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PACK_PROP_DELETED));

        query_count += sprintf((char*)(stmt + query_count),", cast(ltrim(%s,\""DP_CRID_SERIES_START"\") as int) as crid_id",
         (const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_CRID));
    }

    query_count += sprintf((char*)(stmt + query_count), " FROM %s",
        (const char*)PLANNER_TABLE_NAME);

    if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
    {
        query_count += sprintf((char*)(stmt + query_count), " LEFT JOIN %s on%s.%s  = crid_id ",
            (const char*)SIGNUP_TABLE_NAME,
            (const char*)PLANNER_TABLE_NAME,
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));
    }

    query_count += sprintf((char*)(stmt + query_count), " WHERE (%s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));

    query_count += sprintf((char*)(stmt + query_count), " OR %s=1)",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=0",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DELETED));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=1",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW));

    query_count += sprintf((char*)(stmt + query_count), " AND %s=0 AND (",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TEMP_BOOKED));

    for(booking_index=0; booking_index < booking_count; booking_index++)
    {
        if (params->bookings_info_list[booking_index].is_service_data_available)
        {
            if (flag)
            {
                query_count += sprintf((char*)(stmt + query_count), " OR ");
            }
            else
            {
                flag = TRUE;
            }

            /* start time and evtref */
            query_count += sprintf((char*)(stmt + query_count),
            " ((%s = %llu) AND (%s&%llu) = %llu)",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME),
            params->bookings_info_list[booking_index].event_start_time,
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF),
            SERVICE_TRIPLET_MASK,
            params->bookings_info_list[booking_index].service_triplet);
        }
    }

    query_count += sprintf((char*)(stmt + query_count), ")");

    query_count += sprintf((char*)(stmt + query_count)," GROUP BY %s HAVING MIN(%s)",
     (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF),
     (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    /* Keep these macros in mind while changing Booking info SQL query
    MAX_EACH_BOOKING_EVENT_SQL_QUERY_SIZE and MAX_BOOKINGS_SQL_QUERY_SELECT_FIELDS_SIZE */
    DP_LOG_INFO1(("Booking list SQL query length[%u] sql_query: \n[%s]",
        strlen((const char *)stmt), stmt));

    DP_LOG_FN_EXIT(status);
    return status;
}

int FrameJSONResponse(void* pArg, int argc, char** argv, char** azColName)
{
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CU_PVR_CONTENT_REF content_ref = {0};
    MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *params = (MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS *)pArg;
    BOOLEAN rec_failed = FALSE;
    BOOLEAN rem_booked = FALSE;
    USHORT rec_state = DBP_BOOKING_STATUS_ILLEGAL;
    USHORT b_type = DBP_BOOKING_TYPE_UNDEF;
    USHORT booking_index = 0;
    USHORT booking_count = 0;
    unsigned long long start_time = 0;
    unsigned long long service_triplet = 0;
    ULONG crid_id =0;
    USHORT signup_prop_del = 0;

    DP_DECLARE_FUNCTION("formJSONResponse");
    DP_LOG_FN_ENTRY();

    booking_count = params->bookings_list_count;
    params->is_data_available = TRUE;

    if (argv[PLANNER_PROP_IDX_PROGRAMID])
    {
        content_ref.program_id = (unsigned char *)atoi(
            argv[PLANNER_PROP_IDX_PROGRAMID]);
    }

    if (argv[PLANNER_PROP_IDX_STRATEGY_REMIND])
    {
        rem_booked = atoi(argv[PLANNER_PROP_IDX_STRATEGY_REMIND]);
    }

    if (argv[PLANNER_PROP_IDX_IS_FAILED])
    {
        rec_failed = atoi(argv[PLANNER_PROP_IDX_IS_FAILED]);
    }

    if (argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS])
    {
        rec_state = atoi(argv[PLANNER_PROP_IDX_RECORD_BOOKING_STATUS]);
    }

    if (argv[PLANNER_PROP_IDX_BOOKING_TYPE])
    {
        b_type = atoi(argv[PLANNER_PROP_IDX_BOOKING_TYPE]);
    }

    if (argv[PLANNER_PROP_IDX_EVENT_REF])
    {
        service_triplet = DPA_JSON_UTIL_StringToLongLongInt(
            (unsigned char *)argv[PLANNER_PROP_IDX_EVENT_REF]);
        DP_LOG_INFO1(("FrameJSONResponse triplet[%lld] ",service_triplet));
    }

    if (argv[PLANNER_PROP_IDX_EVENT_START_TIME])
    {
        start_time = DPA_JSON_UTIL_StringToLongLongInt(
            (unsigned char *)argv[PLANNER_PROP_IDX_EVENT_START_TIME]);
        DP_LOG_INFO1(("FrameJSONResponse start_time[%lld] ",start_time));
    }

    if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
    {
        if (argv[PLANNER_PROP_IDX_SIGNUP_PACK_PROP_DELETED])
        {
            signup_prop_del = atoi(argv[PLANNER_PROP_IDX_SIGNUP_PACK_PROP_DELETED]);
        }
        if (argv[PLANNER_PROP_IDX_SIGNUP_PROP_CRID])
        {
            crid_id = atoi(argv[PLANNER_PROP_IDX_SIGNUP_PROP_CRID]);
        }
    }

    for(booking_index=0; booking_index < booking_count; booking_index++)
    {
        if((params->bookings_info_list[booking_index].event_start_time == start_time)
            && (params->bookings_info_list[booking_index].service_triplet == service_triplet))
        {
            VWS_JSON_AddItem(params->json_resp, NULL);

            VWS_JSON_StartObject(params->json_resp);

            if (params->param_type == MHC_REQUEST_PARAM_TYPE_SERVICE_ID)
            {
                VWS_Format_Uint32_Property_To_JSON(params->json_resp,
                   JSON_PAYLOAD_SERVICE_KEY,
                   params->bookings_info_list[booking_index].service_key);
            }
            else if (params->param_type == MHC_REQUEST_PARAM_TYPE_LCN)
            {
                VWS_Format_Uint32_Property_To_JSON(params->json_resp,
                   JSON_PAYLOAD_LCN,
                   params->bookings_info_list[booking_index].lcn);
            }

            /* Convert secs to millisecs while sending response */
            VWS_Format_64Bits_Property_To_JSON(params->json_resp,
               JSON_PAYLOAD_START_TIME,
               (params->bookings_info_list[booking_index].event_start_time * 1000));

            VWS_Format_Uint32_Property_To_JSON(params->json_resp,
               JSON_PAYLOAD_CHANNEL_IDX,
               params->bookings_info_list[booking_index].channel_seq);

            /* 4. id field formation */
            if(OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                        CU_CONTENT_TYPE_PVR, &content_ref,
                        content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
            {
                VWS_Format_String_Property_To_JSON(params->json_resp, JSON_STRING_ID,
                    (const char*)content_identifier);
            }
            /* 5. booking type */
            DPA_JSON_REF_AddEventBookingTypeToJSON(b_type, params->json_resp);
            AddIsSeriesExists(b_type, params->json_resp,crid_id,signup_prop_del);
            /* 6. recording state */
            if (rec_failed)
            {
                 VWS_Format_String_Property_To_JSON(params->json_resp,
                                        JSON_STRING_REC_STATE, JSON_STRING_FAILED);
            }
            else
            {
                DPA_JSON_FillRecordingState(rec_state, params->json_resp);
            }

            /* 7. Reminder state */
            VWS_Format_Bool_Property_To_JSON(params->json_resp,
                                   JSON_STRING_IS_REMINDER, rem_booked);

            VWS_JSON_EndObject(params->json_resp);
            break;
        }
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return SQLITE_OK;
}

  static void AddIsSeriesExists(USHORT booking_type,VWS_JSON_Context_t *json_resp,ULONG crid_id,USHORT signup_prop_del)
{
   if ((booking_type & (DBP_BOOKING_TYPE_SERIES | DBP_BOOKING_TYPE_RECURRING |DBP_BOOKING_TYPE_EXPLICIT))!=0)
    {
        if((crid_id != INVALID_SERIES_ID) && (signup_prop_del == 0))
        {
           VWS_Format_Bool_Property_To_JSON(json_resp, JSON_STRING_IS_SERIES_BOOKING, TRUE);
        }
        else
        {
           VWS_Format_Bool_Property_To_JSON(json_resp, JSON_STRING_IS_SERIES_BOOKING, FALSE);
        }
    }
    else
    {
    VWS_Format_Bool_Property_To_JSON(json_resp, JSON_STRING_IS_SERIES_BOOKING, FALSE);
    }
}

static SYSTEM_STATUS ExecuteServiceSQLQuery(char *sql_stmt,
                                            sqlite3_callback sqlite_clbk,
                                            void *clbk_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
#ifdef ENABLE_IBSI_SUPPORT
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handles = NULL;
#endif /* ENABLE_IBSI_SUPPORT */
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3 *service_db_handle = NULL;

    DP_DECLARE_FUNCTION("ExecuteServiceSQLQuery");
    DP_LOG_FN_ENTRY();

#ifdef ENABLE_IBSI_SUPPORT
    status = DPA_JSON_REF_IBSI_LockAndGetDBHandle( REF_IBSI_HDL_NUM,
                                                   &ser_event_db_handles);

    service_db_handle = ser_event_db_handles ? ser_event_db_handles->db_handle : NULL;
#else
    status = DBC_AcquireDBAccess(PKR_DB_GetDBHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &service_db_handle);
#endif
    if ((status != DP_API_STATUS_OK) &&
        (status != DP_API_STATUS_NEW_DB_HANDLE))
    {
        DP_LOG_ERROR(("Failed in Acquiring service DB Handle !!"));
    }
    else
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                       service_db_handle,
                                       (const char *)sql_stmt,
                                       sqlite_clbk,
                                       (void *)clbk_params,
                                       NULL)))
        {
            DP_LOG_ERROR(("SERVICE REF query : sqlite3_exec failed status[%d] ",
                                        sqlite_status));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            status = DP_API_STATUS_OK;
        }

#ifdef ENABLE_IBSI_SUPPORT
        if(ser_event_db_handles != NULL)
        {
            DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handles);
        }
#else
        status = DBC_ReleaseDBAccess(PKR_DB_GetDBHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DP_LOG_ERROR(("Failed in DBC_ReleaseDBAccess ... status[%d]", status));
        }
#endif /* ENABLE_IBSI_SUPPORT */
    }

    DP_LOG_FN_EXIT(status);
    return status;
}
