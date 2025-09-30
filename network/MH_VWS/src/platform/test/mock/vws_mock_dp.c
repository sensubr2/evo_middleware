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
//#include "service_log.h"
#include "service_internal.h"
#include "dpp_service_api.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vws_test_util.h"
#include "dp_query.h"
#include "vws_mem.h"
#include "dp_mem.h"

#include "servicequery.h"

static MEMMAN_API_MemoryPoolHandle*  f_json_mem_pool = NULL;
static DBC_CLIENT_HANDLE f_dbs_client_handle;
DIAG_LOG_uiSegmentId_t  g_dp_diag_segment_id;
static BOOLEAN is_future_mock;
static SYSTEM_STATUS f_DPA_JSON_REF_GetContentInstancesEx_status = DP_API_STATUS_OK;
static SYSTEM_STATUS f_DBP_GetContentPropertiesEx_status = DP_API_STATUS_OK;
static DBP_CONTENT_REQUEST_RESULT *f_DBP_GetContentPropertiesEx_req_res = NULL;
static ULONG transcode_status = 1;
static SYSTEM_STATUS f_DPPEvent_API_GetEventIDFromStartTimeServRef_status = DP_API_STATUS_OK;
BOOLEAN g_locked_chn_post_status = false;

void Mock_Set_DP_Return_Value(VWS_MOCK_DP_API_VALUE api, void* value)
{
    if(value)
    {
        switch(api)
        {
            case VWS_MOCK_DP_DPA_JSON_REF_GETCONTENTINSTANCESEX_STATUS:
                f_DPA_JSON_REF_GetContentInstancesEx_status = *((SYSTEM_STATUS*)value);
                break;
            case VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_STATUS:
                f_DBP_GetContentPropertiesEx_status = *((SYSTEM_STATUS*)value);
                break;
            case VWS_MOCK_DP_DBP_GETCONTENTPROPERTIES_EX_RESULT:
                f_DBP_GetContentPropertiesEx_req_res = (DBP_CONTENT_REQUEST_RESULT*)value;
            case VWS_MOCK_DP_DPPEVENT_API_GETEVENTIDFROMSTARTTIMESERVREF_STATUS:
                f_DPPEvent_API_GetEventIDFromStartTimeServRef_status = *((SYSTEM_STATUS*)value);
        }
    }
}

SYSTEM_STATUS DPA_JSON_GetList(DPA_JSON_REQUEST_PARAMS *in_request_params)
{
	return DP_API_STATUS_OK;
}

void * DPA_JSON_Malloc(ULONG size)
{
    void * new_memory = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    if(NULL == (new_memory = MEMMAN_API_AllocStaticP(
                                f_json_mem_pool, (uint32_t)size)))
    {
        printf("FATAL !!!! Malloc FAILED for %d Bytes",size);
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        printf("Malloc for %d Bytes, Pointer: 0x%08X",size, new_memory);
    }

    return new_memory;
}

SYSTEM_STATUS DPA_JSON_Free(void * pointer)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    if(pointer != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK( MEMMAN_API_FreeStaticP(f_json_mem_pool,
             pointer)))
        {
            printf("MEMMAN_API_FreeStaticP failed "
                "with return_status 0x%08X", status);
            status = DP_API_STATUS_NOT_OK;
        }
    }

    return status;
}

SYSTEM_STATUS DBS_API_CommitList(
                    DBC_CLIENT_HANDLE   client_handle,
                    void *              service_list,
                    DBS_DB_TYPE         db_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    return status;
}

SYSTEM_STATUS DBS_API_DisableAllEITScheduleInfo(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    return status;
}

SYSTEM_STATUS DBS_API_EnableAllEITScheduleInfo(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    return status;
}

DBC_CLIENT_HANDLE DBSAdapter_GetClientHandle(void)
{
    return f_dbs_client_handle;
}

SYSTEM_STATUS DPPEvent_API_GetEventIDFromStartTimeServRef(SERVICE_REF serv_ref, uint32_t event_start_time,
                                                                        USHORT* event_id)
{
    return f_DPPEvent_API_GetEventIDFromStartTimeServRef_status;
}

SYSTEM_STATUS DPPService_API_GetLCNListFromServiceTripletStringList(_in_ UBYTE **dvb_service_list,
                                                                    _in_ USHORT service_list_count,
                                                                    _out_ USHORT * lcn_list)
{
    return DP_API_STATUS_OK;
}


SYSTEM_STATUS DPPEvent_API_GetEventLocFromContentInstanceID(_out_ DVB_EVENT_REF *event_ref, _in_ UBYTE  *content_id,
                                                                        _in_ UBYTE  *instance_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_FrameUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_content_id, UBYTE *p_uri,
                                 UBYTE *p_external_uri, USHORT *p_external_uri_len)
{
   if((p_external_uri != NULL) && (p_external_uri_len != NULL))
   {
       /* <pps root path>/<household id>/<content id>/bookmarks/<bookmark id> */
       strcpy(p_external_uri,"pps/households/123/PEL:PVE://4/bookmarks/23");
       *p_external_uri_len = strlen("pps/households/123/PEL:PVE://4/bookmarks/23");
       return DP_API_STATUS_OK;
   }

   return DP_API_STATUS_INVALID_PARAMETER;
 }

SYSTEM_STATUS DPA_JSON_ExtractUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_external_uri,
                                   UBYTE *p_uri, UBYTE *p_uri_len)
{
   if((p_uri != NULL) && (p_uri_len != NULL))
   {
       strcpy(p_uri,"23");
       *p_uri_len = strlen("23");
       return DP_API_STATUS_OK;
   }

   return DP_API_STATUS_INVALID_PARAMETER;
}
DPPEvent_API_GetSchEventInfoByEventID(DVB_EVENT_REF dvb_evt_ref, GRID_EVENT_INFO *event_info,int synopsis_max_size,int event_name_len)
{
 return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceID(char * service_id,USHORT * pseudo_ch)
{
    ULONG network_id = 0;
    ULONG ts_id = 0;
    ULONG svc_id = 0;

    if (g_locked_chn_post_status)
    {
      sscanf((const char *)service_id, "dvb://%x.%x.%x",(unsigned int *)&(network_id), (unsigned int *)&(ts_id), (unsigned int *)&(svc_id));
      *pseudo_ch = (USHORT) svc_id;
    }
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetDVBRefBySerivceKey(ULONG service_key, DVB_EVENT_REF *event_ref)
{
    event_ref->original_network_id = 0;
    event_ref->transport_stream_id = 0;
    event_ref->service_id = 0;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPService_API_GetServiceIDByLCN(USHORT pseudo_ch,
                                               char* service_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPPVR_API_GetLocatedProgramInfo(DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, ULONG prog_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfo(DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    return DP_API_STATUS_OK;
}
SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfo(DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_GetDBTypeFromInstanceID(ULONG instance_id, SHORT *db_type)
{
    return DP_API_STATUS_OK;
}

#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS DPA_JSON_REF_Transcode_Planner_GetInfo(DPA_JSON_REF_TRANSCODE_PLANNER_INFO *planner_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_GetTranscodeStateFromTranscodeID(ULONG transcode_id, ULONG *trans_status)
{
    *trans_status = transcode_status;
    transcode_status++;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_GetTranscodeProfileFromInstanceID(ULONG instance_id, ULONG *profile_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_GetSeriesTranscodeInfo(
                                            DPA_JSON_REF_TRANSCODE_PLANNER_INFO *planner_info)
{
    return DP_API_STATUS_OK;
}
#endif

SYSTEM_STATUS DPA_JSON_REF_UTIL_FormTargetDevices(VWS_JSON_Context_t *json_resp)
{
    return DP_API_STATUS_OK;
}

void DPA_JSON_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                   const UBYTE **name, USHORT *name_len,
                                   const UBYTE **value, USHORT *value_len)
{
   *name_len = 0;
   *value_len = 0;

   for (; ((*offset) < query_len) && query[*offset]=='&'; (*offset)++); /* skip & */

   *name = query + (*offset);
   for (; (*offset) < query_len && query[*offset] && query[*offset] != '=' && query[*offset] != '&'; (*offset)++, (*name_len)++);

   if (query[*offset] == '=')
   {
      (*offset)++;
      *value = query + (*offset);
      for (; ((*offset) < query_len) && query[*offset] && query[*offset] != '&'; (*offset)++, (*value_len)++);
   }
   else
   {
      (*offset)++;
      *value = 0;
   }
}

/* Set the future event mock status for IsFutureEvent call */
void DPPEvent_API_setFutureEvent(BOOLEAN is_future)
{
    is_future_mock = is_future;
}

/* Returns the future event status by reading the value set by calling DPPEvent_API_setFutureEvent */
SYSTEM_STATUS DPPEvent_API_IsFutureEvent(_in_ UBYTE * content_id, _out_ BOOLEAN *is_future_event)
{
    *is_future_event = is_future_mock;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_GetContentInstancesEx(REF_CONTENT_INSTANCE_REQ_PARAMS *ci_request_params)
{
    switch(f_DPA_JSON_REF_GetContentInstancesEx_status)
    {
        case DP_API_STATUS_OK :
        case DP_API_STATUS_NO_DATA:
            /* proper json object is expected in case of success */
            if(ci_request_params && ci_request_params->json_resp )
            {
                VWS_JSON_StartObject(ci_request_params->json_resp);
                VWS_JSON_EndObject(ci_request_params->json_resp);
            }
            break;
        default :
            { /* Do Nothing */ }
    }

    return f_DPA_JSON_REF_GetContentInstancesEx_status;
}

SYSTEM_STATUS DBP_GetContentPropertiesEx(_in_out_ DP_CONTENT_REQUEST_RESULT *req_res)
{
    if(f_DBP_GetContentPropertiesEx_req_res && req_res)
    {
        *req_res = *f_DBP_GetContentPropertiesEx_req_res;
        printf("mock:DBP_GetContentPropertiesEx: value [%d]\n",req_res->result->content_res_props->integer_value);
    }

    return f_DBP_GetContentPropertiesEx_status;
}

SYSTEM_STATUS DPA_JSON_REF_Planner_GetRecordState(DPA_JSON_REF_PLANNER_REC_STATE *rec_state)
{
    static DBP_BOOKING_STATUS  booking_status = DBP_BOOKING_STATUS_ILLEGAL;

    booking_status = (booking_status == DBP_BOOKING_STATUS_ILLEGAL?DBP_BOOKING_STATUS_BOOKED:\
                        (booking_status == DBP_BOOKING_STATUS_BOOKED?DBP_BOOKING_STATUS_IN_PROGRESS:DBP_BOOKING_STATUS_ENDED));
    rec_state->booking_status = booking_status;
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_ServiceGetInfo(DPA_JSON_REF_SERVICE_INFO *service_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfoForValidation(
                                            DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    planner_info->content_available = 1;

    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfoForValidation(
                                            DPA_JSON_REF_PLANNER_INFO *planner_info)
{
    planner_info->content_available = 1;

    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_Signup_GetInfoForValidation(
                                        DPA_JSON_REF_SIGNUP_INFO *signup_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_GetUSBContentList(DPA_JSON_REQUEST_PARAMS *request_params,
                                         VWS_JSON_Context_t *json_resp)
{
    return DP_API_STATUS_OK;
}

DVR_SYSTEM_MODE DBP_GetCurrentSystemMode(void)
{
    return DVR_SYSTEM_MODE_PVR;
}

DVR_SYSTEM_MODE DBP_GetCurrentDVRSystemMode(void)
{
    return DVR_SYSTEM_MODE_PVR;
}

void DP_Memory_PrintStats(MEMORY_STATISTICS *memory_statistics)
{
}

SYSTEM_STATUS DPPEvent_API_GetEventLocFromServiceIDStartTime(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref)
{
  return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                                    _out_ DBP_CONTENT_RESULT *content_result)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_InsertDeletedContent(_in_ DBP_CONTENT_ELEMENT *content_element)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBP_DeleteContentEx(_in_ DBP_CONTENT_REQUEST *req)
{
    return DP_API_STATUS_OK;
}

STATUS ENGAPIServiceQueryGetEPGServiceList(_in_out_ EPG_SERVICE_LIST *serv_list,
                                                    _out_ EPG_SERVICE_LIST_STATUS *list_status,
                                                    _in_ LIST_SORT_CRITERIA *criteria)
{
    return OK;
}

STATUS ENGAPIServiceQueryAddService(_in_ UBYTE list_id,
        _in_ USHORT service_index, _in_ LOCATOR *locator,
        _in_ SERVICE_CHANNEL_NUM channel_number)
{
    return OK;
}

STATUS ENGAPIServiceQueryAddAllService(_in_ UBYTE list_id)
{
    return OK;
}

STATUS ENGAPIServiceQueryCommitEPGServiceList(_in_ UBYTE list_category,
        _in_ USHORT oper_mask)
{
    return OK;
}

STATUS ENGAPIServiceQueryDestroyEPGServiceList(_in_ UBYTE list_id)
{
    return OK;
}

BOOLEAN ENGAPIServiceQueryFindService(_in_ LOCATOR locator,
        _in_ UBYTE list_id, _out_ USHORT *service_index)
{
    return TRUE;
}

STATUS ENGAPIServiceQueryRemoveServiceAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    return OK;
}

STATUS ENGAPIServiceQueryRemoveAllService(_in_ UBYTE list_id)
{
    return OK;
}

