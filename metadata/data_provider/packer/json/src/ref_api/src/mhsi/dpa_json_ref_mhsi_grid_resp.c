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
*  File Name           : dpa_json_ref_mhsi_grid_resp.c
*  Author              : Murali Mohan
*
*  Description         :  This file provides the json response of grid query using MHSI core apis
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"

#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Nvram */
#include "memcfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"


/* Data Provider includes*/
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_channels.h"
#include "dpa_json_ref_content_instances.h"
#include "dpa_json_ref_grid.h"
#include "dpa_json_ref_common.h"

/**************************************defines ********************************************/
#define JSON_PVR_FIELD_MAX_LENGTH   (64)
#define EXTENDED_DATA_LENGTH        (255)
#define MAX_EVENTS_PER_SERVICES     255


/************************************************* Static function declarations ***********************************************/
static SYSTEM_STATUS AllocateMemeoryForGridEvents(UBYTE             in_services,
                                                                    UBYTE             in_events,
                                                                    GRID_WINDOW_RESP  *grid_resp);

static void FreeMemoryOfGridEvents(UBYTE            in_services,
                                                 UBYTE            in_events,
                                                 GRID_WINDOW_RESP *grid_resp);

static SYSTEM_STATUS GetMHSIGridInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                              VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FillMHSIEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                  GRID_WINDOW_RESP *grid_resp,
                                                  VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                       VWS_JSON_Context_t *json_resp);

static void FillEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                               PROGRAM_EVENT_INFO *event_info,
                               VWS_JSON_Context_t *json_resp);

/*********************************************** Global function definitions ************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetChannelScheduleInfo(REF_CHANNELS_REQUEST_PARAMS *channels_req_params,
                                                                        REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                                                        sqlite3_stmt *prepared_stmt,VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status                = DP_API_STATUS_NOT_OK;
    SQLITE3_STATUS sqlite_status        = SQLITE_ERROR;
    USHORT no_of_items_in_result        = 0;
    NDS_TIME nds_time                   = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetChannelScheduleInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!channels_req_params || !content_instance_req_info || !prepared_stmt || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("invalid input parameters"));
        status =  DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (content_instance_req_info->params->start_date_time == 0)
    {
        if (OK == APIGetUtcNdsCurrentTime(&nds_time))
        {
            content_instance_req_info->params->start_date_time = MJD_TO_EPOCH(nds_time.mjd) + nds_time.mutc;
        }
        else
        {
            goto Exit;
        }
    }

    if (content_instance_req_info->params->duration== 0)
    {
        content_instance_req_info->params->duration = REF_GRID_TIME_MAX_LIMIT_DEFAULT_VALUE;
    }

    VWS_JSON_StartObject(json_resp);
    VWS_JSON_AddItem(json_resp, JSON_REF_FLD_CHANNELS);
    VWS_JSON_StartArray(json_resp);

    sqlite_status = sqlite3_step(prepared_stmt);

    do
    {
        if (sqlite_status == SQLITE_DONE)
        {
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Channels SQL Done : No data Available"));
           status = DP_API_STATUS_NO_DATA;
           break;
        }
        else if (sqlite_status == SQLITE_ROW)
        {
            VWS_JSON_AddItem(json_resp, NULL);
            no_of_items_in_result++;

            if (DP_API_STATUS_OK != (status = DPA_JSON_REF_GetJsonDataForChannelsRequest(
               channels_req_params, prepared_stmt, json_resp)))
            {
               DIAG_LOG_ERROR(g_dp_diag_segment_id,
                   ("Error from SQL Step callback STATUS[0x%x]", status));
               break;
            }
            else
            {
                /* Channel event information filling part from MHSI */
                memset_s(content_instance_req_info->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                snprintf((char *)content_instance_req_info->channel_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (const char *)channels_req_params->channel_id);
                if(channels_req_params->query_locator_info.events_limit == MAX_EITPF_EVENTS)
                {
                    /* Channel event information filling part from EitPF */
                    GetEitPFEventInfo(content_instance_req_info, json_resp);
                }
                else
                {
                    /* Channel event information filling part from MHSI */
                    GetMHSIGridInfo(content_instance_req_info, json_resp);
                }
                VWS_JSON_EndObject(json_resp);
            }
        }
        else
        {
           /* Aborted due to other SQLite errors. */
           DIAG_LOG_ERROR(g_dp_diag_segment_id,
               ("Error from SQL Step callback : Step Failed sql_status[%d] ",sqlite_status));
           status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
           break;
        }
        sqlite_status = sqlite3_step(prepared_stmt);

    } while (sqlite_status != SQLITE_DONE);

    if(status == DP_API_STATUS_OK
        && !channels_req_params->query_locator_info.is_total_items_query)
    {
        if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_ALL)
        {
            VWS_JSON_EndArray(json_resp);

            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL,channels_req_params->query_locator_info.total_items);

            /* Add locator details */
            if(channels_req_params->query_locator_info.total_items > 0)
            {
                DPA_JSON_REF_AddLocatorDetails(json_resp,
                    &channels_req_params->query_locator_info, no_of_items_in_result);
                DPA_JSON_REF_AddLinkDetails(json_resp,
                    &channels_req_params->query_locator_info,
                    channels_req_params->url_query_params,
                    no_of_items_in_result);
            }
            VWS_JSON_EndObject(json_resp);
        }
        else if (channels_req_params->req_type == REF_CHANNEL_REQUEST_TYPE_SINGLE)
        {
            VWS_JSON_EndArray(json_resp);
            /* Append count & total at the end of response */
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
            VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL, no_of_items_in_result);
            /* Add the self link details */
            DPA_JSON_REF_AddLinkDetails(json_resp,
                    &channels_req_params->query_locator_info,
                    channels_req_params->url_query_params,
                    no_of_items_in_result);
            VWS_JSON_EndObject(json_resp);
        }
    }

    DPA_JSON_REF_UTIL_ClearBindings(prepared_stmt);

Exit:
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetMHSIGridInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                               VWS_JSON_Context_t *json_resp)
{
    UBYTE               grid_flag   = 0;
    GRID_WINDOW_REQ     grid_req    = {0};
    GRID_WINDOW_RESP    grid_resp   = {0};
    SERVICE_REF         serv_ref    = {0};
    TAG                 request_handle = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time                   = {0};

    DIAG_DECLARE_FUNCTION(("GetMHSIGridInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered GetMHSIGridInfo"));

    VWS_JSON_AddItem(json_resp, "schedule");
    VWS_JSON_StartArray(json_resp);

    do
    {
        grid_flag                       = (UBYTE)(GRID_FLAG_IN_BAND | GRID_FLAG_SYNC);

        ConvertTimeStampToNdsTime(content_instance_req_info->params->start_date_time, &nds_time);

        grid_req.start_date_time        = nds_time;
        grid_req.window_duration        = content_instance_req_info->params->duration;

        grid_req.include_current_event  = SI_PRESENT_EVENT;
        grid_req.flag                   = INCLUDE_CRID_INFO;
        grid_resp.max_title_length      = EXTENDED_DATA_LENGTH;
        grid_resp.max_synopsis_length   = EXTENDED_DATA_LENGTH;
        grid_resp.num_services          = 1;
        grid_resp.no_of_events          = MAX_EVENTS_PER_SERVICES;

        status = AllocateMemeoryForGridEvents(grid_resp.num_services,
                                              grid_resp.no_of_events,
                                              &grid_resp);
        if(DP_API_STATUS_OK != status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Memory allocation is failed for grid event info filling"));
            break;
        }

        sscanf((const char *)content_instance_req_info->channel_id, "dvb://%hx.%hx.%hx", &(serv_ref.original_network_id),
                                             &(serv_ref.transport_stream_id),
                                             &(serv_ref.service_id));

        grid_resp.grid_resp_serv->serv_ref = serv_ref;
        status = APISchGridWindowEventsRequest(grid_flag, &grid_req,
                                               &request_handle, &grid_resp);
        if(OK != status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("APISchGridWindowEventsRequest() failed"));

            break;
        }

        FillMHSIEventInfo(content_instance_req_info, &grid_resp, json_resp);

    }while(0);

    FreeMemoryOfGridEvents(grid_resp.num_services,
                           grid_resp.no_of_events,
                           &grid_resp);

    VWS_JSON_EndArray(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS FillMHSIEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info, GRID_WINDOW_RESP *grid_resp, VWS_JSON_Context_t *json_resp)
{
    USHORT index = 0;
    UBYTE  temp_str[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    struct tm  ts = {0};

    DIAG_DECLARE_FUNCTION(("FillMHSIEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered FillMHSIEventInfo"));

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("No Of Events %d for service", grid_resp->grid_resp_serv->no_of_events));

    for (index= 0; index< grid_resp->grid_resp_serv->no_of_events; ++index)
    {
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);

        memset_s(content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        snprintf((char *)content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
            "%s;%hx",content_instance_req_info->channel_id,grid_resp->grid_resp_serv->p_grid_event[index].event_id);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENTINSTANCE);
        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_SOURCE, (const char *)REF_JSON_VALUE_SOURCE);

        memset_s(temp_str, JSON_PVR_FIELD_MAX_LENGTH, 0, JSON_PVR_FIELD_MAX_LENGTH);
        APIConvertNdsTimeToAnsiTime(&grid_resp->grid_resp_serv->p_grid_event[index].start_date_time, &ts);
        (void)strftime((char*)temp_str, JSON_PVR_FIELD_MAX_LENGTH, "%Y-%m-%dT%H:%M:%SZ", &ts);

        VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_STARTDATETIME, (const char *)temp_str);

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
            REF_JSON_FLD_DURATION, grid_resp->grid_resp_serv->p_grid_event[index].event_duration);

        VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_TITLE, (const char *)grid_resp->grid_resp_serv->p_grid_event[index].event_title, CONVERSION_TYPE_DVB_STRING_TO_JSON);

        /* synopsis of event */
        VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_SYNOPSIS);
        VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
        VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
            (const char *)REF_JSON_FLD_SHORT, (const char *)grid_resp->grid_resp_serv->p_grid_event[index].synopsis, CONVERSION_TYPE_DVB_STRING_TO_JSON);
        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);

        VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
        /*content object json formation */

        VWS_JSON_EndObject(json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS AllocateMemeoryForGridEvents(UBYTE             in_services,
                                                                    UBYTE             in_events,
                                                                    GRID_WINDOW_RESP  *grid_resp)
{
    UBYTE service_number = 0;
    UBYTE array_count = 0;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("AllocateMemeoryForGridEvents"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("AllocateMemeoryForGridEvents"));

    grid_resp->grid_resp_serv = (GRID_SERVICE_INFO *)DPA_JSON_Malloc(sizeof(GRID_SERVICE_INFO) * in_services);
    if(NULL != grid_resp->grid_resp_serv)
    {
        memset_s(grid_resp->grid_resp_serv, (sizeof(GRID_SERVICE_INFO) * in_services), 0, (sizeof(GRID_SERVICE_INFO) * in_services));
        /* This loop is to allocate memory as per no.of services */
        for(service_number = 0; service_number < in_services; service_number++)
        {
            grid_resp->grid_resp_serv[service_number].p_grid_event = (GRID_EVENT_INFO *)DPA_JSON_Malloc(sizeof(GRID_EVENT_INFO) * in_events);
            if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event)
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                     ("AllocateMemeoryForGridEvents memory allocation failed"));
                status = DP_API_STATUS_NOT_OK;
                break;
            }
            memset_s(grid_resp->grid_resp_serv[service_number].p_grid_event,
                     (sizeof(GRID_EVENT_INFO) * in_events),
                     0,
                     (sizeof(GRID_EVENT_INFO) * in_events));

            /* This loop is to allocate memory as per no. of events per service */
            for(array_count = 0; array_count < in_events; array_count++)
            {
                /* Memory allocation for event crid information */
                grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info = (CRID_INFO *)DPA_JSON_Malloc(sizeof(CRID_INFO));
                if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info)
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                         ("AllocateMemeoryForGridEvents memory allocation failed"));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                memset_s(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info,
                         sizeof(CRID_INFO),
                         0,
                         sizeof(CRID_INFO));

                /* Memory allocation for event title */
                grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title = (UBYTE *)DPA_JSON_Malloc(grid_resp->max_title_length);
                if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title)
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                         ("AllocateMemeoryForGridEvents memory allocation failed"));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                memset_s(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title,
                         grid_resp->max_title_length,
                         0,
                         grid_resp->max_title_length);

                /* Memory allocation for event synopsis */
                grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis = (UBYTE *)DPA_JSON_Malloc(grid_resp->max_synopsis_length);
                if(NULL == grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis)
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,
                         ("AllocateMemeoryForGridEvents memory allocation failed"));
                    status = DP_API_STATUS_NOT_OK;
                    break;
                }
                memset_s(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis, grid_resp->max_synopsis_length, 0,
                         grid_resp->max_synopsis_length);
            }
            if(DP_API_STATUS_OK != status)
            {
                break;
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
             ("AllocateMemeoryForGridEvents memory allocation failed"));
        status = DP_API_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return(status);
}

static void FreeMemoryOfGridEvents(UBYTE            in_services,
                                                 UBYTE            in_events,
                                                 GRID_WINDOW_RESP *grid_resp)
{
    UBYTE service_number = 0;
    UBYTE array_count = 0;

    DIAG_DECLARE_FUNCTION(("AllocateMemeoryForGridEvents"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
         ("FreeMemoryOfGridEvents memory allocation entered"));

    if(NULL != grid_resp->grid_resp_serv)
    {
        for(service_number = 0; service_number < in_services; service_number++)
        {
            if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event)
            {
                for(array_count = 0; array_count < in_events; array_count++)
                {
                    if(NULL != (grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title))
                    {
                        DPA_JSON_Free(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title);
                        grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_title = NULL;
                    }

                    if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info)
                    {
                        DPA_JSON_Free(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info);
                        grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].event_crid_info = NULL;
                    }

                    if(NULL != grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis)
                    {
                        DPA_JSON_Free(grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis);
                        grid_resp->grid_resp_serv[service_number].p_grid_event[array_count].synopsis = NULL;
                    }
                }
                DPA_JSON_Free(grid_resp->grid_resp_serv[service_number].p_grid_event);
                grid_resp->grid_resp_serv[service_number].p_grid_event = NULL;
            }
        }
        DPA_JSON_Free(grid_resp->grid_resp_serv);
        grid_resp->grid_resp_serv = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

static SYSTEM_STATUS GetEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                                       VWS_JSON_Context_t *json_resp)
{
    PROGRAM_EVENT_INFO program_event_info   = {0};
    SERVICE_REF srv_ref                     = {0};
    STATUS api_status                       = ERROR;
    UBYTE present_following                 = 0;
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;
    NDS_TIME nds_time                       = {0};

    DIAG_DECLARE_FUNCTION(("GetEitPFEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered GetEitPFEventInfo"));

    VWS_JSON_AddItem(json_resp, "schedule");
    VWS_JSON_StartArray(json_resp);
    do
    {
        sscanf((const char *)content_instance_req_info->channel_id, "dvb://%hx.%hx.%hx", &(srv_ref.original_network_id),
               &(srv_ref.transport_stream_id), &(srv_ref.service_id));
        /* current event */
        api_status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&srv_ref, present_following, &program_event_info);
        if(OK != api_status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                          ("ENGAPIDvbEimGetDVBEitPFProgramEventInfo() failed"));
            break;
        }
        FillEitPFEventInfo(content_instance_req_info, &program_event_info, json_resp);
        /* future event */
        present_following = 1;
        memset_s(&program_event_info, sizeof(PROGRAM_EVENT_INFO), 0, sizeof(PROGRAM_EVENT_INFO));
        api_status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&srv_ref, present_following, &program_event_info);
        if(OK != api_status)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                          ("ENGAPIDvbEimGetDVBEitPFProgramEventInfo() failed"));
            break;
        }
        FillEitPFEventInfo(content_instance_req_info, &program_event_info, json_resp);
    }while(0);

    VWS_JSON_EndArray(json_resp);

    if(api_status == OK)
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static void FillEitPFEventInfo(REF_CONTENT_INSTANCE_REQ_INFO *content_instance_req_info,
                               PROGRAM_EVENT_INFO *event_info,
                               VWS_JSON_Context_t *json_resp)
{
    UBYTE temp_str[JSON_PVR_FIELD_MAX_LENGTH] = {0};
    struct tm ts = {0};
    NDS_TIME pf_time = {0};

    DIAG_DECLARE_FUNCTION(("FillEitPFEventInfo"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("Entered FillEitPFEventInfo"));

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);

    memset_s(content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    snprintf((char *)content_instance_req_info->content_instance, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
             "%s;%hx",content_instance_req_info->channel_id,event_info->event_id);

    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance);
    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENTINSTANCE);
    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_SOURCE, (const char *)REF_JSON_VALUE_SOURCE);

    memset_s(temp_str, JSON_PVR_FIELD_MAX_LENGTH, 0, JSON_PVR_FIELD_MAX_LENGTH);

    APIAnsiTimeTypeToNdsTime(&event_info->event_startTime, &pf_time);
    APIConvertNdsTimeToAnsiTime(&pf_time, &ts);
    (void)strftime((char*)temp_str, JSON_PVR_FIELD_MAX_LENGTH, "%Y-%m-%dT%H:%M:%SZ", &ts);

    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_STARTDATETIME, (const char *)temp_str);

    /* content object json formation start*/
    VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_CONTENT);
    VWS_JSON_StartObject(content_instance_req_info->params->json_resp);

    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_ID, (const char *)content_instance_req_info->content_instance);

    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_RESOURCE, (const char *)REF_JSON_VALUE_CONTENT);

    VWS_Format_String_Property_To_JSON(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_CONTENTTYPE, (const char *)REF_JSON_VALUE_STANDALONE);

    VWS_Format_Uint32_Property_To_JSON(content_instance_req_info->params->json_resp,
        REF_JSON_FLD_DURATION, event_info->event_duration);

    VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_TITLE, (const char *)event_info->event_name, CONVERSION_TYPE_DVB_STRING_TO_JSON);

    /* synopsis of event */
    VWS_JSON_AddItem(content_instance_req_info->params->json_resp, REF_JSON_FLD_SYNOPSIS);
    VWS_JSON_StartObject(content_instance_req_info->params->json_resp);
    VWS_Handle_Conversions(content_instance_req_info->params->json_resp,
        (const char *)REF_JSON_FLD_SHORT, (const char *)event_info->event_synopsis, CONVERSION_TYPE_DVB_STRING_TO_JSON);
    VWS_JSON_EndObject(content_instance_req_info->params->json_resp);

    VWS_JSON_EndObject(content_instance_req_info->params->json_resp);
    /*content object json formation end */

    VWS_JSON_EndObject(json_resp);

}

