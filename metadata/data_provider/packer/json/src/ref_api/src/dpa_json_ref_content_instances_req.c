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
*  File Name           : dpa_json_ref_content_instances_req.c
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
#include "apisienq.h"
#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

/* LPS includes */
#include "lpsapi_common.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "db_client_api.h"
/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_content_instances.h"
#include "dpp_event_api.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "db_dir_cache.h"
#include "dpa_json_ref_ibsi_qc.h"
#endif


#define REF_CI_MAX_QUERY_SIZE                      (2048)
#define MAX_CI_PLANNER_FIELD_QUERY_SIZE            (1024)

/************* Static function declarations **********************************/
static SYSTEM_STATUS ParseContentInstancesPath(
                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                DVB_EVENT_REF *dvb_event_ref);

static SYSTEM_STATUS GetLinearContentInstanceInfo(
                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                DVB_EVENT_REF *dvb_event_ref);


static SYSTEM_STATUS GetPlannerContentInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);

static SYSTEM_STATUS GetChannelInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref);


static SYSTEM_STATUS GetBookingInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref);

static SYSTEM_STATUS GetInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref);

static void ClearBindings(sqlite3_stmt *prep_stmt);

static BOOLEAN IsValidContentInstanceRequest(DPA_JSON_REQUEST_PARAMS *request_params);

static USHORT PrepareContentInstanceSelectQuery(UBYTE *sql_stmt);

static SYSTEM_STATUS AddFilterParamsToContInstSqlQuery(
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, UBYTE *sql_stmt);

static SYSTEM_STATUS FindEvent(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                 DVB_EVENT_REF *dvb_event_ref);

#ifdef ENABLE_IBSI_SUPPORT
static SYSTEM_STATUS GetIBSIInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref);

static SYSTEM_STATUS GetIBSIServiceHandle(REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handle,
                                                DVB_EVENT_REF *dvb_event_ref,ULONG *service_handle);

static SYSTEM_STATUS UpdateContentInstance(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                sqlite3_stmt *event_stmt,
                                                DB_DIR_SEARCH_PARAMS *params,
                                                DB_SEG_INFO *event_seg_info);

static void ReleaseIBSILockedHandle(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info);
#else
static SYSTEM_STATUS BindValuesToSQLQuery(
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, sqlite3_stmt *prepared_stmt,
    USHORT onid,USHORT tsid,USHORT sid,USHORT eid);

static SYSTEM_STATUS GetDVBSIInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref);

#endif
/************* External functions **********************************/

SYSTEM_STATUS DPA_JSON_REF_GetContentInstances(DPA_JSON_REQUEST_PARAMS *request_params)
{
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params = {0};
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetContentInstances"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!IsValidContentInstanceRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("IsValidContentInstanceRequest failed"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    ci_req_params.path = request_params->path;
    ci_req_params.path_length = request_params->path_length;
    ci_req_params.json_resp = &json_resp;

    if(!SYSTEM_STATUS_IS_OK((status =
                DPA_JSON_REF_InitJSONResponse(&json_resp, request_params))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResp failed with with STATUS[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_GetContentInstancesEx(
                                    &ci_req_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("DPA_JSON_REF_GetContentInstancesEx failed STATUS[0x%x]!!", status));
    }
    else
    {
        /* nothing to do */
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp, status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("CI JSON RESPONSE:\n %s",
                        json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_TermJSONResponse failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_GetContentInstancesEx(REF_CONTENT_INSTANCE_REQ_PARAMS *ci_request_params)
{
    REF_CONTENT_INSTANCE_REQ_INFO content_instance_req_info = {{0}};
    content_instance_req_info.params = ci_request_params;
    content_instance_req_info.content_available = 0;
    DVB_EVENT_REF             dvb_event_ref = {0};

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetContentInstancesEx"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!ci_request_params || !ci_request_params->json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid mandatory parameters"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if(!((ci_request_params->path && ci_request_params->path_length && !ci_request_params->content_instance_identifier)
        || (!ci_request_params->path && !ci_request_params->path_length && ci_request_params->content_instance_identifier)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid path or content instance parameters"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if (ci_request_params->content_instance_identifier &&
        ERR_IS_NOTOK(strcpy_s((char *)content_instance_req_info.content_instance,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char *)ci_request_params->content_instance_identifier)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,(" parameters copy failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ParseContentInstancesPath(
                                    &content_instance_req_info,&dvb_event_ref)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseContentInstancesPath failed STATUS[0x%x]!!", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(
        content_instance_req_info.params->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("VWS_JSON_StartObject failed !! STATUS[0x%x]", status));
    }/* this API is getting linear content instance info (DVB://) */
    else if((REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR == content_instance_req_info.req_type ||
            REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT == content_instance_req_info.req_type)&&
            (!SYSTEM_STATUS_IS_OK(status = GetLinearContentInstanceInfo(&content_instance_req_info,&dvb_event_ref))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetLinearContentInstanceInfo failed !! size[0x%x]", status));
    }/* this API is getting linear content instance info (PEL:PVR://) */
    else if((REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_BOOKED == content_instance_req_info.req_type)&&
            (!SYSTEM_STATUS_IS_OK(status = GetPlannerContentInstanceInfo(&content_instance_req_info))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("GetPlannerContentInstanceInfo failed !! size[0x%x]", status));
    }

    /* Closing json object in success case */
    if(status == DP_API_STATUS_OK || status == DP_API_STATUS_NO_DATA)
    {
        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(
                                content_instance_req_info.params->json_resp)))
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("VWS_JSON_EndObject failed !! STATUS[0x%x]", status));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

static SYSTEM_STATUS ParseContentInstancesPath(
                REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG ret_value = 0;
    UBYTE *unesc_cont_id = NULL;
    USHORT unesc_cont_id_len = 0U;
    UBYTE extra_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {(UBYTE)'\0'};
    USHORT num_of_fields = 0;

    DIAG_DECLARE_FUNCTION(("ParseContentInstancesPath"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!strnlen_s((const char *)content_instance_req_info->content_instance,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) &&
        (1 != sscanf((char *)content_instance_req_info->params->path,
        CONTENT_INSTANCES_PATH, content_instance_req_info->content_instance)))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("contentInstanceId not found."));
        content_instance_req_info->req_type = REF_CONTENT_INSTANCE_REQ_TYPE_ALL;
    }
    else if (!(unesc_cont_id_len = strnlen_s(
                                (const char *)content_instance_req_info->content_instance,
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("content instance id is empty."));
    }
    else if (!(unesc_cont_id = (UBYTE *)UnescapeString(
        (UBYTE *)content_instance_req_info->content_instance, &unesc_cont_id_len)))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("UnescapeString failed."));
    }
    else if (ERR_IS_OK(strncmp_s((char *)content_instance_req_info->content_instance,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)REF_DVB_PREFIX,
        REF_DVB_PREFIX_LEN, (int *)&ret_value)) && (!ret_value))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("linear content contentInstance."));
        content_instance_req_info->req_type = REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR;

        num_of_fields = sscanf((char *)content_instance_req_info->content_instance,
                                    CONTENT_INSTANCES_DVB_HEX_PATH, &dvb_event_ref->original_network_id,
                                    &dvb_event_ref->transport_stream_id, &dvb_event_ref->service_id,
                                    &dvb_event_ref->event_id, extra_str);

        if(MAX_NUM_OF_DVB_QUADRUPLICATE_FIELDS != num_of_fields)
        {
            if(content_instance_req_info->params->start_date_time > 0 &&
                (MAX_NUM_OF_DVB_QUADRUPLICATE_FIELDS -1) == num_of_fields)
            {/*event id is not supplied. Attempt to form content instane for current event.*/
                content_instance_req_info->req_type = REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT;
                DIAG_LOG_WARN(g_dp_diag_segment_id,("Event ID is not supplied.\
                             Attempting to form content instance for current event."));
                status = FindEvent(content_instance_req_info,dvb_event_ref);
            }
            else
            {
                /* Return error if content instance id is not in the format dvb://%hx.%hx.%hx;%hx
                This includes the case where there is a non numeric value at the end of content instance
                DP_API_STATUS_NO_DATA is mapped to HTTP_STATUS_CODE_404(Resource Not Found)*/

                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("content_instance id is not in proper format :\
                num_of_fields :[%d], extra_str(can be empty):[%s]", num_of_fields,extra_str));
                status = DP_API_STATUS_NO_DATA;
            }
        }
    }
    /*In case of hybrid planner contentInstance is of format PED:PVR hence the below check*/
    else if ((ERR_IS_OK(strncmp_s((char *)content_instance_req_info->content_instance,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)REF_PEL_PREFIX,
        REF_PEL_PREFIX_LEN, (int *)&ret_value)) && (!ret_value)) ||
        (ERR_IS_OK(strncmp_s((char *)content_instance_req_info->content_instance,
        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char *)REF_PED_PREFIX,
        REF_PEL_PREFIX_LEN, (int *)&ret_value)) && (!ret_value)))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("planner content contentInstance."));
        content_instance_req_info->req_type = REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_BOOKED;
    }
     else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Resource not found."));
        /*DP_API_STATUS_NO_DATA is mapped to HTTP_STATUS_CODE_404(Resource Not Found)*/
        status = DP_API_STATUS_NO_DATA;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetLinearContentInstanceInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                       DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GetLinearContentInstanceInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#if defined(ENABLE_XTV_SUPPORT)
    if (!SYSTEM_STATUS_IS_OK(status = GetBookingInfo(content_instance_req_info,dvb_event_ref)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetBookingInfo failed !! size[0x%x]", status));
#ifdef ENABLE_IBSI_SUPPORT
        ReleaseIBSILockedHandle(content_instance_req_info);
#endif
    }
    else
#endif
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetInstanceInfo(content_instance_req_info,dvb_event_ref)))
        {
          DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetInstanceInfo failed !! size[0x%x]", status));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetChannelInfo(content_instance_req_info,dvb_event_ref)))
        {
          DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetChannelInfo failed !! size[0x%x]", status));
        }
        else
        {
           /* do nothing */
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetChannelInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref)
{
    DPA_JSON_REF_SERVICE_INFO service_info = {0};
    unsigned long long triplet = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetChannelInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    triplet = FORM_TRIPLET(dvb_event_ref->original_network_id,
                           dvb_event_ref->transport_stream_id,
                           dvb_event_ref->service_id);
    service_info.triplet = triplet;
    service_info.json_resp = content_instance_req_info->params->json_resp;
    status = DPA_JSON_REF_ServiceGetInfo(&service_info);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


static SYSTEM_STATUS GetBookingInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref)
{
    DPA_JSON_REF_PLANNER_INFO planner_info = {};
    UBYTE href[DPA_REF_MAX_URI_LEN] = "";
    UBYTE instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    uint32_t old_saved_offset = 0;
    bool old_firstItem = false;
    uint32_t old_depth = 0;

    DIAG_DECLARE_FUNCTION(("GetBookingInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    sprintf((char *)instance_id,
        CONTENT_INSTANCES_DVB_DEC_PATH, dvb_event_ref->original_network_id,
        dvb_event_ref->transport_stream_id, dvb_event_ref->service_id,
        dvb_event_ref->event_id);

    planner_info.booking_id =content_instance_req_info->booking_id;
    planner_info.json_resp = content_instance_req_info->params->json_resp;
    planner_info.instance_id = instance_id;
    planner_info.content_available = 0;
    planner_info.req_type= REF_BOOK_REQUEST_TYPE_CONTENT_INSTANCES;
    planner_info.is_show_item = TRUE;

    /* saving the current offset in json context, as it will
    help to clear the data till this offset in order to avoid
    empty booking json object in case of no data  */
    old_saved_offset = content_instance_req_info->params->json_resp->offset;
    old_firstItem = content_instance_req_info->params->json_resp->firstItem;
    old_depth = content_instance_req_info->params->json_resp->depth;

    if(!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_VALUE_BOOKING)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_AddItem for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(content_instance_req_info->params->json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_StartObject for links failed.."));
    }

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_Planner_GetInfo(&planner_info)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_Planner_GetInfo FAILED."));
    }
    if (planner_info.content_available)
    {
        if(!SYSTEM_STATUS_IS_OK(status =
                        DPA_JSON_REF_UTIL_FormTargetDevices(content_instance_req_info->params->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("TargetDevices not formed..."));
        }

        if(!SYSTEM_STATUS_IS_OK(status =
                    VWS_JSON_AddItem(content_instance_req_info->params->json_resp, JSON_FIELD_LINKS)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_AddItem for links failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(content_instance_req_info->params->json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_StartObject for links failed.."));
        }
        else
        {
            VWS_JSON_URI_Encode((char*)content_instance_req_info->booking_id,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
            FORM_BOOKING_ID_URL(href, encoded_str);
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(content_instance_req_info->params->json_resp,
                REF_JSON_FLD_EVENT_BOOKING, (const char *)href, HTTP_REQ_GET, FALSE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_Link_To_JSON for links failed.."));
            }
            memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            VWS_JSON_URI_Encode((char*)content_instance_req_info->content_instance,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char *)encoded_str);
            FORM_CONTENT_INSTANCE_ID_URL((const char *)href,encoded_str);
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(content_instance_req_info->params->json_resp,
                REF_JSON_FLD_PLANNER_EVENT,(const char *)href, HTTP_REQ_GET, FALSE)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_Format_Link_To_JSON for links failed.."));
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(content_instance_req_info->params->json_resp)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndObject for links failed.."));
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(content_instance_req_info->params->json_resp)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndObject for links failed.."));
            }
        }
    }
    /* As booking data is not found, so clearing the buffer from saved offset to
    existing json offset. Also reseting json buffer offset with old saved offset */
    else if(!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                (content_instance_req_info->params->json_resp, old_saved_offset, old_firstItem,old_depth)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("VWS_JSON_ClearJsonBufferFromOffset for bookings failed.."));
        status = DP_API_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetInstanceInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#ifdef ENABLE_IBSI_SUPPORT
    status = GetIBSIInstanceInfo(content_instance_req_info,dvb_event_ref);
#else
    status = GetDVBSIInstanceInfo(content_instance_req_info,dvb_event_ref);
#endif

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_IBSI_SUPPORT

static void ReleaseIBSILockedHandle(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    sqlite3_stmt *prepared_stmt = NULL;
    sqlite3_stmt **event_stmt_arr = NULL;
    REF_IBSI_PREP_STMTS_HANDLE* event_db_handle = NULL;

    DIAG_DECLARE_FUNCTION(("ReleaseIBSILockedHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT == content_instance_req_info->req_type)
    {
        event_db_handle = (REF_IBSI_PREP_STMTS_HANDLE*)content_instance_req_info->params->stmt_handle;
        event_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(event_db_handle,REF_IBSI_HDL_NUM_DB_EVE,REF_IBSI_HDL_NUM_DB_EVE_QRY_EVE_RID);
        prepared_stmt = event_stmt_arr[content_instance_req_info->params->event_seg_num];

        ClearBindings(prepared_stmt);
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(event_db_handle);
        content_instance_req_info->params->stmt_handle = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static SYSTEM_STATUS GetIBSIInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *prepared_stmt = NULL;
    sqlite3_stmt **event_stmt_arr = NULL;
    REF_IBSI_PREP_STMTS_HANDLE* event_db_handle = NULL;

    DIAG_DECLARE_FUNCTION(("GetIBSIInstanceInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR == content_instance_req_info->req_type)
        {
            status = FindEvent(content_instance_req_info,dvb_event_ref);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("error getting free service,event db handle"));
                break;
            }
        }

        event_db_handle = (REF_IBSI_PREP_STMTS_HANDLE*)content_instance_req_info->params->stmt_handle;
        event_stmt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(event_db_handle,REF_IBSI_HDL_NUM_DB_EVE,REF_IBSI_HDL_NUM_DB_EVE_QRY_EVE_RID);
        prepared_stmt = event_stmt_arr[content_instance_req_info->params->event_seg_num];

        status = DPA_JSON_REF_FillContentInstanceJSONData(
                            content_instance_req_info,
                            prepared_stmt);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in filling row info [0x%x]",status));
        }

        ClearBindings(prepared_stmt);
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(event_db_handle);
        content_instance_req_info->params->stmt_handle = NULL;
    }while(0);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetIBSIServiceHandle(REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handle,
                                                DVB_EVENT_REF *dvb_event_ref,ULONG *service_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt **ser_seq_stmnt_arr = NULL;
    SERVICE_REF serv_ref = {0};

    DIAG_DECLARE_FUNCTION(("GetIBSIServiceHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    ser_seq_stmnt_arr = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handle,REF_IBSI_HDL_NUM_DB_SSQ,REF_IBSI_HDL_NUM_DB_SSQ_QRY_HDL);
    if(!ser_seq_stmnt_arr)
    {/*TODO: attempt to prepare statement.*/
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Service sequence DB not yet available"));
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        serv_ref.original_network_id = dvb_event_ref->original_network_id;
        serv_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
        serv_ref.service_id = dvb_event_ref->service_id;

        status = DPA_JSON_REF_UTIL_GetServiceHandle(ser_seq_stmnt_arr[0],
                                                    serv_ref, service_handle);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS FindEvent(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                 DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    USHORT event_index = 0U,event_seg_count = 0U;
    ULONG service_handle_start = 0U, service_handle_end = 0U;
    ULONG service_handle = 0U;
    USHORT sqlite_status = SQLITE_ERROR;
    sqlite3_stmt **event_seq_stmt = NULL;
    REF_IBSI_PREP_STMTS_HANDLE *ser_event_db_handle = NULL;
    DB_DIR_SEARCH_PARAMS params = {0};
    DB_SEG_INFO event_seg_info = {0};

    DIAG_DECLARE_FUNCTION(("FindEvent"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    status = DPA_JSON_REF_IBSI_LockAndGetDBHandle(
                        REF_IBSI_HDL_NUM,
                        &ser_event_db_handle);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("error getting free service,event db handle"));
        goto Exit;
    }
    /*1. find service handle for the given service tripplet
         from services_seq.Service table
     */
    status = GetIBSIServiceHandle(ser_event_db_handle,dvb_event_ref,
                                &service_handle);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in getting service handle [0x%x]",status));
        goto Exit;
    }

    params.db_type = DIRECTORY_DB_USAGE_TYPE_EVENT_DB;
    if(REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT == content_instance_req_info->req_type)
    {
        params.criteria = DB_DIR_SEARCH_BY_DATE;
        params.search_input = content_instance_req_info->params->start_date_time;
        params.evt_end_time= content_instance_req_info->params->start_date_time + content_instance_req_info->params->duration;
        params.db_seg_num = DB_DIR_SEARCH_ALL_SEGMENTS;
        if (!SYSTEM_STATUS_IS_OK(status = DB_DIR_FindSegment(&params,&event_seg_info)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DB_DIR_FindSegment Failed.[0x%x]",status));
            status = DP_API_STATUS_NO_DATA;
            goto Exit;
        }
        else if(!event_seg_info.downloaded)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("DB not available yet at event index [%d]",event_seg_info.seg_num));
            status = DP_API_STATUS_NO_DATA;
            goto Exit;
        }/*Relying on DB_DIR_FindSegment to return a valid segment number*/
        event_index = event_seg_info.seg_num;
        event_seg_count = ((REF_IBSI_GET_DB_SEG_COUNT(ser_event_db_handle,REF_IBSI_HDL_NUM_DB_EVE) > 0) ?
                          (event_index+1) : 0);
    }
    else if(REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR == content_instance_req_info->req_type)
    {
        event_index = 0;
        event_seg_count = REF_IBSI_GET_DB_SEG_COUNT(ser_event_db_handle,REF_IBSI_HDL_NUM_DB_EVE);
    }

    service_handle_start = (service_handle << 19);
    service_handle_end = (service_handle<<19 | 0x7FFFF);

    event_seq_stmt = REF_IBSI_GET_PREPARED_STATEMENTS(ser_event_db_handle,REF_IBSI_HDL_NUM_DB_EVE,REF_IBSI_HDL_NUM_DB_EVE_QRY_EVE_RID);
    for(;event_index < event_seg_count;event_index++)
    {
        sqlite3_stmt *event_stmt = event_seq_stmt[event_index];

        if(!event_stmt)
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("event statement not yet prepared at index [%d]",event_index));
            status = DP_API_STATUS_NO_DATA;
            continue;
        }

        if (SQLITE_OK != sqlite3_bind_int(event_stmt, 1, service_handle_start))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind 1 at event index[%d]Failed.",event_index));
            ClearBindings(event_stmt);
            break;
        }

        if (SQLITE_OK != sqlite3_bind_int(event_stmt, 2, service_handle_end))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind 2 at event index[%d] Failed.",event_index));
            ClearBindings(event_stmt);
            break;
        }
        if (REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR == content_instance_req_info->req_type &&
            SQLITE_OK != sqlite3_bind_int(event_stmt, 3, dvb_event_ref->event_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind 3 at event index[%d] Failed.",event_index));
            ClearBindings(event_stmt);
            break;
        }

        sqlite_status = sqlite3_step(event_stmt);
        do
        {
            if (sqlite_status == SQLITE_DONE)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("No data Available"));
                status = DP_API_STATUS_NO_DATA;
                break;
            }
            else if (sqlite_status == SQLITE_ROW)
            {
                params.search_input = event_index;
                params.db_seg_num = event_index;
                params.criteria = DB_DIR_SEARCH_BY_SEG_NUM;
                if(SYSTEM_STATUS_IS_OK(status = UpdateContentInstance(content_instance_req_info,
                                      event_stmt,
                                      &params,
                                      &event_seg_info)))
                {
                    break;
                }
            }
            else
            {
                /* Aborted due to other SQLite errors. */
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed "));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            sqlite_status = sqlite3_step(event_stmt);
        } while (sqlite_status != SQLITE_DONE);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("event [%d,%d] found in event table[%d]",
                                               service_handle,dvb_event_ref->event_id,event_index));
            content_instance_req_info->params->stmt_handle = (void*)ser_event_db_handle;
            break;
        }
        else
        {
            ClearBindings(event_stmt);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_ContentInstanceExecSQLQuery error status[0x%x]",status));
            if(DP_API_STATUS_NO_DATA != status)
                break;
        }
    }
Exit:
    if(!SYSTEM_STATUS_IS_OK(status) && ser_event_db_handle)
    {
        DPA_JSON_REF_IBSI_ReleaseLockedDBHandle(ser_event_db_handle);
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS UpdateContentInstance(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                sqlite3_stmt *event_stmt,
                                                DB_DIR_SEARCH_PARAMS *params,
                                                DB_SEG_INFO *event_seg_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    sqlite_int64 row_id = 0;
    ULONG end_time = 0U,start_time = 0U, duration = 0U,event_id;
    UBYTE event_id_str[DPA_TEMP_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION(("UpdateContentInstance"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    row_id = sqlite3_column_int(event_stmt, EVENT_COL_IDX_MY_ROW_ID);
    event_id = (ULONG)sqlite3_column_int(event_stmt, EVENT_COL_IDX_E_EVENT_ID);
    duration = sqlite3_column_int(event_stmt, EVENT_COL_IDX_E_DURATION);
    end_time = (row_id & 524287) + event_seg_info->seg_start_time;
    start_time = end_time - duration;

    if(REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR == content_instance_req_info->req_type &&
        SYSTEM_STATUS_IS_OK(status = DB_DIR_FindSegment(params,event_seg_info)))
    {
        end_time = (row_id & 524287) + event_seg_info->seg_start_time;
        start_time = end_time - duration;
        content_instance_req_info->params->start_date_time = event_seg_info->seg_start_time;
        content_instance_req_info->params->event_seg_num = event_seg_info->seg_num;
        status = DP_API_STATUS_OK;
    }
    else if (REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT == content_instance_req_info->req_type &&
             content_instance_req_info->params->start_date_time <= end_time &&
             content_instance_req_info->params->start_date_time >= start_time)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("row id [%llu], event start time [%lu], current time[%lu], event end time[%lu]",
        row_id,start_time,content_instance_req_info->params->start_date_time,end_time));

        sprintf((char*) event_id_str, ";%hx", event_id);
        strncat_s((char*)content_instance_req_info->content_instance,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                  (const char*)event_id_str,strnlen_s((const char*)event_id_str,DPA_TEMP_STRING_LENGTH_32B));
        /*it is assumed that params.content_instance is MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN long max.*/
        strncat_s((char*)content_instance_req_info->params->content_instance_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                  (const char*)event_id_str,strnlen_s((const char*)event_id_str,DPA_TEMP_STRING_LENGTH_32B));

        content_instance_req_info->params->start_date_time = event_seg_info->seg_start_time;
        content_instance_req_info->params->event_seg_num = event_seg_info->seg_num;
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            ("updated content instance url [%s]",
            content_instance_req_info->content_instance));
        status = DP_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,
            ("skipping event [%lu] for request type [%d]",event_id,content_instance_req_info->req_type));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#else

static SYSTEM_STATUS FindEvent(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                 DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SERVICE_REF service_ref = {0};
    UBYTE extra_str[DPA_TEMP_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION(("FindEvent"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    service_ref.original_network_id = dvb_event_ref->original_network_id;
    service_ref.service_id = dvb_event_ref->service_id;
    service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
    if(!SYSTEM_STATUS_IS_OK(status = DPPEvent_API_GetEventIDFromStartTimeServRef(service_ref,
                                                                    content_instance_req_info->params->start_date_time,
                                                                    &dvb_event_ref->event_id)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPPEvent_API_GetEventIDFromStartTimeServRef error [0x%x]",status));
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        sprintf((char*) extra_str, ";%hx", dvb_event_ref->event_id);
        strncat_s((char*)content_instance_req_info->content_instance,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                  (const char*)extra_str,strnlen_s((const char*)extra_str,DPA_TEMP_STRING_LENGTH_32B));
        /*it is assumed that params.content_instance is MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN long max.*/
        strncat_s((char*)content_instance_req_info->params->content_instance_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                  (const char*)extra_str,strnlen_s((const char*)extra_str,DPA_TEMP_STRING_LENGTH_32B));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
static SYSTEM_STATUS GetDVBSIInstanceInfo(
                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                        DVB_EVENT_REF *dvb_event_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    REF_CONTENT_PREP_STMT_HANDLES *ref_cont_prep_stmt_handle = NULL;
    sqlite3_stmt *prepared_stmt = NULL;
    USHORT db_idx = 0;
    SHORT handle_index = REF_INVALID_HANDLE;

    DIAG_DECLARE_FUNCTION(("GetDVBSIInstanceInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    if (DP_API_STATUS_OK != DPA_JSON_REF_LockAndGetFreeDBHandle(
        REF_CONTENT_DB_HANDLE, (void **)&ref_cont_prep_stmt_handle, &handle_index))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]", handle_index));
    }

    for(; db_idx < REF_MAX_NUM_DB_DAYS; db_idx++)
    {
        if (REF_IS_HANDLE_NOT_VALID(handle_index))
        {
            prepared_stmt = (sqlite3_stmt *)DPA_JSON_REF_PrepareNewContentQuery(
                REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_INSTANCE, db_idx);
        }
        else
        {
            prepared_stmt =
            ref_cont_prep_stmt_handle[handle_index].ref_cont_prep_stmt_list[
                        REF_PREP_STMT_IDX_GET_CONTENT_FOR_CONTENT_INSTANCE + db_idx];
        }
        if (!prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(!SYSTEM_STATUS_IS_OK (status = BindValuesToSQLQuery(
                                        content_instance_req_info, prepared_stmt,
                                        dvb_event_ref->original_network_id,
                                        dvb_event_ref->transport_stream_id,
                                        dvb_event_ref->service_id,
                                        dvb_event_ref->event_id)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                            ("Error in BindValuesToSQLQuery : %x ",status));
        }
        else if(!SYSTEM_STATUS_IS_OK (status =
            DPA_JSON_REF_ContentInstanceExecSQLQuery(
                        content_instance_req_info, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error in ExecSQLQuery : STATUS[%x] DBIDX[%d] ",status, db_idx));
        }

        ClearBindings(prepared_stmt);
        if (REF_IS_HANDLE_NOT_VALID(handle_index))
        {
            DPA_JSON_REF_ReleasePreparedQuery(prepared_stmt);
        }

        if (content_instance_req_info->content_available)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("Found record.. breaking loop "));
            break;
        }
    }

    if ((!REF_IS_HANDLE_NOT_VALID(handle_index)) && (DP_API_STATUS_OK !=
        DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_CONTENT_DB_HANDLE, handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindValuesToSQLQuery(
    REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, sqlite3_stmt *prepared_stmt,
    USHORT onid,USHORT tsid,USHORT sid,USHORT eid)
{
    unsigned long long triplet = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("BindValuesToSQLQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    triplet = FORM_TRIPLET(onid, tsid, sid);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Bindvalues [%lld, %d]", triplet, eid));

    if (SQLITE_OK != sqlite3_bind_int64(prepared_stmt, 1, triplet))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("BindValueGetCountOnlySrvId: Bind index[1] Failed."));
    }
    else if (SQLITE_OK != sqlite3_bind_int(prepared_stmt, 2, eid))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("BindValueGetCountOnlySrvId: Bind index[2] Failed."));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#endif

static void ClearBindings(sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}

static BOOLEAN IsValidContentInstanceRequest(DPA_JSON_REQUEST_PARAMS *request_params)
{
    int ret_value = 0;
    BOOLEAN is_valid = FALSE;

    if(request_params && request_params->path && (request_params->path_length > 0)
        && request_params->response_callback && request_params->user_data &&
         (ERR_IS_OK(strncmp_s((const char *) request_params->method,
         HTTP_REQUEST_METHOD_LENGTH, (const char*) HTTP_REQ_GET,
         HTTP_REQUEST_METHOD_LENGTH, &ret_value)) && (!ret_value)))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

static SYSTEM_STATUS GetPlannerContentInstanceInfo(
                       REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info)
{
    sqlite3_callback sqlite_clbk = DPA_JSON_REF_PlannerContInstInfoClbk;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE *sql_stmt = NULL;
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("GetPlannerContentInstanceInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!(sql_stmt = (UBYTE*)DPA_JSON_Malloc(REF_CI_MAX_QUERY_SIZE)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_Malloc failed !! size[%d]", REF_CI_MAX_QUERY_SIZE));
    }
    else if (0 == (query_count = PrepareContentInstanceSelectQuery(sql_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("PrepareContentInstanceSelectQuery failed.."));
    }
    else if (DP_API_STATUS_OK != (status = AddFilterParamsToContInstSqlQuery(
                                content_instance_req_info, (sql_stmt + query_count))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
              ("AddFilterParamsToContInstSqlQuery failed.."));
    }
    else if (DP_API_STATUS_OK != (status = DPA_JSON_REF_Planner_ExecuteQuery(sql_stmt,
                                 sqlite_clbk, (void *)content_instance_req_info)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
                  ("DPA_JSON_REF_Planner_ExecuteQuery failed.."));
    }
    else
    {
        if(!content_instance_req_info->content_available)
        {
            status = DP_API_STATUS_NO_DATA;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Data not available"));
        }
    }

    DPA_JSON_Free(sql_stmt);
    sql_stmt = NULL;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

static USHORT PrepareContentInstanceSelectQuery(UBYTE *sql_stmt)
{
    static USHORT query_count = 0;
    static UBYTE sql_stmt_fields[MAX_CI_PLANNER_FIELD_QUERY_SIZE] = {"\0"};

    if ( !sql_stmt_fields[0] )
    {
        query_count += sprintf((char*)sql_stmt_fields, "SELECT ");
        /* This select field index should be in sync with Clbk function switch case */

        /* PrgId to form uri */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), "%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));
        /* Title to form title */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
        /* CntId to form scheduleInstance */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENTID));
        /* strategy remind flag to form type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
        /* PDL download event to form type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));
        /* strategy record flag to form type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));
        /* ESTime to form Event start time */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
        /* LPPos to form last played position */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_POSITION));
        /* Dur to form duration */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));
        /* rec duration*/
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_DURATION));
        /* IsLinked to form isLinked */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_FLAGS_IS_LINKED));
        /* ExpTme to form assetExpiration */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
        /* YoR to form production year */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_YEAROFRELEASE));
        /* StrRat for star rating */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STAR_RATING));
        /* AudLng for audio languages */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_AUDIO_LANGUAGE));
        /* AudTyp for audio type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_AUDIO_TYPE));
        /* EvRsTp for video format */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE));
        /* SubLng for subtitle language */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SUBTITLE_LANGUAGE));
        /* Credit for credits (actor/director etc) */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CREDIT));
        /* Synps for short synopsis */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SYNOPSIS));
        /* ExtInf for long synopsis */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXTENDED_INFO));
        /* ParRat for parental rating */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PARENTAL_RATING));
        /* SsnNum for season number */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SEASON_NUMBER));
        /* EpiNum for episode number */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EPISODE_NUMBER));
        /* SGenre for  sub genres */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SUBGENRE));
        /* Genre for genres */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_GENRE));
        /* Cathup for catchup availability */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CATCHUP_AVAILABILITY));
        /* IsOPPV for OPPV availability */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV));
        /* IsIPPV for IPPV availability */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV));
        /* IsStrm for streamability */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_STREAMABLE));
        /* IsSidld for sideloadability */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SIDELOADABLE));
        /* CntFlg for content flag */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_FLAG));
       /* ManRec for manual recording */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_MANUAL_RECORD));
       /* 'Viewed' for checking whether event is viewed or not */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_VIEWED));
        /* BType for booking type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));
        /* EvtRef for marking the booking schema start */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF));
        /* Failed to form BookingState as FAILED */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
        /* RcBoSt for record booking status */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));
        /* CPSt for content status */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));
        /* RecRsn for record failure reason */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_REASON));
        /* InsId to form scheduleInstance, */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       ( const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID));
        /* BSTime for booking start time */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
       (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));
        /* 'IsKeep' for checking whether event is locked or not */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
            (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_KEEP_FLAG));
        /* channel name */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CHANNEL_NAME));
        /* ChNum for LCN */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CHANNEL_NUMBER));
        /* SrvTy for channel type */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERVICE_TYPE));
        /*MediaInfo for MediaUrl*/
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_MEDIA));
        /*Series ID of this event (SrsId)*/
        query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s",
        (const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

        /* Adding table name to sql query */
        query_count += sprintf((char*)(sql_stmt_fields + query_count),
                                " FROM %s ", (const char*)PLANNER_TABLE_NAME);
    }
    strncpy((char*)sql_stmt, (const char*)sql_stmt_fields, query_count);

    return query_count;
}

static SYSTEM_STATUS AddFilterParamsToContInstSqlQuery(
         REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    STATUS cu_status = ERROR;
    ULONG  prog_id = 0;

    DIAG_DECLARE_FUNCTION(("AddFilterParamsToContInstSqlQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    cu_status = CU_GetContentReference((UBYTE *)(content_instance_req_info->content_instance),
                CU_GET_REF_TYPE_PROGRAM_ID, (void *)&prog_id, sizeof(prog_id));

    if ((OK == cu_status)&&(0 != prog_id))
    {
        sprintf((char *)sql_stmt, "WHERE prgid = %d", (int)prog_id);
        status = DP_API_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("FORMED SQL QUERY : %s", sql_stmt));
    }
    else
    {
       DIAG_LOG_ERROR(g_dp_diag_segment_id,("CU_GetContentReference failed to get prog_id status : %x ", cu_status));
       status = DP_API_STATUS_NO_DATA;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

