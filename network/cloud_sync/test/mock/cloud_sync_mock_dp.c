#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include "systemtime.h"
#include "systemlang.h"
#include "memman_api.h"

#include "diag_log.h"

/* CMCF Includes */
#include "system_common.h"

#include "dpa_json.h"
#include "vws_json.h"
#include "dpa_json_ref_common.h"
#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "dp_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "dpp_service_api.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vws_test_util.h"
#include "dp_query.h"
#include "vws_mem.h"
#include "dp_mem.h"

#define DOWNLOAD_ID "5c9b4e4c4a5d5a0c026fb7e6"

static uint32_t f_num_of_enteries = 0;
static uint32_t f_num_of_deleted_enteries = 0;
DIAG_LOG_uiSegmentId_t  g_dp_diag_segment_id;

SYSTEM_STATUS DPPService_API_GetServiceKeyByLCN( USHORT pseudo_ch,
                                                   char *service_key)
{
    /* returning a dummy service key */
    strcpy_s(service_key, 4, "201");
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetServiceKeyByDVBRef(_in_ DVB_EVENT_REF *event_ref,
                                                   _out_ char *service_key)
{
    /* returning a dummy service key */
    strcpy_s(service_key, 4, "301");
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                                    _out_ DBP_CONTENT_RESULT *content_result)
{
    unsigned long i =0;
    int loop_idx = 0;
    unsigned long *j = content_request->content_req_prop.prop_id_list;

    for(i=0;i<content_request->content_req_prop.num_props;i++)
    {
        switch(j[i])
        {
            case EMD_PLANNER_PROP_EVENT_START_TIME:
                *content_result->content_res_props[i].integer_value = 543293000;
                continue;
            case EMD_PLANNER_PROP_CHANNEL_NUMBER:
                *content_result->content_res_props[i].integer_value = 201;
                continue;
            case EMD_PLANNER_PROP_DURATION:
                *content_result->content_res_props[i].integer_value = 2700000;
                continue;
            case EMD_PLANNER_PROP_RECORD_BOOKING_STATUS:
                *content_result->content_res_props[i].integer_value = 5;
                continue;
            case EMD_PLANNER_PROP_BOOKING_TYPE:
                *content_result->content_res_props[i].integer_value = 1;
                continue;
            case EMD_PLANNER_PROP_CONTENT_STATUS:
                *content_result->content_res_props[i].integer_value = 2;
                continue;
            case EMD_PLANNER_PROP_RECORD_REASON:
                *content_result->content_res_props[i].integer_value = 0;
                continue;
            case EMD_PLANNER_PROP_DOWNLOAD_ID:
                /* request for download Id */
                for (; loop_idx < f_num_of_enteries; loop_idx++)
                {
                    strcpy(content_result->content_res_props[loop_idx].char_value.char_value, DOWNLOAD_ID);
                }
                continue;
            default:
                break;
        }
    }
    return DP_API_STATUS_OK;
}

UBYTE *DP_DB_GetPropertyName(DBP_DB_TYPE db_type, ULONG prop)
{
   if ((PVRDB_DB_TYPE_DELETED == db_type) &&
       (prop == EMD_DELETED_PROP_DOWNLOAD_ID))
   {
        return "DwldId";
   }
   else
   {
       return (NULL);
   }
}
SYSTEM_STATUS DBP_GetContentCountEx(_in_ DBP_CONTENT_REQUEST_RESULT *req_res)
{
    req_res->result->total_available_results = f_num_of_enteries;
    return (SYSTEM_STATUS_OK);
}

SYSTEM_STATUS DBP_SetContentCountEx(uint32_t count)
{
    f_num_of_enteries = count;
    return (SYSTEM_STATUS_OK);
}

SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DBC_PLANNER_RegisterClientInterest(
                        DBC_CLIENT_HANDLE client_handle,
                        uint8_t num_props,
                        uint32_t*  interested_props)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DBP_UpdateContent(_in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ ULONG num_of_contents)
{
    return DP_API_STATUS_OK;

}



SYSTEM_STATUS DBP_DeleteContentEx(_in_ DBP_CONTENT_REQUEST *req)
{
    f_num_of_deleted_enteries++;
    return DP_API_STATUS_OK;
}


uint32_t DBP_GetDeletedCount()
{
    return (f_num_of_deleted_enteries);
}

