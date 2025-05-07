/*****************************************************************************
 *  Copyright (c) 2001       : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : XTV Core
 *  Task/Module Name    : DVBSI: EIT Scheduler access
 *  File Name           : EITSC_NQ.c
 *  Author              : Chris Power
 *  Originated          : 27/6/01
 *
 *  Description         :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.37  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* CMCF Includes */
#ifdef ENABLE_MHSI_SUPPORT
#include "system_common.h"
#include "stdbool.h"
#endif


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apidbm.h"
#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi.h"
#include "apimhsi_search.h"
#endif
#ifdef CDB_USED
#include "apicdb.h"
#endif
#include "api_event_property.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "eitscan.h"
#include "eitsc.h"

#include "crcommon.h"
#ifdef CDB_USED
#include "cdb.h"
#endif /* CDB_USED */


#include "rtc.h"
#include "crsmain.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#if defined(ENABLE_EITDB_SUPPORT) || defined(ENABLE_MHSI_SUPPORT)
#include "eitdb_norm.h"
#endif

#include "si_nq.h"
#include "dvb.h"
#include "eitevent.h"
#include "coretask.h"
#include "oob.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "cal_sienq.h"
#include "cal_common.h"
#include "nwplbsi.h"
#include "null_cons_desc.h"

#define CATCHUP_MASK (0x10)
#define RESTART_MASK (0x40)
#ifdef IP_CMDC_SI_CLIENT
static void PrintFinalGridResp(GRID_WINDOW_RESP *grid_resp);
#endif

#ifdef ENABLE_OOB_SUPPORT


static STATUS SendOIGSIExtendedEventInfoExCRIDReq(DVB_EVENT_REF *event_ref, CRID_INFO  *crid_info);

static STATUS SendOIGSIGridInfoRequest(GENRE_SCH_GRID_EVENT *p_grid_event,
        UBYTE max_size,
        UBYTE *num_events_in_response,
        SERVICE_REF *service_reference,
        BOOLEAN present_following);

static STATUS SendOIGSIExtendedEventInfoRequest(EXTENDED_EVENT_INFO *p_event_info,
        SERVICE_REF *service_ref,
        USHORT event_id);

static STATUS SendOIGSIExtendedEventInfoExReq(GENRE_SCH_GRID_EVENT *p_event_info,
        DVB_EVENT_REF *dvb_event_ref,
        UBYTE max_size);

static STATUS SemsSendOIGSIExtendedEventInfoExReq(GRID_EVENT_INFO *p_event_info,
        DVB_EVENT_REF *dvb_event_ref);

static STATUS SendOIGSIOnDemandEventListRequest(GENRE_SCH_GRID_LIST *p_grid_list,
        UBYTE *max_events,
        USHORT flags,
        USHORT filter_bouquet_id,
        UBYTE filter_content,
        NDS_TIME *loc_start_date_time,
        SERVICE_REF *loc_service_ref,
        UBYTE *p_loc_title);

static STATUS SendOIGSIGridWindowRequest(UBYTE synch_flag,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        MEMORY_TAG *grid_window_resp_tag,
        USHORT *si_req_id,
        void *grid_window_callback);


static STATUS OobGridWindowCallback(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);



static STATUS CopyOigGridResp(GRID_WINDOW_RESP *grid_resp, MEMORY_TAG resp_tag, USHORT info_req_flag, NDS_TIME start_date_time,
        ULONG window_duration);



#endif /*ENABLE_OOB_SUPPORT*/

#if defined(DVB_EXTENDED_INFO_SUPPORT) && defined(ENABLE_MHSI_SUPPORT)
static STATUS MHSI_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search);

extern STATUS FormatExtendedEventInfo(MHSI_API_EXT_EVENT_INFO *mhsi_event_info,
                               USHORT *max_size,
                               UBYTE *event_description);
#endif

#if defined ENABLE_OOB_SUPPORT|| defined IP_CMDC_SI_CLIENT
#define MAX_NUM_ASYNC_REQUESTS                      (30)
#define SI_REQ_MAX_IDENTIFIER_VALUE                 (32767)

/*CQ1273560: IPTV window size changes */
#define MAX_HOUR 7

/*  Session Structure to store the Asynchronous Service Information(SI) Request details */
typedef struct async_si_session
{
    BOOLEAN in_use; /* Identifies if session is used */
    UBYTE flag; /* Input bitmask indicating whether request supports asynch/synch and Inband/OOB */
    USHORT info_req_flag; /* flag indicating if we need to copy synopsis, crid info in the resposonse or not */
    USHORT si_req_id; /* Request identifier  to identify request*/
    MEMORY_TAG resp_tag; /* Mamory Tag for response */
    /*CQ1273560: IPTV Window size changes */
    MEMORY_TAG total_resp_tag; /* Memory tag for aggregating the responses */
    UBYTE include_current_event;
    NDS_TIME start_date_time; /*start date and time for the request */
    ULONG window_duration; /* window duration of the request in secs  */
}ASYNC_SI_SESSION;

ASYNC_SI_SESSION asynch_si_obj_list[MAX_NUM_ASYNC_REQUESTS];

OS_EVENT *si_async_sem;

static STATUS RequestAsyncSiSessionObject(ASYNC_SI_SESSION **asynch_si_req_obj);
static void SetDefaultValuesAsynSiSessionObj(ASYNC_SI_SESSION *async_si_session_obj,
        UBYTE grid_flags,
        USHORT si_req_id,
        GRID_WINDOW_REQ *grid_req);

static STATUS ReleaseAsyncSiSessionObject(ASYNC_SI_SESSION *asynch_si_req_obj);

static STATUS CopyGridWindowResp(USHORT async_si_req_id, GRID_WINDOW_RESP *grid_resp);

static STATUS GetAsyncSiSessionObjByReqId(USHORT async_si_req_id, ASYNC_SI_SESSION **asynch_si_session);


static STATUS GetOobGridWindowEvents(
        UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        MEMORY_TAG *grid_window_resp_tag,
        USHORT *si_req_id,
        const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
        void *grid_window_callback);

static STATUS  ProcessGridWindowOOBEvents(
        UBYTE grid_flags,
        TAG *request_handle,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        CAL_GRID_WINDOW_SERV_LIST *req_serv_list);

STATUS SchGridWindowEventsRequest(UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        TAG *request_handle,
        GRID_WINDOW_RESP *grid_resp);

static void Cal_CheckIfOobGridQueryRequired(GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
        BOOLEAN *oob_query_required);

STATUS Cal_GridWindowCallback(STATUS cal_status,
        USHORT cal_req_id);

extern STATUS Cal_ReleaseCalSessionObjById(USHORT cal_req_id);

static STATUS Cal_SchCancelGridWindowEventsRequest(UBYTE flag, TAG *request_handle);

void AsyncSIInitialise(void);
static void InitializeAsyncSiSessionObjects(void);

#endif


static STATUS ProcessGridWindowInBandEvents(UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp);


static STATUS CheckGroupOfEvent(UBYTE *extended_info,ULONG group_id ,GROUP_TYPE group_type);
STATUS GetDataInExInfobyEventId(EIT_NORM_DATA_HEADER *norm_data_header,
        DATA_IN_EX_INFO  *data_in_ex_info,
        USHORT event_id);
STATUS GetInterDataInExInfobyEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        DATA_IN_EX_INFO *data_in_ex_info,
        USHORT event_id);
STATUS GetDataInExInfo(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT offset,
        DATA_IN_EX_INFO  *data_in_ex_info);

STATUS GetInterDataInExInfo(DATA_IN_EX_INFO *data_in_ex_info,
        EIT_NORM_INTERMEDIATE *event,
        EIT_INTERMEDIATE_DATA_HEADER *inter_header
        );
void DataInExInfo(UBYTE *extended_info, DATA_IN_EX_INFO  *data_in_ex_info);

STATUS DVBSI_SchEventServiceGroup(SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events,
        BOOLEAN use_on_demand_requests);

#ifdef EPG_INFO_BITS
STATUS ProcessSchEpgInformation(SERVICE_REF *service_reference,    USHORT event_id,   UBYTE *epg_info ,UBYTE epg_info_length );
STATUS GetEpgInformationByEventId(EIT_NORM_DATA_HEADER *norm_data_header,UBYTE *epg_info, USHORT event_id ,UBYTE epg_info_length);
STATUS GetInterEpgInformationByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,UBYTE *epg_info, USHORT event_id ,UBYTE epg_info_length);
#endif
#ifdef OPPV_IDENTIFIER
STATUS ProcessSchContentIdentifier (SERVICE_REF *service_ref,USHORT event_id, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier);
STATUS GetContentIdentifier(EIT_NORM_DATA_HEADER *norm_data_header,CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier,USHORT event_id);
STATUS GetInterContentIdentifier(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_id);
#endif

#ifndef STORE_EITSC_ONLY_IN_CDB
#ifdef ENABLE_EITDB_SUPPORT
/*Declaration for EITDB support functions*/
STATUS GetEITDBInBandEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        UBYTE event_pf,BOOLEAN fetch_all_events,BOOLEAN include_end_time,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_id_list);

STATUS GetEITDBInBandAllEvents(EITDB_WINDOW_REQ  *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_id_list);

void FindEITDBInBandEventInEventList(EITDB_EVENT_SEARCH_LIST *search_event_list,
        ULONG no_of_events, ULONG *total_num_events);

STATUS GetEITDBEventInfoByEventId(void *event_id,EITDB_EVENT_INFO *event_info);

static STATUS GetEITDBInBandEvent(DB_ACCESS_CONTROL *access,SERVICE_REF *service_reference,UBYTE present_following,
        NDS_TIME *request_start_time,ULONG *event_duration,
        USHORT *event_id,USHORT *event_offset_index,BOOLEAN first_event);

static STATUS GetEITDBInBandEventByOffset(DB_ACCESS_CONTROL *access,SERVICE_REF *service_reference,
                                          USHORT event_offset_idx,USHORT start_event_mjd,USHORT *event_id);
#endif
#endif

STATUS ProcessSchGetEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size);


STATUS ProcessSchGetEventInfoByEventIdCache(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info,
        BOOLEAN monitor_type,
        TIME_STAMP event_start_time,
        ULONG event_duration);

static STATUS ProcessSchSeriesIdentifier(DVB_EVENT_REF dvb_event_ref,
        CRID_INFO *crid_info);

#ifndef CORE_DISABLE_DVBSI

static STATUS ProcessSchFirstEventInfo(SERVICE_REF service_ref,ULONG event_start_time,
        CR_EVENT_DATA* event_data);

static STATUS ProcessSchNextEventInfo(CR_EVENT_DATA* event_data);

static STATUS ProcessExtendedInfo(DVB_EVENT_REF dvb_event_ref, DATA_IN_EX_INFO *data_in_ex_info);

#endif
static STATUS ProcessSchEventRepeatInfo(const DVB_EVENT_REF *event_ref, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info);

static STATUS ProcessSchGetExtendedEventInfo(SERVICE_REF *service_reference,
        USHORT event_id,
        EXTENDED_EVENT_INFO *event_info);

/* Extern functions */
#ifdef DVB_EXTENDED_INFO_SUPPORT
extern STATUS ProcessExtendedEventPFInformation(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_extended_description, XCONNECTION xconnection, USHORT *max_size);
#endif

extern void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE byte2,
        USHORT *out_short);
extern void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2,
        UBYTE in_byte3, UBYTE byte4,
        ULONG *out_long);
#if defined (STORE_EITSC_ONLY_IN_CDB)
extern EITSC_FLASH_ACCESS EitScGetFlashState(void);
#endif

#ifndef CORE_DISABLE_DVBSI

static STATUS GetInBandEvent(SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        BOOLEAN first_event);

static STATUS GetGridWindowInBandEvent(
        SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_name_len,
        UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        BOOLEAN first_event,
        USHORT info_req_flag);

static STATUS ProcessGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties);
static STATUS ExtractEventPropertyFromNorm(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property);
static STATUS ExtractEventPropertyFromInter(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property);
#ifdef IP_CMDC_SI_CLIENT
static STATUS ExtractEventPropertyFromCalInband(DVB_EVENT_REF event, EVENT_PROPERTY *event_property);
#endif
static STATUS ProcessGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties);
static STATUS ExtractEventPropertyFromNorm(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property);
static STATUS ExtractEventPropertyFromInter(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property);
#endif

/*CQ1273560: IPTV window size changes */
#ifdef ENABLE_OOB_SUPPORT
static STATUS AllocateTotalRespMemory(MEMORY_TAG *total_resp_tag,GRID_WINDOW_RESP *grid_resp);
static STATUS OobPartialGridWindowCallback(OOB_STATUS oob_status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);
static ASYNC_SI_SESSION* GetAsyncSessionObjectByRequestID(OOB_REQ_ID oob_req_id);
static void CopyEventsFromRespToTotalResp(ASYNC_SI_SESSION *async_session,
        BOOLEAN *total_response_received);
static void ReleaseGridMemory(MEMORY_TAG *resp_tag);
static void CopyEventInfo(GRID_EV *total_grid_event, GRID_EV *grid_event);

#endif

USHORT serv_count = 0;
#define MIN(a,b)((a) < (b) ? (a) : (b))

#ifdef IP_CMDC_SI_CLIENT
static USHORT cal_count = 0;
#endif

/* This flag will be reset in get first service when we start with DVB again. */
#ifdef IP_CMDC_SI_CLIENT
BOOLEAN inCalServicesRegion = FALSE;
static STATUS CheckCridInfoInCAL(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
static STATUS GetCALService(SERVICE_REF *service_ref);
static STATUS CALGetNextService(SERVICE_REF *service_ref);
static STATUS CALGetServiceRefByIndex(SERVICE_REF *service_ref, USHORT indx);
extern STATUS CheckModeByFEType(FRONTEND_TYPE frontend );
#endif

/******************************************************************************
 *
 *  Function Name : LimitServiceCount
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG LimitServiceCount(ULONG required_num_of_services,
        ULONG num_of_services_in_resp)
{
    ULONG ret_num_of_services = num_of_services_in_resp;

    if(num_of_services_in_resp > required_num_of_services)
    {
        ret_num_of_services = required_num_of_services;
    }

    return ret_num_of_services;
}

/******************************************************************************
 *
 *  Function Name : LimitEventCount
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG LimitEventCount(ULONG required_num_of_events,
        ULONG num_of_events_in_resp)
{
    ULONG ret_num_of_events = num_of_events_in_resp;

    if(num_of_events_in_resp > required_num_of_events)
    {
        ret_num_of_events = required_num_of_events;
    }

    return ret_num_of_events;
}



/*******************************************************************************
 *
 *  Function Name : APISchGetEventInfoByTime
 *  Description   : This function will enquire on the schedule database and
 *                : return information about the requested service for the
 *                : requested time (in grid_event).  The responce will contain
 *                : information about a single event.
 *
 *                : NOTE:
 *                :     This function should not be used in new EPG
 *                :     developments, rather use APISchEventServiceGroup()
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *
 *  Changes       : grid_event
 *                :     - holds event information
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByTime(const SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event)
{
    STATUS status;
    UBYTE max_events = 1;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGetEventInfoByTime", "Called by task %03lu", CORE_GET_TASK_ID));

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISchGetEventInfoByTime", "S:%u D:%u T:%u", service_reference->service_id, grid_event->event_start_day, grid_event->event_start_time));

    status = APISchEventServiceGroup((SERVICE_REF*)service_reference,
            present_following,
            max_size,
            grid_event,
            &max_events,
            TRUE);

    if((status == OK) && (max_events != 1))
    {
        status = ERROR;
    }

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISchGetEventInfoByTime", "Status: %u", status));

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGetEventInfoByTime", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#if defined (ENABLE_MHSI_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : GetMHSIEventInformation
 *  Description   : This function will enquire on the schedule database and
 *                : return information about the requested service for the
 *                : requested time (in grid_event).  If the request is performed
 *                : OOB then the responce will have up to num_events in the
 *                : grid_event array filled, if the request is serviced form
 *                : the STB cache the grid_event will have one element filled.
 *                : The number of actual responses in the grid_event array
 *                : filled will be passed back to the calling function in the
 *                : num_events parameter. This is the internal Core interface to
 *                : this functionality.
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *                : UBYTE *num_events
 *                :     - number of elements in grid_event
 *                : BOOLEAN use_on_demand_requests
 *                :     - FALSE - look in cached schedule only
 *                :     - TRUE  - look in cached schedule first and if not found
 *                :               then send request to OIG
 *
 *  Changes       : grid_event
 *                :     - holds event information
 *                : num_events
 *                :     - holds actual of elements in grid_event array used
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetMHSIEventInformation(SERVICE_REF *service_reference,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_DATE_TIME event_date_time;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EVENT_INFO* event_info = NULL;
    USHORT event_index = 0;
    STATUS status = NOT_OK;

    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
    input_criteria.criteria.event_date_time = &event_date_time;

    event_date_time.start_date_time =
        MHSI_CONVERT_TO_EPOCH(grid_event->event_start_day, grid_event->event_start_time);
    event_date_time.service_ref.service_id = service_reference->service_id;
    event_date_time.service_ref.ts_id = service_reference->transport_stream_id;
    event_date_time.service_ref.network_id = service_reference->original_network_id;

    event_date_time.num_of_events = *num_events;

    event_info = (MHSI_API_EVENT_INFO*)PseudoMalloc(((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

    if(NULL != event_info)
    {
        output_event.elem.event_info = event_info;
        /* ULive01144387 - Series link icon is seen for events which is not a series event
           after tuning from series event service to non series event service */
        memset(event_info, 0, ((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

        mhsi_status = MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            *num_events = 0;
            status = WARN_NOT_AVAILABLE;
        }
        else
        {
            *num_events = output_event.num_of_results;

            for(event_index = 0; event_index < (output_event.num_of_results); event_index++)
            {
                grid_event[event_index].event_start_day =
                    (USHORT) MHSI_EPOCH_TO_MJD(event_info[event_index].start_date_time);
                grid_event[event_index].event_start_time =
                    MHSI_EPOCH_TO_SEC(event_info[event_index].start_date_time);
                grid_event[event_index].event_id = event_info[event_index].event_id;
                grid_event[event_index].event_genre = event_info[event_index].content_nibbles;
                grid_event[event_index].event_content = event_info[event_index].user_nibbles;
                grid_event[event_index].event_duration = event_info[event_index].duration;
                grid_event[event_index].event_rating = event_info[event_index].event_rating;

                if(grid_event[event_index].event_name != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            grid_event[event_index].event_name,
                            (UBYTE*)(event_info[event_index].event_name),
                            event_info[event_index].event_name_length,
                            max_size);
                }
            }
            status  = OK;
        }
        PseudoFree(event_info);
    }
    return(status);
}
#endif /* (ENABLE_MHSI_SUPPORT) */

/*******************************************************************************
 *
 *  Function Name : DVBSI_SchEventServiceGroup
 *  Description   : This function will enquire on the schedule database and
 *                : return information about the requested service for the
 *                : requested time (in grid_event).  If the request is performed
 *                : OOB then the responce will have up to num_events in the
 *                : grid_event array filled, if the request is serviced form
 *                : the STB cache the grid_event will have one element filled.
 *                : The number of actual responses in the grid_event array
 *                : filled will be passed back to the calling function in the
 *                : num_events parameter. This is the internal Core interface to
 *                : this functionality.
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *                : UBYTE *num_events
 *                :     - number of elements in grid_event
 *                : BOOLEAN use_on_demand_requests
 *                :     - FALSE - look in cached schedule only
 *                :     - TRUE  - look in cached schedule first and if not found
 *                :               then send request to OIG
 *
 *  Changes       : grid_event
 *                :     - holds event information
 *                : num_events
 *                :     - holds actual of elements in grid_event array used
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DVBSI_SchEventServiceGroup(SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events,
        BOOLEAN use_on_demand_requests)

{
#if (!defined (ENABLE_MHSI_SUPPORT)) && (!defined (STORE_EITSC_ONLY_IN_CDB))
    UBYTE event_pf = present_following;
    UBYTE total_events_retrieved = 0;
    UBYTE events_retrieved = 0;
    UBYTE first_event = (UBYTE)TRUE;
    USHORT event_index = 0;
    GENRE_SCH_GRID_EVENT    *p_grid_event = grid_event;
#endif
#if (defined(ENABLE_MHSI_SUPPORT) || defined(STORE_EITSC_ONLY_IN_CDB))
    USHORT                  req_start_day = 0;
    ULONG                   req_start_time = 0;
    UBYTE                   temp_num_events = 1;
    GENRE_SCH_GRID_EVENT    temp_grid_event = {0};
#endif

    NDS_TIME                temp_time;
    STATUS status = NOT_OK;

#if defined (ENABLE_MHSI_SUPPORT)
    use_on_demand_requests = use_on_demand_requests;

    if((service_reference) && (num_events) && (grid_event) && (*num_events > 0))
    {
        req_start_day = grid_event->event_start_day;
        req_start_time = grid_event->event_start_time;

        if (present_following == SI_PRESENT_EVENT)
        {
            status = GetMHSIEventInformation(service_reference, max_size, grid_event, num_events);
            if((*num_events == 1) && ((req_start_day < grid_event[0].event_start_day) ||
                        ((req_start_day == grid_event[0].event_start_day) &&
                         (req_start_time < grid_event[0].event_start_time))))
            {
                /* Requirement is for Current event, but current event is hole,
                   it would have got a nearby future event.
                   Thus change the status and number of events to 0 */
                *num_events = 0;
                status = WARN_EVENT_NOT_AVAILABLE;
            }
        }
        else
        {
            /* Get first event with application given start date and time,
             * if there is no current event(hole), the event got is a future (get based on num_events requested)
             * if first event event is a valid current event, get future/following events with grid_event[0]+duration */

            temp_grid_event = grid_event[0];
            status = (GetMHSIEventInformation(service_reference, max_size, &temp_grid_event, &temp_num_events));
            if ((OK == status) && (temp_num_events > 0))
            {
                /* Check whether the obtained event is following since current event is hole */
                if ((req_start_day < temp_grid_event.event_start_day) ||
                        ((req_start_day == temp_grid_event.event_start_day) &&
                         (req_start_time < temp_grid_event.event_start_time)))
                {
                    if (*num_events > 1)
                    {
                        status = (GetMHSIEventInformation(service_reference, max_size, grid_event, num_events));
                    }
                    else
                    {
                        /* Since required event is one following and it is been already aquired if it comes here, so no query again */
                        grid_event[0] = temp_grid_event;
                        *num_events = temp_num_events;
                    }
                }
                else
                {
                    /* Query again with current event's end time as start time to obtain following events */
                    temp_time.mjd = temp_grid_event.event_start_day;
                    temp_time.mutc = temp_grid_event.event_start_time;
                    (void)AddSecondsToNdsTime(&temp_time, (LONG)temp_grid_event.event_duration);
                    grid_event->event_start_day = temp_time.mjd;
                    grid_event->event_start_time = temp_time.mutc;
                    status = (GetMHSIEventInformation(service_reference, max_size, grid_event, num_events));
                }
            }
            else
            {
                /* No single event is available */
                *num_events = temp_num_events;
            }
        }
    }
    return status;

#else
#if defined (STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if((service_reference != NULL) && (grid_event != NULL) && (num_events != NULL) && (*num_events > 0))
        {
            req_start_day = grid_event->event_start_day;
            req_start_time = grid_event->event_start_time;
            if (present_following == SI_PRESENT_EVENT)
            {
                status = (CDB_CCI_SchEventServiceGroup(service_reference, max_size, grid_event, num_events));
                if ((*num_events > 0) &&
                        ((req_start_day < grid_event->event_start_day) ||
                         ((req_start_day == grid_event->event_start_day) &&
                          (req_start_time < grid_event->event_start_time))))
                {
                    /* Requirement is for Current event, but current event is hole,
                       CDB would have returned a nearby future event.
                       Thus change the status and number of events to 0 */
                    *num_events = 0;
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
            else /* ULive00794468 */
            {
                temp_grid_event = grid_event[0];
                status = (CDB_CCI_SchEventServiceGroup(service_reference, max_size, &temp_grid_event, &temp_num_events));
                if (temp_num_events > 0)
                {
                    /* Check whether the obtained event is following since current event is hole */
                    if ((req_start_day < temp_grid_event.event_start_day) ||
                            ((req_start_day == temp_grid_event.event_start_day) &&
                             (req_start_time < temp_grid_event.event_start_time)))
                    {
                        if (*num_events > 1)
                        {
                            status = (CDB_CCI_SchEventServiceGroup(service_reference, max_size, grid_event, num_events));
                        }
                        else
                        {
                            /* Since required event is one following and it is been already aquired if it comes here, so no query again */
                            grid_event[0] = temp_grid_event;
                            *num_events = temp_num_events;
                        }
                    }
                    else
                    {
                        /* Query again with current event's end time as start time to obtain following events */
                        temp_time.mjd = temp_grid_event.event_start_day;
                        temp_time.mutc = temp_grid_event.event_start_time;
                        (void)AddSecondsToNdsTime(&temp_time, (LONG)temp_grid_event.event_duration);
                        grid_event->event_start_day = temp_time.mjd;
                        grid_event->event_start_time = temp_time.mutc;
                        status = (CDB_CCI_SchEventServiceGroup(service_reference, max_size, grid_event, num_events));
                    }
                }
                else
                {
                    /* No single event is available */
                    *num_events = temp_num_events;
                }
            }
        }
    }
    return status;
#else

    if((service_reference) && (grid_event != NULL) && (num_events != NULL) && (*num_events > 0))
    {
        if(*num_events > MAX_REQUESTED_EVENTS)
        {
            *num_events = MAX_REQUESTED_EVENTS;
        }

        if(max_size > 0)
        {
            for(event_index = 0; event_index < *num_events; event_index++, p_grid_event++)
            {
                if(p_grid_event->event_name != NULL)
                {
                    p_grid_event->event_name[0] = STRING_TERMINATOR;
                    status = OK;
                }
            }
        }
        else
        {
            status = OK;
        }

        p_grid_event = grid_event;

#ifdef IP_CMDC_SI_CLIENT
        /* ulive01143450-CLONE of 1119147:[PTM] CLONE of 1118918: Event info is not
           displayed in synopsis area on EPG Home screen */
        /* On-demand requests are not honored in this API for OTT services.
           Reason being this API supports on-demand fetching in other mechanisms
           (OIG for e.g). So caller shouldn't think that
           API supports on-demand fetching for OTT also*/
        if(OK == IsServiceAvailableInCAL(service_reference))
        {
            while((*num_events != 0) && (status == OK))
            {
                /* set the number of events we are asking for */
                events_retrieved = *num_events;

                status = Cal_SIGridInfoRequest(p_grid_event, max_size,
                        &events_retrieved, service_reference,
                        event_pf);

                if(status == OK)
                {
                    *num_events -= events_retrieved;
                    total_events_retrieved += events_retrieved;

                    /*
                     * now we must set the time index of the next
                     * grid event to refer to the new event we
                     * are after
                     * we will do this by adding the duration of the
                     * current event to the time of the event.
                     */

                    if(*num_events != 0)
                    {
                        if(events_retrieved != 0)
                        {
                            /*
                             * get the time of the next event
                             * we are interested in and write it into the
                             * p_grid_event array's next element
                             */
                            p_grid_event += (events_retrieved - 1);

                            temp_time.mjd = p_grid_event->event_start_day;
                            temp_time.mutc = p_grid_event->event_start_time;

                            AddSecondsToNdsTime(&temp_time,
                                    (LONG)p_grid_event->event_duration);

                            p_grid_event++;

                            p_grid_event->event_start_day = temp_time.mjd;
                            p_grid_event->event_start_time = temp_time.mutc;
                        }
                        /*
                         * ELSE
                         * we have not managed to retrieve any further
                         * events, so we should exit.
                         */
                    }
                    /*
                     * ELSE
                     * we have filled the requested number of events
                     */
                }
            }
        }
        else
#endif /* IP_CMDC_SI_CLIENT */
        {
            while((*num_events != 0) && (status == OK))
            {
                events_retrieved = 0;

                /* attempt to get the event in-band */
                status = GetInBandEvent(service_reference,
                        event_pf,
                        max_size,
                        p_grid_event,
                        (BOOLEAN)first_event);
                first_event = (UBYTE)FALSE;

                if(status == OK)
                {
                    events_retrieved = 1;
                }

#ifdef ENABLE_OOB_SUPPORT
                else if ((status == DB_REQUEST_SI_ON_DEMAND) && (use_on_demand_requests == TRUE))
                {
                    /* set the number of events we are asking for */
                    events_retrieved = *num_events;

                    /* the IB request failed, lets try OOB */

                    status = SendOIGSIGridInfoRequest(p_grid_event,max_size,
                            &events_retrieved, service_reference,
                            (event_pf == SI_PRESENT_EVENT)?FALSE:TRUE);

                    if(events_retrieved < *num_events)
                    {
                        status = NOT_OK;
                    }
                    total_events_retrieved += events_retrieved;
                    break;

                }
#endif /* ENABLE_OOB_SUPPORT */

                if(status == OK)
                {
                    *num_events -= events_retrieved;
                    total_events_retrieved += events_retrieved;

                    /*
                     * now we must set the time index of the next
                     * grid event to refer to the new event we
                     * are after
                     *
                     * we will do this by adding the duration of the
                     * current event to the time of the event.
                     */

                    if(*num_events != 0)
                    {
                        if(events_retrieved != 0)
                        {
                            /*
                             * get the time of the next event
                             * we are interested in and write it into the
                             * p_grid_event array's next element
                             */
                            p_grid_event += (events_retrieved - 1);

                            temp_time.mjd = p_grid_event->event_start_day;
                            temp_time.mutc = p_grid_event->event_start_time;

                            AddSecondsToNdsTime(&temp_time,
                                    (LONG)p_grid_event->event_duration);

                            p_grid_event++;

                            p_grid_event->event_start_day = temp_time.mjd;
                            p_grid_event->event_start_time = temp_time.mutc;
                        }
                        /*
                         * ELSE
                         * we have not managed to retrieve any further
                         * events, so we should exit.
                         */
                    }
                    /*
                     * ELSE
                     * we have filled the requested number of events
                     */
                }
            }
        }
        *num_events = total_events_retrieved;
    }

    return(status);
#endif
#endif
}


/*******************************************************************************
 *
 *  Function Name : APISchEventServiceGroup
 *  Description   : This function will enquire on the schedule database and
 *                : return information about the requested service for the
 *                : requested time (in grid_event).  If the request is performed
 *                : OOB then the responce will have up to num_events in the
 *                : grid_event array filled, if the request is serviced form
 *                : the STB cache the grid_event will have one element filled.
 *                : The number of actual responses in the grid_event array
 *                : filled will be passed back to the calling function in the
 *                : num_events parameter.
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *                : UBYTE *num_events
 *                :     - number of elements in grid_event
 *                : BOOLEAN use_on_demand_requests
 *                :     - FALSE - look in cached schedule only
 *                :     - TRUE  - look in cached schedule first and if not found
 *                :               then send request to OIG
 *
 *  Changes       : grid_event
 *                :     - holds event information
 *                : num_events
 *                :     - holds actual of elements in grid_event array used
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchEventServiceGroup(SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        UBYTE *num_events,
        BOOLEAN use_on_demand_requests)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchEventServiceGroup", "Called by task %03lu", CORE_GET_TASK_ID));

    status =  DVBSI_SchEventServiceGroup(service_reference, present_following, max_size, grid_event, num_events, use_on_demand_requests);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchEventServiceGroup", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : DVBSI_SchEventDescription
 *  Description   : This function extracts the event description for an event
 *                  on a specified service and with a specified event ID.
 *
 *  Parameters    : SERVICE_REF service_reference -  service id
 *                  USHORT event_id - event reference
 *                  NDS_TIME *date_time - time to start looking for event
 *                  UBYTE *max_size - max. length of event (excluding string terminator)
 *                  BOOLEAN time_search - FALSE - start search at beginning of EIT subtable
 *                                        TRUE  - start search at specified time
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or ERROR
 *
 ******************************************************************************
 * CQ756563: [MHSI_Huawei]: Synopsis is lost on tuning to OPPV service from
 *                          What's playing now
 ******************************************************************************/
STATUS DVBSI_SchEventDescription(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search)
{
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID event_id;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EVENT_INFO event_info = {{0}};
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    USHORT day_offset;
    USHORT start_date;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header;
    EIT_NORM_DATA_HEADER* norm_data_header;
#endif
#endif
#ifdef IP_CMDC_SI_CLIENT
    SERVICE_REF serv_ref = {0};
#endif
    STATUS status = NOT_OK;

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DVBSI_SchEventDescription", "S:%u Id:%u", dvb_event_ref->service_id, dvb_event_ref->event_id));
#if defined (ENABLE_MHSI_SUPPORT)
    date_time = date_time;
    time_search = time_search;
    if((dvb_event_ref) && (event_description) && (max_size) && (*max_size > 0))
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        input_criteria.criteria.by_event_id = &event_id;

        event_id.service_ref.service_id = dvb_event_ref->service_id;
        event_id.service_ref.ts_id = dvb_event_ref->transport_stream_id;
        event_id.service_ref.network_id = dvb_event_ref->original_network_id;
        event_id.event_id = dvb_event_ref->event_id;

        output_event.elem.event_info = &event_info;

        mhsi_status= MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            status = WARN_NOT_AVAILABLE;
        }

        else
        {
            *max_size = CopyDvbStringToBuffer(
                    event_description,
                    (UBYTE*)(event_info.event_description),
                    event_info.event_description_length,
                    *max_size);
            status = OK;
        }
    }

    return (status);

#else
#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if ((event_description != NULL) && (max_size != NULL))
        {
            status = CDB_CCI_SchEventDescription(dvb_event_ref, event_description, max_size);
        }
    }
    return status;
#else

    if ((event_description != NULL) && (max_size != NULL))
    {
        if( max_size[0] > 0)
        {
            event_description[0] = STRING_TERMINATOR;
        }

        tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
        tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
        tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
        tid_extensions.sub_table_id_mask = EXTENSIONS_123;
        status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

        if (status == OK)
        {
            if (time_search == TRUE)
            {
                status = LocateEitSchedSubTable(&access, &tid_extensions, date_time->mjd, NORM_EITSC_DATA);
                if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date))== OK))
                {
                    /* should be 0 - 3 */
                    day_offset = date_time->mjd - start_date;
                    status = GetSynopsis(norm_data_header,
                            day_offset,
                            dvb_event_ref->event_id,
                            max_size,
                            event_description);
                    UnlockEitSubtableData(&access);
                }
                /* try intermediate data */
                else if((status = LocateEitSchedSubTable(&access, &tid_extensions, date_time->mjd, INTER_EITSC_DATA)) == OK)
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);
                    if (status == OK)
                    {
                        day_offset = date_time->mjd - start_date;
                        status = GetInterSynopsis(inter_header,
                                day_offset,
                                dvb_event_ref->event_id,
                                max_size,
                                event_description);
                        UnlockEitSubtableInterData(&access);
                    }
                }
            }
            else /* have to search all subtables for required event */
            {
                status = NOT_OK;
                if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
                {
                    while(status != OK)
                    {
                        if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                        {
                            if(GetSynopsis(norm_data_header,
                                        EIT_DATA_INVALID,
                                        dvb_event_ref->event_id,
                                        max_size,
                                        event_description) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableData(&access);
                        }
                        else
                        {
                            if(LockEitSubtableInterData(&access, (void**)&inter_header, &start_date) == OK)
                            {
                                if(GetInterSynopsis(inter_header,
                                            EIT_DATA_INVALID,
                                            dvb_event_ref->event_id,
                                            max_size,
                                            event_description) == OK)
                                {
                                    status = OK;
                                }

                                UnlockEitSubtableInterData(&access);
                            }
                        }

                        if((status != OK) &&
                                (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                        {
                            break;
                        }
                    }
                }
            }
            CloseTable(&access);

#ifdef ENABLE_OOB_SUPPORT
            if(status != OK)
            {
                /*
                 * we must request this information OOB, as
                 * it is beyond the current schedule depth
                 */
                EXTENDED_EVENT_INFO event_info = {0};
                SERVICE_REF tmpsrvref;
                USHORT eventid;

                event_info.event_title = NULL;
                event_info.event_title_length= 0;
                event_info.event_synopsis = event_description;
                event_info.event_synopsis_length = *max_size;

                tmpsrvref.service_id = dvb_event_ref->service_id;
                tmpsrvref.transport_stream_id = dvb_event_ref->transport_stream_id;
                tmpsrvref.original_network_id = dvb_event_ref->original_network_id;
                eventid = dvb_event_ref->event_id;

                status = SendOIGSIExtendedEventInfoRequest(&event_info, &tmpsrvref,
                        eventid);

                *max_size = event_info.event_synopsis_length;
            }
#endif /* ENABLE_OOB_SUPPORT */
            /*ULive01483627:[HEADEND] [ASTRO_5C_PVR-SAT-5C-098]The Video Mosaic application is not working properly*/
#ifdef IP_CMDC_SI_CLIENT
            if (status != OK)
            {
                DvbEventRefToServiceRef(&serv_ref, dvb_event_ref);
                if(OK == IsServiceAvailableInCAL(&serv_ref))
                {
                    status = GetCalEventDescription(dvb_event_ref, event_description, max_size);
                    /*ULive01720135*/
                    if (status != OK)
                    {
                        status = CalGetEventDescriptionOOB(event_description,
                                &serv_ref, dvb_event_ref->event_id, max_size);
                    }
                }
            }
#endif

        }
    }

    return((status == OK)?OK:ERROR);
#endif
#endif
}

/*******************************************************************************
 *
 *  Function Name : APISchEventDescription
 *  Description   : This function extracts the event description for an event
 *                  on a specified service and with a specified event ID.
 *
 *  Parameters    : SERVICE_REF service_reference -  service id
 *                  USHORT event_id - event reference
 *                  NDS_TIME *date_time - time to start looking for event
 *                  UBYTE *max_size - max. length of event (excluding string terminator)
 *                  BOOLEAN time_search - FALSE - start search at beginning of EIT subtable
 *                                        TRUE  - start search at specified time
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS APISchEventDescription(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, UBYTE *max_size, BOOLEAN time_search)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchEventDescription", "Called by task %03lu", CORE_GET_TASK_ID));

    status = DVBSI_SchEventDescription(dvb_event_ref, date_time, event_description, max_size, time_search);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchEventDescription", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


#if defined(DVB_EXTENDED_INFO_SUPPORT) && defined(ENABLE_MHSI_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : MHSI_GetDVBExtendedEventInfo
 *  Description   : This function extracts the event description for an event
 *                  on a specified service and with a specified event ID.
 *
 *  Parameters    : SERVICE_REF service_reference -  service id
 *                  USHORT event_id - event reference
 *                  NDS_TIME *date_time - time to start looking for event
 *                  UBYTE *max_size - max. length of event (excluding string terminator)
 *                  BOOLEAN time_search - FALSE - start search at beginning of EIT subtable
 *                                        TRUE  - start search at specified time
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
static STATUS MHSI_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search)
{
    STATUS status = NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria = {0};
    MHSI_API_EVENT_INPUT_EXT_EVENT_INFO by_event_id = {{0}};
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EXT_EVENT_INFO * mhsi_event_info = NULL;

    if (dvb_event_ref != NULL && dvb_event_ref->event_id != EIT_DATA_INVALID && event_description != NULL && max_size != NULL)
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_EXT_EVENT_INFO;
        input_criteria.criteria.ext_event_info = &by_event_id;

        by_event_id.event_id = dvb_event_ref->event_id;
        by_event_id.service_ref.service_id = dvb_event_ref->service_id;
        by_event_id.service_ref.ts_id = dvb_event_ref->transport_stream_id;
        by_event_id.service_ref.network_id = dvb_event_ref->original_network_id;
        if(time_search)
        {
            by_event_id.start_date_time = MHSI_CONVERT_TO_EPOCH(date_time->mjd, date_time->mutc);
        }
        mhsi_event_info = (MHSI_API_EXT_EVENT_INFO*)APIMalloc(sizeof(MHSI_API_EXT_EVENT_INFO));

        if(mhsi_event_info)
        {
            memset(mhsi_event_info, 0, sizeof(MHSI_API_EXT_EVENT_INFO));
            output_event.elem.ext_event_info = mhsi_event_info;

            mhsi_status = MHSI_API_GetEventInformation(
                    &input_criteria,
                    &output_event);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else
            {
                status = FormatExtendedEventInfo(mhsi_event_info, max_size, event_description);
            }
            APIFree(mhsi_event_info);
        }
    }
    return (status);
}

#endif
/*******************************************************************************
 *
 *  Function Name : DVBSI_GetDVBExtendedEventInfo
 *  Description   : This function extracts the extended event description for an event
 *                  on a specified service and with a specified event ID.
 *
 *  Parameters    : SERVICE_REF service_reference -  service id
 *                  USHORT event_id - event reference
 *                  NDS_TIME *date_time - time to start looking for event
 *                  USHORT *max_size - max. length of event (excluding string terminator)
 *                  BOOLEAN time_search - FALSE - start search at beginning of EIT subtable
 *                                        TRUE  - start search at specified time
 *  Changes       : UBYTE *event_description - description of event
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS DVBSI_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time, UBYTE *event_description, USHORT *max_size, BOOLEAN time_search)
{
    STATUS status = NOT_OK;

#ifndef CORE_DISABLE_DVBSI
#if !(defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT))
    SERVICE_REF service_ref = {0};
    TID_EXTENSIONS tid_extensions = {0};
    DB_ACCESS_CONTROL access;
    USHORT day_offset;
    USHORT start_date;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    EIT_NORM_DATA_HEADER *norm_data_header;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if (dvb_event_ref !=NULL && event_description !=NULL && max_size != NULL)
        {
            status = (CDB_CCI_SchExtendedEventDescription(dvb_event_ref, event_description, max_size));
        }
    }
#else
    if (dvb_event_ref !=NULL && event_description !=NULL && max_size != NULL)
    {
        EXT_INFO_CALL_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DVBSI_GetDVBExtendedEventInfo", "Event:%d, Service:%d; max size:%d",
                    dvb_event_ref->event_id, dvb_event_ref->service_id, *max_size));

        service_ref.service_id = dvb_event_ref->service_id;
        service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
        service_ref.original_network_id = dvb_event_ref->original_network_id;

#ifdef IP_CMDC_SI_CLIENT
        if(OK == IsServiceAvailableInCAL(&service_ref))
        {
            if(status != OK)
            {
                status = Cal_GetDVBExtendedEventInfo(dvb_event_ref,event_description,max_size);
            }

            /*If event is not present in inband data then fetch the event data from the latest browsed grid
              window from out of band*/
            if(OK != status)
            {
                status =  Cal_GetLongSynopsisFromGridResp(dvb_event_ref,
                        event_description,
                        max_size);
            }
            if(OK != status)
            {
                /*if no event description is present , initialize max_size to 0*/
                *max_size = 0;
            }
        }
        else
#endif /*IP_CMDC_SI_CLIENT*/
        {
            tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
            tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;
            status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT , XCONNECTION_INVALID);

            if (status == OK)
            {
                if (time_search == TRUE)
                {
                    if ((LocateEitSchedSubTable(&access, &tid_extensions, date_time->mjd, NORM_EITSC_DATA) == OK)
                            && (LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK))
                    {
                        /* should be 0 - 3 */
                        day_offset = date_time->mjd - start_date;
                        status = GetDVBExtendedInfo(norm_data_header,
                                day_offset,
                                dvb_event_ref->event_id,
                                max_size,
                                event_description);
                        UnlockEitSubtableData(&access);
                    }
                    /* try intermediate data */
                    else if(LocateEitSchedSubTable(&access, &tid_extensions, date_time->mjd, INTER_EITSC_DATA) == OK)
                    {
                        status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                        if (status == OK)
                        {
                            day_offset = date_time->mjd - start_date;
                            status = GetInterDVBExtendedInfo(inter_data_header,
                                    day_offset,
                                    dvb_event_ref->event_id,
                                    max_size,
                                    event_description);
                            UnlockEitSubtableInterData(&access);
                        }
                    }
                }
                else  /*  should search all the events */
                {
                    status = NOT_OK;
                    if (LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
                    {
                        while (status != OK)
                        {
                            if (LockEitSubtableData(&access,(void**)&norm_data_header,&start_date) == OK )
                            {
                                status = GetDVBExtendedInfo(norm_data_header,
                                        EIT_DATA_INVALID,
                                        dvb_event_ref->event_id,
                                        max_size,
                                        event_description);
                                UnlockEitSubtableData(&access);
                            }
                            else if (LockEitSubtableInterData(&access,(void **)&inter_data_header,&start_date) == OK )
                            {
                                status = GetInterDVBExtendedInfo(inter_data_header,
                                        EIT_DATA_INVALID,
                                        dvb_event_ref->event_id,
                                        max_size,
                                        event_description);
                                UnlockEitSubtableInterData(&access);
                            }
                            if ((status != OK) && (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                            {
                                break;
                            }
                        }
                    }
                }
                CloseTable(&access);
            }

        }
    }
    EXT_INFO_CALL_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DVBSI_GetDVBExtendedEventInfo", "Status:%d; max size:%d",
                status, *max_size));
#endif

#elif defined(DVB_EXTENDED_INFO_SUPPORT) && defined(ENABLE_MHSI_SUPPORT)
    status = MHSI_GetDVBExtendedEventInfo(dvb_event_ref, date_time, event_description, max_size, time_search);

#endif /* !CORE_DISABLE_DVBSI */
    return (status);
}

/*******************************************************************************
 *  Function Name : APIRetrieveExtendedEventInfo
 *
 *  Description   : This function extracts the extended event description
 *                  (dvb extended info) for an event on a specified service and
 *                  with a specified event ID from EIT PF or EITSC.
 *
 *  Parameters    : DVB_EVENT_REF *event_ref - event id whose extended info is requested.
 *                  UBYTE *event_description - pointer to buffer where the data is to be
 filled.
 *                  NDS_TIME *date_time      - time and date of the event if time based
 search is requested.
 *                  USHORT *max_size         - the maximum size of data requested.
 *                  BOOLEAN time_search      - flag to indicate whether time based search
 or all the data should be searched for the
 given event.
 *
 *  Changes       : UBYTE *event_description - extended info is filled to this buffer.
 *                  USHORT *max_size         - actual size of data copied to buffer is
 *                                             returned in this variable.
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS APIRetrieveExtendedEventInfo (const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time,
        UBYTE *event_description, USHORT *max_size, BOOLEAN time_search)
{
    STATUS status = DATA_NOT_AVAILABLE;

#ifdef DVB_EXTENDED_INFO_SUPPORT
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRetrieveExtendedEventInfo", "Called by task %03lu", CORE_GET_TASK_ID));
    if ((dvb_event_ref !=NULL) && (event_description !=NULL) && (max_size != NULL))
    {
        /* From the application point of view, EIT-PF is a common table, no xconn given */
        status = ProcessExtendedEventPFInformation(dvb_event_ref, event_description, XCONNECTION_INVALID, max_size);
        if(status != OK)
        {
            if((((time_search == TRUE) && (date_time != NULL)) ||(time_search == FALSE)))
            {
                status = DVBSI_GetDVBExtendedEventInfo(dvb_event_ref, date_time, event_description,
                        max_size, time_search);
                if (status != OK)
                {
                    *max_size = 0;
                    if (status == DB_TABLE_INVALID)
                    {
                        status = ILLEGAL_PARAMETER;
                    }
                    else
                    {
                        status = DATA_NOT_AVAILABLE;
                    }
                }
            }
            else
            {
                *max_size = 0;
                status = ILLEGAL_PARAMETER;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        if (max_size != NULL)
        {
            *max_size = 0;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRetrieveExtendedEventInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#else
    status = ILLEGAL_FEATURE;
#endif
    return (status);
}

/*******************************************************************************
 *  Function Name : APISchEventExtendedInfo
 *
 *  Description   : This function extracts the extended event description
 *                  (dvb extended info) for an event on a specified service and
 *                  with a specified event ID.
 *
 *  Parameters    : DVB_EVENT_REF *event_ref - event id whose extended info is requested.
 *                  UBYTE *event_description - pointer to buffer where the data is to be
 filled.
 *                  NDS_TIME *date_time      - time and date of the event if time based
 search is requested.
 *                  USHORT *max_size         - the maximum size of data requested.
 *                  BOOLEAN time_search      - flag to indicate whether time based search
 or all the data should be searched for the
 given event.
 *
 *  Changes       : UBYTE *event_description - extended info is filled to this buffer.
 *                  USHORT *max_size         - actual size of data copied to buffer is
 *                                             returned in this variable.
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS APISchEventExtendedInfo(const DVB_EVENT_REF *dvb_event_ref, NDS_TIME *date_time,
        UBYTE *event_description, USHORT *max_size, BOOLEAN time_search)
{
#ifdef DVB_EXTENDED_INFO_SUPPORT
    STATUS status = DATA_NOT_AVAILABLE;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchEventExtendedInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((dvb_event_ref !=NULL) && (event_description !=NULL) && (max_size != NULL) &&
            (((time_search == TRUE) && (date_time != NULL)) ||(time_search == FALSE)))
    {
        status = DVBSI_GetDVBExtendedEventInfo(dvb_event_ref, date_time, event_description,
                max_size, time_search);
        if (status != OK)
        {
            *max_size = 0;
            if (status == DB_TABLE_INVALID)
            {
                status = ILLEGAL_PARAMETER;
            }
            else
            {
                status = DATA_NOT_AVAILABLE;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        if (max_size != NULL)
        {
            *max_size = 0;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchEventExtendedInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
#else
    return ( ILLEGAL_FEATURE );
#endif /* end ifdef DVB_EXTENDED_INFO_SUPPORT */
}

/*******************************************************************************
 *
 *  Function Name : APIGetExtendedEventInfo
 *  Description   : This function will retrieve (from the OOB channel) extended
 *                : information about a specified event_id.
 *
 *  Parameters    : SERVICE_REF service_reference
 *                :     - service to enquire on
 *                : UBYTE event_id
 *                :     - event_id for extended information request
 *                : EXTENDED_EVENT_INFO *event_info
 *                :     - event information structure to hold response
 *
 *  Changes       : event_info
 *                :     - holds extended event information
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetExtendedEventInfo(SERVICE_REF *service_reference,
        USHORT event_id,
        EXTENDED_EVENT_INFO *event_info)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetExtendedEventInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((service_reference != NULL) && (event_info != NULL))
    {
        status = ProcessSchGetExtendedEventInfo(service_reference, event_id, event_info);
    }
    else
    {
        status = INVALID_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetExtendedEventInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchGetExtendedEventInfo
 *  Description   : This function will retrieve (from the OOB channel) extended
 *                : information about a specified event_id.
 *
 *  Parameters    : SERVICE_REF service_reference
 *                :     - service to enquire on
 *                : UBYTE event_id
 *                :     - event_id for extended information request
 *                : EXTENDED_EVENT_INFO *event_info
 *                :     - event information structure to hold response
 *
 *  Changes       : event_info
 *                :     - holds extended event information
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchGetExtendedEventInfo(SERVICE_REF *service_reference,
        USHORT event_id,
        EXTENDED_EVENT_INFO *event_info)
{
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID by_event_id;
    MHSI_API_EVENT_OUTPUT output_event;
    MHSI_API_EVENT_INFO* mhsi_event_info = NULL;
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif
#endif
    STATUS status = NOT_OK;

#if defined(ENABLE_MHSI_SUPPORT)
    if((service_reference) && (event_info))
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        input_criteria.criteria.by_event_id = &by_event_id;

        by_event_id.event_id = event_id;
        by_event_id.service_ref.service_id = service_reference->service_id;
        by_event_id.service_ref.ts_id = service_reference->transport_stream_id;
        by_event_id.service_ref.network_id = service_reference->original_network_id;

        mhsi_event_info = (MHSI_API_EVENT_INFO*)APIMalloc(sizeof(MHSI_API_EVENT_INFO));

        if(mhsi_event_info)
        {
            output_event.elem.event_info = mhsi_event_info;
            /* ULive01144387 - Series link icon is seen for events which is not a series event
               after tuning from series event service to non series event service */
            memset(mhsi_event_info, 0, sizeof(MHSI_API_EVENT_INFO));

            mhsi_status = MHSI_API_GetEventInformation(
                    &input_criteria,
                    &output_event);

            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else
            {
                event_info->event_content = mhsi_event_info->user_nibbles;
                event_info->event_duration = mhsi_event_info->duration;
                event_info->event_genre = mhsi_event_info->content_nibbles;
                event_info->event_rating = mhsi_event_info->event_rating;

                if(event_info->event_synopsis != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            event_info->event_synopsis,
                            (UBYTE*)(mhsi_event_info->event_description),
                            mhsi_event_info->event_description_length,
                            event_info->event_synopsis_length);
                }

                if(event_info->event_title != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            event_info->event_title,
                            (UBYTE*)(mhsi_event_info->event_name),
                            mhsi_event_info->event_name_length,
                            event_info->event_title_length);
                }

                if(event_info->default_event_title != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            event_info->default_event_title,
                            (UBYTE*)(mhsi_event_info->default_event_name),
                            mhsi_event_info->default_event_name_length,
                            event_info->default_event_title_length);
                }

                status = OK;
            }

            APIFree(mhsi_event_info);
        }
    }
#else
#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if((event_info != NULL) && (service_reference != NULL))
        {
            status = CDB_CCI_GetExtendedEventInfo(service_reference, event_id, event_info);
        }
    }
#else
    if((event_info != NULL) &&
            (service_reference != NULL))
    {
        if((event_info->event_synopsis_length > 0) &&
                (event_info->event_synopsis != NULL))
        {
            event_info->event_synopsis[0] = STRING_TERMINATOR;
        }

        if((event_info->event_title_length > 0) &&
                (event_info->event_title != NULL))
        {
            event_info->event_title[0] = STRING_TERMINATOR;
        }

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = service_reference->service_id;
            tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
            tid_extensions.table_id_extension_3 = service_reference->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if(GetExtendedEventInfo(norm_data_header,
                                    event_info,
                                    event_id) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                    {
                        if(GetInterExtendedEventInfo(inter_data_header,
                                    event_info,
                                    event_id) == OK)
                        {
                            status = OK;
                        }
                        UnlockEitSubtableInterData(&access);
                    }
                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }

                }
            }

            CloseTable(&access);
        }

#ifdef ENABLE_OOB_SUPPORT
        if(status != OK)
        {
            /* try the request OOB */
            status =  SendOIGSIExtendedEventInfoRequest(event_info, service_reference,
                    event_id);
        }
#elif defined (IP_CMDC_SI_CLIENT)
        if(status != OK)
        {
            if(OK == IsServiceAvailableInCAL(service_reference))
            {
                status =  Cal_GetExtendedEventInfo(event_info, service_reference,event_id);

                /*If event is not present in inband data then fetch the event data from the latest browsed grid
                  window from out of band*/
                if(OK != status)
                {
                    status = CopyExtendedEventInfoFromGridResp(event_info, event_id, service_reference);
                    /*If event is not present in last browsed grid then fetch the event data from Out of Band*/
                    /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
                    if(OK != status)
                    {
                        status = Cal_GetOOBExtendedEventInfo(event_info, service_reference,event_id);
                    }
                }
            }
        }
#endif /* ENABLE_OOB_SUPPORT */

    }

#endif
#endif

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetEventList
 *  Description   : This function will retrieve (from the OOB channel) a list
 *                : of events relevant to the infomation specified by the loc_XXX
 *                : information, the response from the SI-Servers will be sorted
 *                : in accordance to the flags field.  Full information about
 *                : this function can be found in ER.TN.CRX.149
 *
 *  Parameters    : GENRE_SCH_GRID_LIST *p_grid_list
 *                :     - pointer to grid information list array
 *                : UBYTE *max_events
 *                :     - maximum number of elements to be written to p_grid_list
 *                :       structure
 *                : USHORT flags
 *                :     - flags field spoecifying sort style
 *                :         OOB_EI_GL_SORT_BY_TIME
 *                :         OOB_EI_GL_SORT_BY_AZ
 *                :         OOB_EI_GL_DIRECTION
 *                :         OOB_EI_GL_INCLUDE_CURRENT
 *                :         OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2
 *                : USHORT filter_bouquet_id
 *                :     - bouquet to search in
 *                : UBYTE filter_content
 *                :     - content nibbles to search for, 0 nibble specifies
 *                :       no search
 *                : NDS_TIME *loc_start_date_time
 *                :     - location date and time to start searching from
 *                : SERVICE_REF *loc_service_ref
 *                :     - location service reference to search on
 *                : UBYTE *p_loc_title
 *                :     - possible title string to search for
 *
 *  Changes       : event_info
 *                :     - holds extended event information
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetEventList(GENRE_SCH_GRID_LIST *p_grid_list,
        UBYTE *max_events,
        USHORT flags,
        USHORT filter_bouquet_id,
        UBYTE filter_content,
        NDS_TIME *loc_start_date_time,
        SERVICE_REF *loc_service_ref,
        UBYTE *p_loc_title)
{
    STATUS status = ILLEGAL_FEATURE;

#ifdef ENABLE_OOB_SUPPORT

    if((p_grid_list) &&
            (loc_start_date_time) &&
            (loc_service_ref) &&
            (p_loc_title))
    {
        API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetEventList", "Called by task %03lu", CORE_GET_TASK_ID));

        status = SendOIGSIOnDemandEventListRequest(p_grid_list,
                max_events,
                flags,
                filter_bouquet_id,
                filter_content,
                loc_start_date_time,
                loc_service_ref,
                p_loc_title);

        API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetEventList", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#else

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetEventList", "OOB not suppoted Called by task %03lu", CORE_GET_TASK_ID));

#endif /* ENABLE_OOB_SUPPORT */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoForEventIdList
 *  Description   : This function will return the event information all the events
 *                : that are given the event_id_list. Currently this is internally
 *                : used by core. No API is exposed for this.
 *
 *  Parameters    : USHORT *event_id_list - DVB event ID list
 *                : USHORT *num_events - Number of events in the event ID list
 *                : SERVICE_REF *service_ref - Service to which the event belongs
 *                : USHORT max_length - Maximum event name length
 *                : GENRE_SCH_GRID_EVENT *event_info - Event information
 *  Changes       : event_info_list, num_events
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoForEventIdList(USHORT *event_id_list,USHORT *num_events,
        SERVICE_REF *service_ref, USHORT max_length, GENRE_SCH_GRID_LIST *event_info_grid_list )
{
    STATUS status = NOT_OK;

#ifndef STORE_EITSC_ONLY_IN_CDB
    USHORT event_count_loop;
    USHORT num_events_which_has_event_info = 0;
    DVB_EVENT_REF dvb_event_ref;
#endif

    GENRE_SCH_GRID_EVENT event_info;
    EXTENDED_EVENT_INFO extended_event_info = {0};

    /* Allocate memory to store name temporarily */
    event_info.event_name = NULL;
    extended_event_info.event_title_length = (UBYTE)max_length;
    extended_event_info.event_synopsis_length = 0;
    extended_event_info.event_synopsis = NULL;

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if((service_ref != NULL) && (num_events != NULL) && (event_id_list != NULL) && (event_info_grid_list != NULL))
        {
            status = CDB_CCI_SchGetEventInfoForEventIdList(event_id_list, num_events, service_ref, &event_info, max_length);
        }
    }
#else

    if((service_ref != NULL) && (num_events != NULL) &&
            (event_id_list != NULL) && (event_info_grid_list != NULL))
    {

        dvb_event_ref.service_id = service_ref->service_id;
        dvb_event_ref.transport_stream_id = service_ref->transport_stream_id;
        dvb_event_ref.original_network_id = service_ref->original_network_id;
        for(event_count_loop = 0; event_count_loop < (*num_events); ++event_count_loop)
        {

            status = NOT_OK;
            dvb_event_ref.event_id = event_id_list[event_count_loop];
            extended_event_info.event_title = event_info_grid_list[event_count_loop].event_name;

            status = ProcessSchGetEventInfoByEventId(&dvb_event_ref, &event_info, 0);

            status |= ProcessSchGetExtendedEventInfo(service_ref, event_id_list[event_count_loop],
                    &extended_event_info); /* This call is to get the event name only */

            if (status == OK)
            {
                event_info_grid_list[event_count_loop].service_ref.service_id = service_ref->service_id;
                event_info_grid_list[event_count_loop].service_ref.transport_stream_id = service_ref->transport_stream_id;
                event_info_grid_list[event_count_loop].service_ref.original_network_id = service_ref->original_network_id;
                event_info_grid_list[event_count_loop].event_start_time = event_info.event_start_time;
                event_info_grid_list[event_count_loop].event_start_day = event_info.event_start_day;
                event_info_grid_list[event_count_loop].event_duration = event_info.event_duration;
                event_info_grid_list[event_count_loop].event_id = event_id_list[event_count_loop];
                event_info_grid_list[event_count_loop].event_genre = event_info.event_genre;
                event_info_grid_list[event_count_loop].event_content = event_info.event_content;
                event_info_grid_list[event_count_loop].event_rating = event_info.event_rating;
                num_events_which_has_event_info++;
            }
        }
        *num_events = num_events_which_has_event_info;
    }
    if (num_events_which_has_event_info > 0)
    {
        status = OK;
    }
#endif
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APISchGetEventInfoByEventId
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF
 *                  Does not currently work OOB
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                : UBYTE max_size
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size )

{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGetEventInfoByEventId", "Called by task %03lu", CORE_GET_TASK_ID));

    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISchGetEventInfoByEventId", "S:%u Id:%u max_size:%d", dvb_event_ref->service_id, dvb_event_ref->event_id, max_size));

        status = ProcessSchGetEventInfoByEventId((DVB_EVENT_REF*)dvb_event_ref, event_info, max_size);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGetEventInfoByEventId", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoByEventId
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF
 *                  Does not currently work OOB
 *                  Defined here because its also called from xtvsupt module
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                : UBYTE max_size
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size)
{
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID by_event_id;
    MHSI_API_EVENT_OUTPUT output_event;
    MHSI_API_EVENT_INFO* mhsi_event_info = NULL;
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif
#endif
    STATUS status = NOT_OK;

#if defined (IP_CMDC_SI_CLIENT) || defined (STORE_EITSC_ONLY_IN_CDB)
    SERVICE_REF serv_ref = {0};
#endif /*IP_CMDC_SI_CLIENT*/

#if defined(ENABLE_MHSI_SUPPORT)

    if((dvb_event_ref) && (event_info))
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        input_criteria.criteria.by_event_id = &by_event_id;

        by_event_id.event_id = dvb_event_ref->event_id;
        by_event_id.service_ref.service_id = dvb_event_ref->service_id;
        by_event_id.service_ref.ts_id = dvb_event_ref->transport_stream_id;
        by_event_id.service_ref.network_id = dvb_event_ref->original_network_id;

        mhsi_event_info = (MHSI_API_EVENT_INFO*)APIMalloc(sizeof(MHSI_API_EVENT_INFO));

        if(mhsi_event_info)
        {
            output_event.elem.event_info = mhsi_event_info;
            /* ULive01144387 - Series link icon is seen for events which is not a series event
               after tuning from series event service to non series event service */
            memset(mhsi_event_info, 0, sizeof(MHSI_API_EVENT_INFO));

            mhsi_status = MHSI_API_GetEventInformation(
                    &input_criteria,
                    &output_event);


            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else
            {

                event_info->event_content = mhsi_event_info->user_nibbles;
                event_info->event_duration = mhsi_event_info->duration;
                event_info->event_genre = mhsi_event_info->content_nibbles;
                event_info->event_rating = mhsi_event_info->event_rating;
                event_info->event_start_day = (USHORT)MHSI_EPOCH_TO_MJD(mhsi_event_info->start_date_time);
                event_info->event_start_time = MHSI_EPOCH_TO_SEC(mhsi_event_info->start_date_time);
                event_info->event_id = mhsi_event_info->event_id;

                if(event_info->event_name != NULL)
                {
                    (void)CopyDvbStringToBuffer(
                            event_info->event_name,
                            (UBYTE*)(mhsi_event_info->event_name),
                            mhsi_event_info->event_name_length,
                            max_size);
                }
                status = OK;
            }

            APIFree(mhsi_event_info);
        }
    }

    return status;

#else
#if defined(STORE_EITSC_ONLY_IN_CDB)
    USHORT          event_id;
    USHORT          num_events;

#endif /* STORE_EITSC_ONLY_IN_CDB */

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if((event_info != NULL) && (dvb_event_ref != NULL))
        {
            event_id    = dvb_event_ref->event_id;
            num_events  = 1;

            serv_ref.service_id = dvb_event_ref->service_id;
            serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
            serv_ref.original_network_id    = dvb_event_ref->original_network_id;

            status = (CDB_CCI_SchGetEventInfoForEventIdList(
                        &event_id,
                        &num_events,
                        &serv_ref,
                        event_info,
                        max_size));

        }
    }
    else
    {
        status = EIT_DATA_NOT_ACCESSIBLE;
    }
    return status;
#else

    if((event_info != NULL) &&
            (dvb_event_ref != NULL))
    {
        if(event_info->event_name != NULL)
        {
            event_info->event_name[0] = STRING_TERMINATOR;
        }

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
            tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            status = LocateFirstEitScSubTable(&access, &tid_extensions);
            while(status == OK)
            {
                status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date);
                if(status == OK)
                {
                    /* initialise start date - will get updated in GetEventByEventId() */
                    event_info->event_start_day = start_date;
                    status = GetEventByEventId(norm_data_header,
                            event_info,
                            dvb_event_ref->event_id,
                            max_size);

                    UnlockEitSubtableData(&access);
                }
                else
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                    if(status == OK)
                    {
                        /* initialise start date  - will get updated in GetInterEventByEventId() */
                        event_info->event_start_day = start_date;
                        status = GetInterEventByEventId(inter_data_header,
                                event_info,
                                dvb_event_ref->event_id,
                                max_size);

                        UnlockEitSubtableInterData(&access);
                    }
                }

                if(status != OK)
                {
                    status = LocateNextEitScSubTable(&access, &tid_extensions);
                }
                else
                {
                    break;
                }
            }

            CloseTable(&access);
        }

#ifdef ENABLE_OOB_SUPPORT
        if (status != OK)
        {
            status = SendOIGSIExtendedEventInfoExReq(event_info, dvb_event_ref, max_size);
        }
#elif defined (IP_CMDC_SI_CLIENT)
        if(status != OK)
        {
            DvbEventRefToServiceRef(&serv_ref, dvb_event_ref);
            if(OK == IsServiceAvailableInCAL(&serv_ref))
            {
                status = Cal_GetEventInfoByEventId (dvb_event_ref, event_info, max_size);

                /*If event is not present in inband data then fetch the event data from the latest browsed grid
                  window*/
                if(OK != status)
                {
                    status = CopyGenreSchGridEventFromGridResp(event_info,
                            dvb_event_ref->event_id,
                            &serv_ref,
                            max_size);
                }
                /*If event is not present in last browsed grid then fetch the event data from out of band*/
                /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
                if(OK != status)
                {
                    status = Cal_GetOOBExtendedEventInfobyEventID(event_info,
                            &serv_ref,dvb_event_ref->event_id,max_size);
                }
            }
        }
#endif /* ENABLE_OOB_SUPPORT */
    }

    return (status);
#endif
#endif
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoByEventIdCache
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF
 *                  Does not currently work OOB
 *                  Defined here because its also called from xtvsupt module
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GENRE_SCH_GRID_EVENT *event_info
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoByEventIdCache(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info,
        BOOLEAN monitor_type,
        TIME_STAMP event_start_time,
        ULONG event_duration)
{
#if defined (ENABLE_MHSI_SUPPORT)
        MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
        MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
        MHSI_API_EVENT_INPUT_BY_EVENT_ID by_event_id;
        MHSI_API_EVENT_OUTPUT output_event;
        MHSI_API_EVENT_INFO* mhsi_event_info = NULL;
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
        TID_EXTENSIONS tid_extensions;
        EIT_NORM_DATA_HEADER *norm_data_header;
        EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
        DB_ACCESS_CONTROL access;
        USHORT start_date;
#endif
#endif
        STATUS status = NOT_OK;

#if defined (IP_CMDC_SI_CLIENT) || defined (STORE_EITSC_ONLY_IN_CDB)
        SERVICE_REF serv_ref = {0};
        NDS_TIME nds_time = {0};
        BOOLEAN oob_data = TRUE;
#endif /*IP_CMDC_SI_CLIENT*/

#if defined(ENABLE_MHSI_SUPPORT)

        if((dvb_event_ref) && (event_info))
        {
            input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
            input_criteria.criteria.by_event_id = &by_event_id;

            by_event_id.event_id = dvb_event_ref->event_id;
            by_event_id.service_ref.service_id = dvb_event_ref->service_id;
            by_event_id.service_ref.ts_id = dvb_event_ref->transport_stream_id;
            by_event_id.service_ref.network_id = dvb_event_ref->original_network_id;

            mhsi_event_info = (MHSI_API_EVENT_INFO*)APIMalloc(sizeof(MHSI_API_EVENT_INFO));

            if(mhsi_event_info)
            {
                output_event.elem.event_info = mhsi_event_info;
                /* ULive01144387 - Series link icon is seen for events which is not a series event
                   after tuning from series event service to non series event service */
                memset(mhsi_event_info, 0, sizeof(MHSI_API_EVENT_INFO));

                mhsi_status = MHSI_API_GetEventInformation(
                        &input_criteria,
                        &output_event);


                if(MHSI_API_STATUS_OK != mhsi_status)
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
                else
                {

                    event_info->event_content = mhsi_event_info->user_nibbles;
                    event_info->event_duration = mhsi_event_info->duration;
                    event_info->event_genre = mhsi_event_info->content_nibbles;
                    event_info->event_rating = mhsi_event_info->event_rating;
                    event_info->event_start_day = (USHORT)MHSI_EPOCH_TO_MJD(mhsi_event_info->start_date_time);
                    event_info->event_start_time = MHSI_EPOCH_TO_SEC(mhsi_event_info->start_date_time);
                    event_info->event_id = mhsi_event_info->event_id;

                    if(event_info->event_name != NULL)
                    {
                        (void)CopyDvbStringToBuffer(
                                event_info->event_name,
                                (UBYTE*)(mhsi_event_info->event_name),
                                mhsi_event_info->event_name_length,
                                MAX_DVB_TITLE);
                    }

                    status = OK;
                }

                APIFree(mhsi_event_info);
            }
        }

        return status;

#else
#if defined(STORE_EITSC_ONLY_IN_CDB)
        USHORT          event_id;
        USHORT          num_events;
#endif /* STORE_EITSC_ONLY_IN_CDB */

#if defined(STORE_EITSC_ONLY_IN_CDB)
        if(EitScGetFlashState() != FLASH_ACCESSING)
        {
            if((event_info != NULL) && (dvb_event_ref != NULL))
            {
                event_id    = dvb_event_ref->event_id;
                num_events  = 1;

                serv_ref.service_id = dvb_event_ref->service_id;
                serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
                serv_ref.original_network_id    = dvb_event_ref->original_network_id;

                status = (CDB_CCI_SchGetEventInfoForEventIdList(
                            &event_id,
                            &num_events,
                            &serv_ref,
                            event_info,
                            MAX_DVB_TITLE));

            }
        }
        else
        {
            status = EIT_DATA_NOT_ACCESSIBLE;
        }
        return status;
#else

        if((event_info != NULL) &&
                (dvb_event_ref != NULL))
        {
            if(event_info->event_name != NULL)
            {
                event_info->event_name[0] = STRING_TERMINATOR;
            }

            if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
            {
                tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
                tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
                tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
                tid_extensions.sub_table_id_mask = EXTENSIONS_123;

                status = LocateFirstEitScSubTable(&access, &tid_extensions);
                while(status == OK)
                {
                    status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date);
                    if(status == OK)
                    {
                        /* initialise start date - will get updated in GetEventByEventId() */
                        event_info->event_start_day = start_date;
                        status = GetEventByEventId(norm_data_header,
                                event_info,
                                dvb_event_ref->event_id,
                                MAX_DVB_TITLE);

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {
                        status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                        if(status == OK)
                        {
                            /* initialise start date  - will get updated in GetInterEventByEventId() */
                            event_info->event_start_day = start_date;
                            status = GetInterEventByEventId(inter_data_header,
                                    event_info,
                                    dvb_event_ref->event_id,
                                    MAX_DVB_TITLE);

                            UnlockEitSubtableInterData(&access);
                        }
                    }

                    if(status != OK)
                    {
                        status = LocateNextEitScSubTable(&access, &tid_extensions);
                    }
                    else
                    {
                        break;
                    }
                }

                CloseTable(&access);
            }

#ifdef ENABLE_OOB_SUPPORT
            if (status != OK)
            {
                status = SendOIGSIExtendedEventInfoExReq(event_info, dvb_event_ref, MAX_DVB_TITLE);
            }
#elif defined (IP_CMDC_SI_CLIENT)
               /*This function checks if the data is available in cache and returns the data if not based on the monitor type
                appropriate data is filled and status is returned*/
                if(status != OK)
                {
                    DvbEventRefToServiceRef(&serv_ref, dvb_event_ref);
                    if(OK == IsServiceAvailableInCAL(&serv_ref))
                    {
                        status = Cal_GetEventInfoByTime (dvb_event_ref, event_info, event_start_time, &oob_data);

                        /* If event is not present in Inband then fill up the Input parameters in
                           output buffer based on the monitor type flag*/
                        /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
                        if ((OK != status) && (TRUE == oob_data))
                        {
                            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessSchGetEventInfoByEventIdCache", "monitor type %x", monitor_type));
                            if (TRUE == monitor_type)
                            {
                                ConvertTimeStampToNdsTime(event_start_time, &nds_time);
                                event_info->event_start_day = nds_time.mjd;
                                event_info->event_start_time = nds_time.mutc;
                                event_info->event_duration = event_duration;
                                event_info->event_name[0] = '\0';
                                status = OK;
                            }
                            else
                            {
                                status = DB_REQUEST_SI_ON_DEMAND;
                            }
                        }
                    }
                }
#endif /* ENABLE_OOB_SUPPORT */

        }

        return (status);
#endif
#endif
}

/*******************************************************************************
 *
 *  Function Name : APISchGetSeriesCridInfo
 *  Description   : This function will return the series_id, upid & their expiration times in crid_info.
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                      : CRID_INFO  *crid_info
 *  Changes       : crid_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchGetSeriesCridInfo(DVB_EVENT_REF event_ref, CRID_INFO  *crid_info)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGetSeriesCridInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ProcessSchSeriesIdentifier(event_ref, crid_info);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGetSeriesCridInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetEventRepeatInfo
 *  Description   : This returns the next repeat time of the given event.
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : UBYTE *num_repeat_info
 *                : EVENT_REPEAT_INFO *event_repeat_info
 *  Changes       : event_repeat_info, num_repeat_info
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetEventRepeatInfo(const DVB_EVENT_REF *event_reference, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetEventRepeatInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((event_reference != NULL) && (event_repeat_info != NULL) && (num_repeat_info != NULL))
    {
        status = ProcessSchEventRepeatInfo(event_reference, num_repeat_info, event_repeat_info);
    }
    else
    {
        status = INVALID_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetEventRepeatInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APISignupResSetJITWindow
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISignupResSetJITWindow (ULONG jit_search_window)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISignupResSetJITWindow", "Called by task %03lu", CORE_GET_TASK_ID));

    status = SetJITWindow(jit_search_window);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISignupResSetJITWindow", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);

}
/*******************************************************************************
 *
 *  Function Name : APISignupResSetQuickSearchInterval
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISignupResSetQuickSearchInterval (ULONG search_interval)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISignupResSetQuickSearchInterval", "Called by task %03lu", CORE_GET_TASK_ID));

    status = SetQuickSearchInterval(search_interval);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISignupResSetQuickSearchInterval", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/******************************************************************************
 *
 * Function Name : CheckGroupOfEvent
 *
 * Description:
 *
 * Arguments  :
 * Modifies   :
 * Returns    :
 *
 *****************************************************************************/
static STATUS CheckGroupOfEvent(UBYTE *extended_info,ULONG group_id ,GROUP_TYPE group_type)
{
    USHORT bytes_processed = 0;
    UBYTE content_tag=0x00;
    UBYTE no_push_ids=0;
    ULONG real_push_id=0;
    USHORT real_series_id=0;
    USHORT push_exp_date=0,series_exp_date=0;
    STATUS status = NOT_OK;

    content_tag = extended_info[bytes_processed];
    bytes_processed += 1;

    if(content_tag & UPID_MASK)
    {
        bytes_processed += BYTES_UPID_DATA;
    }
    if(content_tag & SERIES_MASK && group_type == S_GROUP)
    {
        GetUshortFromTwoUbytes(extended_info[bytes_processed], extended_info[bytes_processed+1],&series_exp_date);
        GetUshortFromTwoUbytes(extended_info[bytes_processed+2], extended_info[bytes_processed+3],&real_series_id);
        bytes_processed += BYTES_SERIES_DATA;
        if(group_id == real_series_id)
        {
            status = OK;
        }
        else
        {
            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckGroupOfEvent", "Returns NOT_OK NEW SERIES %d",real_series_id));
            status = NOT_OK;
        }
    }
    if(content_tag & PUSH_MASK && group_type == P_GROUP)
    {
        no_push_ids = extended_info[bytes_processed];
        bytes_processed+=1;
        while(no_push_ids>0)
        {
            no_push_ids-=1;
            GetUshortFromTwoUbytes(extended_info[bytes_processed], extended_info[bytes_processed+1],&push_exp_date);
            GetUlongFromFourUbytes(extended_info[bytes_processed+2],extended_info[bytes_processed+3],
                    extended_info[bytes_processed+4],extended_info[bytes_processed+5],&real_push_id);
            bytes_processed += MIN_BYTES_PUSH_DATA;
            if(group_id == real_push_id)
            {
                status = OK;
                break;
            }
            else
            {
                PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckGroupOfEvent", "Returns NOT_OK NEW PUSH %d",real_push_id));
                status = NOT_OK;
            }
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : APISchCheckEvGroup
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISchCheckEvGroup (DVB_EVENT_REF event_ref,ULONG group_id,GROUP_TYPE group_type)
{
    DATA_IN_EX_INFO data_in_ex_info;
    STATUS status = ILLEGAL_PARAMETER;
    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};

    data_in_ex_info.data = crid_data_block;
    data_in_ex_info.length = EXTENDED_DATA_LENGTH;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchCheckEvGroup", "Called by task %03lu", CORE_GET_TASK_ID));

    if(group_type == P_GROUP || group_type == S_GROUP)
    {
        status=ExtractExtendedInfo( event_ref,  &data_in_ex_info);
        if (status == OK)
        {
            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISchCheckEvGroup", "Group:%d ID:%d",group_type,group_id));
            status = CheckGroupOfEvent(data_in_ex_info.data,group_id,group_type);
        }
        else
        {
            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APISchCheckEvGroup", "ExtractExtendedInfo returns ERROR %d",status));
            status = ERROR;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchCheckEvGroup", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}
/*******************************************************************************
 *
 *  Function Name :RepeatInfo
 *  Description   :Extracts the repeat information cached and returns the same through
 *                :event_repeat_info parameter.
 *
 *  Parameters    :UBYTE *extended_info, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info
 *                :
 *  Changes       :event_repeat_info, num_repeat_info
 *
 *  Returns       :STATUS
 *                  - DATA_NOT_AVAILABLE when the data is not available.
 *                  - OK when tha data is available.
 *
 ******************************************************************************/
STATUS RepeatInfo(UBYTE *extended_info, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info)
{
    USHORT bytes_processed = 0;
    UBYTE content_tag;
    STATUS status = DATA_NOT_AVAILABLE;
    UBYTE num_repeat_info_stored = 0;

    content_tag = extended_info[bytes_processed];
    bytes_processed += 1;

    if(content_tag & UPID_MASK)
    {
        bytes_processed += BYTES_UPID_DATA;
    }
    if(content_tag & SERIES_MASK)
    {
        bytes_processed += BYTES_SERIES_DATA;
    }
    if(content_tag & PUSH_MASK)
    {
        bytes_processed = bytes_processed + (MIN_BYTES_PUSH_DATA * (UBYTE)extended_info[bytes_processed]);
        bytes_processed+=1;
    }
    if(content_tag & PULL_MASK)
    {
        bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
        bytes_processed+=1;
    }
    if (content_tag & REPEAT_INFO_MASK)
    {
        *num_repeat_info = (*num_repeat_info > extended_info[bytes_processed]) ? extended_info[bytes_processed] : *num_repeat_info;
        bytes_processed++;
        while (num_repeat_info_stored < *num_repeat_info)
        {
            event_repeat_info[num_repeat_info_stored].event_start_time = 0;
            /* Get event start day */
            GetUshortFromTwoUbytes(extended_info[bytes_processed],
                    extended_info[bytes_processed + 1], &event_repeat_info[num_repeat_info_stored].event_start_day);
            /* Get event start time */
            GetUshortFromTwoUbytes(extended_info[bytes_processed + 2],
                    extended_info[bytes_processed + 3], (USHORT*)&event_repeat_info[num_repeat_info_stored].event_start_time);
            event_repeat_info[num_repeat_info_stored].event_start_time = event_repeat_info[num_repeat_info_stored].event_start_time * DIS_START_TIME_OFFSET;
            /* Get service ID */
            GetUshortFromTwoUbytes(extended_info[bytes_processed + 4],
                    extended_info[bytes_processed + 5], &event_repeat_info[num_repeat_info_stored].service_id);
            /* Get transport stream ID */
            GetUshortFromTwoUbytes(extended_info[bytes_processed + 6],
                    extended_info[bytes_processed + 7], &event_repeat_info[num_repeat_info_stored].transport_stream_id);
            /* Get Original network ID */
            GetUshortFromTwoUbytes(extended_info[bytes_processed + 8],
                    extended_info[bytes_processed + 9], &event_repeat_info[num_repeat_info_stored].original_network_id);
            /* Get event genere */
            event_repeat_info[num_repeat_info_stored].event_genre = extended_info[bytes_processed + 10];
            /* Get content nibble */
            event_repeat_info[num_repeat_info_stored].event_content = extended_info[bytes_processed + 11];
            num_repeat_info_stored++;
            bytes_processed += MAX_REPEAT_INFO_LENGTH;
        }
        status = OK;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name :RecordReplayAccessInfo
 *  Description   :Queries the access status for record and replay
 *                :
 *
 *
 *
 *  Parameters    :In:  UBYTE *extended_info
 *                :Out: UBYTE *access_info
 *  Changes       :access_info
 *
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS RecordReplayAccessInfo(UBYTE *extended_info, UBYTE *access_info, UBYTE num_bytes)
{

    UBYTE bytes_processed = 0;
    UBYTE content_tag;
    STATUS status = OK;

    content_tag = extended_info[bytes_processed];
    bytes_processed += 1;
    if (content_tag & UPID_MASK)
    {
        bytes_processed += BYTES_UPID_DATA;
    }
    if (content_tag & SERIES_MASK)
    {
        bytes_processed += BYTES_SERIES_DATA;
    }
    if (content_tag & PUSH_MASK)
    {
        bytes_processed = bytes_processed + (MIN_BYTES_PUSH_DATA * (UBYTE)extended_info[bytes_processed]);
        bytes_processed += 1;
    }
    if (content_tag & PULL_MASK)
    {
        bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)extended_info[bytes_processed]);
        bytes_processed += 1;
    }
    if (content_tag & REPEAT_INFO_MASK)
    {
        bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)extended_info[bytes_processed]);
        bytes_processed+=1;
    }
    if (content_tag & EXTENDED_INFO_MASK)
    {
        bytes_processed += 2;
    }
    if (content_tag & BDL_INFO_MASK)
    {
        bytes_processed += MAX_BDL_INFO_LENGTH;
    }
    if (content_tag & RECORD_REPLAY_INFO_MASK)
    {
        num_bytes  = (num_bytes > MAX_RECORD_REPLAY_INFO_LENGTH) ? MAX_RECORD_REPLAY_INFO_LENGTH: num_bytes ;
        memcpy(access_info, &extended_info[bytes_processed], num_bytes);
        bytes_processed += MAX_RECORD_REPLAY_INFO_LENGTH;
    }
    else
    {
        access_info = 0x00;
        status = NOT_OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name :SeriesInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
void SeriesInfo(UBYTE *extended_info, CRID_INFO *crid_info)
{

    USHORT bytes_processed = 0;
    UBYTE content_tag;
    USHORT exp_date=0;
    USHORT ushort_id=0;
    ULONG ulong_id=0;

    content_tag = extended_info[bytes_processed];
    bytes_processed += 1;

    if(content_tag & UPID_MASK)
    {
        GetUshortFromTwoUbytes(extended_info[bytes_processed], extended_info[bytes_processed+1],&exp_date);
        GetUlongFromFourUbytes(extended_info[bytes_processed+2],extended_info[bytes_processed+3],
                extended_info[bytes_processed+4],extended_info[bytes_processed+5],&ulong_id);
        bytes_processed += BYTES_UPID_DATA;
    }

    crid_info->upid_exp_date = exp_date;
    crid_info->upid = ulong_id;
    exp_date = 0;
    ulong_id = 0;

    if(content_tag & SERIES_MASK)
    {
        GetUshortFromTwoUbytes(extended_info[bytes_processed], extended_info[bytes_processed+1],&exp_date);
        GetUshortFromTwoUbytes(extended_info[bytes_processed+2], extended_info[bytes_processed+3],&ushort_id);
        bytes_processed += BYTES_SERIES_DATA;
    }

    crid_info->series_exp_date=exp_date;
    crid_info->series_id=ushort_id;
    exp_date = 0;
    ushort_id = 0;

}

/*******************************************************************************
 *
 *  Function Name :GetRecordReplayAccessInfo
 *  Description   :Queries the access status for record and replay
 *                :
 *
 *
 *
 *  Parameters    :In:   EIT_NORM_DATA_HEADER *norm_data_header
 *                :      USHORT offset
 *                :Out:  UBYTE *access_info
 *  Changes       :access_info
 *
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS GetRecordReplayAccessInfo(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT offset,
        UBYTE *access_info,
        UBYTE num_bytes)
{
    EIT_EVT_NORM *events_start, *actual_event;
    UBYTE *name_strings_start;
    STATUS status = OK;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);
    actual_event = &events_start[offset];
    name_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the name information */
    if((actual_event != NULL) &&
            (actual_event->extended_info != EIT_DATA_INVALID) &&
            (access_info != NULL) )
    {
        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            status = RecordReplayAccessInfo(&(name_strings_start[actual_event->extended_info & 0x7fff]),access_info,num_bytes);
        }
        else
        {
            status = RecordReplayAccessInfo(&(name_strings_start[actual_event->extended_info]),access_info,num_bytes);
        }
    }
    else
    {
        status = NOT_OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetSeriesInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetSeriesInfo(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT offset,
        CRID_INFO *crid_info)
{
    EIT_EVT_NORM *events_start, *actual_event;
    UBYTE *name_strings_start;
    STATUS status = OK;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);
    actual_event = &events_start[offset];
    name_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the name information */
    if((actual_event != NULL) &&
            (actual_event->extended_info != EIT_DATA_INVALID) &&
            (crid_info != NULL) )
    {
        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            SeriesInfo(&(name_strings_start[actual_event->extended_info & 0x7fff]),crid_info);
        }
        else
        {
            SeriesInfo(&(name_strings_start[actual_event->extended_info]),crid_info);
        }
    }
    else
    {
        status = NOT_OK;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name :GetRepeatInfo
 *  Description   :This function obtains the actual event from the event header and then passes
 *                :the event extended information to the RepeatInfo function.
 *                :
 *  Parameters    :EIT_NORM_DATA_HEADER *norm_data_header,
 USHORT offset, UBYTE *num_repeat_info,
 EVENT_REPEAT_INFO *event_repeat_info
 *                :
 *  Changes       :Nothing
 *
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS GetRepeatInfo(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT offset, UBYTE *num_repeat_info,
        EVENT_REPEAT_INFO *event_repeat_info)
{
    EIT_EVT_NORM *events_start, *actual_event;
    UBYTE *name_strings_start;
    STATUS status;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);
    actual_event = &events_start[offset];
    name_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the name information */
    if((actual_event != NULL) &&
            (actual_event->extended_info != EIT_DATA_INVALID) &&
            (event_repeat_info != NULL) )
    {
        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            status = RepeatInfo(&(name_strings_start[actual_event->extended_info & 0x7fff]), num_repeat_info, event_repeat_info);
        }
        else
        {
            status = RepeatInfo(&(name_strings_start[actual_event->extended_info]), num_repeat_info, event_repeat_info);
        }
    }
    else
    {
        status = NOT_OK;
    }
    return(status);
}


#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name :GetEventRepeatInfoByEventId
 *  Description   :This function finds out the offset of an event based on event ID.
 *                :This offset is passed as argument to the functions called in this
 *                :function.
 *
 *  Parameters    :EIT_NORM_DATA_HEADER *norm_data_header, UBYTE *num_repeat_info,
 EVENT_REPEAT_INFO *event_repeat_info,
 USHORT event_id
 *                :
 *  Changes       :None
 *
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS GetEventRepeatInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header, UBYTE *num_repeat_info,
        EVENT_REPEAT_INFO *event_repeat_info,
        USHORT event_id)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if(events_start[event_offset].event_id == event_id)
        {
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }
            break;
        }
        event_offset++;
    }
    if(current_day != EIT_DATA_INVALID)
    {
        status = GetRepeatInfo(norm_data_header, event_offset, num_repeat_info, event_repeat_info);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetEventRecordReplayAccessInfoByEventId
 *  Description   :Queries the access status for record and replay
 *                :
 *
 *
 *
 *  Parameters    :In:  EIT_NORM_DATA_HEADER *norm_data_header
 *                      USHORT event_id
 *                      UBYTE num_bytes
 *                :Out: UBYTE *access_info
 *  Changes       :access_info
 *
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS GetEventRecordReplayAccessInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
        UBYTE *access_info,
        UBYTE num_bytes,
        USHORT event_id)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if(events_start[event_offset].event_id == event_id)
        {
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }
            break;
        }
        event_offset++;
    }
    if(current_day != EIT_DATA_INVALID)
    {
        status = GetRecordReplayAccessInfo(norm_data_header, event_offset,access_info, num_bytes);
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name :GetSeriesInfoByEventId
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetSeriesInfoByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
        CRID_INFO *crid_info,
        USHORT event_id)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if(events_start[event_offset].event_id == event_id)
        {
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }
            break;
        }
        event_offset++;
    }
    if(current_day != EIT_DATA_INVALID)
    {
        status = GetSeriesInfo(norm_data_header, event_offset,crid_info);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetInterRepeatInfo
 *  Description   :This function passes extended info base pointer to RepeatInfo
 *                :based on header and event detail.
 *
 *  Parameters    :UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info,
 :EIT_NORM_INTERMEDIATE *event,
 :EIT_INTERMEDIATE_DATA_HEADER *inter_header
 *                :
 *  Changes       :None.
 *
 *  Returns       :Nothing.
 *
 ******************************************************************************/
void GetInterRepeatInfo(UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info,
        EIT_NORM_INTERMEDIATE *event,
        EIT_INTERMEDIATE_DATA_HEADER *inter_header
        )
{
    if ((event->extended_info_length > 0) &&
            (event_repeat_info!= NULL) &&
            (event != NULL) &&
            (inter_header != NULL))
    {
        if (event->evt.extended_info != EIT_DATA_INVALID)
        {
            RepeatInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - event->evt.extended_info], num_repeat_info, event_repeat_info);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name :GetInterEventRecordReplayAccessInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
void GetInterEventRecordReplayAccessInfo(UBYTE *access_info,
        UBYTE num_bytes,
        EIT_NORM_INTERMEDIATE *event,
        EIT_INTERMEDIATE_DATA_HEADER *inter_header
        )
{
    if ((event->extended_info_length > 0) &&
            (access_info!= NULL) &&
            (num_bytes > 0) &&
            (event != NULL) &&
            (inter_header != NULL))
    {
        if (event->evt.extended_info != EIT_DATA_INVALID)
        {
            RecordReplayAccessInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - event->evt.extended_info],access_info,num_bytes);

        }
    }
}


/*******************************************************************************
 *
 *  Function Name :GetInterSeriesInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
void GetInterSeriesInfo(CRID_INFO *crid_info,
        EIT_NORM_INTERMEDIATE *event,
        EIT_INTERMEDIATE_DATA_HEADER *inter_header
        )
{
    if ((event->extended_info_length > 0) &&
            (crid_info!= NULL) &&
            (event != NULL) &&
            (inter_header != NULL))
    {
        if (event->evt.extended_info != EIT_DATA_INVALID)
        {
            SeriesInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - event->evt.extended_info],crid_info);

        }
    }
}

/*******************************************************************************
 *
 *  Function Name :GetInterEventRepeatInfoByEventId
 *  Description   :This function compares the event_id parameter
 *                :with the event information cached and passes appropriate
 *                :EIT_NORM_INTERMEDIATE pointer for further processing.
 *                :
 *  Parameters    :EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, UBYTE *num_repeat_info,
 :EVENT_REPEAT_INFO *event_repeat_info,
 :USHORT event_id
 *                :
 *  Changes       :None.
 *
 *  Returns       :Nothing.
 *
 ******************************************************************************/
STATUS GetInterEventRepeatInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header, UBYTE *num_repeat_info,
        EVENT_REPEAT_INFO *event_repeat_info,
        USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start;
    EIT_NORM_INTERMEDIATE  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)((void *)&inter_data_header[1]);
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                actual_event = &events_start[event_offset];
                break;
            }
            event_offset = events_start[event_offset].next_event;
        }

        if(actual_event != NULL)
        {
            GetInterRepeatInfo(num_repeat_info, event_repeat_info,
                    actual_event,
                    inter_data_header);
            status = OK;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetInterEventRecordReplayAccessInfoByEventId
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetInterEventRecordReplayAccessInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        UBYTE *access_info,
        UBYTE num_bytes,
        USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start;
    EIT_NORM_INTERMEDIATE  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)((void *)&inter_data_header[1]);
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                actual_event = &events_start[event_offset];
                break;
            }
            event_offset = events_start[event_offset].next_event;
        }

        if(actual_event != NULL)
        {

            GetInterEventRecordReplayAccessInfo(access_info,
                    num_bytes,
                    actual_event,
                    inter_data_header);
            status = OK;
        }
    }
    return(status);
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
 *
 *  Function Name : ProcessSchEventRecordReplayAccessInfo
 *  Description   : This function will return the record replay access information for an
 *                : event referenced by a DVB_EVENT_REF
 *  Parameters    : TABLE_TYPE table_type
 : DESC_INPUT_DATA  desc_input
 *                : UBYTE *access_info
 *  Changes       : access_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchEventRecordReplayAccessInfo(TABLE_TYPE table_type, DESC_INPUT_DATA  desc_input, UBYTE *access_info, UBYTE num_bytes)
{
    STATUS status = NOT_OK;
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_REC_REPLAY rec_rep_input;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_REC_REPLAY rec_replay;
#else

#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

    USHORT info_buffer_length = MAX_RECORD_REPLAY_INFO_LENGTH;
#endif

#if defined (ENABLE_MHSI_SUPPORT)
    if((access_info) && (desc_input.type.event_ref))
    {
        access_info[0] &= 0xF0;

        rec_rep_input.event_id = desc_input.type.event_ref->event_id;
        rec_rep_input.service_ref.service_id = desc_input.type.event_ref->service_id;
        rec_rep_input.service_ref.ts_id = desc_input.type.event_ref->transport_stream_id;
        rec_rep_input.service_ref.network_id = desc_input.type.event_ref->original_network_id;

        memset(&input_criteria, 0, sizeof(MHSI_API_EVENT_INPUT_CRITERIA));
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_REC_REPLAY_INFO;
        input_criteria.criteria.record_replay = &rec_rep_input;

        output_event.elem.record_replay = &rec_replay;

        mhsi_status = MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            status = NOT_OK;
        }

        else
        {
            access_info[0] |= (UBYTE)(rec_replay.record & 0x0003);
            access_info[0] |= (UBYTE)((rec_replay.replay & 0x0003) << 2);
            status = OK;
        }
    }

#else
    switch(table_type)
    {
        case EIT_SCHED:
            {
                if(desc_input.type.event_ref != NULL)
                {
#if defined(STORE_EITSC_ONLY_IN_CDB)
                    if(EitScGetFlashState() != FLASH_ACCESSING)
                    {
                        if(access_info != NULL)
                        {
                            status = CDB_CCI_SchGetEventRecordReplayAccessInfo(desc_input.type.event_ref, access_info, num_bytes);
                        }
                    }
#else
                    if(access_info != NULL)
                    {

                        if(OpenTable(&access, (TABLE_TYPE)EIT_SCHED, EITSC_TIMEOUT,XCONNECTION_INVALID) == OK)
                        {
                            tid_extensions.table_id_extension_1 = desc_input.type.event_ref->service_id;
                            tid_extensions.table_id_extension_2 = desc_input.type.event_ref->transport_stream_id;
                            tid_extensions.table_id_extension_3 = desc_input.type.event_ref->original_network_id;
                            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

                            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
                            {
                                while(status != OK)
                                {
                                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                                    {
                                        if(GetEventRecordReplayAccessInfoByEventId(norm_data_header,access_info, num_bytes, (USHORT)desc_input.type.event_ref->event_id) == OK)
                                        {
                                            status = OK;
                                        }

                                        UnlockEitSubtableData(&access);
                                    }
                                    else
                                    {

                                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                                        {

                                            if(GetInterEventRecordReplayAccessInfoByEventId(inter_data_header,access_info, num_bytes, (USHORT)desc_input.type.event_ref->event_id) == OK)
                                            {
                                                status = OK;
                                            }

                                            UnlockEitSubtableInterData(&access);
                                        }

                                    }

                                    if((status != OK) &&
                                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                                    {
                                        break;
                                    }
                                }
                            }

                            CloseTable(&access);
                        }
                    }
#endif
                }
            }
            break;

        case EIT_PF:
            {
                if(desc_input.type.service_ref != NULL)
                {
                    status = APIGetDescriptor(DT_XTV_RECORD_REPLAY, table_type, NDS_PRIVATE_DATA_SPECIFIER, desc_input, access_info, &info_buffer_length);
                }
            }
            break;

        case SDT:
            {
                if(desc_input.type.service_ref != NULL)
                {
                    status = APIGetDescriptor(DT_XTV_RECORD_REPLAY, table_type, NDS_PRIVATE_DATA_SPECIFIER, desc_input, access_info, &info_buffer_length);
                }
            }
            break;

        case SDTA:
            {
                if(desc_input.type.service_ref != NULL)
                {
                    status = APIGetDescriptor(DT_XTV_RECORD_REPLAY, table_type, NDS_PRIVATE_DATA_SPECIFIER, desc_input, access_info, &info_buffer_length);
                }
            }
            break;

        default:
            break;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetRecordReplayAccessInfo
 *  Description   : This function will return the record replay access information from the xtv_record_replay_descriptor.
 *
 *  Parameters    : TABLE_TYPE table_type
 : DESC_INPUT_DATA  desc_input
 *                : UBYTE  *access_info
 *  Changes       : access_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetRecordReplayAccessInfo(TABLE_TYPE table_type, DESC_INPUT_DATA  desc_input, UBYTE  *access_info)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetRecordReplayAccessInfo", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ProcessSchEventRecordReplayAccessInfo(table_type, desc_input, access_info, 1);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetRecordReplayAccessInfo", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *  Function Name : APIGetRecordReplayAccessInfoEx
 *  Description   : This function will return the record replay access information from the xtv_record_replay_descriptor.
 *  Parameters    : TABLE_TYPE table_type
 *                : DESC_INPUT_DATA  desc_input
 *                : UBYTE  *access_info
 *                : UBYTE num_bytes
 *  Changes       : access_info
 *  Returns       : STATUS
 ******************************************************************************/
STATUS APIGetRecordReplayAccessInfoEx(TABLE_TYPE table_type, DESC_INPUT_DATA  desc_input, UBYTE  *access_info, UBYTE num_bytes)
{
    STATUS status;
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetRecordReplayAccessInfoEx", "Called by task %03lu", CORE_GET_TASK_ID));
    status = ProcessSchEventRecordReplayAccessInfo(table_type, desc_input, access_info, num_bytes);
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetRecordReplayAccessInfoEx", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return(status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name :GetInterSeriesInfoByEventId
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetInterSeriesInfoByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        CRID_INFO *crid_info,
        USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start;
    EIT_NORM_INTERMEDIATE  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE *)((void *)&(inter_data_header[1]));
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                actual_event = &events_start[event_offset];
                break;
            }
            event_offset = events_start[event_offset].next_event;
        }

        if(actual_event != NULL)
        {

            GetInterSeriesInfo(crid_info,
                    actual_event,
                    inter_data_header);
            status = OK;
        }
    }
    return(status);
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
 *
 *  Function Name : ProcessSchEventRepeatInfo
 *  Description   : Finds event info header based on the event reference passed.
 *  Parameters    : DVB_EVENT_REF *event_ref, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info
 *  Changes       : Nothing
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchEventRepeatInfo(const DVB_EVENT_REF *event_ref, UBYTE *num_repeat_info, EVENT_REPEAT_INFO *event_repeat_info)
{
    STATUS status = NOT_OK;

#ifndef CORE_DISABLE_DVBSI

#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(event_repeat_info!=NULL)
        {
            status = CDB_CCI_GetEventRepeatInfo(event_ref, event_repeat_info);
        }
    }
#else /* STORE_EITSC_ONLY_IN_CDB */

    if(event_repeat_info!=NULL)
    {
        if(OpenTable(&access, (TABLE_TYPE)EIT_SCHED, EITSC_TIMEOUT,XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = event_ref->service_id;
            tid_extensions.table_id_extension_2 = event_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = event_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;
            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if (GetEventRepeatInfoByEventId(norm_data_header, num_repeat_info, event_repeat_info, event_ref->event_id) == OK)
                        {
                            status = OK;
                        }
                        UnlockEitSubtableData(&access);
                    }
                    else
                    {
                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {
                            if (GetInterEventRepeatInfoByEventId(inter_data_header,num_repeat_info, event_repeat_info, event_ref->event_id) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }
                    }
                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        status = DATA_NOT_AVAILABLE;
                        break;
                    }
                }
            }
            CloseTable(&access);
        }
    }
#endif
#endif /* !CORE_DISABLE_DVBSI */

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchSeriesIdentifier
 *  Description   : This function will return the crid information for an
 *                     : event referenced by a DVB_EVENT_REF
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                      : CRID_INFO *crid_info
 *  Changes       : crid_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchSeriesIdentifier(DVB_EVENT_REF event_ref, CRID_INFO *crid_info)
{

#ifdef SERIES_LINK
#ifdef ENABLE_MHSI_SUPPORT
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_GROUP_INPUT_CRID_INFO crid_info_loc;
    MHSI_API_GROUP_OUTPUT crid_info_mhsi;
    MHSI_API_CRID_INFO crid_output;
    USHORT crid_index = 0;
    MHSI_API_STATUS mhsi_status;

#else

#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

#endif
    STATUS status = NOT_OK;

#ifdef IP_CMDC_SI_CLIENT
    SERVICE_REF serv_ref = {0};
#endif


#ifdef ENABLE_MHSI_SUPPORT


    /*fill the event reference into the input criteria*/
    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_CRID_INFO;

    crid_info_loc.event_id = event_ref.event_id;
    crid_info_loc.service_ref.service_id = event_ref.service_id;
    crid_info_loc.service_ref.ts_id = event_ref.transport_stream_id;
    crid_info_loc.service_ref.network_id = event_ref.original_network_id;
    input_criteria.criteria.crid_info = &crid_info_loc;
    crid_info_mhsi.elem.crid_info = &crid_output;

    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchSeriesIdentifier", "Event Ref [%d %d %d %d]",
                event_ref.event_id,event_ref.service_id,
                event_ref.transport_stream_id,event_ref.original_network_id));

    mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&crid_info_mhsi);

    if (MHSI_API_STATUS_OK == mhsi_status)
    {
        /*copy the first crid info received into the output*/
        if (crid_info_mhsi.num_of_results > 0) /*This means that the event is definately part of a series (or push)*/
        {
            for (crid_index = 0; crid_index < crid_info_mhsi.elem.crid_info->num_of_groups; crid_index++)
            {
                CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchSeriesIdentifier",
                            "no_groups %u type %u",
                            crid_info_mhsi.elem.crid_info->num_of_groups,
                            crid_info_mhsi.elem.crid_info->group_info[crid_index].group_type));
                /*search only for series events and not push events from the result array*/
                if (crid_info_mhsi.elem.crid_info->group_info[crid_index].group_type == MHSI_API_GROUP_TYPE_SERIES)
                {
                    /*return the first result found (it will always be MHSI_API_GROUP_TYPE_SERIES anway for the way the current HE is)*/
                    crid_info->series_id = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_id;
                    crid_info->series_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_expiration_time;
                    crid_info->upid = crid_info_mhsi.elem.crid_info->program_id;
                    crid_info->upid_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->program_expiration_time;
                    status = OK;
                    CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchSeriesIdentifier", "series id=%d",
                                crid_info->series_id));

                    break;
                }
            }
        }
        else
        {
            /*the event is not part of any series (or push).*/
            CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchSeriesIdentifier", "MHSI API no results"));
        }
    }
    else
    {
        CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSchSeriesIdentifier", "MHSI API error: 0x%X",
                    mhsi_status));
    }

#else /*ENABLE_MHSI_SUPPORT*/

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(crid_info!=NULL)
        {
            status = CDB_CCI_SchGetSeriesCridInfo(&event_ref, crid_info);
        }
    }
#else

    if(crid_info!=NULL)
    {

        if(OpenTable(&access, (TABLE_TYPE)EIT_SCHED, EITSC_TIMEOUT,XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = event_ref.service_id;
            tid_extensions.table_id_extension_2 = event_ref.transport_stream_id;
            tid_extensions.table_id_extension_3 = event_ref.original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if(GetSeriesInfoByEventId(norm_data_header,crid_info, event_ref.event_id) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {

                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {

                            if(GetInterSeriesInfoByEventId(inter_data_header,crid_info, event_ref.event_id) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }

                    }

                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }
                }
            }

            CloseTable(&access);
        }

        /* Calling oob code here for getting extended info for event ( CRID ) */
#ifdef ENABLE_OOB_SUPPORT
        if(status != OK)
        {
            status =  SendOIGSIExtendedEventInfoExCRIDReq(&event_ref, crid_info);
        }
#elif defined(IP_CMDC_SI_CLIENT)
        /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
        if (status != OK)
        {
            DvbEventRefToServiceRef(&serv_ref, &event_ref);
            if (OK == IsServiceAvailableInCAL(&serv_ref))
            {
                status =  CheckCridInfoInCAL(&event_ref, crid_info);
            }
        }
#endif
    }
#endif
#endif /*ENABLE_MHSI_SUPPORT*/
    return (status);
#else/* SERIES_LINK */
    return ILLEGAL_FEATURE;
#endif/* SERIES_LINK */
}

#ifdef IP_CMDC_SI_CLIENT
/******************************************************************************
 *
 *  Function Name : CheckCridInfoInCAL
 *
 *  Description   :Gets crid info from CAL data base or goes OOB
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CheckCridInfoInCAL(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    STATUS status = NOT_OK;

    status = CALCridInfoInband(event_ref, crid_info);

    if (OK != status)
    {
        status = CALGetCridInfoGridResponse(event_ref,crid_info);

        if (OK != status)
        {
            status = CALCridInfoRequest(event_ref, crid_info);
        }
    }
    return status;
}
#endif
#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : DBM_Get_First_Event_Info
 *  Description   : This function will return information about a
 *                     : an event in a service, which starts at/or after event_start_time.
 *
 *  Parameters    : SERVICE_REF service_ref
 *                      :     -service reference of the service to be searched
 *                      : USHORT event_start_time
 *                      :     - time for which event search has to be done
 *                      : CR_EVENT_DATA *event_data
 *                      :     - pointer to the structure to which event data has to be copied
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS DBM_Get_First_Event_Info(SERVICE_REF service_ref, ULONG event_start_time,
        CR_EVENT_DATA *event_data)
{
    return(ProcessSchFirstEventInfo(service_ref,event_start_time,event_data));
}


#ifdef IP_CMDC_SI_CLIENT
/*******************************************************************************
 *
 *  Function Name : CAL_Get_Event_Info
 *  Description   : This function will return information about a
 *                     : an event in a service, which starts at/or after event_start_time.
 *
 *  Parameters    : CAL_CR_EVENT_DATA *event_data
 *                      :     -pointer to the structure to which event data has to be copied
 *                      : USHORT event_start_time
 *                      :     - time for which event search has to be done
 *                      : ULONG *event_indx
 *                      :     - index of the event structure.
 *
 *  Changes       : event_data, event_indx
 *  Returns       : status
 *
 ******************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS CAL_Get_Event_Info(CAL_CR_EVENT_DATA *event_data, ULONG event_start_time, ULONG *event_indx)
{
    return(ProcessSchEventInfoInCAL(event_data, event_start_time, event_indx));
}

#endif

/*******************************************************************************
 *
 *  Function Name : DBM_Get_Next_Event_Info
 *  Description   : This function will return information about the event next
 *                     : to a specified event
 *
 *  Parameters    : CR_EVENT_DATA *event_data
 *                      :     - pointer to the structure to which event data has to be copied. This will also
 *                               give the reference for the current event.
 *
 *  Changes       : event_data
 *  Returns       : status
 *
 ******************************************************************************/
STATUS DBM_Get_Next_Event_Info(CR_EVENT_DATA *event_data)
{
    return(ProcessSchNextEventInfo(event_data));
}


/******************************************************************************
 *
 * Function Name : DBM_GetNumServices
 *
 * Description      : This returns the number of services in the bouquet
 *                     or in Network / NIT
 *
 * Arguments      :  None
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
USHORT DBM_GetNumServices(void)
{
    USHORT service_count = 0;

    service_count += DBM_GetNumDVBServices();

#ifdef IP_CMDC_SI_CLIENT
    service_count += CAL_GetNumServices();
#endif

    return service_count;
}

/******************************************************************************
 *
 * Function Name : DBM_GetNumServices
 *
 * Description      : This returns the number of services in the bouquet
 *                     or in Network / NIT
 *
 * Arguments      :  None
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/

USHORT DBM_GetNumDVBServices(void)
{
    USHORT service_count;
    STATUS status;
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    service_count = 0;

    /* BAT is a common table, no xconnection given */
    status = InitTableAccess(&access, &section, BAT, DBM_GetBouquetId(), XCONNECTION_INVALID);

    /* Need to look into NIT if BAT not available for BAT Less service scanning for OCN*/
    if( (status == DB_TABLE_INVALID) || ( status == DB_SUB_TABLE_UNAVAILABLE) )
    {
        status = InitTableAccess(&access, &section, NIT, ExtractNetworkIdFromNitTable(), XCONNECTION_INVALID);
    }

    if(status == OK)
    {
        do
        {
            (void) BatNitCountNumServices(section, ST_ALL_TYPES, &service_count);
            status = LocateNextSection(&access, &section);
        }while(status == OK);

        if(status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }

        CloseTable(&access);
    }

    return service_count;
}

/******************************************************************************
 *
 * Function Name : CAL_GetNumServices
 *
 * Description      : This returns the number of services in the bouquet
 *                     or in Network / NIT
 *
 * Arguments      :  None
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
#ifdef IP_CMDC_SI_CLIENT
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
USHORT CAL_GetNumServices(void)
{
    USHORT service_count = 0;
   UBYTE err = OS_TIMEOUT;

   /*ULive01728230*/
   EVENT_LIST_SEM_PEND(err);

   if (OS_NO_ERR == err)
   {
    service_count = Eitsc_GetNumServices();

        EVENT_LIST_SEM_POST();
   }
    return service_count;
}
#endif

/******************************************************************************
 *
 * Function Name : DBM_GetFirstService
 *
 * Description      : This returns the service reference of first service in the BAT
 *                     or in Network / NIT.
 *              if nonCAL DCB data is available, then the first service is returned from it.
 *              if that is not available, then CAL will be consulted.
 *
 * Arguments      :  SERVICE_REF * first_service_ptr
 *
 * Modifies   : None
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
STATUS DBM_GetFirstService(SERVICE_REF *service_ref)
{
    STATUS status;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    USHORT service_count = 0;

    serv_count = 0;

    /* BAT is a common table, no xconnection given */
    status = InitTableAccess(&access, &section, BAT, DBM_GetBouquetId(), XCONNECTION_INVALID);

    /* Need to look into NIT if BAT not available for BAT Less service scanning for OCN*/

    if( (status == DB_TABLE_INVALID) || ( status == DB_SUB_TABLE_UNAVAILABLE) )
    {
        status = InitTableAccess(&access, &section, NIT, ExtractNetworkIdFromNitTable(), XCONNECTION_INVALID);
    }

    if(status == OK)
    {
        do
        {
            status = BatNitServiceRef(section, 0, ST_ALL_TYPES, service_ref, &service_count);

            if(status == OK)
            {

#ifdef IP_CMDC_SI_CLIENT
                inCalServicesRegion = FALSE;
#endif
                serv_count++;
                break;
            }
            status = LocateNextSection(&access, &section);
        }while(status == OK);

        CloseTable(&access);
    }

#ifdef IP_CMDC_SI_CLIENT
    /* we go to call only if status is not OK above i.e couldnt find in any service in DVB*/
    /* serv_count will later be used for getting the next service in DVB only */
    /* no need to touch it here */
    /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
    if(OK != status)
    {
        cal_count = 0;
        status = CALGetServiceRefByIndex(service_ref,cal_count);

        /* TO CHECK : do we need to make the below true only incase of success above ? */
        if(OK == status)
        {
            inCalServicesRegion = TRUE;
            cal_count ++;
        }
    }

#endif

    return status;
}



#ifdef IP_CMDC_SI_CLIENT
/******************************************************************************
 *
 * Function Name : SearchCALService
 *
 * Description      : This gets the CAL Service
 *
 * Arguments      :  SERVICE_REF * service_ref, index
 *
 * Modifies   : service_ref
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
/*ULive01493155*/
static STATUS GetCALService(SERVICE_REF *service_ref)
{
    STATUS status =NOT_OK;

    /* When cal_count is zero we need to give the 1st CAL service
     * else we need to return the next CAL Service
     */
    status = CALGetServiceRefByIndex(service_ref, cal_count);

    if (OK == status)
    {
        cal_count ++ ;
    }

    return status;
}

/******************************************************************************
 *
 * Function Name : GetCALService
 *
 * Description      : This gets the CAL Service
 *
 * Arguments      :  SERVICE_REF * service_ref, index
 *
 * Modifies   : service_ref
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
/*ULive01493155*/
static STATUS CALGetNextService(SERVICE_REF *service_ref)
{
    STATUS status = NOT_OK;

    status = GetCALService(service_ref);

    /*After we access the last CAL service we need to check if we need to access 1st CAL service or the 1st SAT service
      in the next call to DBM_GetNextService . HEnce we need to update the cal_count variable
      if the cal_count variable is 0 then we need to return the 1st CAL service else we need to return the 1st SAT service
     */
    if (cal_count >= CAL_GetNumServices())
    {
        if (OK == CheckModeByFEType(IP_FRONTEND))
        {
            cal_count = 0;
        }
    }
    /* This can happen when we have hit the end of CALServices and need start back */
    /* Two things can happen.
       1. in Pure IP, below attempt to get service from DVB will fail and we go back to the start of CAL services at the end of this function
       this is similar to what happens when we are just about to cross over the DVB service boundary into CAL region
       2. in Hybrid mode, below attempt to get service from DVB will be success full and the loop DVB Service + CAL Service is completed    */
    if(OK != status)
    {
        inCalServicesRegion = FALSE;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoByEventIdCAL
 *
 *  Description   : Gets Event Information by event id
 *
 *  Params        : [IN]  const DVB_EVENT_REF *dvb_event_ref
 *                  [OUT] GRID_EVENT_INFO *p_event_info
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoByEventIdCAL(DVB_EVENT_REF *dvb_event_ref, GRID_EVENT_INFO *p_event_info)
{
	STATUS status = NOT_OK;

	status = GetEventInfoByEventIdCALInband(dvb_event_ref, p_event_info);

	if (status != OK)
	{
		status = GetEventInfoByEventIdCALOOB(dvb_event_ref, p_event_info);
	}

	return status;

}

#endif

/******************************************************************************
 *
 * Function Name : DBM_GetNextService
 *
 * Description      : This returns the service reference of next service in the BAT
 *                    or in Network / NIT.
 *
 * Arguments      :  SERVICE_REF * service_ref
 *
 * Modifies   : service_ref
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
STATUS DBM_GetNextService(SERVICE_REF *service_ref)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    USHORT service_count = 0;
    DB_ACCESS_CONTROL access;

#ifdef IP_CMDC_SI_CLIENT
    /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
    if(TRUE == inCalServicesRegion)
    {
        status = CALGetNextService(service_ref);
        /*ULive01493155*/
    }
#endif

    /* If we reached the end of CAL Services above, need to start from first with DVB Service Region */
    if(status != OK)
    {
        /* BAT is a common table, no xconnection given */
        status = InitTableAccess(&access, &section, BAT, DBM_GetBouquetId(), XCONNECTION_INVALID);

        /* Need to look into NIT if BAT not available for BAT Less service scanning for OCN*/

        if( (status == DB_TABLE_INVALID) || ( status == DB_SUB_TABLE_UNAVAILABLE) )
        {
            status = InitTableAccess(&access, &section, NIT, ExtractNetworkIdFromNitTable(), XCONNECTION_INVALID);
        }
        if(status == OK)
        {
            do
            {
                status = BatNitServiceRef(section,serv_count, ST_ALL_TYPES, service_ref, &service_count);

                if(status == OK)
                {
                    break;
                }
                status = LocateNextSection(&access, &section);
            }while(status == OK);

            CloseTable(&access);
        }

        serv_count++;

        if(serv_count >= DBM_GetNumDVBServices())
        {
            serv_count = 0;

#ifdef IP_CMDC_SI_CLIENT

            /* If we are here it is either because
               1. we are in pure IP mode in which case DBM_GetNumService() is expected to return 0.
               2. we are in Hybrid Mode and we have looped one cycle in DVB */
            /* Either way, we need to set a flag saying we are in CAL region */
            /*and set the cal_count variable to 0 */
            /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
            inCalServicesRegion = TRUE;
            cal_count = 0;
#endif
        }

    }
    return(status);
}


#ifdef IP_CMDC_SI_CLIENT
/******************************************************************************
 *
 * Function Name : CALGetServiceRefByIndex
 *
 * Description      : This returns the service reference based on the index passed
 *
 * Arguments      :  SERVICE_REF * service_ref, index
 *
 * Modifies   : service_ref
 *
 * Returns    : STATUS - OK if successful, NOT_OK otherwise
 *
 *
 *****************************************************************************/
/*ULive01493155*/
static STATUS CALGetServiceRefByIndex(SERVICE_REF *service_ref, USHORT indx)
{
    STATUS status = NOT_OK;
    USHORT service_count = 0;
    SERVICE_REF *temp_service_ref = NULL;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
    service_count = Eitsc_GetNumServices();

    if (indx < service_count)
    {
        temp_service_ref = Eitsc_GetServiceRef(indx);
        COPY_SERV_REF(service_ref, temp_service_ref);
        status = OK;
    }

        EVENT_LIST_SEM_POST();
    }

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : ProcessSchFirstEventInfo
 *  Description   : This function will return the event information for the first
 *                     : event in a service, which starts after event_start_time
 *  Parameters    : SERVICE_REF service_ref
 *                      :     -service reference of the service to be searched
 *                      : USHORT event_start_time
 *                      :     - time for which event search has to be done
 *                      : CR_EVENT_DATA *event_data
 *                      :     - pointer to the structure to which event data has to be copied
 *  Changes       : CR_EVENT_DATA *event_data
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchFirstEventInfo(SERVICE_REF service_ref,ULONG event_start_time,
        CR_EVENT_DATA* event_data)
{
    STATUS status = NOT_OK;

#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        status = CDB_CCI_SchFirstEventInfo(&service_ref, event_start_time, event_data);
    }
    return status;
#else

    event_data->service_id = service_ref.service_id;
    event_data->transport_stream_id = service_ref.transport_stream_id;
    event_data->original_network_id = service_ref.original_network_id;

    if(event_data!=NULL)
    {

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT,XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = service_ref.service_id;
            tid_extensions.table_id_extension_2 = service_ref.transport_stream_id;
            tid_extensions.table_id_extension_3 = service_ref.original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {

                        if(GetNormFirstEventInfo(norm_data_header,event_start_time,event_data,start_date) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {

                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {

                            if(GetInterFirstEventInfo(inter_data_header,event_start_time,event_data,start_date) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }

                    }

                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }
                }
            }

            CloseTable(&access);
        }

    }
    return (status);
#endif

}

/*******************************************************************************
 *
 *  Function Name : ProcessSchNextEventInfo
 *  Description      : This function will return information about the event next
 *                        : to a specified event
 *
 *  Parameters     : CR_EVENT_DATA *event_data
 *                        :     - pointer to the structure to which event data has to be copied. This will also
 *                               give the reference for the current event as input to the function.
 *
 *  Changes       : event_data
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessSchNextEventInfo(CR_EVENT_DATA* event_data)
{
    STATUS status = NOT_OK;
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(event_data!=NULL)
        {
            status = CDB_CCI_SchNextEventInfo(event_data);
        }
    }
    return status;
#else

    if(event_data!=NULL)
    {

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT,XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = event_data->service_id;
            tid_extensions.table_id_extension_2 = event_data->transport_stream_id;
            tid_extensions.table_id_extension_3 = event_data->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if(GetNormNextEventInfo(norm_data_header,event_data,start_date) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {

                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {

                            if(GetInterNextEventInfo(inter_data_header,event_data,start_date) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }

                    }

                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }
                }
            }

            CloseTable(&access);
        }

    }
    return (status);
#endif
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
 *
 *  Function Name : ExtractSeriesInfo
 *  Description      : This function will return crid information about a specified event
 *
 *  Parameters     : DVB_EVENT_REF event_ref
 *                        : CRID_INFO *crid_info
 *                                        - pointer to the structure to which crid info has to be copied.
 *
 *  Changes        : crid_info
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS ExtractSeriesInfo(DVB_EVENT_REF event_ref, CRID_INFO *crid_info)
{
    return(ProcessSchSeriesIdentifier(event_ref, crid_info));
}

/*******************************************************************************
 *
 *  Function Name : APIGetSchEpgInformation
 *  Description   : The EPG requires that it displays events that fall into a
 *                  particular Box Office type. Any event can be associated with
 *                  different Box office types. For this the Core requires that it
 *                  gives the EPG the information regarding the Box Office categories
 *                  to which an event belongs. This is done by parsing through the
 *                  descriptor EPG_INFO_DESCRIPTOR in EIT which gives the Box Office
 *                  categories of the event in terms of a Bit Field.
 *
 *  Parameters    : service_ref    :    The service in which the event of
 *                                   event_id belongs.
 *                  event_id       : Event for which the Epg Information is to be extracted.
 *                  epg_info          :    The EPG information that is extracted from the EPG_INFO_DESCRIPTOR in EIT represented in a bit pattern that is to be interpreted by the EPG.
 *                  epg_info_length: length of the epg_info_bits to be extracted
 *
 *  Changes       :
 *  Returns       : OK on success else NOT_OK
 *
 ******************************************************************************/

STATUS APIGetSchEpgInformation( SERVICE_REF service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length)
{
    STATUS status;

#ifndef EPG_INFO_BITS

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetSchEpgInformation", "EPG_INFO_BITS not supported Called by task %03lu", CORE_GET_TASK_ID));
    status = NOT_OK;

#else

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetSchEpgInformation", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ProcessSchEpgInformation(&service_reference,event_id,epg_info,epg_info_length);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetSchEpgInformation", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#endif
    return (status);
}

#ifdef EPG_INFO_BITS
/*******************************************************************************
 *
 *  Function Name : ProcessSchEpgInformation
 *  Description   : The EPG requires that it displays events that fall into a
 *                  particular Box Office type. Any event can be associated with
 *                  different Box office types. For this the Core requires that it
 *                  gives the EPG the information regarding the Box Office categories
 *                  to which an event belongs. This is done by parsing through the
 *                  descriptor EPG_INFO_DESCRIPTOR in EIT which gives the Box Office
 *                  categories of the event in terms of a Bit Field.
 *
 *  Parameters    : service_ref    :    The service in which the event of
 *                                   event_id belongs.
 *                  event_id       : Event for which the Epg Information is to be extracted.
 *                  epg_info          :    The EPG information that is extracted from the EPG_INFO_DESCRIPTOR in EIT represented in a bit pattern that is to be interpreted by the EPG.
 *                  epg_info_length: length of the epg_info_bits to be extracted
 *
 *  Changes       :
 *  Returns       : OK on success else NOT_OK
 *
 ******************************************************************************/
STATUS ProcessSchEpgInformation(SERVICE_REF *service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length)
{
    STATUS status = NOT_OK;
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_EPG_INFO_BITS epg_info_input;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EPG_INFO_BITS epg_info_bits;
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif
#endif


#if defined (ENABLE_MHSI_SUPPORT)
    if((service_reference) && (epg_info))
    {
        epg_info_input.event_id = event_id;
        epg_info_input.service_ref.network_id = service_reference->original_network_id;
        epg_info_input.service_ref.service_id = service_reference->service_id;
        epg_info_input.service_ref.ts_id = service_reference->transport_stream_id;

        memset(&input_criteria, 0, sizeof(MHSI_API_EVENT_INPUT_CRITERIA));
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS;
        input_criteria.criteria.epg_info_bits = &epg_info_input;

        output_event.elem.epg_info_bits = &epg_info_bits;

        mhsi_status = MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            status = NOT_OK;
        }

        else
        {
            if(EPGE_MAX_EPG_BIT_INFO_LENGTH > 4)
            {
                status = NOT_OK;
            }
            else
            {
                memcpy(epg_info,epg_info_bits.epg_info_bits,EPGE_MAX_EPG_BIT_INFO_LENGTH);
                status = OK;
            }
        }
    }

#else
#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(service_reference != NULL)
        {
            status = CDB_CCI_GetSchEpgInformation(service_reference, event_id, epg_info, epg_info_length);
        }
    }
#else

    if(service_reference != NULL)
    {

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = service_reference->service_id;
            tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
            tid_extensions.table_id_extension_3 = service_reference->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if(GetEpgInformationByEventId(norm_data_header,
                                    epg_info,
                                    event_id,
                                    epg_info_length) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {
                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {

                            if(GetInterEpgInformationByEventId(inter_data_header,
                                        epg_info,
                                        event_id,
                                        epg_info_length) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }
                    }

                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }
                }
            }

            CloseTable(&access);
        }

    }
#endif
#endif
    return (status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : GetEpgInformationByEventId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetEpgInformationByEventId(EIT_NORM_DATA_HEADER *norm_data_header,
        UBYTE *epg_info,
        USHORT event_id,UBYTE epg_info_length)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;

    if (norm_data_header != NULL)
    {
        events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

        /* find the actual offset of the event using the event id */
        while(event_offset < norm_data_header->events_stored)
        {
            if(events_start[event_offset].event_id == event_id)
            {
                CopyEpgInformationOut(epg_info,epg_info_length,event_offset,norm_data_header);
                status = OK;
                break;
            }
            event_offset++;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetInterEpgInformationByEventId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetInterEpgInformationByEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,UBYTE *epg_info, USHORT event_id, UBYTE epg_info_length)
{
    EIT_NORM_INTERMEDIATE *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;;

    if (inter_data_header != NULL)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)((void *)&inter_data_header[1]);
        while(event_offset < inter_data_header->events_stored)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                CopyInterEpgInformationOut(epg_info,epg_info_length,event_offset,inter_data_header);
                status = OK;
                break;
            }

            event_offset++;
        }
    }
    return status;
}
#endif /* !CORE_DISABLE_DVBSI */
#endif

/*******************************************************************************
 *
 *  Function Name : APISchGetContentIdentifier
 *  Description   : To get the Content identifier for the a particular event.
 *
 *  Parameters    : IN : event_id
 *                      service_ref
 *                      content_identifier_type
 *                  OUT: content_identifier
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS APISchGetContentIdentifier (USHORT event_id, SERVICE_REF service_ref, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier)
{
    STATUS status = NOT_OK;

#ifndef OPPV_IDENTIFIER

    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISchGetContentIdentifier", "OPPV_IDENTIFIER not supported Called by task %03lu", CORE_GET_TASK_ID));

#else

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGetContentIdentifier", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ProcessSchContentIdentifier(&service_ref,event_id, content_identifier_type, content_identifier);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGetContentIdentifier", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif
    return (status);

}
#ifdef OPPV_IDENTIFIER
/*******************************************************************************
 *
 *  Function Name : ProcessSchContentIdentifier
 *  Description   : To get the Content identifier for the a particular event.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : OK on success else NOT_OK
 *
 ******************************************************************************/
STATUS ProcessSchContentIdentifier (SERVICE_REF *service_ref,USHORT event_id, CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier)
{
    STATUS status = NOT_OK;
#if defined (ENABLE_MHSI_SUPPORT)
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_CONTENT_ID content_id;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_CONTENT_IDENTIFIER content_output;
#else /* ENABLE_MHSI_SUPPORT */
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif
#endif /* ENABLE_MHSI_SUPPORT */

#if defined (ENABLE_MHSI_SUPPORT)
    if((service_ref) && (content_identifier) && (OPPV_CONTENT_IDENTIFIER == content_identifier_type))
    {
        content_id.service_ref.service_id = service_ref->service_id;
        content_id.service_ref.ts_id = service_ref->transport_stream_id;
        content_id.service_ref.network_id = service_ref->original_network_id;
        content_id.event_id = event_id;

        memset(&input_criteria, 0, sizeof(MHSI_API_EVENT_INPUT_CRITERIA));
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER;
        input_criteria.criteria.content_id = &content_id;

        content_output.oppv_identifier = (char*)content_identifier->oppv_content_identifier;
        output_event.elem.content_identifier = &content_output;


        mhsi_status = MHSI_API_GetEventInformation(
                &input_criteria,
                &output_event);

        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            status = NOT_OK;
        }
        else
        {
            status = OK;
        }
    }
#else

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(service_ref != NULL)
        {
            status = CDB_CCI_SchGetContentIdentifier(service_ref, event_id, content_identifier_type, content_identifier);
        }
    }
#else

    if(service_ref != NULL)
    {

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = service_ref->service_id;
            tid_extensions.table_id_extension_2 = service_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = service_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            if(LocateFirstEitScSubTable(&access, &tid_extensions) == OK)
            {
                while(status != OK)
                {
                    if(LockEitSubtableData(&access, (void**)&norm_data_header, &start_date) == OK)
                    {
                        if(GetContentIdentifier(norm_data_header,
                                    content_identifier_type,
                                    content_identifier,
                                    event_id) == OK)
                        {
                            status = OK;
                        }

                        UnlockEitSubtableData(&access);
                    }
                    else
                    {
                        if(LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date) == OK)
                        {

                            if(GetInterContentIdentifier(inter_data_header,
                                        content_identifier_type,
                                        content_identifier,
                                        event_id) == OK)
                            {
                                status = OK;
                            }

                            UnlockEitSubtableInterData(&access);
                        }
                    }

                    if((status != OK) &&
                            (LocateNextEitScSubTable(&access, &tid_extensions) != OK))
                    {
                        break;
                    }
                }
            }
            CloseTable(&access);
        }
    }
#endif
#endif
    return (status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name :GetContentIdentifier
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetContentIdentifier(EIT_NORM_DATA_HEADER *norm_data_header,CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier,USHORT event_id)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;

    if (norm_data_header != NULL)
    {
        events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

        /* find the actual offset of the event using the event id */
        while(event_offset < norm_data_header->events_stored)
        {
            if(events_start[event_offset].event_id == event_id)
            {
                CopyContentIdentifierOut(content_identifier_type,content_identifier,event_offset,norm_data_header);
                status = OK;
                break;
            }
            event_offset++;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name :GetInterContentIdentifier
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetInterContentIdentifier(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,CONTENT_IDENTIFIER_TYPE content_identifier_type, CONTENT_IDENTIFIER *content_identifier, USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;;

    if (inter_data_header != NULL)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)((void *)&inter_data_header[1]);

        while(event_offset < inter_data_header->events_stored)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                (void)CopyInterContentIdentifierOut(content_identifier_type,content_identifier,event_offset,inter_data_header);
                status = OK;
                break;
            }
            event_offset++;
        }
    }

    return status;
}
#endif /* !CORE_DISABLE_DVBSI */
#endif

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name :DataInExInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
void DataInExInfo(UBYTE *extended_info, DATA_IN_EX_INFO  *data_in_ex_info)
{
    USHORT data_length;
    data_length = NameOffsetInExInfo(extended_info);

    if(data_length > data_in_ex_info->length)
    {
        data_length = data_in_ex_info->length;
    }
    memcpy(data_in_ex_info->data, extended_info, data_length);
    data_in_ex_info->length=data_length;
}
/*******************************************************************************
 *
 *  Function Name :GetDataInExInfo
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetDataInExInfo(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT offset,
        DATA_IN_EX_INFO  *data_in_ex_info)
{
    EIT_EVT_NORM *events_start, *actual_event;
    UBYTE *name_strings_start;
    STATUS status = ERROR;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);
    actual_event = &events_start[offset];
    name_strings_start = (UBYTE*)(&events_start[norm_data_header->events_stored]);

    /* now get the name information */
    if((actual_event != NULL) &&
            (actual_event->extended_info != EIT_DATA_INVALID) &&
            (data_in_ex_info != NULL) )
    {
        if(actual_event->extended_info & EIT_STRING_COMPRESSED)
        {
            DataInExInfo(&(name_strings_start[actual_event->extended_info & 0x7fff]),data_in_ex_info);
        }
        else
        {
            DataInExInfo(&(name_strings_start[actual_event->extended_info]),data_in_ex_info);
        }
        status = OK;
    }

    return(status);
}
/*******************************************************************************
 *
 *  Function Name :GetDataInExInfobyEventId
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetDataInExInfobyEventId(EIT_NORM_DATA_HEADER *norm_data_header,
        DATA_IN_EX_INFO  *data_in_ex_info,
        USHORT event_id)
{
    EIT_EVT_NORM *events_start;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset = 0;
    USHORT current_day = EIT_DATA_INVALID;

    events_start = (EIT_EVT_NORM*)((void *)&norm_data_header[1]);

    /* find the actual offset of the event using the event id */
    while(event_offset < norm_data_header->events_stored)
    {
        if(events_start[event_offset].event_id == event_id)
        { /*
           * determine the day offset from the event offset,
           * work backwards throught the array
           */
            for(current_day = 4; current_day != 0; current_day--)
            {
                if(event_offset >= norm_data_header->day_first_event[current_day - 1])
                {
                    /* remove the offset of one (current day is unsigned) */
                    current_day--;
                    break;
                }
            }

            break;
        }

        event_offset++;
    }
    if(current_day != EIT_DATA_INVALID)
    {
        status = GetDataInExInfo(norm_data_header, event_offset, data_in_ex_info);

    }

    return(status);
}
/*******************************************************************************
 *
 *  Function Name :GetInterDataInExInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetInterDataInExInfo(DATA_IN_EX_INFO *data_in_ex_info,
        EIT_NORM_INTERMEDIATE *event,
        EIT_INTERMEDIATE_DATA_HEADER *inter_header
        )
{
    STATUS status=ERROR;

    if ((event->extended_info_length > 0) &&
            (data_in_ex_info!= NULL) &&
            (event != NULL) &&
            (inter_header != NULL))
    {
        if (event->evt.extended_info != EIT_DATA_INVALID)
        {
            DataInExInfo(&((UBYTE*)inter_header)[inter_header->chunk_size - event->evt.extended_info],data_in_ex_info);
            status = OK;
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name :GetInterDataInExInfobyEventId
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetInterDataInExInfobyEventId(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        DATA_IN_EX_INFO *data_in_ex_info,
        USHORT event_id)
{
    EIT_NORM_INTERMEDIATE *events_start;
    EIT_NORM_INTERMEDIATE  *actual_event = NULL;
    STATUS status = WARN_EVENT_NOT_AVAILABLE;
    USHORT event_offset;
    USHORT event_count;

    if (inter_data_header->first_event != EIT_DATA_INVALID)
    {
        events_start = (EIT_NORM_INTERMEDIATE*)((void *)&inter_data_header[1]);
        event_offset = inter_data_header->first_event;

        /* find the actual offset of the event using the event id */
        for (event_count = 0; event_count < inter_data_header->events_stored; event_count++)
        {
            if(events_start[event_offset].evt.event_id == event_id)
            {
                actual_event = &events_start[event_offset];
                break;
            }
            event_offset = events_start[event_offset].next_event;
        }

        if(actual_event != NULL)
        {

            status= GetInterDataInExInfo(data_in_ex_info,
                    actual_event,
                    inter_data_header);

        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name :ProcessExtendedInfo
 *  Description   :
 *                :
 *
 *
 *
 *  Parameters    :
 *                :
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/

static STATUS ProcessExtendedInfo(DVB_EVENT_REF dvb_event_ref, DATA_IN_EX_INFO *data_in_ex_info)
{
    STATUS status = NOT_AVAILABLE;
#ifndef STORE_EITSC_ONLY_IN_CDB
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
#endif

#if defined(STORE_EITSC_ONLY_IN_CDB)
    if(EitScGetFlashState() != FLASH_ACCESSING)
    {
        if(data_in_ex_info != NULL)
        {
            status = CDB_CCI_GetExtendedCRIDInfo(&dvb_event_ref, data_in_ex_info);
        }
    }
    return status;
#else

    if(data_in_ex_info != NULL)
    {
        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = dvb_event_ref.service_id;
            tid_extensions.table_id_extension_2 = dvb_event_ref.transport_stream_id;
            tid_extensions.table_id_extension_3 = dvb_event_ref.original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            status = LocateFirstEitScSubTable(&access, &tid_extensions);
            while(status == OK)
            {
                status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date);
                if(status == OK)
                {

                    status = GetDataInExInfobyEventId(norm_data_header,
                            data_in_ex_info,
                            dvb_event_ref.event_id);

                    UnlockEitSubtableData(&access);
                }
                else
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                    if(status == OK)
                    {
                        status = GetInterDataInExInfobyEventId(inter_data_header,
                                data_in_ex_info,
                                dvb_event_ref.event_id);

                        UnlockEitSubtableInterData(&access);
                    }
                }

                if(status != OK)
                {
                    status = LocateNextEitScSubTable(&access, &tid_extensions);
                }
                else
                {
                    break;
                }
            }

            CloseTable(&access);
        }

    }
    return (status);
#endif
}
#endif /* !CORE_DISABLE_DVBSI */

/*******************************************************************************
 *
 *  Function Name : ExtractExtendedInfo
 *  Description   : Extracts the Extended info data stord along with name alone.
 *  Parameters    : IN event_ref
 *                : OUT data_in_ex_info
 *  Changes       : data_in_ex_info
 *
 *  Returns       : Status
 *
 ******************************************************************************/

STATUS ExtractExtendedInfo(DVB_EVENT_REF event_ref, DATA_IN_EX_INFO *data_in_ex_info)
{
    STATUS status = NOT_OK;
#ifndef CORE_DISABLE_DVBSI
    if(data_in_ex_info->data != NULL)
    {
        status = ProcessExtendedInfo(event_ref,data_in_ex_info);
    }
#endif /* !CORE_DISABLE_DVBSI */
    return status;
}

/*******************************************************************************
 *  Function Name : APISchGridWindowEvents
 *  Description   : This fuction gets the grid event details through a single core call.
 *                  This also supports synchronous and asynchronous responses for
 *                  both in-band and out-of-band events.
 *
 *  Parameters    : IN grid_flags
 *                : IN *grid_req
 *                : IN,OUT *request_handle
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
STATUS APISchGridWindowEvents(UBYTE grid_flags,GRID_WINDOW_REQ *grid_req,TAG *request_handle,GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;

    status = APISchGridWindowEventsRequest(grid_flags,grid_req,request_handle,grid_resp);

    return status;

}


#ifdef CORE_CMDC_DBG_L2
/******************************************************************************
 *
 *  Function Name : CalDebugPrintGridResp
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CalDebugPrintGridResp(GRID_WINDOW_REQ *grid_req, GRID_WINDOW_RESP *grid_resp)
{
    UBYTE num_services = grid_resp->num_services;
    UBYTE num_events = grid_resp->no_of_events;
    UBYTE indx1 = 0;
    UBYTE indx2 = 0;
    ULONG mutc = 0;

    ULONG req_start_time = 0;
    ULONG req_end_time = 0;

    req_start_time = grid_req->start_date_time.mutc;
    req_end_time = req_start_time + grid_req->window_duration;

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "CalDebugPrintGridResp",
                "num_services %u req_start_date %u req_start_time h/m/s %u/%u/%u req_end_time h/m/s %u/%u/%u",
                num_services,
                grid_req->start_date_time.mjd,
                (UBYTE)(req_start_time / 3600),
                (UBYTE)((req_start_time % 3600) / 60),
                (UBYTE)(req_start_time % 60),
                (UBYTE)(req_end_time / 3600),
                (UBYTE)((req_end_time % 3600) / 60),
                (UBYTE)(req_end_time % 60)));

    for(indx1 = 0; indx1 < num_services; indx1++)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "CalDebugPrintGridResp",
                    "service_ref 0x%x 0x%x 0x%x num_events_in_req %u num_of_events_in_resp %u",
                    grid_resp->grid_resp_serv[indx1].serv_ref.service_id,
                    grid_resp->grid_resp_serv[indx1].serv_ref.transport_stream_id,
                    grid_resp->grid_resp_serv[indx1].serv_ref.original_network_id,
                    num_events,
                    grid_resp->grid_resp_serv[indx1].no_of_events));

        for(indx2 = 0; (indx2 < grid_resp->grid_resp_serv[indx1].no_of_events); indx2++)
        {
            mutc = grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].start_date_time.mutc;

            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CalDebugPrintGridResp",
                        "event_id %u start_date %u start_time h/m/s %u/%u/%u event_duration %u ",
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].event_id,
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].start_date_time.mjd,
                        (UBYTE)(mutc / 3600),
                        (UBYTE)((mutc % 3600) / 60),
                        (UBYTE)(mutc % 60),
                        ((grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].event_duration)/60)));

            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CalDebugPrintGridResp",
                        "event_title %s event_rating %u event_content %u user_nibble %u flag 0x%x",
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].event_title,
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].event_rating,
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].event_content,
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].user_nibble,
                        grid_resp->grid_resp_serv[indx1].p_grid_event[indx2].flag));
        }
    }
}
#endif /* CORE_CMDC_DBG_L2 */

/*******************************************************************************
 *  Function Name : APISchGridWindowEventsRequest
 *  Description   : This fuction gets the grid event details through a single core call.
 *                  This also supports synchronous and asynchronous responses for
 *                  both in-band and out-of-band events.
 *
 *  Parameters    : IN grid_flags
 *                : IN *grid_req
 *                : IN,OUT *request_handle
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
STATUS APISchGridWindowEventsRequest(
        UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        TAG *request_handle,
        GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;
    UBYTE  indx = 0;
    GRID_SERVICE_INFO   *p_grid_resp_serv = NULL;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGridWindowEventsRequest", "Called by task %03lu", CORE_GET_TASK_ID));

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "APISchGridWindowEventsRequest",
                "Entry grid_flags = %d",
                grid_flags));

    do
    {
        /* Parameter Validation  */
        if (request_handle == NULL || (grid_flags == (UBYTE)GRID_FLAG_BAD_FLAG) || (grid_resp == NULL))
        {
            API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                        "ERROR: request handle or grid response is NULL or Bad flag in Request", CORE_GET_TASK_ID));
            status = ILLEGAL_PARAMETER;
            break;
        }

        if (grid_resp->grid_resp_serv == NULL)
        {
            API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                        "ERROR: Grid response service is NULL, grid_resp_serv: 0x%X", CORE_GET_TASK_ID, (ULONG)grid_resp->grid_resp_serv));
            status = ILLEGAL_PARAMETER;
            break;
        }

        /* CQ:1117295*/
        if (grid_resp->grid_resp_serv->p_grid_event == NULL)
        {
            API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                        "ERROR: grid event is NULL, grid_resp_serv->p_grid_event: 0x%X", CORE_GET_TASK_ID, (ULONG)grid_resp->grid_resp_serv->p_grid_event));
            status = ILLEGAL_PARAMETER;
            break;
        }

#ifdef IP_CMDC_SI_CLIENT
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "APISchGridWindowEventsRequest",
                    "calling SchGridWindowEventsRequest"));

        if (*request_handle == 0)
        {
            if(grid_req == NULL)
            {
                API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                            "ERROR: Grid Req is NULL ", CORE_GET_TASK_ID));
                status = ILLEGAL_PARAMETER;
                break ;
            }
        }
        status = SchGridWindowEventsRequest(grid_flags,
                grid_req,
                request_handle,
                grid_resp);

#else /* !IP_CMDC_SI_CLIENT */

        if (*request_handle == 0)
        {
            if(grid_req == NULL)
            {
                API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                            "ERROR: Grid Req is NULL ", CORE_GET_TASK_ID));
                status = ILLEGAL_PARAMETER;
            }
            else
            {
#ifdef CIRCULAR_GUIDE_SUPPORT
                if ((grid_flags & (UBYTE)GRID_FLAG_CIRCULAR) == (UBYTE)GRID_FLAG_CIRCULAR)
                {
                    status = ProcessCircularInBandEvents(grid_flags, grid_req, grid_resp);
                }
                else
#endif /* CIRCULAR_GUIDE_SUPPORT */
                {
                    status = ProcessGridWindowInBandEvents(grid_flags,
                            grid_req,
                            grid_resp);

                    if(OK != status)
                    {
                        if( (grid_flags == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC)) || ( grid_flags == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC) ) )
                        {
#ifdef ENABLE_OOB_SUPPORT
                            status = ProcessGridWindowOOBEvents(grid_flags,
                                    request_handle,
                                    grid_req,
                                    grid_resp,
                                    NULL);

#else
                            status = ILLEGAL_FEATURE;
#endif
                        }
                    }
                }
            }
        }
#ifdef ENABLE_OOB_SUPPORT
        else if(grid_flags == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC))
        {
            status = CopyGridWindowResp(*((USHORT *)((void *)request_handle)), grid_resp);
        }
#endif
        else
        {
            API_DVBSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                        "ERROR: Req handle is Valid but flag is not OOB Asynch ", CORE_GET_TASK_ID));
            status = ILLEGAL_PARAMETER;
        }
#endif /* IP_CMDC_SI_CLIENT */
    }while(FALSE);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGridWindowEventsRequest",
                "Exit with status: 0x%X", CORE_GET_TASK_ID, status));

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "APISchGridWindowEventsRequest",
                "Exit ret_status 0x%x",
                status));

    if ((status != OK)
            && (status != ILLEGAL_PARAMETER)
            && (status != ILLEGAL_FEATURE)
            && (status != STATUS_ASYNCHRONOUS))
    {
        status = NOT_OK;
        /* ULive01464217: when Cband services are added to favorites, EIT is not acquired for Ku band services in favorites(Genre) Guide. */
        if(NULL != grid_resp)
        {
            p_grid_resp_serv = grid_resp->grid_resp_serv;
            for (indx = 0;indx < grid_resp->num_services;indx++)
            {
                if(p_grid_resp_serv->no_of_events > 0)
                {
                    status = OK;
                    break;
                }
                ++p_grid_resp_serv;
            }
        }
    }
    return status;
}


/*******************************************************************************
 *  Function Name : ProcessGridWindowInBandEvents
 *  Description   : This fuction gets the grid in-band event details either from
 *                      MHSI or DVBSI.
 *                  This supports synchronous and asynchronous responses.
 *
 *  Parameters    :IN grid_flags
 *                : IN *grid_req
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
static STATUS ProcessGridWindowInBandEvents(
        UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_MHSI_SUPPORT
    MHSI_API_EVENT_INPUT_GRID_WINDOW grid_window;
    MHSI_API_EVENT_INPUT_CRITERIA    input_criteria;
    MHSI_API_EVENT_OUTPUT            output_event;
    MHSI_API_SERVICE_REF*            service_references = NULL;
    MHSI_API_GRID_EVENT_INFO*        mhsi_event_info = NULL;
    MHSI_API_GRID_EVENT_INFO*        free_mhsi_event_info = NULL;
    MHSI_API_STATUS                  mhsi_status = MHSI_API_STATUS_NOT_OK;
    UBYTE                            number_of_services = 0;
    UBYTE                            total_events_per_service = 0;
    UBYTE                            srv_index = 0;
    UBYTE                            evt_index = 0;
    BOOLEAN                          add_event = TRUE;
#else
#ifndef STORE_EITSC_ONLY_IN_CDB
    STATUS                           inband_status = NOT_OK;
    NDS_TIME                         temp_time;
    USHORT                           j = 0;
    UBYTE                            total_events_retrieved = 0;
    UBYTE                            events_retrieved;
    UBYTE                            first_event = (UBYTE)TRUE;
    UBYTE                            event_pf= 0;
    USHORT                           info_req_flag = 0;  /* flags indicating wether to extract synopsis and crid info or not */
#endif
#endif

#ifndef STORE_EITSC_ONLY_IN_CDB
    GRID_SERVICE_INFO *              grid_resp_serv = NULL;
    GRID_EVENT_INFO *                p_grid_event = NULL;
    TIME_STAMP                       event_end_time = 0;
#endif

    TIME_STAMP                       request_end_time = 0;

#ifdef IP_CMDC_SI_CLIENT
    TIME_STAMP request_start_time;
#endif /* IP_CMDC_SI_CLIENT */


    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ProcessGridWindowInBandEvents",
                "entry"));

    EIT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessGridWindowInBandEvents",
                "Entered ProcessGridWindowInBandEvents, grid_flags : 0x%X", grid_flags));

#ifdef ENABLE_MHSI_SUPPORT
    /* Fill the Input Criteria for grid Windowing */
    input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
    input_criteria.criteria.grid_window = &grid_window;

    number_of_services = grid_resp->num_services;
    service_references = (MHSI_API_SERVICE_REF*)APIMalloc(number_of_services * sizeof(MHSI_API_SERVICE_REF));
    total_events_per_service = grid_resp->no_of_events;

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ProcessGridWindowInBandEvents",
                "servs %u events %u grid_flags %u req_flag %u",
                number_of_services,
                total_events_per_service,
                grid_flags,
                grid_req->flag));

    if(service_references != NULL)
    {
        /* Fill all services requested to MHSI request structure */
        for(srv_index = 0; srv_index < number_of_services; srv_index++)
        {
            service_references[srv_index].service_id = grid_resp->grid_resp_serv[srv_index].serv_ref.service_id;
            service_references[srv_index].ts_id = grid_resp->grid_resp_serv[srv_index].serv_ref.transport_stream_id;
            service_references[srv_index].network_id = grid_resp->grid_resp_serv[srv_index].serv_ref.original_network_id;
            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ProcessGridWindowInBandEvents", "ser %u ts %u n/w %u",
                        service_references[srv_index].service_id,
                        service_references[srv_index].ts_id,
                        service_references[srv_index].network_id));
        }

        grid_window.service_ref = service_references;
        grid_window.num_of_services = number_of_services;
        /* Fill the Window start and end time */
        grid_window.win_start_time =
            MHSI_CONVERT_TO_EPOCH(grid_req->start_date_time.mjd, grid_req->start_date_time.mutc);
        grid_window.win_end_time =
            grid_window.win_start_time + grid_req->window_duration;
        grid_window.max_no_of_events_per_service = grid_resp->no_of_events;

        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ProcessGridWindowInBandEvents",
                    "start %u end %u dur %u max_events_per_service %u",
                    grid_window.win_start_time,
                    grid_window.win_end_time,
                    (grid_window.win_end_time - grid_window.win_start_time),
                    grid_window.max_no_of_events_per_service));

        mhsi_event_info = (MHSI_API_GRID_EVENT_INFO*)APIMalloc(number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO));

        if(mhsi_event_info)
        {
            /* This pointer is to free the memory as the otehr will be moving */
            free_mhsi_event_info = mhsi_event_info;
            /* ULive01144387 - Series link icon is seen for events which is not a series event
               after tuning from series event service to non series event service */
            memset(mhsi_event_info, 0, (number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO)));

            output_event.elem.grid_event_info = mhsi_event_info;
            mhsi_status = MHSI_API_GetEventInformation(
                    &input_criteria,
                    &output_event);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "ProcessGridWindowInBandEvents", "status ERR %u",
                            mhsi_status));
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else
            {
                grid_resp_serv = grid_resp->grid_resp_serv;
                MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ProcessGridWindowInBandEvents", "results %u",
                            output_event.num_of_results));
                request_end_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time) + grid_req->window_duration;

                for(srv_index = 0; srv_index < number_of_services; srv_index++)
                {
                    /*
                     * Take One srevice at a time from Grid window response and
                     * fill the event details for each service until it reaches
                     * the window duration
                     */
                    if(grid_resp_serv != NULL)
                    {
                        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "ProcessGridWindowInBandEvents", "serv %u",
                                    grid_resp_serv->serv_ref.service_id));
                        evt_index = 0U;
                        add_event = TRUE;
                        if((p_grid_event = grid_resp_serv->p_grid_event) != NULL)
                        {
                            /*
                             * ulive01272028-[MHSI] No info is seen in the guide if the event timings overlap.
                             */
                            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "ProcessGridWindowInBandEvents",
                                        "serv %u grid_s %u max %u req_time %u",
                                        mhsi_event_info->sref.service_id,
                                        grid_resp_serv->serv_ref.service_id,
                                        total_events_per_service,
                                        request_end_time));

                            /*
                             * ULive02391488 - Schedule Information of a channel is displaying against a different channel on guide.
                             * In this particualr scenario the service line up has services having same service id on different TS, 
                             * with one service having no SI and the one below it(in service line up) having SI.
                             * Since MHSI fills the SI data in the buffer only if its available, CORE was filling the first found service
                             * data wrongly. HEnce the check should be for entire triplet and not mere service id.
                             * 
                             */

                            while((mhsi_event_info->sref.service_id == grid_resp_serv->serv_ref.service_id) &&
                                  (mhsi_event_info->sref.ts_id == grid_resp_serv->serv_ref.transport_stream_id) &&
                                  (mhsi_event_info->sref.network_id == grid_resp_serv->serv_ref.original_network_id))
                            {
                                event_end_time = mhsi_event_info->start_date_time +
                                    mhsi_event_info->duration;

                                MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            "ProcessGridWindowInBandEvents",
                                            "WinS %u WinE %u start %u dur %u eve_end %u evts %u ",
                                            grid_window.win_start_time,
                                            grid_window.win_end_time,
                                            mhsi_event_info->start_date_time,
                                            mhsi_event_info->duration,
                                            event_end_time,
                                            evt_index));

                                /*
                                 * 1. read only the max number of events
                                 * 2. The events start time should be less than the Window end time,
                                 *          should not be equal to [as we will get extra event if we use =]
                                 */
                                if((evt_index < total_events_per_service) &&
                                        (mhsi_event_info->start_date_time < grid_window.win_end_time) &&
                                        (add_event == TRUE))
                                {
                                    if(p_grid_event->event_title)
                                    {
                                        (void)CopyDvbStringToBuffer(
                                                p_grid_event->event_title,
                                                (UBYTE*)(mhsi_event_info->event_name),
                                                mhsi_event_info->event_name_length,
                                                grid_resp->max_title_length);
                                        p_grid_event->event_id = mhsi_event_info->event_id;
                                    }
                                    if((p_grid_event->synopsis) && (grid_req->flag & OOB_EI_IX_INCLUDE_SYNOPSIS))
                                    {
                                        (void)CopyDvbStringToBuffer(
                                                p_grid_event->synopsis,
                                                (UBYTE*)(mhsi_event_info->event_description),
                                                mhsi_event_info->event_description_length,
                                                grid_resp->max_synopsis_length);
                                    }

                                    p_grid_event->event_duration = mhsi_event_info->duration;

                                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                "ProcessGridWindowInBandEvents",
                                                "request_end_time %u event_end_time %u",
                                                request_end_time,
                                                event_end_time));
                                    p_grid_event->start_date_time.mjd = (USHORT)MHSI_EPOCH_TO_MJD(mhsi_event_info->start_date_time);
                                    p_grid_event->start_date_time.mutc = MHSI_EPOCH_TO_SEC(mhsi_event_info->start_date_time);

                                    /* CQ 1141658 - Parental rating changes are reflecting only in info
                                     * banner in FSV but not in guide */
                                    p_grid_event->event_content = mhsi_event_info->user_nibbles;
                                    p_grid_event->user_nibble = mhsi_event_info->content_nibbles;
                                    p_grid_event->event_rating = mhsi_event_info->event_rating;


                                    if((grid_req->flag & INCLUDE_CRID_INFO) && (p_grid_event->event_crid_info))
                                    {
                                        p_grid_event->event_crid_info->upid = mhsi_event_info->program_id;
                                        p_grid_event->event_crid_info->upid_exp_date = (USHORT)mhsi_event_info->program_expiration_time;
                                        p_grid_event->event_crid_info->series_id = (USHORT)mhsi_event_info->group_id;
                                        p_grid_event->event_crid_info->series_exp_date = (USHORT)mhsi_event_info->group_expiration_time;
                                    }
                                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                "ProcessGridWindowInBandEvents",
                                                "NAME %s SYN %s upid %u upid_ex %u ser_id %u ser_ex %u",
                                                p_grid_event->event_title,
                                                p_grid_event->synopsis,
                                                p_grid_event->event_crid_info->upid,
                                                p_grid_event->event_crid_info->upid_exp_date,
                                                p_grid_event->event_crid_info->series_id,
                                                p_grid_event->event_crid_info->series_exp_date));
#ifdef ENABLE_IBSI_SUPPORT
                                    if(p_grid_event->additional_info != NULL)
                                    {
                                        *(p_grid_event->additional_info) = mhsi_event_info->epg_info_bits;
                                    }
#endif
                                    evt_index++;
                                    p_grid_event++;
                                    if(event_end_time >= request_end_time)
                                    {
                                        /*
                                         * Do not add events further on: This is to avoid giving any overlapped events to application
                                         * which are starting in same window. So, let us give only one event on the boundary of window
                                         */
                                        add_event = FALSE;
                                    }
                                }
                                else
                                {
                                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                                "ProcessGridWindowInBandEvents",
                                                "Event can not fit"));
                                }
                                mhsi_event_info++;
                            }
                        }
                        grid_resp_serv->no_of_events = evt_index;
                        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "ProcessGridWindowInBandEvents",
                                    "Events for ser %u is %u",
                                    grid_resp_serv->serv_ref.service_id,
                                    evt_index));
                        grid_resp_serv++;
                    }
                }
                status = OK;
            }
            APIFree(free_mhsi_event_info);
            APIFree(service_references);
        }
        else
        {
            APIFree(service_references);
            MHSI_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "ProcessGridWindowInBandEvents",
                        "@@@@@@ Memory UnAvailable For %u @@@@@ BOX DIES SOON",
                        (number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO))));
        }
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                    "ProcessGridWindowInBandEvents",
                    "@@@@@@ Memory UnAvailable For %u @@@@@ BOX DIES SOON",
                    (number_of_services * sizeof(MHSI_API_SERVICE_REF))));
    }
#else
#ifdef STORE_EITSC_ONLY_IN_CDB
    status = CDB_CCI_GetGridWindowInBandEvents(grid_flags, grid_req, grid_resp);
#else

#ifdef IP_CMDC_SI_CLIENT
    request_start_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time);
#endif /* IP_CMDC_SI_CLIENT */

    request_end_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time) + grid_req->window_duration;

    grid_resp_serv = grid_resp->grid_resp_serv;

    info_req_flag = grid_req->flag;

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ProcessGridWindowInBandEvents",
                "num_services %u",
                grid_resp->num_services));

    for(j = 0; j < grid_resp->num_services; j++)
    {
        status = OK;

        total_events_retrieved = 0;

        event_pf = grid_req->include_current_event;

        first_event = (UBYTE)TRUE;

        if(grid_resp_serv != NULL)
        {
            if((p_grid_event = grid_resp_serv->p_grid_event) != NULL)/*check this*/
            {
                p_grid_event->start_date_time.mjd = grid_req->start_date_time.mjd;
                p_grid_event->start_date_time.mutc = grid_req->start_date_time.mutc;

                grid_resp_serv->no_of_events = grid_resp->no_of_events;

#ifdef IP_CMDC_SI_CLIENT
                CAL_MSG_L2((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "ProcessGridWindowInBandEvents",
                            "serv_ref 0x%x 0x%x 0x%x",
                            grid_resp_serv->serv_ref.service_id,
                            grid_resp_serv->serv_ref.transport_stream_id,
                            grid_resp_serv->serv_ref.original_network_id));

                if(OK == IsServiceAvailableInCAL(&grid_resp_serv->serv_ref))
                {
                    CAL_MSG_L2((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "ProcessGridWindowInBandEvents",
                                "service-requested is IP type. srv-ref = 0x%x.0x%x.0x%x",
                                grid_resp_serv->serv_ref.service_id,
                                grid_resp_serv->serv_ref.transport_stream_id,
                                grid_resp_serv->serv_ref.original_network_id));

                    /* Ip(cmdc) service */
                    (void)Cal_ProcessGridWindowInBandEvents(request_start_time,
                            request_end_time,
                            &grid_resp_serv->serv_ref,
                            p_grid_event,
                            grid_resp,
                            &total_events_retrieved,
                            grid_req->flag);
                }
                else
#endif /* !IP_CMDC_SI_CLIENT */
                {
                    while((grid_resp_serv->no_of_events != 0) && (OK == status))
                    {
                        events_retrieved = 0;

                        if(p_grid_event->event_title != NULL)
                        {
                            p_grid_event->event_title[0] = STRING_TERMINATOR;
                        }
                        if(p_grid_event->synopsis != NULL)
                        {
                            p_grid_event->synopsis[0] = STRING_TERMINATOR;
                        }
                        /* attempt to get the event in-band */
                        status = GetGridWindowInBandEvent(&grid_resp_serv->serv_ref/*grid_req->service_reference*/,
                                event_pf,
                                grid_resp->max_title_length,
                                grid_resp->max_synopsis_length,
                                p_grid_event,
                                (BOOLEAN)first_event,
                                info_req_flag );


                        first_event = (UBYTE)FALSE;

                        if(OK == status)
                        {
                            /* CQ 786423: Highlight remains on the last event when key_right is selected in guide */
                            /* If event start time falls outside the window size break the loop */
                            if( request_end_time <= (ConvertNdsTimeToTimeStamp(&p_grid_event->start_date_time)) )
                            {
                                break;
                            }

                            inband_status = OK;

                            events_retrieved = 1;

                            grid_resp_serv->no_of_events -= events_retrieved;

                            total_events_retrieved += events_retrieved;

                            /*
                             * now we must set the time index of the next
                             * grid event to refer to the new event we
                             * are after
                             *
                             * we will do this by adding the duration of the
                             * current event to the time of the event.
                             */

                            if(grid_resp_serv->no_of_events != 0)
                            {
                                if(events_retrieved != 0)
                                {
                                    /*
                                     * get the time of the next event
                                     * we are interested in and write it into the
                                     * p_grid_event array's next element
                                     */
                                    p_grid_event += (events_retrieved - 1); /*not reqd as only one evnt retrieved in INBAND but let it be there */


                                    temp_time.mjd = p_grid_event->start_date_time.mjd;
                                    temp_time.mutc = p_grid_event->start_date_time.mutc;

                                    (void)AddSecondsToNdsTime(&temp_time,
                                            (LONG)p_grid_event->event_duration);
                                    event_end_time = ConvertNdsTimeToTimeStamp(&temp_time);

                                    /* CQ 786423: Highlight remains on the last event when key_right is selected
                                       in guide */
                                    if(request_end_time > event_end_time)
                                    {
                                        p_grid_event++;

                                        p_grid_event->start_date_time.mjd = temp_time.mjd;
                                        p_grid_event->start_date_time.mutc = temp_time.mutc;
                                    }
                                    else
                                    {
                                        break;
                                    }
                                }/*End of (events_retrieved != 0)*/
                                /*
                                 * ELSE
                                 * we have not managed to retrieve any further
                                 * events, so we should exit.
                                 */
                            }/*End of (grid_resp_serv->no_of_events != 0)*/
                            /*
                             * ELSE
                             * we have filled the requested number of events
                             */
                        }/*End of (status == OK)*/
                        else if(event_pf == SI_PRESENT_EVENT)
                        {
                            event_pf = SI_FOLLOWING_EVENT;
                            status = OK;
                        }
                    }/*End of while loop */
                }

                grid_resp_serv->no_of_events = total_events_retrieved;
            }
            else
            {
                EIT_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessGridWindowInBandEvents", "p_grid_event is NULL"));

                status = ILLEGAL_PARAMETER;
            }

            grid_resp_serv++;

#ifdef ENABLE_OOB_SUPPORT
            if(status != OK && ((grid_flags == (UBYTE)((GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC))) || (grid_flags == (UBYTE)((GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC)))))
            {
                break;
            }
#endif /* ENABLE_OOB_SUPPORT */
        }
        else
        {
            EIT_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessGridWindowInBandEvents", "grid_resp_serv is NULL"));

            status = ILLEGAL_PARAMETER;
            break;
        }
    }

    if(status != OK)
    {
#ifndef IP_CMDC_SI_CLIENT /* ULive01495159 */
        if((grid_flags == (UBYTE)((GRID_FLAG_IN_BAND | GRID_FLAG_SYNC))) || (grid_flags == (UBYTE)((GRID_FLAG_IN_BAND | GRID_FLAG_ASYNC))))
#endif /* IP_CMDC_SI_CLIENT */
        {
            if(OK == inband_status)
            {
                status = OK;
            }
        }
    }
#endif
#endif
    EIT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessGridWindowInBandEvents",
                "Exit with status:0x%X ", status));

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ProcessGridWindowInBandEvents",
                "exit"));

    return(status);
}

#ifndef STORE_EITSC_ONLY_IN_CDB
#ifdef ENABLE_EITDB_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetEITDBEventInfoByEventId
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF
 *
 *  Parameters    : [in]*dvb_event_ref => Event ref of the event
 *                : [out]*event_info => to return event information
 *
 *  Changes       :
 *  Returns       : OK if all the event info are fetched else error
 *
 ******************************************************************************/
STATUS GetEITDBEventInfoByEventId(void *event_id,EITDB_EVENT_INFO *event_info)
{
    /*CQ1288145: Error should be returned only if the mandatory properties are not fetched*/
    STATUS event_info_status;
    CRID_INFO event_crid_info;
    NDS_TIME temp_time;
    GENRE_SCH_GRID_EVENT genre_grid_event;
    UBYTE synopsis_max_size = MAX_DVB_SYNOPSIS;
#ifdef DVB_EXTENDED_INFO_SUPPORT
    USHORT extended_synopsis_max_size = MAX_EVENT_EXTENDED_SYNOPSIS;
#endif
    SERVICE_REF serv_ref;
    DVB_EVENT_REF *dvb_event_ref = (DVB_EVENT_REF *)event_id;

    EITDB_FUNC_ENTRY();

    EITDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEITDBEventInfoByEventId","S:%u Id:%u",
                dvb_event_ref->service_id, dvb_event_ref->event_id));
    event_info->event_ref = *(dvb_event_ref);

    genre_grid_event.event_name = event_info->event_name;

    event_info_status = ProcessSchGetEventInfoByEventId((DVB_EVENT_REF*)dvb_event_ref,&genre_grid_event, MAX_DVB_TITLE);

    if(event_info_status == OK)
    {
        event_info->event_genre = genre_grid_event.event_genre;
        event_info->event_sub_genre = genre_grid_event.event_content;
        event_info->event_start_time.mutc = genre_grid_event.event_start_time;
        event_info->event_start_time.mjd = genre_grid_event.event_start_day;
        temp_time = event_info->event_start_time;
        AddSecondsToNdsTime(&temp_time,genre_grid_event.event_duration);
        event_info->event_end_time.mutc = temp_time.mutc;
        event_info->event_end_time.mjd = temp_time.mjd;
        event_info->event_rating = genre_grid_event.event_rating;
    }
    else
    {
        EITDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEITDBEventInfoByEventId","Event info not found"));
    }

    if(event_info_status == OK)
    {
        DVBSI_SchEventDescription(dvb_event_ref,&event_info->event_start_time,event_info->synopsis,&synopsis_max_size,TRUE);

#ifdef DVB_EXTENDED_INFO_SUPPORT
        DVBSI_GetDVBExtendedEventInfo(dvb_event_ref,&event_info->event_start_time,
                event_info->extended_synopsis, &extended_synopsis_max_size,TRUE);
#endif
        if(ProcessSchSeriesIdentifier(*dvb_event_ref,&event_crid_info) == OK)
        {
            event_info->series_id = event_crid_info.series_id;
        }

        serv_ref.service_id = dvb_event_ref->service_id;
        serv_ref.original_network_id = dvb_event_ref->original_network_id;
        serv_ref.transport_stream_id = dvb_event_ref->transport_stream_id;

        ExtractServiceName(&serv_ref,event_info->service_name,MAX_DVB_SERVICE_NAME);

#ifdef IP_CMDC_SI_CLIENT
        /*ULive01714374*/
        if (OK == Cal_ServiceRefToPseudoCh(&serv_ref, &event_info->logical_ch_num))
        {
                CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEITDBEventInfoByEventId", "Serv Ref %d %d %d LCN %d",
                                                            serv_ref.service_id,
                                                            serv_ref.transport_stream_id,
                                                            serv_ref.original_network_id,
                                                            event_info->logical_ch_num));
        }
        else
#endif
        if(ServiceRefToPseudoCh(&serv_ref,&event_info->logical_ch_num,BAT) != OK)
        {
            if(ServiceRefToPseudoCh(&serv_ref,&event_info->logical_ch_num,NIT) != OK)
            {
                ServiceRefToPseudoCh(&serv_ref,&event_info->logical_ch_num,SDT);
            }
        }
    }

    EITDB_FUNC_EXIT(event_info_status);
    return (event_info_status);
}

/*******************************************************************************
 *  Function Name : GetEITDBInBandEvents
 *  Description   : Fetch the events of the specified services in between a time window
 *
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [in]event_pf => Flag to indicate if the search should include or current event
 *                                 or following event
 *                 [in]fetch_all_events => Flag to indicate if the search should should fetch all
 *                                         events of the services from the start time
 *                 [in]include_end_time => Flag to indicate if the search should should consider
 *                                         the event ending at request end time or not
 *                 [out]*total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [in]*event_id_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        UBYTE event_pf,BOOLEAN fetch_all_events,BOOLEAN include_end_time,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    STATUS status = NOT_OK;
    STATUS open_table_status = NOT_OK;
    NDS_TIME temp_time;
    ULONG service_idx = 0;
    BOOLEAN first_event = TRUE;
    EITDB_SERVICE_INFO *epgcont_resp_serv = NULL;
    USHORT *event_id_list = (USHORT *)event_list;
    /*This is for sorting the events in descending order.This is an array of two, each 'sort_data' is for one subtable.
      During the search, the first event offset and last event offset are store in this array for each subtable.
      We have to do this way as for fetching the events in descending order we need to get the results from the last of
      search results. As we cannot store the total number of search results,we need to store the offsets of events to
      fetch it from the subtables while forming the final result list*/
    EITDB_SORT_DATA sort_data[2];
    BYTE sort_data_idx = 0;
    USHORT fetched_event_id = 0;
    ULONG req_num_of_events = epgcont_req->required_num_results;
    TIME_STAMP event_end_time = 0;
    TIME_STAMP request_end_time = 0;
    NDS_TIME request_start_time;
    ULONG event_duration = 0;
    USHORT evt_offset_idx = 0;
    ULONG num_of_evt_till_prev_serv = 0;
    ULONG offset_from_end_idx = 0;
    UBYTE present_following_event;
    DB_ACCESS_CONTROL access = {0};
#ifdef IP_CMDC_SI_CLIENT
    UBYTE err = OS_TIMEOUT;
#else
    UBYTE err = OS_NO_ERR;
#endif

    EITDB_FUNC_ENTRY();

    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__ ,"Request Start Time : %lu",ConvertNdsTimeToTimeStamp(&epgcont_req->start_date_time)));
    request_end_time = ConvertNdsTimeToTimeStamp(&epgcont_req->start_date_time) + epgcont_req->window_duration;
    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Request End Time : %lu",request_end_time));

    epgcont_resp_serv = epgcont_resp->eitdb_resp_serv;

    /*Lock the sources, as we don't want to get the results from an updating source*/
    open_table_status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
#ifdef IP_CMDC_SI_CLIENT
    EVENT_LIST_SEM_PEND(err);
#endif

    if((open_table_status == OK)&&(err == OS_NO_ERR))
    {
        for(service_idx = 0;service_idx < epgcont_resp->num_services;service_idx++,epgcont_resp_serv++)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Searching for events for service: <%hu,%hu,%hu>",
                                                          epgcont_resp_serv->serv_ref.original_network_id,
                                                          epgcont_resp_serv->serv_ref.transport_stream_id,
                                                          epgcont_resp_serv->serv_ref.service_id));
            status = OK;
            /*This is to indicate when we have to fetch the events from the following event.
              Once the first event is found this is made as false */
            first_event = TRUE;
            /*This is required to do for every service as the offsets for events per service will be different*/
            memset(sort_data,0,sizeof(EITDB_SORT_DATA) * 2);
            sort_data_idx = 0;

            request_start_time.mjd = epgcont_req->start_date_time.mjd;
            request_start_time.mutc = epgcont_req->start_date_time.mutc;
            present_following_event = event_pf;
            while(OK == status)
            {
                /*Fetch a single event based on the start time*/
                status = GetEITDBInBandEvent(&access,&epgcont_resp_serv->serv_ref,present_following_event,
                                             &request_start_time,&event_duration,&fetched_event_id,
                                             &evt_offset_idx,first_event);
#ifdef IP_CMDC_SI_CLIENT
                if(status == DB_SUB_TABLE_UNAVAILABLE)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Searching for events for the service in CAL"));

                    /*The events for this service should be checked only in CAL only if there is no subtable scheduled for
                      this service*/
                    status = CAL_GetEITDBInBandEvent(&epgcont_resp_serv->serv_ref,present_following_event,&request_start_time,
                                                     first_event,&event_duration,&fetched_event_id,&evt_offset_idx);
                }
#endif
                if(OK == status)
                {
                    first_event = FALSE;
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"One event found, Event ref<%hu,%hu,%hu,%hu>",
                                epgcont_resp_serv->serv_ref.original_network_id,
                                epgcont_resp_serv->serv_ref.transport_stream_id,
                                epgcont_resp_serv->serv_ref.service_id,fetched_event_id));
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Request End Time: %lu, Found Event Start Time: %lu",
                                request_end_time,ConvertNdsTimeToTimeStamp(&request_start_time)));

                    /*Start time of the fetched event*/
                    temp_time.mjd = request_start_time.mjd;
                    temp_time.mutc = request_start_time.mutc;

                    AddSecondsToNdsTime(&temp_time,(LONG)event_duration);

                    /*End time of the fetched event*/
                    event_end_time = ConvertNdsTimeToTimeStamp(&temp_time);

                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Found Event End Time: %lu",event_end_time));

                    /*If we have to fetch all events from the specified start time, no need to check for the end time of events*/
                    if(fetch_all_events != TRUE)
                    {
                        if(epgcont_req->window_duration != 0)
                        {
                            /*if event at end time is not be included for search, break if the request end time is equal to
                              event end time*/
                            if((request_end_time < (ConvertNdsTimeToTimeStamp(&request_start_time)))||
							    /*CQ 1725922: Changing the end time interpretation to include the event running at the end time*/
                               ((include_end_time == FALSE)&&(request_end_time <= event_end_time)))
                            {
                                break;
                            }
                        }
                    }
                    /*Update the total number of events found*/
                    (*total_num_results)++;

                    if(sort_order_asc == TRUE)
                    {
                        /*This will make the event list in ascending order of event start time
                          as the events are stored chronologically*/
                        if((epgcont_req->start_index < *total_num_results) && (req_num_of_events != 0))
                        {
                            *event_id_list++ = fetched_event_id;
                            epgcont_resp_serv->no_of_events++;
                            req_num_of_events--;
                        }
                    }
                    else
                    {
                        /*For descending order store the offsets of the first and last event found during search for every subtable*/
                        if(sort_data[sort_data_idx].mjd == 0)
                        {
                            sort_data[sort_data_idx].mjd = request_start_time.mjd;
                            sort_data[sort_data_idx].start_evt_offset = evt_offset_idx;
                        }
                        else if(evt_offset_idx <= sort_data[sort_data_idx].end_evt_offset)
                        {
                            sort_data_idx++;
                            sort_data[sort_data_idx].mjd = request_start_time.mjd;
                            sort_data[sort_data_idx].start_evt_offset = evt_offset_idx;
                        }
                        sort_data[sort_data_idx].end_evt_offset = evt_offset_idx;
                    }

                    /* CQ 786423: Highlight remains on the last event when key_right is selected in guide */
                    if((fetch_all_events == TRUE)||(request_end_time > event_end_time))
                    {
                        request_start_time.mjd = temp_time.mjd;
                        request_start_time.mutc = temp_time.mutc;
                    }
                    else
                    {
                        break;
                    }
                }/*End of (status == OK)*/
                else if(present_following_event == SI_PRESENT_EVENT)
                {
                    present_following_event = SI_FOLLOWING_EVENT;
                    status = OK;
                }
            } /*End of while loop */

            /*Sort based on descending order will happen here*/
            if((sort_order_asc == FALSE)&&(epgcont_req->start_index < *total_num_results)&&(req_num_of_events != 0))
            {
                /*For fetching the events only for the first service if the start index falls in between the events,
                  the event to read should be modified according to the start index*/
                if(req_num_of_events == epgcont_req->required_num_results)
                {
                    offset_from_end_idx = epgcont_req->start_index - num_of_evt_till_prev_serv;
                    if((sort_data[sort_data_idx].start_evt_offset + offset_from_end_idx) > sort_data[sort_data_idx].end_evt_offset)
                    {
                        offset_from_end_idx -= (sort_data[sort_data_idx].end_evt_offset - sort_data[sort_data_idx].start_evt_offset);
                        sort_data_idx--;
                    }
                    sort_data[sort_data_idx].end_evt_offset -= offset_from_end_idx;
                }

                /*Copy the events to the aggregted list*/
                /*We have to first take the second subtable to start with if the search items spans to second subtable*/
                for(;(sort_data_idx >= 0)&&(req_num_of_events > 0);sort_data_idx--)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort data index: %hu",sort_data_idx));

                    if(sort_data[sort_data_idx].mjd != 0)
                    {
                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort data start index: %hu",sort_data[sort_data_idx].start_evt_offset));
                        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Sort data end index: %hu",sort_data[sort_data_idx].end_evt_offset));

                        for(evt_offset_idx = sort_data[sort_data_idx].end_evt_offset;evt_offset_idx >= sort_data[sort_data_idx].start_evt_offset;evt_offset_idx--)
                        {
                            status = GetEITDBInBandEventByOffset(&access,&epgcont_resp_serv->serv_ref,evt_offset_idx,sort_data[sort_data_idx].mjd,&fetched_event_id);
                            if((status == OK)&&(req_num_of_events > 0))
                            {
                                *event_id_list++ = fetched_event_id;
                                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Copying event id: %hu",fetched_event_id));
                                epgcont_resp_serv->no_of_events++;
                                req_num_of_events --;
                            }
                            if(evt_offset_idx == sort_data[sort_data_idx].start_evt_offset)
                            {
                                break;
                            }
                        }
                    }
                }
            }
            num_of_evt_till_prev_serv = *total_num_results;
        }
    }

    if(open_table_status == OK)
    {
        CloseTable(&access);
    }

#ifdef IP_CMDC_SI_CLIENT
    if(err == OS_NO_ERR)
    {
        EVENT_LIST_SEM_POST();
    }
#endif

    EITDB_FUNC_EXIT(status);
    return(status);
}

/*******************************************************************************
 *  Function Name : GetEITDBAllEventsDescending
 *  Description   : Fetch all the events of the specified services in descending order
 *
 *  Parameters    : [in]*access => Databse access handle
 *                  [in]*tid_extensions => Extensions to locate subtable
 *                  [in]*epgcont_resp_serv => The structure for holding the response of the search
 *                                            (service list and no of events found for each service)
 *                  [in]*epgcont_req => The time params for the search
 *                  [out]*total_num_results => Total number of results found for the search query
 *                  [in]*event_id_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetEITDBAllEventsDescending(TID_EXTENSIONS *tid_extensions,EITDB_SERVICE_INFO *epgcont_resp_serv,
                                          EITDB_WINDOW_REQ *epgcont_req,ULONG *total_num_results,USHORT *event_id_list)
{
    STATUS status;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_EVT_NORM *start_of_norm_events;
    ULONG event_idx = 0;
    EIT_INTERMEDIATE_DATA_HEADER *norm_inter_header;
    EIT_NORM_INTERMEDIATE *start_of_inter_events;
    EIT_NORM_INTERMEDIATE *inter_event;
    ULONG temp_event_idx;
    DB_ACCESS_CONTROL access;

    EITDB_FUNC_ENTRY();

    status = OpenTable(&access,EIT_SCHED,EITSC_TIMEOUT,XCONNECTION_INVALID);
    if(status == OK)
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITSC table opened successfully"));

        /*Since we have to fetch the events in descending order,locate the events from the last subtable*/
        status = LocateLastEitScSubTable(&access,tid_extensions);

        while(status == OK)
        {
            status = LockEitSubtableData(&access,(void **)&norm_data_header,NULL);
            if(status == OK)
            {
                (*total_num_results) += norm_data_header->events_stored;
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subtable Norm data Locked, Number of events stored in subtable: %hu",
                                                                         norm_data_header->events_stored));
                if((epgcont_req->start_index < *total_num_results) && (epgcont_req->required_num_results > 0))
                {
                    start_of_norm_events = (EIT_EVT_NORM *)(norm_data_header + 1);
                    /*If the start index falls in between the events of a service, then the event fetching has
                      to start from between. In descending case event reading has to be done from end*/
                    if(epgcont_req->start_index >= (*total_num_results - norm_data_header->events_stored))
                    {
                        event_idx = *total_num_results - epgcont_req->start_index;
                    }
                    else
                    {
                        event_idx = norm_data_header->events_stored;
                    }
                    /*Copy the event ids to the aggregated event list*/
                    for(;(event_idx != 0)&&(epgcont_req->required_num_results > 0);event_idx--)
                    {
                        *event_id_list++ = start_of_norm_events[event_idx - 1].event_id;
                        epgcont_resp_serv->no_of_events++;
                        epgcont_req->required_num_results--;
                    }
                }
                UnlockEitSubtableData(&access);
            }
            else
            {
                status = LockEitSubtableInterData(&access,(void **)&norm_inter_header,NULL);
                if(status == OK)
                {
                    (*total_num_results) += norm_inter_header->events_stored;
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subtable Inter data Locked,Number of events stored in subtable: %hu",
                                                                             norm_inter_header->events_stored));
                    if((epgcont_req->start_index < *total_num_results) && (epgcont_req->required_num_results > 0))
                    {
                        start_of_inter_events = (EIT_NORM_INTERMEDIATE *)&norm_inter_header[1];
                        inter_event =  start_of_inter_events + norm_inter_header->first_event;
                        /*If the start index falls in between the events of a service, then the event fetching has
                          to start from between. In descending case event reading has to be done from end*/
                        if(epgcont_req->start_index >= (*total_num_results - norm_inter_header->events_stored))
                        {
                            event_idx = *total_num_results - epgcont_req->start_index;
                        }
                        else
                        {
                            event_idx = norm_inter_header->events_stored;
                        }

                        for(;(event_idx != 0) && (epgcont_req->required_num_results > 0);event_idx--)
                        {
                            /*For inter we have to move like this as the events are stored as linked list*/
                            for(temp_event_idx = 1;temp_event_idx < event_idx;temp_event_idx++)
                            {
                                inter_event = start_of_inter_events + inter_event->next_event;
                            }
                            /*Copy the event ids to the aggregated event list*/
                            *event_id_list++ = inter_event->evt.event_id;
                            epgcont_resp_serv->no_of_events++;
                            epgcont_req->required_num_results--;
                            inter_event = start_of_inter_events + norm_inter_header->first_event;
                        }
                    }
                    UnlockEitSubtableInterData(&access);
                }
           }
           EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Locating Previous Subtable"));
           status = LocatePrevEitScSubTable(&access,tid_extensions);
        }
        CloseTable(&access);
    }

#ifdef IP_CMDC_SI_CLIENT
    if((status == DB_SUB_TABLE_UNAVAILABLE)||(status == DB_TABLE_INVALID)||(status == DB_TABLE_TIMEOUT))
    {
        /*Service not present in EIT SI. Try in CAL cache*/
        SERVICE_REF serv_ref;
        ULONG num_of_events = 0;

        serv_ref.service_id = tid_extensions->table_id_extension_1;
        serv_ref.transport_stream_id = tid_extensions->table_id_extension_2;
        serv_ref.original_network_id = tid_extensions->table_id_extension_3;

        num_of_events = CAL_GetEITDBAllEventsDescending(&serv_ref,epgcont_req->start_index,
                                                      epgcont_req->required_num_results,event_id_list,total_num_results);
        if(num_of_events)
        {
            epgcont_resp_serv->no_of_events = num_of_events;
            epgcont_req->required_num_results -= num_of_events;
            event_id_list += num_of_events;
        }
    }
#endif

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : GetEITDBAllEventsAscending
 *  Description   : Fetch all the events of the specified services in ascending order
 *
 *  Parameters    :[in]*tid_extensions => Extensions to locate subtable
 *                 [in]*epgcont_resp_serv => The structure for holding the response of the search
 *                                           (service list and no of events found for each service)
 *                 [in]*epgcont_req => The time params for the search
 *                 [out]*total_num_results => Total number of results found for the search query
 *                 [in]*event_id_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
static STATUS GetEITDBAllEventsAscending(TID_EXTENSIONS *tid_extensions,EITDB_SERVICE_INFO *epgcont_resp_serv,
                                         EITDB_WINDOW_REQ *epgcont_req,ULONG *total_num_results,
                                         USHORT *event_id_list)
{
    STATUS status;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_EVT_NORM *start_of_norm_events;
    ULONG event_idx = 0;
    EIT_INTERMEDIATE_DATA_HEADER *norm_inter_header;
    EIT_NORM_INTERMEDIATE *start_of_inter_events;
    EIT_NORM_INTERMEDIATE *inter_event;
    ULONG temp_event_idx;
    DB_ACCESS_CONTROL access;

    EITDB_FUNC_ENTRY();

    status = OpenTable(&access,EIT_SCHED,EITSC_TIMEOUT,XCONNECTION_INVALID);
    if(status == OK)
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITSC table opened successfully"));

        /*Since we have to fetch the events in ascending order, locate the events from the first subtable*/
        status = LocateFirstEitScSubTable(&access,tid_extensions);

        while(status == OK)
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subtable Located"));
            status = LockEitSubtableData(&access,(void **)&norm_data_header,NULL);
            if(status == OK)
            {
                (*total_num_results) += norm_data_header->events_stored;
                EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subtable Norm data Locked,Number of events stored in subtable: %hu",
                                                                          norm_data_header->events_stored));

                if((epgcont_req->start_index < *total_num_results) && (epgcont_req->required_num_results > 0))
                {
                    start_of_norm_events = (EIT_EVT_NORM *)(norm_data_header + 1);
                    /*If the start index falls in between the events of a service, then the event fetching has
                      to start from between*/
                    if(epgcont_req->start_index >= (*total_num_results - norm_data_header->events_stored))
                    {
                        event_idx = epgcont_req->start_index - (*total_num_results - norm_data_header->events_stored);
                    }
                    /*Copy the event ids to the aggregated event list*/
                    for(;(event_idx < norm_data_header->events_stored) && (epgcont_req->required_num_results > 0);event_idx++)
                    {
                        *event_id_list++ = start_of_norm_events[event_idx].event_id;
                        epgcont_resp_serv->no_of_events++;
                        epgcont_req->required_num_results--;
                    }
                }
                UnlockEitSubtableData(&access);
            }
            else
            {
                status = LockEitSubtableInterData(&access,(void **)&norm_inter_header,NULL);
                if(status == OK)
                {
                    (*total_num_results) += norm_inter_header->events_stored;
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subtable Inter data Locked,Number of events stored in subtable: %hu",
                                                                              norm_inter_header->events_stored));
                    if((epgcont_req->start_index < *total_num_results) && (epgcont_req->required_num_results > 0))
                    {
                        start_of_inter_events = (EIT_NORM_INTERMEDIATE *)(norm_inter_header + 1);
                        inter_event =  start_of_inter_events + norm_inter_header->first_event;
                        /*If the start index falls in between the events of service, then the event fetching has
                          to start from between*/
                        if(epgcont_req->start_index >= (*total_num_results - norm_inter_header->events_stored))
                        {
                            event_idx = epgcont_req->start_index - (*total_num_results - norm_inter_header->events_stored);
                        }
                        /*For inter we have to move like this as the events are stored as linked list*/
                        for(temp_event_idx = 0;temp_event_idx < event_idx;temp_event_idx++)
                        {
                            inter_event = start_of_inter_events + inter_event->next_event;
                        }
                        /*Copy the event ids to the aggregated event list*/
                        for(;(event_idx < norm_inter_header->events_stored) && (epgcont_req->required_num_results > 0);event_idx++)
                        {
                            *event_id_list++ = inter_event->evt.event_id;
                            inter_event = start_of_inter_events + inter_event->next_event;
                            epgcont_resp_serv->no_of_events++;
                            epgcont_req->required_num_results--;
                        }
                    }
                    UnlockEitSubtableInterData(&access);
                }
            }
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Locating Next Subtable"));
            status = LocateNextEitScSubTable(&access,tid_extensions);
        }
        CloseTable(&access);
    }

#ifdef IP_CMDC_SI_CLIENT
    if((status == DB_SUB_TABLE_UNAVAILABLE)||(status == DB_TABLE_INVALID)||(status == DB_TABLE_TIMEOUT))
    {
        /*Service not present in EIT SI. Try in CAL cache*/
        SERVICE_REF serv_ref;
        ULONG num_of_events = 0;

        serv_ref.service_id = tid_extensions->table_id_extension_1;
        serv_ref.transport_stream_id = tid_extensions->table_id_extension_2;
        serv_ref.original_network_id = tid_extensions->table_id_extension_3;

        num_of_events = CAL_GetEITDBAllEventsAscending(&serv_ref,epgcont_req->start_index,
                                                      epgcont_req->required_num_results,event_id_list,total_num_results);
        if(num_of_events)
        {
            epgcont_resp_serv->no_of_events = num_of_events;
            epgcont_req->required_num_results -= num_of_events;
            event_id_list += num_of_events;
            status = OK;
        }
    }
#endif
    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : GetEITDBInBandAllEvents
 *  Description   : Fetch all the events of the specified services(used for browse)
 *
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [out]* total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [in]*event_id_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandAllEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
                               ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    STATUS status = NOT_OK;
    USHORT service_idx = 0;
    EITDB_SERVICE_INFO *epgcont_resp_serv = NULL;
    TID_EXTENSIONS tid_extensions;
    USHORT *event_id_list = (USHORT *)event_list;

    EITDB_FUNC_ENTRY();

    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Start index: %lu,Require num_of_results: %lu",
                                                              epgcont_req->start_index,epgcont_req->required_num_results));
    epgcont_resp_serv = epgcont_resp->eitdb_resp_serv;

    /*Fetch events for the specified services in loop*/
    for(service_idx = 0;service_idx < epgcont_resp->num_services;service_idx++,epgcont_resp_serv++)
    {
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Fetching events for serv ref: <%hu,%hu,%hu>",
                                                                  epgcont_resp_serv->serv_ref.original_network_id,
                                                                  epgcont_resp_serv->serv_ref.transport_stream_id,
                                                                  epgcont_resp_serv->serv_ref.service_id));

        tid_extensions.table_id_extension_1 = epgcont_resp_serv->serv_ref.service_id;
        tid_extensions.table_id_extension_2 = epgcont_resp_serv->serv_ref.transport_stream_id;
        tid_extensions.table_id_extension_3 = epgcont_resp_serv->serv_ref.original_network_id;
        tid_extensions.sub_table_id_mask = EXTENSIONS_123;

        if(sort_order_asc == TRUE)
        {
            /*Called when the events are fetched in ascending order*/
            status = GetEITDBAllEventsAscending(&tid_extensions,epgcont_resp_serv,
                                                 epgcont_req,total_num_results,event_id_list);
        }
        else
        {
            /*Called when the events are fetched in descending order*/
            status = GetEITDBAllEventsDescending(&tid_extensions,epgcont_resp_serv,
                                                 epgcont_req,total_num_results,event_id_list);
        }
        /*Move the event id list pointing to the next free event id slot.*/
        event_id_list += epgcont_resp_serv->no_of_events;
        EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of events fetched: %lu",
                                                                  epgcont_resp_serv->no_of_events));
    }

    EITDB_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetEITDBInBandEvent
 *  Description   : This function will retrieve event id and event offset in norm/inter
 *                  for a single event and write it into grid_event structure from the
 *                  STB schedule cache
 *
 *  Parameters    : [in]*service_reference =>service to enquire about
 *                : [in]present_following => include the present event in the response or not
 *                : [in]*request_start_time => start time to search and event from
 *                : [out]event_duration => duration of the found event
 *                : [out]*event_id => event id of the found event
 *                : [out]*event_offset_index => event offset of the found event
 *                : [in]first_event => TRUE if first event of search else FALSE
 *
 *  Changes       :
 *  Returns       : OK if event found else event not found
 *
 ******************************************************************************/

static STATUS GetEITDBInBandEvent(DB_ACCESS_CONTROL *access,SERVICE_REF *service_reference,UBYTE present_following,
                                  NDS_TIME *request_start_time,ULONG *event_duration,
                                  USHORT *event_id,USHORT *event_offset_index,BOOLEAN first_event)
{
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header;
    TID_EXTENSIONS tid_extensions;
    DIS_SEARCH_TIMES search;
    USHORT start_date;
    USHORT st_Xover_date = 0; /* This will be set to 1 for subtable cross over scenario */
    STATUS status;
    USHORT days = 0;
    BOOLEAN locate_subtable = TRUE;

    /* Store gridevent time and data in case we want to return error */
    USHORT tempStartDay = request_start_time->mjd;
    ULONG tempStartTime = request_start_time->mutc;

    EITDB_FUNC_ENTRY();

    tid_extensions.table_id_extension_1 = service_reference->service_id;
    tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_reference->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    search.present_following = present_following;
    search.requested_time = (request_start_time->mutc / DIS_START_TIME_OFFSET);

    status = LocateEitSchedSubTable(access,&tid_extensions, request_start_time->mjd, NORM_EITSC_DATA);

    do
    {
        if((status == OK) && ((status = LockEitSubtableData(access, (void**)&norm_data_header, &start_date)) == OK))
        {
            EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetEITDBInBandEvent", "EIT Final Data"));
            if (request_start_time->mjd < start_date)
            {
                /* This can only happen if we call LocateNextSubtable for following event*/
                request_start_time->mjd = start_date;
                search.requested_time = 0;
            }
            /* get day offset, should = 0 - 3 */
            /* st_Xover_date will be set to 1 for subtable cross over scenario */
            request_start_time->mjd -= st_Xover_date;
            search.day = request_start_time->mjd - start_date;
            search.requested_time += ((st_Xover_date == 1)?DIS_DAY_SEC_OFFSET:0);
            if(present_following == SI_PRESENT_EVENT)
            {
                status = EITDBProcessSchEventPresent(norm_data_header,request_start_time,event_duration,
                                                       event_id,event_offset_index,&search);
            }
            else
            {
                status = EITDBProcessSchEventFollowing(norm_data_header,request_start_time,event_duration,
                                                        event_id,event_offset_index,&search,first_event);
            }
            UnlockEitSubtableData(access);
        }
        /* try intermediate data */
        else
        {
            /* This condition will be checked for first time only */
            if(locate_subtable == TRUE)
            {
                status = LocateEitSchedSubTable(access, &tid_extensions,request_start_time->mjd,INTER_EITSC_DATA);
            }
            else
            {
                status = OK;
            }

            if(status == OK)
            {
                status = LockEitSubtableInterData(access, (void**)&inter_header, &start_date);

                if (status == OK)
                {
                    EITDB_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetEITDBInBandEvent","EIT Inter Data"));

                    if (request_start_time->mjd < start_date)
                    {
                        /* This can only happen if we call LocateNextSubtable for following event*/
                        request_start_time->mjd = start_date;
                        search.requested_time = 0;
                    }
                    /* get day offset, should = 0 - 3 */
                    search.day = request_start_time->mjd - start_date;

                    if(present_following == SI_PRESENT_EVENT)
                    {
                        status = EITDBProcessSchInterEventPresent(inter_header,request_start_time,event_duration,
                                                                  event_id,event_offset_index,&search);
                    }
                    else
                    {
                        status = EITDBProcessSchInterEventFollowing(inter_header,request_start_time,event_duration,
                                                                    event_id,event_offset_index,&search,first_event);
                    }
                    UnlockEitSubtableInterData(access);
                }
            }
        }
        /* Resetting locate_subtable to TRUE */
        locate_subtable = TRUE;
        /*ULive01938871: Do this only if the start time of the first event falls in a gap of event SI,
                         else we will go to the first same table in loop, untill the gap is filled */
        if((present_following == SI_PRESENT_EVENT) && (first_event == TRUE) &&
           ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
        {
            /* Event is not found in the required 4_7 subtable, thus it can
               be searched in 0_3 subtable to check any previous event of
               it spills over the required day subtable*/
            if (OK == GetEitScSubtableDays(access, &days))
            {
                if (DAYS_4_7 == (EIT_SCHED_DAYS)days)
                {
                    if (OK == LocateFirstEitScSubTable(access, &tid_extensions))
                    {
                        st_Xover_date = 1;
                        status = OK;
                        locate_subtable = FALSE;
                    }
                }
            }
        }
        else if ((present_following == SI_FOLLOWING_EVENT) &&
             ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
        {
            if (OK == LocateNextEitScSubTable(access, &tid_extensions))
            {
                status = OK;
                locate_subtable = FALSE;
            }
        }
    }while((status == OK) && (locate_subtable == FALSE));

    if (status != OK)
    {
        request_start_time->mjd = tempStartDay ;
        request_start_time->mutc = tempStartTime ;
    }

    EITDB_FUNC_EXIT(status);
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : FindEITDBInBandEventInEventList
 *  Description   : This function searches for the events present in the eitdb
 *                  search list and updates the list with if the event is found
 *                  or not
 *
 *  Parameters    : [in_out]*search_event_list => The list containing the list
 *                          of events to find.
 *                : [in]no_of_events => No of events present in the list
 *                  [out]*total_num_events => Total number of events actually found
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void FindEITDBInBandEventInEventList(EITDB_EVENT_SEARCH_LIST *search_event_list,
                                     ULONG no_of_events, ULONG *total_num_events)
{
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    EITDB_EVENT_SEARCH_LIST *event_list = search_event_list;
    STATUS status = NOT_OK;
#ifdef IP_CMDC_SI_CLIENT
    GENRE_SCH_GRID_EVENT event_info = {0};
#endif

    EITDB_FUNC_ENTRY();

    if(event_list != NULL)
    {
        /*Search for all the events in the list*/
        while(event_list < (search_event_list + no_of_events))
        {
            status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
            if(status == OK)
            {
                tid_extensions.table_id_extension_1 = event_list->event_ref.service_id;
                tid_extensions.table_id_extension_2 = event_list->event_ref.transport_stream_id;
                tid_extensions.table_id_extension_3 = event_list->event_ref.original_network_id;
                tid_extensions.sub_table_id_mask = EXTENSIONS_123;

                status = LocateFirstEitScSubTable(&access, &tid_extensions);
                while(status == OK)
                {
                    status = LockEitSubtableData(&access, (void**)&norm_data_header,&event_list->event_start_time.mjd);
                    if(status == OK)
                    {
                        /*Search for the event in the norm data*/
                        status = EITDBGetNormEventStartTimeByEventId(norm_data_header,event_list->event_ref.event_id,&event_list->event_start_time);
                        if(status == OK)
                        {
                            /*Mark the event as found in the list*/
                            event_list->event_found = TRUE;
                        }
                        UnlockEitSubtableData(&access);
                    }
                    else
                    {
                        status = LockEitSubtableInterData(&access, (void**)&inter_data_header,&event_list->event_start_time.mjd);
                        if(status == OK)
                        {
                            /*Search for the event in the inter data*/
                            status = EITDBGetInterEventStartTimeByEventId(inter_data_header,event_list->event_ref.event_id,&event_list->event_start_time);
                            if(status == OK)
                            {
                                /*Mark the event as found in the list*/
                                event_list->event_found = TRUE;
                            }
                            UnlockEitSubtableInterData(&access);
                        }
                    }
                    if(status != OK)
                    {
                        status = LocateNextEitScSubTable(&access, &tid_extensions);
                    }
                    else
                    {
                        /*Update the total number of events found*/
                        (*total_num_events)++;
                        break;
                    }
                }
                CloseTable(&access);
            }

#ifdef IP_CMDC_SI_CLIENT
            if((status == DB_SUB_TABLE_UNAVAILABLE)||(status == DB_TABLE_TIMEOUT))
            {
                status = Cal_GetEventInfoByEventId(&event_list->event_ref,&event_info, 0);
                if(status == OK)
                {
                    event_list->event_found = TRUE;
                    event_list->event_start_time.mjd = event_info.event_start_day;
                    event_list->event_start_time.mutc = event_info.event_start_time;
                    /*Update the total number of events found*/
                    (*total_num_events)++;
                }
            }
#endif
            /*Proceed to the next event in the list*/
            event_list++;
        }
    }
    EITDB_FUNC_EXIT(OK);
}

/*******************************************************************************
 *
 *  Function Name : GetEITDBInBandEventByOffset
 *  Description   : This function will retrieve event id of an event indicated by
 *                  the event offset
 *
 *  Parameters    : [in]*service_reference =>service to enquire about
 *                : [in]event_offset_idx => Offset of the event in norm/inter data
 *                : [in]start_event_mjd => MJD of the event. This is used to find
 *                                         the subtable
 *                : [out]*event_id =>event id of the event
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS GetEITDBInBandEventByOffset(DB_ACCESS_CONTROL *access,SERVICE_REF *service_reference,
                                          USHORT event_offset_idx,USHORT start_event_mjd,USHORT *event_id)
{
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    TID_EXTENSIONS tid_extensions;
    STATUS status;

    EITDB_FUNC_ENTRY();

    tid_extensions.table_id_extension_1 = service_reference->service_id;
    tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_reference->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    status = LocateEitSchedSubTable(access,&tid_extensions,start_event_mjd,NORM_EITSC_DATA);
    if(status == OK)
    {
        status = LockEitSubtableData(access, (void**)&norm_data_header,NULL);
        if(status == OK)
        {
            status = EITDBFetchNormEventIdByOffset(norm_data_header,event_offset_idx,event_id);
            UnlockEitSubtableData(access);
        }
    }
    /* try intermediate data */
    else
    {
        status = LocateEitSchedSubTable(access, &tid_extensions, start_event_mjd,INTER_EITSC_DATA);
        if(status == OK)
        {
            status = LockEitSubtableInterData(access, (void**)&inter_data_header,NULL);
            if (status == OK)
            {
                status = EITDBFetchInterEventIdByOffset(inter_data_header,event_offset_idx,event_id);
                UnlockEitSubtableInterData(access);
            }
        }
    }

#ifdef IP_CMDC_SI_CLIENT
    if(status == DB_SUB_TABLE_UNAVAILABLE)
    {
        status = CAL_GetEventIdByOffset(service_reference,event_offset_idx,event_id);
    }
#endif

    EITDB_FUNC_EXIT(status);
    return(status);
}

#elif defined (ENABLE_MHSI_SUPPORT)

/*******************************************************************************
 *
 *  Function Name : FindEITDBInBandEventInEventList
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    : [in_out]*search_event_list => The list containing the list
 *                          of events to find.
 *                : [in]no_of_events => No of events present in the list
 *                  [out]*total_num_events => Total number of events actually found
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void FindEITDBInBandEventInEventList(EITDB_EVENT_SEARCH_LIST *search_event_list,
        ULONG no_of_events, ULONG *total_num_events)
{

}

/*******************************************************************************
 *  Function Name : GetEITDBInBandAllEvents
 *  Description   : Fetch all the events of the specified services(used for browse)
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [out]* total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [out]*event_list => The list of row_id found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandAllEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    return (NOT_OK);
}

/*******************************************************************************
 *  Function Name : GetEITDBInBandEvents
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [in]event_pf => Flag to indicate if the search should include or current event
 *                                 or following event
 *                 [in]fetch_all_events => Flag to indicate if the search should fetch all
 *                                         events of the services from the start time
 *                 [in]include_end_time => Flag to indicate if the search should consider
 *                                         the event ending at request end time or not
 *                 [out]*total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [out]*event_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        UBYTE event_pf,BOOLEAN fetch_all_events,BOOLEAN include_end_time,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    return (NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : GetEITDBEventInfoByEventId
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    : [in]*event_id => row_id of the event
 *                : [out]*event_info => to return event information
 *
 *  Changes       :
 *  Returns       : OK if all the event info are fetched else error
 *
 ******************************************************************************/
STATUS GetEITDBEventInfoByEventId(void *event_id,EITDB_EVENT_INFO *event_info)
{
    return (NOT_OK);
}

#endif /* ENABLE_EITDB_SUPPORT */

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : GetInBandEvent
 *  Description   : This function will retrieve information about a single
 *                : event and write it into the grid_event structure from the
 *                : STB schedule cache
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_size
 *                :     - max event name length of each grid event element
 *                : GENRE_SCH_GRID_EVENT *grid_event
 *                :     - event structure to write too
 *
 *  Changes       : grid_event
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetInBandEvent (
        SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_size,
        GENRE_SCH_GRID_EVENT *grid_event,
        BOOLEAN first_event )
{
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    DIS_SEARCH_TIMES search;
    USHORT start_date;
    STATUS status;
    NDS_TIME event_time_date;
    BOOLEAN locate_subtable = TRUE;

    /* Store gridevent time and data in case we want to return error */
    USHORT tempStartDay = grid_event->event_start_day;
    ULONG tempStartTime = grid_event->event_start_time;

    event_time_date.mjd = grid_event->event_start_day;
    event_time_date.mutc = grid_event->event_start_time;

    tid_extensions.table_id_extension_1 = service_reference->service_id;
    tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_reference->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

    if (status == OK)
    {
        search.present_following = present_following;
        search.requested_time = (grid_event->event_start_time / DIS_START_TIME_OFFSET);

        status = LocateEitSchedSubTable(&access, &tid_extensions, grid_event->event_start_day, NORM_EITSC_DATA);

        do
        {
            if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date)) == OK))
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandEvent", "EIT Final Data"));
                if (grid_event->event_start_day < start_date)
                {
                    /* This can only happen if we call LocateNextSubtable
                       for following event*/
                    grid_event->event_start_day = start_date;
                    search.requested_time = 0;
                }
                /* get day offset, should = 0 - 3 */
                search.day = grid_event->event_start_day - start_date;
                if(present_following == SI_PRESENT_EVENT)
                {
                    status = ProcessSchEventPresent(norm_data_header, max_size, grid_event, &search);
                }
                else
                {
                    status = ProcessSchEventFollowing (
                            norm_data_header,
                            max_size,
                            grid_event,
                            &search,
                            first_event );
                }

#ifdef ENABLE_OOB_SUPPORT
                if(status != OK)
                {
                    status = DB_REQUEST_SI_ON_DEMAND;
                }
#elif defined (IP_CMDC_SI_CLIENT)
                if(status != OK)
                {
                    status = DB_REQUEST_SI_ON_DEMAND;
                }
#endif /* ENABLE_OOB_SUPPORT */

                UnlockEitSubtableData(&access);
            }
            /* try intermediate data */
            else
            {
                /* This condition will be checked for first time only */
                if(locate_subtable == TRUE)
                {
                    status = LocateEitSchedSubTable(&access, &tid_extensions, grid_event->event_start_day, INTER_EITSC_DATA);

                    /* Unable to find both Norm and Inter EIT subtable data */
                    if(status != OK)
                    {
#ifdef ENABLE_OOB_SUPPORT
                        if(status != DB_REQUEST_SI_ON_DEMAND)
                        {
                            status = WARN_SERVICE_NOT_AVAILABLE;
                        }
#elif defined (IP_CMDC_SI_CLIENT)
                        if(status != DB_REQUEST_SI_ON_DEMAND)
                        {
                            status = WARN_SERVICE_NOT_AVAILABLE;
                        }
#endif /* ENABLE_OOB_SUPPORT */
                    }
                }
                else
                {
                    status = OK;
                }

                if(status == OK)
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);
                    if (status == OK)
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandEvent", "EIT Inter Data"));
                        if (grid_event->event_start_day < start_date)
                        {
                            /* This can only happen if we call LocateNextSubtable
                               for following event*/
                            grid_event->event_start_day = start_date;
                            search.requested_time = 0;
                        }
                        /* get day offset, should = 0 - 3 */
                        search.day = grid_event->event_start_day - start_date;
                        if(present_following == SI_PRESENT_EVENT)
                        {
                            status = ProcessSchInterEventPresent(inter_header, max_size, grid_event, &search);
                        }
                        else
                        {
                            status = ProcessSchInterEventFollowing (
                                    inter_header,
                                    max_size,
                                    grid_event,
                                    &search,
                                    first_event);
                        }

#ifdef ENABLE_OOB_SUPPORT
                        if(status != OK)
                        {
                            status = DB_REQUEST_SI_ON_DEMAND;
                        }
#elif defined (IP_CMDC_SI_CLIENT)
                        if(status != OK)
                        {
                            status = DB_REQUEST_SI_ON_DEMAND;
                        }
#endif /* ENABLE_OOB_SUPPORT */

                        UnlockEitSubtableInterData(&access);
                    }
                }
            }

            /* Resetting locate_subtable to TRUE */
            locate_subtable = TRUE;

            if ((present_following != SI_PRESENT_EVENT) &&
                    ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
            {
                if (OK == LocateNextEitScSubTable(&access, &tid_extensions))
                {
                    status = OK;
                    locate_subtable = FALSE;
                }
            }
        }while((status == OK) && (locate_subtable == FALSE));

        if ((status != OK) && (present_following == SI_PRESENT_EVENT))
        {
            /* In all cases try out last event of last subtable.
             * In case this function gets called for days 0_3
             * sub_table, there won't be sub_table corresponding to
             * (mjd-4) day and GetLastEventOfSubtable does not return OK.
             * So there is no need to add any more logic to decide when
             * to call GetLastEventOfSubtable */
            if (GetLastEventOfSubtable(&tid_extensions, grid_event,
                        max_size, (event_time_date.mjd - 4)) == OK)
            {
                if (CheckIfEventInRequiredTime(grid_event, &event_time_date) == TRUE)
                {
                    /* Found an event in last sub_table that runs till requested
                     * day and time */
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInBandEvent", "CheckIfEventInRequiredTime Called"));
                    status = OK;
                }
            }
        }
        CloseTable(&access);
    }
    if (status != OK)
    {
        grid_event->event_start_day = tempStartDay ;
        grid_event->event_start_time = tempStartTime ;
    }

    return(status);
}
/*******************************************************************************
 *
 *  Function Name : GetGridWindowInBandEvent
 *  Description   : This function will retrieve information (including synopsis)
 *                : about a single event and write it into grid_event structure
 *                : from the STB schedule cache
 *
 *  Parameters    : SERVICE_REF *service_reference
 *                :     - service to enquire about
 *                : UBYTE present_following
 *                :     - include the present event in the response or not
 *                : UBYTE max_name_len
 *                :     - max event name length of each grid event element
 *                : UBYTE max_synopsis_len
 *                :     - max synopsis name length of each grid event element
 *                : GRID_EVENT_INFO *grid_event
 *                :     - event structure to write too
 *                : USHORT info_req_flag
 *                      - flag indicating if we need to copy synopsis and CRID info
 *
 *  Changes       : grid_event
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS GetGridWindowInBandEvent(
        SERVICE_REF *service_reference,
        UBYTE present_following,
        UBYTE max_name_len,
        UBYTE max_synopsis_len,
        GRID_EVENT_INFO *grid_event,
        BOOLEAN first_event,
        USHORT info_req_flag)
{
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_header;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    DIS_SEARCH_TIMES search;
    USHORT start_date;
    USHORT st_Xover_date = 0; /* This will be set to 1 for subtable cross over scenario */
    STATUS status;
    USHORT days = 0;
    BOOLEAN locate_subtable = TRUE;
    UBYTE catchup_info = 0;


    /* Store gridevent time and data in case we want to return error */
    USHORT tempStartDay = grid_event->start_date_time.mjd;
    ULONG tempStartTime = grid_event->start_date_time.mutc;

    tid_extensions.table_id_extension_1 = service_reference->service_id;
    tid_extensions.table_id_extension_2 = service_reference->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_reference->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

    if (status == OK)
    {
        search.present_following = present_following;
        search.requested_time = (grid_event->start_date_time.mutc / DIS_START_TIME_OFFSET);

        status = LocateEitSchedSubTable(&access, &tid_extensions, grid_event->start_date_time.mjd, NORM_EITSC_DATA);

        do
        {
            catchup_info = 0; /*reset to 0 for the next events catchup property*/

            if ((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date)) == OK))
            {
                EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetGridWindowInBandEvent", "EIT Final Data"));

                if (grid_event->start_date_time.mjd < start_date)
                {
                    /* This can only happen if we call LocateNextSubtable
                       for following event*/
                    grid_event->start_date_time.mjd = start_date;
                    search.requested_time = 0;
                }
                /* get day offset, should = 0 - 3 */
                /* st_Xover_date will be set to 1 for subtable cross over scenario */
                grid_event->start_date_time.mjd -= st_Xover_date;
                search.day = grid_event->start_date_time.mjd - start_date;
                if(present_following == SI_PRESENT_EVENT)
                {
                    status = GridWindowProcessSchEventPresent(norm_data_header,
                            max_name_len,
                            max_synopsis_len,
                            grid_event,
                            &search,
                            info_req_flag);
                }
                else
                {
                    status = GridWindowProcessSchEventFollowing (
                            norm_data_header,
                            max_name_len,
                            max_synopsis_len,
                            grid_event,
                            &search,
                            first_event,
                            info_req_flag);
                }

                /*ULive01257469-Implementation of catchup for PDL3*/
                if(OK == status)
                {
                    if(grid_event->private_data_byte != NULL )
                    {
                        /* 1st byte of rec replay desc will return the requried details */
                        if(GetEventRecordReplayAccessInfoByEventId(norm_data_header,&catchup_info, 1, (USHORT)grid_event->event_id) == OK)
                        {
                            if(catchup_info & CATCHUP_MASK)
                            {
                                /*catch up is present*/
                                ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = TRUE;
                                ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                            }
                            else
                            {
                                /*catch up is not present*/
                                ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = FALSE;
                                ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                            }
                        }
                        else
                        {
                            /*catch up is not present*/
                            ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = FALSE;
                            ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                        }
                    }
                }

#ifdef ENABLE_OOB_SUPPORT
                if(status != OK)
                {
                    status = DB_REQUEST_SI_ON_DEMAND;
                }
#endif /* ENABLE_OOB_SUPPORT */

                UnlockEitSubtableData(&access);
            }
            /* try intermediate data */
            else
            {
                /* This condition will be checked for first time only */
                if(locate_subtable == TRUE)
                {
                    status = LocateEitSchedSubTable(&access, &tid_extensions, grid_event->start_date_time.mjd, INTER_EITSC_DATA);

                    /* Unable to find both Norm and Inter EIT subtable data */
                    if(status != OK)
                    {
#ifdef ENABLE_OOB_SUPPORT
                        if(status != DB_REQUEST_SI_ON_DEMAND)
                        {
                            status = WARN_SERVICE_NOT_AVAILABLE;
                        }
#endif /* ENABLE_OOB_SUPPORT */
                    }
                }
                else
                {
                    status = OK;
                }

                if(status == OK)
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_header, &start_date);



                    if (status == OK)
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetGridWindowInBandEvent", "EIT Inter Data"));

                        if (grid_event->start_date_time.mjd < start_date)
                        {
                            /* This can only happen if we call LocateNextSubtable
                               for following event*/
                            grid_event->start_date_time.mjd = start_date;
                            search.requested_time = 0;
                        }
                        /* get day offset, should = 0 - 3 */
                        search.day = grid_event->start_date_time.mjd - start_date;

                        if(present_following == SI_PRESENT_EVENT)
                        {
                            status = GridWindowProcessSchInterEventPresent(inter_header,
                                    max_name_len,
                                    max_synopsis_len,
                                    grid_event, &search,
                                    info_req_flag);
                        }
                        else
                        {
                            status = GridWindowProcessSchInterEventFollowing (
                                    inter_header,
                                    max_name_len,
                                    max_synopsis_len,
                                    grid_event,
                                    &search,
                                    first_event,
                                    info_req_flag);
                        }

                        /*ULive01257469-Implementation of catchup for PDL3*/
                        if(OK == status)
                        {
                            if(grid_event->private_data_byte != NULL )
                            {
                                /* 1st byte of rec replay desc will return the requried details */
                                if(GetInterEventRecordReplayAccessInfoByEventId(inter_header,&catchup_info, 1, (USHORT)grid_event->event_id) == OK)
                                {
                                    if(catchup_info & CATCHUP_MASK)
                                    {
                                        /*catch up is present*/
                                        ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = TRUE;
                                        ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                                    }
                                    else
                                    {
                                        /*catch up is not present*/
                                        ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = FALSE;
                                        ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                                    }
                                }
                                else
                                {
                                    /*catch up is not present*/
                                    ((EVENT_PROPERTY*)(grid_event->private_data_byte))->property_val.bool_val = FALSE;
                                    ((EVENT_PROPERTY*)(grid_event->private_data_byte))->type = CATCH_UP_AVAILABILITY ;
                                }
                            }
                        }

#ifdef ENABLE_OOB_SUPPORT
                        if(status != OK)
                        {
                            status = DB_REQUEST_SI_ON_DEMAND;
                        }
#endif /* ENABLE_OOB_SUPPORT */

                        UnlockEitSubtableInterData(&access);
                    }
                }
            }

            /* Resetting locate_subtable to TRUE */
            locate_subtable = TRUE;

            if ((present_following == SI_PRESENT_EVENT) &&
                    ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
            {
                /* Event is not found in the required 4_7 subtable, thus it can
                   be searched in 0_3 subtable to check any previous event of
                   it spills over the required day subtable*/
                if (OK == GetEitScSubtableDays(&access, &days))
                {
                    if (DAYS_4_7 == (EIT_SCHED_DAYS)days)
                    {
                        if (OK == LocateFirstEitScSubTable(&access, &tid_extensions))
                        {
                            st_Xover_date = 1;
                            status = OK;
                            locate_subtable = FALSE;
                        }
                    }
                }
            }
            else if ((present_following == SI_FOLLOWING_EVENT) &&
                    ((status == WARN_NOT_AVAILABLE) || (status == WARN_EVENT_NOT_AVAILABLE)))
            {
                if (OK == LocateNextEitScSubTable(&access, &tid_extensions))
                {
                    status = OK;
                    locate_subtable = FALSE;
                }
            }
        }while((status == OK) && (locate_subtable == FALSE));

        (void)CloseTable(&access);
    }
    if (status != OK)
    {
        grid_event->start_date_time.mjd = tempStartDay ;
        grid_event->start_date_time.mutc = tempStartTime ;
    }
    return(status);
}
#endif /* !CORE_DISABLE_DVBSI */
/*ULive01481769:Adding the stub functions for EITDB support with CDB*/
#else
#ifdef ENABLE_EITDB_SUPPORT
/*******************************************************************************
 *  Function Name : GetEITDBInBandEvents
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [in]event_pf => Flag to indicate if the search should include or current event
 *                                 or following event
 *                 [in]fetch_all_events => Flag to indicate if the search should fetch all
 *                                         events of the services from the start time
 *                 [in]include_end_time => Flag to indicate if the search should consider
 *                                         the event ending at request end time or not
 *                 [out]*total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [out]*event_list => The list of event ids found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        UBYTE event_pf,BOOLEAN fetch_all_events,BOOLEAN include_end_time,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    return (NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : GetEITDBEventInfoByEventId
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    : [in]*event_id => row_id of the event
 *                : [out]*event_info => to return event information
 *
 *  Changes       :
 *  Returns       : OK if all the event info are fetched else error
 *
 ******************************************************************************/
STATUS GetEITDBEventInfoByEventId(void *event_id,EITDB_EVENT_INFO *event_info)
{
    return (NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : FindEITDBInBandEventInEventList
 *  Description   : Stub function for CDB case. Implementation will be added in future
 *
 *  Parameters    : [in_out]*search_event_list => The list containing the list
 *                          of events to find.
 *                : [in]no_of_events => No of events present in the list
 *                  [out]*total_num_events => Total number of events actually found
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void FindEITDBInBandEventInEventList(EITDB_EVENT_SEARCH_LIST *search_event_list,
        ULONG no_of_events, ULONG *total_num_events)
{

}
/*******************************************************************************
 *  Function Name : GetEITDBInBandAllEvents
 *  Description   : Fetch all the events of the specified services(used for browse)
 *  Parameters    :[in]*epgcont_req => The request for searching events (time window)
 *                 [in-out]*epgcont_resp => The structure for holding the response of the search
 *                                          (service list and no of events found for each service)
 *                 [out]* total_num_results => Total number of results found for the search query
 *                 [in]sort_order_asc => Sort order ascending or descending
 *                 [out]*event_list => The list of row_id found for the search query
 *  Changes       :
 *  Returns       : OK if success else NOT_OK
 ******************************************************************************/
STATUS GetEITDBInBandAllEvents(EITDB_WINDOW_REQ *epgcont_req,EITDB_WINDOW_RESP *epgcont_resp,
        ULONG *total_num_results,BOOLEAN sort_order_asc,void *event_list)
{
    return (NOT_OK);
}
#endif /* ENABLE_EITDB_SUPPORT */
#endif /* STORE_EITSC_ONLY_IN_CDB */

/*******************************************************************************
 *
 *  Function Name : APIGetEventPropertySync
 *  Description   : This function will retrieve the requested information about a single event and write it
 *                       into the property_val parameter of the output.
 *
 *
 *  Parameters    : IN :        DVB_EVENT_REF event : Event of which properties are requested.
 *                         INOUT :  EVENT_PROPERTY *event_property : Pointer to struct array containing all
 *                                      requested properties in the type field and allocated, initialized memory in
 *                                      property_value field which will be returned by the API.
 *                         INOUT : UBYTE *num_properties : Pointer to number of requested properties.
 *                                      The output value will contain number of properties returned.
 *
 *  Returns       : STATUS : OK if atleast one property is successfully returned.
 *                                     NOT_OK : if all property retrievals fail.
 *                                     ILLEGAL_PARAMETER : Input pointers are Null or num_properties is 0.
 *
 ******************************************************************************/
/*CQ01491402*/
STATUS APIGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties)
{
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetEventPropertySync", "Called by task %03lu", CORE_GET_TASK_ID));

    /*Validations*/
    if((event_property == NULL) ||
            (num_properties == NULL) ||
            ((num_properties != NULL ) && (*num_properties == 0)))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
#ifndef CORE_DISABLE_DVBSI
        status = ProcessGetEventPropertySync(event, event_property, num_properties);
#endif /* CORE_DISABLE_DVBSI*/
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetEventPropertySync", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#ifndef CORE_DISABLE_DVBSI
/*******************************************************************************
 *
 *  Function Name : ProcessGetEventPropertySync
 *  Description   : This function will locate the input event in the Norm or Inter data of the EITSC,
 *                        retrieve all the requested information about the event and write it into the
 *                        property_val parameter of the output.
 *
 *
 *  Parameters    : IN :        DVB_EVENT_REF event : Event of which properties are requested.
 *                         INOUT :  EVENT_PROPERTY *event_property : Pointer to struct array containing all
 *                                      requested properties in the type field and allocated, initialized memory in
 *                                      property_value field which will be returned by the function.
 *                         INOUT : UBYTE *num_properties : Pointer to number of requested properties.
 *                                      The output value will contain number of properties returned.
 *
 *  Returns       : STATUS : OK if atleast one property is successfully returned.
 *                                     NOT_OK : if all property retrievals fail.
 *
 ******************************************************************************/
static STATUS ProcessGetEventPropertySync(DVB_EVENT_REF event, EVENT_PROPERTY *event_property, UBYTE *num_properties)
{

    STATUS status = NOT_OK;
    STATUS extract_property_status = NOT_OK;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
    EIT_NORM_DATA_HEADER *norm_data_header = NULL;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header = NULL;
    TID_EXTENSIONS tid_extensions;
    UBYTE num_properties_found =0 ;
    UBYTE i = 0;

	#ifdef IP_CMDC_SI_CLIENT
/* Logic for ip property. currently we will use the inband data list for sync api.
we may not use property query as this implementation will be superceded by evo db.
so just check in inband si for restart and catchup now . later everything will be in evo db*/
	
	DELIVERY_DESC del_desc;
	SERVICE_REF service_ref;
	
	 
	do
	{
		
		service_ref.original_network_id=event.original_network_id;
		service_ref.service_id = event.service_id;
		service_ref.transport_stream_id=event.transport_stream_id;
		/* this is to check if the event is in home network . if yes., get the desc from home SI */
		del_desc.tag=GetNULLConsumerDescriptorTag();
		status = GetDeliveryDescriptor(&service_ref, &del_desc);
		if(status!=OK)
			break;
		else
	#endif
	
    if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
    {
        tid_extensions.table_id_extension_1 = event.service_id;
        tid_extensions.table_id_extension_2 = event.transport_stream_id;
        tid_extensions.table_id_extension_3 = event.original_network_id;
        tid_extensions.sub_table_id_mask = EXTENSIONS_123;

        status = LocateFirstEitScSubTable(&access, &tid_extensions);

        do
        {
            if((status == OK) && ((status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date)) == OK))
            {
                for (i = 0 ; i < *num_properties; i++)
                {
                    extract_property_status = ExtractEventPropertyFromNorm(norm_data_header,event.event_id,&event_property[i]);

                    if (extract_property_status == OK)
                    {
                        num_properties_found++;
                    }
                    else if (extract_property_status == WARN_EVENT_NOT_AVAILABLE)
                    {
                        /*Event not found so no need to look for other properties. Break from loop.*/
                        break;
                    }
                }
                UnlockEitSubtableData(&access);

                if (extract_property_status != WARN_EVENT_NOT_AVAILABLE)
                {
                    /*The event is present in the Norm, no need to check in the next subtable*/
                    break;
                }
            }
            else if((status= LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date)) == OK)
            {
                for (i = 0 ; i < *num_properties; i++)
                {
                    extract_property_status = ExtractEventPropertyFromInter(inter_data_header,event.event_id,&event_property[i]);

                    if (extract_property_status == OK)
                    {
                        num_properties_found++;
                    }
                    else if (extract_property_status == WARN_EVENT_NOT_AVAILABLE)
                    {
                        /*Event not found so no need to look for other properties. Break from loop.*/
                        break;
                    }
                }

                UnlockEitSubtableInterData(&access);

                if (extract_property_status != WARN_EVENT_NOT_AVAILABLE)
                {
                    /*The event is present in the Inter, no need to check in the next subtable*/
                    break;
                }

            }

            if((status != OK) ||
                    (extract_property_status == WARN_EVENT_NOT_AVAILABLE)
              )
            {
                status = LocateNextEitScSubTable(&access, &tid_extensions);
            }
        }
        while(status== OK);

        CloseTable(&access);
    }

	#ifdef IP_CMDC_SI_CLIENT

		}while(0);

	if((status != OK) ||
                    (extract_property_status == WARN_EVENT_NOT_AVAILABLE))
		{
			/* A check to make sure SI is there is ip */
			status=IsServiceAvailableInCAL(&service_ref);
			if(status==OK)
				{
					for (i = 0 ; i < *num_properties; i++)
						{
							/* This sprint checking for restart or catchup flag. rest can be added later. */
							extract_property_status=ExtractEventPropertyFromCalInband(event,event_property);
							if(extract_property_status == OK)
												{
											num_properties_found++;
								}
						}
				}
		}
		
	
	#endif


    *num_properties = num_properties_found;
    if (*num_properties > 0)
    {
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }



    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractEventPropertyFromNorm
 *  Description   : This function will extract the required event property for the event from the
 *                       Norm data and fill it in the event_property field of the output.
 *
 *  Parameters    : IN : EIT_NORM_DATA_HEADER *norm_data_header:pointer to locked
 *                                      Norm event block
 *                         IN :  USHORT event_id : Event for which the property id retrieved.
 *                         INOUT EVENT_PROPERTY *event_property : The type field contains the
 *                                    required event property. The property_val field will contain the
 *                                    returned value.
 *
 *  Returns       : STATUS : OK if property successfully retrieved..
 *                      NOT_OK otherwise
 *
 ******************************************************************************/
static STATUS ExtractEventPropertyFromNorm(EIT_NORM_DATA_HEADER *norm_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property)
{
    STATUS ret_status = OK;
    UBYTE event_info ;

    switch (event_property->type)
    {
        case CATCH_UP_AVAILABILITY:
		case RESTART_AVAILABILITY:
            {
                /* checking for Restart flag in 1st byte */
                ret_status = GetEventRecordReplayAccessInfoByEventId(norm_data_header,&event_info, 1, event_id) ;
                if(ret_status  == OK)
                {
                    if(((event_info & CATCHUP_MASK) && (event_property->type ==  CATCH_UP_AVAILABILITY))
						||((event_info & RESTART_MASK) && (event_property->type ==  RESTART_AVAILABILITY)))
                    {
                        /*catch up is present*/
                        event_property->property_val.bool_val = TRUE;
                        
                    }
                    else
                    {
                        /*catch up is not present*/
                        event_property->property_val.bool_val = FALSE;
                        
                    }
                }
                else if (ret_status == NOT_OK)
                {
                    /*catch up is not present*/
                    event_property->property_val.bool_val = FALSE;
                    ret_status = OK;
              
                }
            }
            break;

        case EVENT_PROPERTY_LONG_SYNOPSIS: /*currently not supported*/
        default:
            ret_status = NOT_OK;
            break;
    }

    return(ret_status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractEventPropertyFromInter
 *  Description   : This function will extract the required event property for the event from the
 *                       Inter data and fill it in the event_property field of the output.
 *
 *  Parameters    : IN : EIT_INTERMEDIATE_DATA_HEADER *inter_data_header:pointer to locked
 *                                      Inter event block
 *                         IN :  USHORT event_id : Event for which the property id retrieved.
 *                         INOUT EVENT_PROPERTY *event_property : The type field contains the
 *                                    required event property. The property_val field will contain the
 *                                    returned value.
 *
 *  Returns       : STATUS : OK if property successfully retrieved..
 *                      NOT_OK otherwise
 *
 ******************************************************************************/
static STATUS ExtractEventPropertyFromInter(EIT_INTERMEDIATE_DATA_HEADER *inter_data_header,
        USHORT event_id,
        EVENT_PROPERTY *event_property)
{
    STATUS ret_status = OK;
    UBYTE event_info ;

    switch (event_property->type)
    {
        case CATCH_UP_AVAILABILITY:
		case RESTART_AVAILABILITY:
            {
                /* Checking for restart flag in 1st byte of rec replay desc */
                ret_status = GetInterEventRecordReplayAccessInfoByEventId(inter_data_header,&event_info, 1, event_id);
                if(ret_status  == OK)
                {
                    if(((event_info & CATCHUP_MASK) && (event_property->type ==  CATCH_UP_AVAILABILITY))
						||((event_info & RESTART_MASK) && (event_property->type ==  RESTART_AVAILABILITY)))
                    {
                        /*catch up is present*/
                        event_property->property_val.bool_val = TRUE;
                        
                    }
                    else
                    {
                        /*catch up is not present*/
                        event_property->property_val.bool_val = FALSE;
                        
                    }
                }
                else if (ret_status  == NOT_OK)
                {
                    /*catch up is not present*/
                    event_property->property_val.bool_val = FALSE;
                    ret_status = OK;
              
                }
            }
            break;

        case EVENT_PROPERTY_LONG_SYNOPSIS:
        default:
            ret_status = NOT_OK;
            break;
    }

    return(ret_status);
}

#ifdef IP_CMDC_SI_CLIENT
/*******************************************************************************
 *
 *  Function Name : ExtractEventPropertyFromCalInband
 *  Description   : This function will extract the required event property for the event from the
 *                       cal and fill it in the event_property field of the output.
 *
 *  Parameters    : IN : DVB_EVENT_REF event:event to check
 *                         INOUT EVENT_PROPERTY *event_property : The type field contains the
 *                                    required event property. The property_val field will contain the
 *                                    returned value.
 *
 *  Returns       : STATUS : OK if property successfully retrieved..
 *                      NOT_OK otherwise
 *
 ******************************************************************************/

static STATUS ExtractEventPropertyFromCalInband(DVB_EVENT_REF event, EVENT_PROPERTY *event_property)
{

    STATUS status=NOT_OK;
    UBYTE record_replay_flags;

    if(event_property->type == CATCH_UP_AVAILABILITY || event_property->type == RESTART_AVAILABILITY)
		{
			
			/* if the below api returns not available , then add provision for property query. but not now */
			if(GetCalEventRecordReplayinfo(&event,&record_replay_flags)== OK)
				{
				
					if(event_property->type == CATCH_UP_AVAILABILITY)
						{
							event_property->property_val.bool_val = record_replay_flags&CATCHUP_MASK;
						}
					else
						{
							event_property->property_val.bool_val = record_replay_flags&RESTART_MASK;
						}
											
					status=OK;
				}
		}
    
    return status;

}

#endif

#endif /*CORE_DISABLE_DVBSI*/

#if defined ENABLE_OOB_SUPPORT || defined IP_CMDC_SI_CLIENT


/*******************************************************************************
 *  Function Name : ProcessGridWindowOOBEvents
 *  Description   : This fuction gets the grid Out-of-band(OOB) event details.
 *                         This supports synchronous and asynchronous responses.
 *
 *  Parameters    :IN grid_flags
 *                : IN,OUT *request_handle
 *                : IN *grid_req
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
static STATUS  ProcessGridWindowOOBEvents(
        UBYTE grid_flags,
        TAG *request_handle,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        CAL_GRID_WINDOW_SERV_LIST *req_serv_list)
{
    STATUS status = NOT_OK;
    MEMORY_TAG resp_tag = NULL;
    ASYNC_SI_SESSION *asynch_si_req_obj = NULL;
    USHORT si_req_id = OOB_ILLEGAL_REQUEST_ID;
    /*CQ1273560: IPTV window size changes */
    GRID_WINDOW_REQ temp_grid_req;
    void *grid_window_callback = NULL;

    memset(&temp_grid_req, 0, sizeof(GRID_WINDOW_REQ));

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ProcessGridWindowOOBEvents",
                "grid_flags : 0x%X, num_services: 0x%X",
                grid_flags, grid_resp->num_services));

    OOB_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Entered ProcessGridWindowOOBEvents",
                "grid_flags : 0x%X, num_services: 0x%X", grid_flags, grid_resp->num_services));


    /* Here if the request contains more services and events than supported
       we restrict to only what is supported */

    grid_resp->num_services = (UBYTE)LimitServiceCount(OOB_MAX_GRID_SERVICES, grid_resp->num_services);

    grid_resp->no_of_events = (UBYTE)LimitEventCount(OOB_MAX_GRID_EVENTS, grid_resp->no_of_events);

    GetSIRequestIdentifier(&si_req_id);

    /* we return a request handle only if the request is async */
    if( (grid_flags & (UBYTE)GRID_FLAG_ASYNC) )
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ProcessGridWindowOOBEvents",
                    "oob_async, requsting async si object"));


        status = RequestAsyncSiSessionObject(&asynch_si_req_obj);

        if(OK == status)
        {
            SetDefaultValuesAsynSiSessionObj(asynch_si_req_obj,
                    grid_flags,
                    si_req_id,
                    grid_req) ;


            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ProcessGridWindowOOBEvents",
                        "requsting async si object success"));

            /*CQ1273560: IPTV window size changes */
            memcpy(&temp_grid_req, grid_req,sizeof(GRID_WINDOW_REQ));

#ifdef ENABLE_OOB_SUPPORT
            grid_window_callback = OobGridWindowCallback;

            if(grid_req->window_duration/(60*60) > MAX_HOUR)
            {
                if( AllocateTotalRespMemory(&asynch_si_req_obj->total_resp_tag,grid_resp) == OK)
                {
                    temp_grid_req.window_duration = MAX_HOUR*60*60;
                    grid_window_callback = OobPartialGridWindowCallback;
                }
            }
#endif
            /*CQ1273560: IPTV window size changes */

            status = GetOobGridWindowEvents(grid_flags,
                    &temp_grid_req,
                    grid_resp,
                    &asynch_si_req_obj->resp_tag,
                    &si_req_id,
                    req_serv_list,
                    grid_window_callback);

            if(status == STATUS_ASYNCHRONOUS)
            {
                *request_handle = (void*)(ULONG)asynch_si_req_obj->si_req_id;
            }
            else
            {
                ReleaseAsyncSiSessionObject(asynch_si_req_obj);
                *request_handle = 0;
            }
        }
        else
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ProcessGridWindowOOBEvents",
                        "Failed to get a session object ",
                        status));

            OOB_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ProcessGridWindowOOBEvents",
                        "Failed to get a session object ", status));
        }
    }
    else
    {
        status = GetOobGridWindowEvents(grid_flags,
                grid_req,
                grid_resp,
                &resp_tag,
                &si_req_id,
                req_serv_list,
                grid_window_callback);

    }

    OOB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessGridWindowOOBEvents",
                "Exit with status: 0x%X ", status));

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ProcessGridWindowOOBEvents",
                "Exit with status: 0x%X ",
                status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetSIRequestIdentifier
 *  Description   : This function gets a request id to identify the SI request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetSIRequestIdentifier(USHORT *request_id)
{
    static USHORT si_req_identifier = 1;

    /* Request message identifier used to
       track and match request/responses,
       value should be 0 - 32767 */
    if(si_req_identifier > SI_REQ_MAX_IDENTIFIER_VALUE)
    {
        si_req_identifier = 1;
    }
    *request_id = si_req_identifier++;
}


/**************************************************************************************
 *
 *  Function Name : GetOobGridWindowEvents
 *
 *  Description   : This function calls OOB server specific wrapper function to
 *                  send grid window request to OOB server and get the response
 *
 *  Parameters    : UBYTE flag - flag to indicate synch or async req
 *                  GRID_WINDOW_REQ *grid_req - grid Window req structure
 *                  GRID_WINDOW_RESP *grid_resp - appl response structure
 *                                                (both Input and Output)
 *                  MEMORY_TAG *grid_window_resp_tag - ouput memory tag to be
 *                                                     filled with OIG response
 *                  USHORT *si_req_id - req identifier
 *
 *  Changes       : GRID_WINDOW_RESP *grid_resp - Is filled with response for sync req
 *
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/

static STATUS GetOobGridWindowEvents(
        UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        MEMORY_TAG *grid_window_resp_tag,
        USHORT *si_req_id,
        const CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
        void *grid_window_callback)
{
    STATUS status = NOT_OK;

#ifdef IP_CMDC_SI_CLIENT
    grid_window_resp_tag = grid_window_resp_tag;
    grid_window_callback = grid_window_callback;

    status = SendCmdcSiGridWindowRequest(((UBYTE)(CAL_OOB_SYNC_CHECK(grid_flags)?TRUE:FALSE)),
            grid_req,
            grid_resp,
            si_req_id,
            req_serv_list);

#else /* !IP_CMDC_SI_CLIENT */
    status = SendOIGSIGridWindowRequest((grid_flags == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC)?TRUE:FALSE),
            grid_req,
            grid_resp,
            grid_window_resp_tag,
            si_req_id,
            grid_window_callback);
#endif /* IP_CMDC_SI_CLIENT */

    return status;
}


/****************************************************************************************
 *
 *  Function Name : RequestAsyncSiSessionObject
 *
 *  Description   : This function allocates a session object
 *
 *  Parameters    :
 *                  Output-  asynch_si_req_obj : asynch session object
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ****************************************************************************************/
static STATUS RequestAsyncSiSessionObject(ASYNC_SI_SESSION **asynch_si_req_obj)
{
    STATUS status = NOT_OK;
    USHORT obj_list_index = 0;
    UBYTE err;

    OSSemPend(si_async_sem, 0, &err);

    for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
    {
        if(asynch_si_obj_list[obj_list_index].in_use == FALSE)
        {
            asynch_si_obj_list[obj_list_index].in_use = TRUE;
            *asynch_si_req_obj = &asynch_si_obj_list[obj_list_index];
            status = OK;
            break;
        }
    }

    OSSemPost(si_async_sem);

    return status;
}

/****************************************************************************************
 *
 *  Function Name : RequestAsyncSiSessionObject
 *
 *  Description   : This function sets  default values to async session object
 *                  to it
 *
 *  Parameters    : Input -  grid_flags        : flag indicating sync/async & Inband/OOB
 *                  Input -  si_req_id         : si request identifier
 *                  Input - info_req_flag : flag indicating if we need to copy synopsis and CRID info
 *                  Output-  asynch_si_req_obj : asynch session object
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ****************************************************************************************/
static void SetDefaultValuesAsynSiSessionObj(ASYNC_SI_SESSION *async_si_session_obj,
        UBYTE grid_flags,
        USHORT si_req_id,
        GRID_WINDOW_REQ *grid_req)
{
    async_si_session_obj->flag = grid_flags;
    async_si_session_obj->si_req_id = si_req_id;
    /* Storing the flags that tell if we need to copy synopsis and crid info in the response or not */
    async_si_session_obj->info_req_flag = grid_req->flag;
    async_si_session_obj->start_date_time.mjd = grid_req->start_date_time.mjd;
    async_si_session_obj->start_date_time.mutc = grid_req->start_date_time.mutc;
    async_si_session_obj->window_duration = grid_req->window_duration;
}

/**************************************************************************************
 *
 *  Function Name : CopyGridWindowResp
 *
 *  Description   : It finds the aync session obj and calls server specfic function to
 *                  copy the grid window  response to the application response structure
 *                  in case of async request
 *  Parameters    : USHORT async_si_req_id - req id to identify the async request
 *                  GRID_WINDOW_RESP *grid_resp - appl. response structure to which the
 *                                                actual response be copied
 *  Changes       : GRID_WINDOW_RESP *grid_resp - Is filled with grid window response
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/
static STATUS CopyGridWindowResp(
        USHORT async_si_req_id,
        GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;
    ASYNC_SI_SESSION *asynch_si_session_obj = NULL;

    if(OK == GetAsyncSiSessionObjByReqId(async_si_req_id,&asynch_si_session_obj))
    {
        if(asynch_si_session_obj->flag == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC))
        {
#ifdef IP_CMDC_SI_CLIENT
            CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "CopyGridWindowResp",
                        "async_si_req_id %u response_mem_tag 0x%x",
                        async_si_req_id,
                        asynch_si_session_obj->resp_tag));

            status = CopyCmdcGridResp(grid_resp,
                    &asynch_si_session_obj->start_date_time,
                    asynch_si_session_obj->window_duration,
                    asynch_si_session_obj->info_req_flag);

            /* Application might ask this data again, so do not delete on demand data
               collected in intermediate buffer, the same should be freed once grid window api is called again */

#else /* !IP_CMDC_SI_CLIENT */
            status =  CopyOigGridResp(grid_resp, asynch_si_session_obj->resp_tag,
                    asynch_si_session_obj->info_req_flag,
                    asynch_si_session_obj->start_date_time,
                    asynch_si_session_obj->window_duration);
#endif /* IP_CMDC_SI_CLIENT */

        }
        ReleaseAsyncSiSessionObject(asynch_si_session_obj);
    }

    return status;
}


/****************************************************************************************
 *
 *  Function Name : ReleaseAsyncSiSessionObject
 *
 *  Description   : This function releases the sesssion object passed and marks it as
 *                  not in use.
 *
 *  Parameters    : Input -   asynch_si_req_obj     : The session object to be released
 *
 *  Returns       : OK                                Succes
 *
 ***************************************************************************************/
static STATUS ReleaseAsyncSiSessionObject(ASYNC_SI_SESSION *asynch_si_req_obj)
{
    UBYTE err;

    OSSemPend(si_async_sem, 0, &err);

    asynch_si_req_obj->flag = 0xFF;
    asynch_si_req_obj->resp_tag = NULL;
    /*CQ1273560: IPTV window size changes */
    asynch_si_req_obj->total_resp_tag = NULL;
    asynch_si_req_obj->include_current_event = 0;
    asynch_si_req_obj->si_req_id = 0xFFFF;
    asynch_si_req_obj->in_use = FALSE;

    OSSemPost(si_async_sem);

    return(OK);
}


/******************************************************************************
 *
 *  Function Name : InitializeAsyncSiSessionObjects
 *
 *  Description   : This function initializes the async SI session objects
 *
 *  Parameters    : I/O -   None
 *  Returns       : None
 ******************************************************************************/

static void InitializeAsyncSiSessionObjects(void)
{
    USHORT obj_list_index = 0;

    for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
    {
        asynch_si_obj_list[obj_list_index].in_use = FALSE;
        asynch_si_obj_list[obj_list_index].flag = 0xFF;
        asynch_si_obj_list[obj_list_index].resp_tag = NULL;
        /*CQ1273560: IPTV window size changes */
        asynch_si_obj_list[obj_list_index].total_resp_tag = NULL;
        asynch_si_obj_list[obj_list_index].include_current_event = 0;
        asynch_si_obj_list[obj_list_index].si_req_id = 0xFFFF;
        asynch_si_obj_list[obj_list_index].info_req_flag = 0;
        asynch_si_obj_list[obj_list_index].start_date_time.mjd = 0;
        asynch_si_obj_list[obj_list_index].start_date_time.mutc = 0;
        asynch_si_obj_list[obj_list_index].window_duration = 0;
    }
}


/******************************************************************************
 *
 *  Function Name : AsyncSIInitialise
 *
 *  Description   : This function calls to initialize the async SI session
 *                  objects & creating semaphore used for synchronization
 *  Parameters    : I/O -   None
 *  Returns       : None
 ******************************************************************************/

void AsyncSIInitialise(void)
{
    InitializeAsyncSiSessionObjects();

    /* create semaphore*/
    if((si_async_sem = OSSemCreate(1)) == NULL)
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"AsyncSIInitialise",
                    "Async SI Semaphore Creation Failed"));
    }
}


/****************************************************************************************
 *
 *  Function Name : GetAsyncSiSessionObjByReqId
 *
 *  Description   : This function retrieves the asynch session obj based on  request id
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ******************************************************************************************/

static STATUS GetAsyncSiSessionObjByReqId(
        USHORT async_si_req_id,
        ASYNC_SI_SESSION **asynch_si_session)
{
    STATUS status = NOT_OK;
    USHORT i = 0;

    for(i = 0; i < MAX_NUM_ASYNC_REQUESTS; i++)
    {
        if(asynch_si_obj_list[i].si_req_id == async_si_req_id)
        {
            *asynch_si_session = &asynch_si_obj_list[i];

            status = OK;
            break;
        }
    }
    return status;
}


#endif

#ifdef IP_CMDC_SI_CLIENT

/******************************************************************************
 *
 *  Function Name : SchGridWindowEventsRequest
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS SchGridWindowEventsRequest(UBYTE grid_flags,
        GRID_WINDOW_REQ *grid_req,
        TAG *request_handle,
        GRID_WINDOW_RESP *grid_resp)
{
    STATUS ret_status = NOT_OK;
    STATUS inband_status = NOT_OK;
    STATUS oob_status = NOT_OK;
    CAL_GRID_WINDOW_SERV_LIST serv_list;
    BOOLEAN oob_query_required = FALSE;
    GRID_WINDOW_REQ grid_req_local;
    ASYNC_SI_SESSION *asynch_si_session_obj = NULL;

    (void)memset((void *)&serv_list, 0, sizeof(CAL_GRID_WINDOW_SERV_LIST));
    /*lint -e717*/
    do
    {
        if(0 == *request_handle)
        {

            /* Check if there is any ip service is requested,
               also check whether inband data is sufficient to meet
               the requirement */
            Cal_CheckIfOobGridQueryRequired(grid_req,
                    grid_resp,
                    &serv_list,
                    &oob_query_required);

            if(TRUE == oob_query_required)
            {
                /* get the data out of band */
                if(CAL_OOB_CHECK(grid_flags))
                {
                    ret_status = ProcessGridWindowOOBEvents(grid_flags,
                            request_handle,
                            grid_req,
                            grid_resp,
                            &serv_list);
                }
            }
        }

        if(STATUS_ASYNCHRONOUS == ret_status)
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "SchGridWindowEventsRequest",
                        "STATUS_ASYNCHRONOUS request_handle %u",
                        *((USHORT *)request_handle)));

            /* Request has gone to server, return from the function, once
               we get the data from the server, it will be notified to application,
               then application will call this api again with proper request handle*/
            break;
        }

        if((NULL == grid_req) && (0 != *request_handle))
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "SchGridWindowEventsRequest",
                        "request_handle %u  grid_flags 0x%x",
                        *((USHORT *)request_handle),
                        grid_flags));

            if(OK == GetAsyncSiSessionObjByReqId(*((USHORT *)((void *)request_handle)),
                        &asynch_si_session_obj))
            {
                if(CAL_OOB_ASYNC_CHECK(asynch_si_session_obj->flag))
                {
                    grid_req_local.start_date_time.mjd = asynch_si_session_obj->start_date_time.mjd;
                    grid_req_local.start_date_time.mutc = asynch_si_session_obj->start_date_time.mutc;
                    grid_req_local.window_duration = asynch_si_session_obj->window_duration;
                    grid_req_local.include_current_event = 0;
                    grid_req_local.flag = asynch_si_session_obj->info_req_flag;
                    /*ULive 1498849*/
                    grid_req = &grid_req_local;
                }
            }
        }

        if(NULL != grid_req)
        {
            inband_status = ProcessGridWindowInBandEvents(grid_flags,
                    grid_req,
                    grid_resp);
        }

        if((0 != *request_handle) && (CAL_OOB_ASYNC_CHECK(grid_flags)))
        {
            oob_status = CopyGridWindowResp(*((USHORT *)((void *)request_handle)), grid_resp);
        }

    }while(FALSE);
    /*lint +e717*/

    if((OK == inband_status)||(OK == oob_status))
    {
        ret_status = OK;
        PrintFinalGridResp(grid_resp);
    }

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}

static void PrintFinalGridResp(GRID_WINDOW_RESP *grid_resp)
{
#ifdef CORE_CMDC_DBG_L2
    ULONG serv_indx = 0;
    ULONG ev_indx = 0;

    for(; serv_indx < grid_resp->num_services; serv_indx++)
    {
        CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintFinalGridResp","serv_ref 0x%x 0x%x 0x%x",
                    grid_resp->grid_resp_serv[serv_indx].serv_ref.service_id,
                    grid_resp->grid_resp_serv[serv_indx].serv_ref.transport_stream_id,
                    grid_resp->grid_resp_serv[serv_indx].serv_ref.original_network_id));

        for(ev_indx = 0 ; ev_indx < grid_resp->grid_resp_serv[serv_indx].no_of_events; ev_indx++)
        {
            CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PrintFinalGridResp","ev_id %u ev_name %s",
                        grid_resp->grid_resp_serv[serv_indx].p_grid_event[ev_indx].event_id,
                        grid_resp->grid_resp_serv[serv_indx].p_grid_event[ev_indx].event_title));

            PrintDateTime(&grid_resp->grid_resp_serv[serv_indx].p_grid_event[ev_indx].start_date_time);
        }
    }
#endif /* CORE_CMDC_DBG_L2 */
}

/******************************************************************************
 *
 *  Function Name : Cal_CheckIfOobGridQueryRequired
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void Cal_CheckIfOobGridQueryRequired(GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        CAL_GRID_WINDOW_SERV_LIST *req_serv_list,
        BOOLEAN *oob_query_required)
{
    UBYTE indx1 = 0;
    GRID_SERVICE_INFO *grid_resp_serv = NULL;
    TIME_STAMP request_start_time = 0;
    TIME_STAMP request_end_time = 0;
    STATUS ret_status = NOT_OK;

    request_start_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time);
    request_end_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time) + grid_req->window_duration;

    grid_resp_serv = grid_resp->grid_resp_serv;
    req_serv_list->num_of_services = 0;

    for(indx1 = 0; indx1 < grid_resp->num_services; indx1++)
    {
        if(OK == IsServiceAvailableInCAL(&grid_resp_serv->serv_ref))
        {/* If IsServiceAvailableInCAL returns OK, it implies its an IP Service */

            req_serv_list->serv_list[req_serv_list->num_of_services].cal_status = CheckIfOobGridQueryRequired(
                                                                                                                request_start_time,
                                                                                                                request_end_time,
                                                                                                                &grid_resp_serv->serv_ref,
                                                                                                                grid_resp->no_of_events);

            if(NOT_OK == req_serv_list->serv_list[req_serv_list->num_of_services].cal_status)
            {
                COPY_SERV_REF(&req_serv_list->serv_list[req_serv_list->num_of_services].service_ref,
                        &grid_resp_serv->serv_ref );


                req_serv_list->serv_list[req_serv_list->num_of_services].oob = TRUE;
                (req_serv_list->num_of_services)++;

                (*oob_query_required) = TRUE;

                CAL_MSG_L2((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                              "Cal_CheckIfOobGridQueryRequired",
                              "OOB Query Required MAX Events Passed [%d] duration [%d]", grid_resp->no_of_events, grid_req->window_duration));
            }

            ret_status = OK;
        }

        grid_resp_serv++;
    }

    PRINT_RETURN_STATUS(ret_status);

}

/***********************************************************************************
 *
 *  Function Name : Cal_GridWindowCallback
 *
 *  Description   : This function is called as a CallBack when CAL response comes
 *                  for Grid Window request and posts an event to app task informing
 *                  about it.
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
STATUS Cal_GridWindowCallback(STATUS cal_status,
        USHORT cal_req_id)
{
    STATUS ret_status = NOT_OK;
    PL_OOB_GRID_WINDOW pl_oob_grid_window = {0};
    ASYNC_SI_SESSION *asynch_si_session_obj = NULL;

    CAL_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "Cal_GridWindowCallback",
                "oob_req_id = %d cal_status %u",
                cal_req_id, cal_status));

    pl_oob_grid_window.error_code = NOT_OK;
    pl_oob_grid_window.req_id = 0xFFFF;

    if(OK == GetAsyncSiSessionObjByReqId(cal_req_id,&asynch_si_session_obj))
    {
        pl_oob_grid_window.req_id = cal_req_id;

        pl_oob_grid_window.error_code = OK;
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GridWindowCallback", "Unable to get Async Session "));
    }

    /* Post Event to Appl with req_id and error_code as payload*/
    ret_status = OSQEasyPost((void *)&pl_oob_grid_window,
            sizeof(PL_OOB_GRID_WINDOW),
            APP_EV_QUEUE,
            OSGetTaskID(),
            APP_TASK,
            EV_OOB_GRID_RESP);

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Cal_SchCancelGridWindowEventsRequest
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_SchCancelGridWindowEventsRequest(UBYTE flag, TAG *request_handle)
{
    USHORT obj_list_index = 0;
    STATUS ret_status = NOT_OK;
    ASYNC_SI_SESSION *asynch_si_session_obj = NULL;


    if(flag == CANCEL_SPECIFIED_REQ)
    {
        if(request_handle != NULL)
        {
            if( OK == GetAsyncSiSessionObjByReqId(*((USHORT *)((void *)request_handle)),
                        &asynch_si_session_obj))
            {
                CAL_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Cal_SchCancelGridWindowEventsRequest",
                            "Cancelling grid request id %u",
                            asynch_si_session_obj->si_req_id));
                Cal_UpdateResponseHandler(asynch_si_session_obj->si_req_id);
                ret_status = ReleaseAsyncSiSessionObject(asynch_si_session_obj);
            }

        }
    }
    else
    {
        for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
        {
            if(asynch_si_obj_list[obj_list_index].si_req_id != OOB_ILLEGAL_REQUEST_ID)
            {
                CAL_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Cal_SchCancelGridWindowEventsRequest",
                            "Cancelling grid request id %u",
                            asynch_si_obj_list[obj_list_index].si_req_id));

                Cal_UpdateResponseHandler(asynch_si_obj_list[obj_list_index].si_req_id);

                ret_status = ReleaseAsyncSiSessionObject(&asynch_si_obj_list[obj_list_index]);
            }
        }
    }

    FreeGridWindowRespMemory(NULL);
    return ret_status;
}

#endif /* IP_CMDC_SI_CLIENT  */

#ifdef ENABLE_OOB_SUPPORT

/*******************************************************************************
 *  Function Name : ReleaseGridMemory
 *  Description   : This fuction releases the memory allocated for grid
 *
 *  Parameters    : IN *resp_tag
 *  Returns       : Status
 ******************************************************************************/
/*CQ1273560: IPTV window size changes */
static void ReleaseGridMemory(MEMORY_TAG *resp_tag)
{
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_res = NULL;
    GRID_SERV *grid_serv = NULL;
    UBYTE service_index;

    if((CMIMemoryLock(*resp_tag,(void**)&grid_info_ex_res) == OK))
    {
        if((CMIMemoryLock(grid_info_ex_res->grid_serv_mem_tag,
                        (void **)&grid_serv) == OK))
        {
            service_index = 0;

            while(service_index < grid_info_ex_res->num_services)
            {
                CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                grid_serv++;
                service_index++;
            }

            CMIMemoryUnlock(grid_info_ex_res->grid_serv_mem_tag);
        }

        CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);


        CMIMemoryUnlock(*resp_tag);
    }
    CMIMemoryRelease(resp_tag);

}

/*******************************************************************************
 *  Function Name : AllocateTotalRespMemory
 *  Description   : This fuction gets the grid Out-of-band(OOB) event details.
 *                         This supports synchronous and asynchronous responses.
 *
 *  Parameters    :IN grid_flags
 *                : IN,OUT *request_handle
 *                : IN *grid_req
 *                : IN,OUT *grid_resp
 *  Returns       : Status
 ******************************************************************************/
/*CQ1273560: IPTV window size changes */
static STATUS AllocateTotalRespMemory(MEMORY_TAG *total_resp_tag,GRID_WINDOW_RESP *grid_resp)
{
    STATUS status = NOT_OK;
    ULONG response_size = 0;
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_resp = NULL;
    GRID_SERV *grid_serv = NULL;
    USHORT service_index = 0;

    response_size = sizeof(OIG_SI_GET_GRID_INFO_EX_RES);
    if((status = CMIMemoryRequest(total_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        CMIMemoryLock(*total_resp_tag, (void **)&grid_info_ex_resp);
        grid_info_ex_resp->num_services = grid_resp->num_services;

        /*Check For status*/
        if((status = CMIMemoryRequest(&grid_info_ex_resp->grid_serv_mem_tag, NO_DISCARD,
                        grid_resp->num_services * sizeof(GRID_SERV))) == OK)
        {
            CMIMemoryLock(grid_info_ex_resp->grid_serv_mem_tag, (void **)&grid_serv);

            for(service_index = 0; service_index < grid_resp->num_services; service_index++)
            {
                if((status = CMIMemoryRequest(&grid_serv->grid_ev_mem_tag, NO_DISCARD,
                                grid_resp->no_of_events * sizeof(GRID_EV))) == OK)
                {
                    grid_serv->no_of_events = 0;
                    grid_serv++;

                    CMIMemoryUnlock(grid_info_ex_resp->grid_serv_mem_tag);
                    CMIMemoryUnlock(*total_resp_tag);
                }
                else
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"AllocateTotalRespMemory",
                                "CMIMemoryRequest Failed!!! with status = %d",status));
                    while(service_index > 0)
                    {
                        grid_serv--;
                        CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                        service_index--;
                    }
                    CMIMemoryRelease(&grid_info_ex_resp->grid_serv_mem_tag);
                    CMIMemoryRelease(total_resp_tag);

                    break;
                }
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"AllocateTotalRespMemory",
                        "CMIMemoryRequest Failed!!! with status = %d",status));

            CMIMemoryRelease(total_resp_tag);
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"AllocateTotalRespMemory",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AllocateTotalRespMemory",
                "Exit with status = %u",status));

    return status;

}

/*********************************************************************************************
 *
 *  Function Name   : SendOIGSIExtendedEventInfoExCRIDReq
 *
 *  Description     :   Here we use OIG_SI_API_GET_EXT_EV_INFO_EX CALORIS api to get the extended info
 *                  for an event, this extended information contains the CRID info which is used for series
 *                  linking. It can be used to identify whether an even is part of a series or not.
 *                  This function is supposed to frame the request necessary for getting the extended event info.
 *                  As  this is a synchronous call, it is also the responsibility of this function to extract the CRID.
 *
 *                  This makes the call to the OOB module where the correct request format is prepared and
 *                  sent to the OIG module from where it is sent to the OIG server (CALORIS). This call will
 *                  then wait till a response from the server is recieved. Once this response is recieved by the
 *                  OOB module, it formats it in the form of OIG_SI_GET_EXT_EV_INFO_EX_RES, from which we
 *                  extract CRID info.
 *
 *  Parameters      :   IN  :  event_ref
 *                  OUT :  crid_info
 *
 *  Changes         :   crid_info
 *
 *  Returns         :   status
 *
 ********************************************************************************************/

static STATUS SendOIGSIExtendedEventInfoExCRIDReq(DVB_EVENT_REF *event_ref, CRID_INFO  *crid_info)
{
    OOB_INFO_REQ oob_info_req = {0};
    MEMORY_TAG ext_ev_info_ex_resp_tag;
    OIG_SI_GET_EXT_EV_INFO_EX_RES *ext_ev_info_ex_res = NULL;
    ULONG response_size = 0;
    STATUS status = NOT_OK;

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_EXT_EV_INFO_EX;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.event_id
        = event_ref->event_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.service_id
        = event_ref->service_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.transport_stream_id
        = event_ref->transport_stream_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.original_network_id
        = event_ref->original_network_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[0]
        = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[1]
        =  (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[2]
        = (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.currency_id = 0;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.private_data_length = 0;

    response_size =  sizeof(OIG_SI_GET_EXT_EV_INFO_EX_RES);

    if( (status = CMIMemoryRequest(&ext_ev_info_ex_resp_tag, NO_DISCARD, response_size)) == OK ){

        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if((status = (STATUS)OOB_InfoRequest(&oob_info_req, ext_ev_info_ex_resp_tag)) == OK){

            if((status = CMIMemoryLock(ext_ev_info_ex_resp_tag, (void **)&ext_ev_info_ex_res)) == OK){

                /* Extracting only the CRID from the entire extended event infomation */
                crid_info->series_exp_date  = ext_ev_info_ex_res->crid_info.series_exp_date;
                crid_info->series_id            = ext_ev_info_ex_res->crid_info.series_id;
                crid_info->upid_exp_date        = ext_ev_info_ex_res->crid_info.upid_exp_date;
                crid_info->upid             = ext_ev_info_ex_res->crid_info.upid;

                CMIMemoryUnlock(ext_ev_info_ex_resp_tag);
            }
            else{
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                            "CMIMemoryLock Failed!!! with status = %d",status));
            }
        }
        else{
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                        "OOB_InfoRequest Failed!!! with status = %d",status));

        }

        CMIMemoryRelease(&ext_ev_info_ex_resp_tag);
    }
    else{
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    return status;
}


/**************************************************************************************
 *
 *  Function Name : SendOIGSIGridInfoRequest
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  grid request to OIG server and get the response
 *
 *  Parameters    : GENRE_SCH_GRID_EVENT *p_grid_event - Event Info structure
 *                  UBYTE max_size - maxm event name length
 *                  UBYTE *num_events_in_response - both Input and Output
 *                  SERVICE_REF *service_reference - service to enquire about
 *                  BOOLEAN present_following - flag indicating whether to
 *                                              include current event or not
 *  Changes       : GENRE_SCH_GRID_EVENT *p_grid_event - Is filled with event info
 *                  UBYTE *num_events_in_response - filled with no of events returned
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/

static STATUS SendOIGSIGridInfoRequest(
        GENRE_SCH_GRID_EVENT *p_grid_event,
        UBYTE max_size,
        UBYTE *num_events_in_response,
        SERVICE_REF *service_reference,
        BOOLEAN present_following)
{
    OOB_INFO_REQ oob_info_req;
    ULONG response_size =0;
    MEMORY_TAG oob_grid_resp_tag = NULL;
    OIG_SI_GET_GRID_INFO_RES *grid_info_res = NULL;
    OIG_SI_GRID_ONE_EV_INFO *oig_si_grid_one_ev_info = NULL;
    UBYTE event_index = 0;
    STATUS status = NOT_OK;
    UBYTE event_name_length = 0 ;
    UBYTE useable_name_length = 0;
    UBYTE events_copied = 0;
    NDS_TIME event_time,request_time;
    TIME_STAMP event_end_time_stamp = 0;
    TIME_STAMP request_timestamp = 0;

    request_time.mjd = p_grid_event->event_start_day;
    request_time.mutc = p_grid_event->event_start_time;
    request_timestamp = ConvertNdsTimeToTimeStamp(&request_time);

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_GRID_INFO;
    memcpy((void*)&oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.service_ref,
            service_reference, sizeof(SERVICE_REF));
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.start_date_time.mutc =
        p_grid_event->event_start_time;
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.start_date_time.mjd =
        p_grid_event->event_start_day;
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.max_events =
        *num_events_in_response;

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.language.lang[0] =
        (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.language.lang[1] =
        (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.language.lang[2] =
        (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.include_current_event =
        present_following;
    response_size =  sizeof(OIG_SI_GET_GRID_INFO_RES);

    if((status = CMIMemoryRequest(&oob_grid_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        if((status = CMIMemoryLock(oob_grid_resp_tag, (void **)&grid_info_res)) == OK)
        {
            response_size = (*num_events_in_response) * (sizeof(OIG_SI_GRID_ONE_EV_INFO));

            *num_events_in_response = 0;

            if((status = (CMIMemoryRequest(&grid_info_res->grid_event_info_tag,
                                NO_DISCARD, response_size))) == OK)

            {
                GetSIRequestIdentifier(&oob_info_req.oob_req_id);

                if(OK == (STATUS)OOB_InfoRequest(&oob_info_req ,oob_grid_resp_tag))
                {
                    if((  status = CMIMemoryLock(oob_grid_resp_tag, (void **)&grid_info_res)) == OK)
                    {
                        if((status = CMIMemoryLock(grid_info_res->grid_event_info_tag,
                                        (void **)&oig_si_grid_one_ev_info)) == OK)
                        {
                            while((event_index < oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_req.max_events)
                                    && (event_index < grid_info_res->no_of_events))
                            {
                                /* Calculate the end time of the event and convert to timestamp */

                                event_time.mjd = oig_si_grid_one_ev_info->start_date_time.mjd;
                                event_time.mutc = oig_si_grid_one_ev_info->start_date_time.mutc;

                                (void)AddSecondsToNdsTime(&event_time,(LONG)oig_si_grid_one_ev_info->event_duration);

                                event_end_time_stamp = ConvertNdsTimeToTimeStamp(&event_time);

                                /* Copy the event only if the event starts on or after the request date and time
                                   or if the event has already started but not yet ended i.e current event
                                   or day cross - over event i.e if event starts at the of previous day and
                                   ends the next day */

                                if(event_end_time_stamp > request_timestamp)
                                {
                                    p_grid_event->event_id = oig_si_grid_one_ev_info->event_id;
                                    p_grid_event->event_start_day = oig_si_grid_one_ev_info->start_date_time.mjd;
                                    p_grid_event->event_start_time = oig_si_grid_one_ev_info->start_date_time.mutc;
                                    p_grid_event->event_duration = oig_si_grid_one_ev_info->event_duration;
                                    p_grid_event->event_rating = oig_si_grid_one_ev_info->event_rating;
                                    p_grid_event->event_genre = oig_si_grid_one_ev_info->event_content;
                                    p_grid_event->event_content = oig_si_grid_one_ev_info->user_nibble;

                                    event_name_length = oig_si_grid_one_ev_info->event_title_length;

                                    if((p_grid_event->event_name != NULL) && (max_size > 0))
                                    {
                                        if(event_name_length > 0)
                                        {
                                            if(event_name_length >= max_size)
                                            {
                                                useable_name_length = max_size - 1;
                                            }
                                            else
                                            {
                                                useable_name_length = event_name_length;
                                            }

                                            memcpy(p_grid_event->event_name,
                                                    oig_si_grid_one_ev_info->event_title,
                                                    useable_name_length);

                                            p_grid_event->event_name[useable_name_length] = STRING_TERMINATOR;
                                        }
                                        else
                                        {
                                            p_grid_event->event_name[0] = STRING_TERMINATOR;
                                        }
                                    }
                                    p_grid_event++;
                                    events_copied++;
                                }

                                event_index++;
                                oig_si_grid_one_ev_info++;

                            }/*end of while loop*/

                            *num_events_in_response = events_copied;

                            if(*num_events_in_response == 0)
                            {
                                status = NOT_OK;
                            }
                            CMIMemoryUnlock(grid_info_res->grid_event_info_tag);
                        }
                        else
                        {
                            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                        "CMIMemoryLock Failed!!! with status = %d",status));
                        }

                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                    "CMIMemoryLock Failed!!! with status = %d",status));
                    }

                }
                else
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                                "OOB_InfoRequest Failed!!! with status = %d",status));
                }
                CMIMemoryRelease(&grid_info_res->grid_event_info_tag);
            }
            else
            {
                CMIMemoryUnlock(oob_grid_resp_tag);
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                            "CMIMemoryRequest Failed!!! with status = %d",status));
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                        "CMIMemoryLock Failed!!! with status = %d",status));
        }

        CMIMemoryRelease(&oob_grid_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridInfoRequest",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }
    return status;
}

/**************************************************************************************
 *
 *  Function Name : SendOIGSIExtendedEventInfoRequest
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  extended event info request to OIG server and get the response
 *
 *  Parameters    : EXTENDED_EVENT_INFO *p_event_info - Extended Event Info structure
 *                  SERVICE_REF *service_reference - service to which the event belog
 *                  USHORT event_id - event of which extended info is requested
 *
 *  Changes       : EXTENDED_EVENT_INFO *p_event_info - Is filled with ext event info
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/

static STATUS SendOIGSIExtendedEventInfoRequest(
        EXTENDED_EVENT_INFO *p_event_info,
        SERVICE_REF *service_ref,
        USHORT event_id)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG ext_ev_info_resp_tag;
    OIG_SI_GET_EXT_EVENT_INFO_RES *ext_ev_info_res = NULL;
    UBYTE length = 0;
    ULONG response_size;
    STATUS status = NOT_OK;
    UBYTE usable_length = 0;

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_EXT_EV_INFO;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.event_id = event_id;
    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.service_ref.service_id
        = service_ref->service_id;
    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.service_ref.transport_stream_id
        = service_ref->transport_stream_id;
    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.service_ref.original_network_id
        = service_ref->original_network_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.language.lang[0]
        = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.language.lang[1]
        =  (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.language.lang[2]
        = (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_req.currency_id = 0;

    response_size =  sizeof(OIG_SI_GET_EXT_EVENT_INFO_RES);

    if((status = CMIMemoryRequest(&ext_ev_info_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if((status = (STATUS)OOB_InfoRequest(&oob_info_req, ext_ev_info_resp_tag)) == OK)
        {
            if((status = CMIMemoryLock(ext_ev_info_resp_tag, (void **)&ext_ev_info_res)) == OK)
            {
                p_event_info->event_rating = ext_ev_info_res->event_rating;
                p_event_info->event_genre = ext_ev_info_res->event_content;
                p_event_info->event_content = ext_ev_info_res->user_nibble;

                length = ext_ev_info_res->event_title_length;

                if(p_event_info->event_title != NULL)
                {
                    if((p_event_info->event_title_length > 0) && (length > 0))
                    {
                        if(length < p_event_info->event_title_length)
                        {
                            usable_length = length;
                        }
                        else
                        {
                            /* length of event titile is greater that buffer allocated hence truncate it */
                            usable_length = (p_event_info->event_title_length - 1);
                        }

                        memcpy(p_event_info->event_title,
                                &ext_ev_info_res->event_title[0],
                                usable_length);

                        p_event_info->event_title[usable_length] = STRING_TERMINATOR;
                        /*p_event_info->event_title_length = length;*/ /*commented as the length is not updated in Inband as well,also engine expects length including NULL terminator*/
                    }
                    else
                    {
                        p_event_info->event_title[0] = STRING_TERMINATOR;
                        /*p_event_info->event_title_length = 0;*//*commented as the length is not updated in Inband as well,also engine expects length including NULL terminator*/
                    }
                }

                length = ext_ev_info_res->synopsis_len;

                if(p_event_info->event_synopsis != NULL)
                {
                    if((p_event_info->event_synopsis_length > 0) && (length > 0))
                    {
                        if(length < p_event_info->event_synopsis_length)
                        {
                            usable_length = length;
                        }
                        else
                        {
                            /* length of event synopsis is greater that buffer allocated hence truncate it */
                            usable_length = (p_event_info->event_synopsis_length - 1);
                        }

                        memcpy(p_event_info->event_synopsis,
                                &ext_ev_info_res->synopsis[0],
                                usable_length);

                        p_event_info->event_synopsis[usable_length] = STRING_TERMINATOR;
                        /*CQ883127: added 1 to include NULL terminator, as inband returns synopsis length including NULL */
                        p_event_info->event_synopsis_length = (usable_length + 1);
                    }
                    else
                    {
                        p_event_info->event_synopsis[0] = STRING_TERMINATOR;
                        /* CQ883127: commented as the length is not updated in Inband as well */
                        /*p_event_info->event_synopsis_length = 0;*/
                    }
                }
                p_event_info->event_duration = ext_ev_info_res->event_duration;
                CMIMemoryUnlock(ext_ev_info_resp_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoRequest",
                            "CMIMemoryLock Failed!!! with status = %d",status));
            }

        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoRequest",
                        "OOB_InfoRequest Failed!!! with status = %d",status));
        }
        CMIMemoryRelease(&ext_ev_info_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoRequest",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : SendOIGSIExtendedEventInfoExReq
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  extended event info request to OIG server and get the response
 *
 *  Parameters    : GENRE_SCH_GRID_EVENT *p_event_info - Extended Event Info Ex structure
 *                  DVB_EVENT_REF *dvb_event_ref - event ref structure of the event to enquire
 *                  UBYTE max_size - max event name length
 *
 *  Changes       : EXTENDED_EVENT_INFO *p_event_info - Is filled with ext event ex info
 *                                                       (including start date-time)
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 ********************************************************************************************/

static STATUS SendOIGSIExtendedEventInfoExReq(GENRE_SCH_GRID_EVENT *p_event_info,
        DVB_EVENT_REF *dvb_event_ref,
        UBYTE max_size)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG ext_ev_info_ex_resp_tag;
    OIG_SI_GET_EXT_EV_INFO_EX_RES *ext_ev_info_ex_res = NULL;
    ULONG length;
    ULONG response_size;
    STATUS status = NOT_OK;

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_EXT_EV_INFO_EX;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.event_id
        = dvb_event_ref->event_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.service_id
        = dvb_event_ref->service_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.transport_stream_id
        = dvb_event_ref->transport_stream_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.original_network_id
        = dvb_event_ref->original_network_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[0]
        = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[1]
        =  (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[2]
        = (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.currency_id = 0;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.private_data_length = 0;

    response_size =  sizeof(OIG_SI_GET_EXT_EV_INFO_EX_RES);

    if((status = CMIMemoryRequest(&ext_ev_info_ex_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if((status = (STATUS)OOB_InfoRequest(&oob_info_req, ext_ev_info_ex_resp_tag)) == OK)
        {
            if((status = CMIMemoryLock(ext_ev_info_ex_resp_tag,
                            (void **)&ext_ev_info_ex_res)) == OK)
            {
                p_event_info->event_rating = ext_ev_info_ex_res->event_rating;
                p_event_info->event_genre = ext_ev_info_ex_res->event_content;
                p_event_info->event_content = ext_ev_info_ex_res->user_nibble;

                /*CQ1755385*/
                length = (max_size < ext_ev_info_ex_res->event_title_length)? max_size:ext_ev_info_ex_res->event_title_length;

                if(p_event_info->event_name != NULL)
                {
                    if(length > 0)
                    {
                        memcpy(p_event_info->event_name,
                                &ext_ev_info_ex_res->event_title[0],
                                length);

                        p_event_info->event_name[length] = STRING_TERMINATOR;
                    }
                    else
                    {
                        p_event_info->event_name[0] = STRING_TERMINATOR;
                    }
                }

                p_event_info->event_duration = ext_ev_info_ex_res->event_duration;
                p_event_info->event_start_day = ext_ev_info_ex_res->start_date_time.mjd;
                p_event_info->event_start_time = ext_ev_info_ex_res->start_date_time.mutc;

                CMIMemoryUnlock(ext_ev_info_ex_resp_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                            "CMIMemoryLock Failed!!! with status = %d",status));
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                        "OOB_InfoRequest Failed!!! with status = %d",status));
        }
        CMIMemoryRelease(&ext_ev_info_ex_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    return status;
}

static STATUS SemsSendOIGSIExtendedEventInfoExReq(GRID_EVENT_INFO *p_event_info,
        DVB_EVENT_REF *dvb_event_ref)
{
    OOB_INFO_REQ oob_info_req;
    MEMORY_TAG ext_ev_info_ex_resp_tag;
    OIG_SI_GET_EXT_EV_INFO_EX_RES *ext_ev_info_ex_res = NULL;
    ULONG response_size;
    STATUS status = NOT_OK;
    USHORT synopis_length = 0;
    UBYTE length = 0;

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_EXT_EV_INFO_EX;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.event_id
        = dvb_event_ref->event_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.service_id
        = dvb_event_ref->service_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.transport_stream_id
        = dvb_event_ref->transport_stream_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.service_ref.original_network_id
        = dvb_event_ref->original_network_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[0]
        = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[1]
        =  (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.language.lang[2]
        = (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.currency_id = 0;

    oob_info_req.info_req.oig_info_req.oig_req.get_ext_event_info_ex_req.private_data_length = 0;

    response_size =  sizeof(OIG_SI_GET_EXT_EV_INFO_EX_RES);

    if((status = CMIMemoryRequest(&ext_ev_info_ex_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        /* CQ1490837: Request identifier was not generated and garbage request id
           is passed to OOB and it is same as request id of CRID task. This is leading
           to hang as only request will be processed and other request will be held for
           ever leading to STB hang. */
        GetSIRequestIdentifier(&oob_info_req.oob_req_id);

        if((status = (STATUS)OOB_InfoRequest(&oob_info_req, ext_ev_info_ex_resp_tag)) == OK)
        {
            if((status = CMIMemoryLock(ext_ev_info_ex_resp_tag,
                            (void **)&ext_ev_info_ex_res)) == OK)
            {
                p_event_info->event_rating = ext_ev_info_ex_res->event_rating;
                p_event_info->event_content = ext_ev_info_ex_res->user_nibble;

                length = ext_ev_info_ex_res->event_title_length;

                if(p_event_info->event_title != NULL)
                {
                    if(length > 0)
                    {
                        memcpy(p_event_info->event_title,
                                &ext_ev_info_ex_res->event_title[0],
                                length);

                        p_event_info->event_title[length] = STRING_TERMINATOR;
                    }
                    else
                    {
                        p_event_info->event_title[0] = STRING_TERMINATOR;
                    }
                }

                synopis_length = ext_ev_info_ex_res->synopsis_len;

                if(p_event_info->synopsis != NULL)
                {
                    if(synopis_length > 0)
                    {
                        memcpy(p_event_info->synopsis,
                                &ext_ev_info_ex_res->synopsis[0],
                                synopis_length);

                        p_event_info->synopsis[synopis_length] = STRING_TERMINATOR;
                    }
                    else
                    {
                        p_event_info->synopsis[0] = STRING_TERMINATOR;
                    }
                }

                /* Copy crid info */
                if(p_event_info->event_crid_info != NULL)
                {
                    memcpy(p_event_info->event_crid_info, &(ext_ev_info_ex_res->crid_info),sizeof(CRID_INFO) );
                }

                p_event_info->event_duration = ext_ev_info_ex_res->event_duration;
                p_event_info->start_date_time.mjd = ext_ev_info_ex_res->start_date_time.mjd;
                p_event_info->start_date_time.mutc = ext_ev_info_ex_res->start_date_time.mutc;

                CMIMemoryUnlock(ext_ev_info_ex_resp_tag);
            }
            else
            {
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                            "CMIMemoryLock Failed!!! with status = %d",status));
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                        "OOB_InfoRequest Failed!!! with status = %d",status));
        }
        CMIMemoryRelease(&ext_ev_info_ex_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIExtendedEventInfoExReq",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    return status;
}

/**************************************************************************************
 *
 *  Function Name : SendOIGSIOnDemandEventListRequest
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  event list request to OIG server and get the response
 *
 *  Parameters    : GENRE_SCH_GRID_LIST *p_grid_list
 *                :     - pointer to grid information list array
 *                : UBYTE *max_events
 *                :     - maximum number of elements to be written to p_grid_list
 *                :       structure
 *                : USHORT flags
 *                :     - flags field spoecifying sort style
 *                :         OOB_EI_GL_SORT_BY_TIME
 *                :         OOB_EI_GL_SORT_BY_AZ
 *                :         OOB_EI_GL_DIRECTION
 *                :         OOB_EI_GL_INCLUDE_CURRENT
 *                :         OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2
 *                : USHORT filter_bouquet_id
 *                :     - bouquet to search in
 *                : UBYTE filter_content
 *                :     - content nibbles to search for, 0 nibble specifies
 *                :       no search
 *                : NDS_TIME *loc_start_date_time
 *                :     - location date and time to start searching from
 *                : SERVICE_REF *loc_service_ref
 *                :     - location service reference to search on
 *                : UBYTE *p_loc_title
 *                :     - possible title string to search for
 *
 *  Changes       : event_info
 *                :     - holds extended event information
 *
 *  Returns       : STATUS -
 *                            OK                                 Succes
 *                            NOT_OK                             Failure
 *************************************************************************************/

static STATUS SendOIGSIOnDemandEventListRequest(GENRE_SCH_GRID_LIST *p_grid_list,
        UBYTE *max_events,
        USHORT flags,
        USHORT filter_bouquet_id,
        UBYTE filter_content,
        NDS_TIME *loc_start_date_time,
        SERVICE_REF *loc_service_ref,
        UBYTE *p_loc_title)
{
    OOB_INFO_REQ oob_info_req;
    ULONG resp_len;
    MEMORY_TAG event_list_resp_tag;
    OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp = NULL;
    OIG_SI_ONE_EVENT *oig_si_one_event = NULL;
    STATUS status;
    USHORT event_index = 0;

    oob_info_req.synch = TRUE;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;

    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_EVENT_LIST;

    if(*max_events > 31)
    {
        *max_events = 31;
    }
    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.max_events = *max_events;

    flags = flags |0x00f8;

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.flags = flags;

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.language.lang[0]
        =(UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.language.lang[1]
        =(UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.language.lang[2]
        =(UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.filter_bouquet_id
        = filter_bouquet_id;

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.filter_content = filter_content;

    memcpy(&oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.loc_start_date_time,
            loc_start_date_time, sizeof(NDS_TIME));

    memcpy(&oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.loc_service_ref,
            loc_service_ref, sizeof(SERVICE_REF));

    oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.loc_title_length
        = strlen(p_loc_title);

    memcpy(oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.p_loc_title, p_loc_title,
            (oob_info_req.info_req.oig_info_req.oig_req.get_event_list_req.loc_title_length+1));

    /*Request memory for oob_info_req.resp_tag*/
    resp_len = sizeof(OIG_SI_GET_EVENT_LIST_RES);

    if((status = CMIMemoryRequest(&event_list_resp_tag, NO_DISCARD, resp_len)) == OK)
    {
        if((status = CMIMemoryLock(event_list_resp_tag, (void **)&si_get_event_list_resp)) == OK)
        {
            if((status = CMIMemoryRequest(&si_get_event_list_resp->event_list,
                            NO_DISCARD, *max_events * sizeof(OIG_SI_ONE_EVENT))) == OK)

            {
                CMIMemoryUnlock(event_list_resp_tag);

                GetSIRequestIdentifier(&oob_info_req.oob_req_id);

                if((status = (STATUS)OOB_InfoRequest(&oob_info_req, event_list_resp_tag)) == OK)
                {
                    if((status = CMIMemoryLock(event_list_resp_tag,
                                    (void **)&si_get_event_list_resp)) == OK)
                    {
                        if((status = CMIMemoryLock(si_get_event_list_resp->event_list,
                                        (void **)&oig_si_one_event)) == OK)
                        {
                            while((event_index < *max_events) && (event_index < si_get_event_list_resp->num_events))
                            {
                                memcpy(&p_grid_list->service_ref, &oig_si_one_event->service_ref,
                                        sizeof(SERVICE_REF));

                                memcpy(p_grid_list->event_name, oig_si_one_event->event_title,
                                        (oig_si_one_event->event_title_len+1));

                                p_grid_list->event_start_time = oig_si_one_event->start_date_time.mutc;
                                p_grid_list->event_duration = oig_si_one_event->event_duration;
                                p_grid_list->event_start_day = oig_si_one_event->start_date_time.mjd;
                                p_grid_list->event_id = oig_si_one_event->event_id;
                                p_grid_list->event_genre = oig_si_one_event->event_content;
                                p_grid_list->event_content = oig_si_one_event->user_nibble;
                                p_grid_list->event_rating = oig_si_one_event->event_rating;
                                event_index++;
                                p_grid_list++;
                                oig_si_one_event++;
                            }
                            *max_events = (UBYTE)event_index;

                            if(*max_events == 0)
                            {
                                status = NOT_OK;
                            }

                            CMIMemoryUnlock(si_get_event_list_resp->event_list);
                        }
                        else
                        {
                            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                                        "CMIMemoryLock Failed!!! with status = %d",status));
                        }
                        CMIMemoryUnlock(event_list_resp_tag);
                    }
                    else
                    {
                        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                                    "CMIMemoryLock Failed!!! with status = %d",status));
                    }
                }
                else
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                                "OOB_InfoRequest Failed!!! with status = %d",status));
                }
                CMIMemoryRelease(&si_get_event_list_resp->event_list);
            }
            else
            {
                CMIMemoryUnlock(event_list_resp_tag);
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                            "CMIMemoryRequest Failed!!! with status = %d",status));
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                        "CMIMemoryLock Failed!!! with status = %d",status));
        }
        CMIMemoryRelease(&event_list_resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIOnDemandEventListRequest",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    return(status);
}

/**************************************************************************************
 *
 *  Function Name : SendOIGSIGridWindowRequest
 *
 *  Description   : This function acts as a wrapper to OOB module to send
 *                  grid window request to OIG server and get the response
 *
 *  Parameters    : UBYTE synch_flag - flag to indicate synch or async req
 *                  GRID_WINDOW_REQ *grid_req - grid Window req structure
 *                  GRID_WINDOW_RESP *grid_resp - appl response structure
 *                                                (both Input and Output)
 *                  MEMORY_TAG *grid_window_resp_tag - ouput memory tag to be
 *                                                     filled with OIG response
 *                  USHORT *si_req_id - req id as input
 *
 *  Changes       : GRID_WINDOW_RESP *grid_resp - Is filled with response for sync req
 *
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/

static STATUS SendOIGSIGridWindowRequest(
        UBYTE synch_flag,
        GRID_WINDOW_REQ *grid_req,
        GRID_WINDOW_RESP *grid_resp,
        MEMORY_TAG *grid_window_resp_tag,
        USHORT *si_req_id,
        void *grid_window_callback)
{
    OOB_INFO_REQ oob_info_req;
    ULONG response_size;
    USHORT service_index = 0;
    STATUS status = NOT_OK;
    GRID_SERVICE_INFO *grid_resp_serv = NULL;
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_resp = NULL;
    GRID_SERV *grid_serv = NULL;



    oob_info_req.synch = (BOOLEAN)synch_flag;
    oob_info_req.oob_callback = grid_window_callback;
    oob_info_req.oob_server_type = OOB_SERVER_TYPE_OIG;
    oob_info_req.info_req.oig_info_req.oig_version = OIG2;
    oob_info_req.oob_server_protocol = OOB_SERVER_OQTP_PROTOCOL;
    oob_info_req.info_req.oig_info_req.oig_api = OIG_SI_API_GET_GRID_INFO_EX;
    /*allocate memory for serv ref*/
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.num_services
        = grid_resp->num_services;

    /* storing the flags that indiacte if we need to copy the synopsis and the crid info */
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.info_req_flag = grid_req->flag;

    grid_resp_serv = grid_resp->grid_resp_serv;

    for(service_index = 0; service_index < grid_resp->num_services; service_index++)
    {
        memcpy(&oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.service_ref[service_index],
                &grid_resp_serv->serv_ref, sizeof(SERVICE_REF));

        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SendOIGSIGridWindowRequest",
                    "serv_ref is net_id = 0x%x, ts_id = 0x%x, service_id = 0x%x",
                    grid_resp_serv->serv_ref.original_network_id,
                    grid_resp_serv->serv_ref.transport_stream_id,
                    grid_resp_serv->serv_ref.service_id));

        grid_resp_serv++;
    }

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SendOIGSIGridWindowRequest",
                "si_req_id is %u",
                *si_req_id));

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.start_date_time.mutc
        = grid_req->start_date_time.mutc;

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.start_date_time.mjd
        = grid_req->start_date_time.mjd;

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.language.lang[0]
        = (UBYTE)((g_preferred_storage.language & 0x00FF0000 )>> BITS_IN_SHORT);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.language.lang[1]
        = (UBYTE)((g_preferred_storage.language & 0x0000FF00 )>> BITS_IN_BYTE);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.language.lang[2]
        = (UBYTE) (g_preferred_storage.language & 0x000000FF);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.include_current_event
        = ~grid_req->include_current_event;



    /* and'ing to remove any other bits, which are not required for synopsis, which may have been set by the app */
    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.include_synopsis
        = (grid_req->flag & OOB_EI_IX_INCLUDE_SYNOPSIS);

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.currency_id = 0;

    /* window_duration is in seconds!*/

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.window_size
        = (UBYTE)(grid_req->window_duration/(60*30)); /* no of evnts requested considering 30 min events*/

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SendOIGSIGridWindowRequest",
                "window_size is 0x%x",
                oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.window_size));

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.max_events =
        grid_resp->no_of_events;

    oob_info_req.info_req.oig_info_req.oig_req.get_grid_info_ex_req.private_data_length = 0;

    response_size = sizeof(OIG_SI_GET_GRID_INFO_EX_RES);

    if((status = CMIMemoryRequest(grid_window_resp_tag, NO_DISCARD, response_size)) == OK)
    {
        CMIMemoryLock(*grid_window_resp_tag, (void **)&grid_info_ex_resp);
        grid_info_ex_resp->num_services = grid_resp->num_services;

        /*Check For status*/
        if((status = CMIMemoryRequest(&grid_info_ex_resp->grid_serv_mem_tag, NO_DISCARD,
                        grid_resp->num_services * sizeof(GRID_SERV))) == OK)
        {
            CMIMemoryLock(grid_info_ex_resp->grid_serv_mem_tag, (void **)&grid_serv);

            for(service_index = 0; service_index < grid_resp->num_services; service_index++)
            {
                if((status = CMIMemoryRequest(&grid_serv->grid_ev_mem_tag, NO_DISCARD,
                                grid_resp->no_of_events * sizeof(GRID_EV))) == OK)
                {
                    grid_serv++;
                }
                else
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridWindowRequest",
                                "CMIMemoryRequest Failed!!! with status = %d",status));
                    while(service_index > 0)
                    {
                        grid_serv--;
                        CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                        service_index--;
                    }
                    CMIMemoryRelease(&grid_info_ex_resp->grid_serv_mem_tag);
                    CMIMemoryRelease(grid_window_resp_tag);

                    break;
                }
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridWindowRequest",
                        "CMIMemoryRequest Failed!!! with status = %d",status));

            CMIMemoryRelease(grid_window_resp_tag);
        }

        if(OK == status)
        {
            CMIMemoryUnlock(grid_info_ex_resp->grid_serv_mem_tag);
            CMIMemoryUnlock(*grid_window_resp_tag);
        }
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridWindowRequest",
                    "CMIMemoryRequest Failed!!! with status = %d",status));
    }

    if(OK == status)
    {
        oob_info_req.oob_req_id = *si_req_id;

        if((status = (STATUS)OOB_InfoRequest(&oob_info_req, *grid_window_resp_tag)) == OK)
        {
            if(synch_flag == (UBYTE)FALSE)
            {
                status = STATUS_ASYNCHRONOUS;
            }
            else
            {
                CopyOigGridResp(grid_resp, *grid_window_resp_tag, grid_req->flag,
                        grid_req->start_date_time,grid_req->window_duration);
            }
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SendOIGSIGridWindowRequest",
                        "OOB_InfoRequest Failed!!! with status = 0x%X",status));
            CMIMemoryRelease(grid_window_resp_tag);
        }
    }

    return status;
}

/***********************************************************************************
 *
 *  Function Name : OobGridWindowCallback
 *
 *  Description   : This function is called as a CallBack when OOB response comes
 *                  for Grid Window request and posts an event to app task informing
 *                  about it.
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/

static STATUS OobGridWindowCallback(
        OOB_STATUS oob_status,
        MEMORY_TAG resp_tag,
        OOB_REQ_ID oob_req_id)
{
    STATUS status = NOT_OK;
    PL_OOB_GRID_WINDOW pl_oob_grid_window = {0};
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_res = NULL;
    GRID_SERV *grid_serv = NULL;
    UBYTE service_index = 0;
    USHORT obj_list_index = 0;

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobGridWindowCallback",
                "oob_req_id = %d",oob_req_id));

    pl_oob_grid_window.error_code = NOT_OK;
    pl_oob_grid_window.req_id = 0xFFFF;

    if(resp_tag != NULL)
    {
        for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
        {
            if(asynch_si_obj_list[obj_list_index].si_req_id == oob_req_id)
            {
                pl_oob_grid_window.req_id = asynch_si_obj_list[obj_list_index].si_req_id;

                if(oob_status == OOB_OK)
                {
                    pl_oob_grid_window.error_code = OK;
                }
                else
                {
                    if((OOB_RECV_TIMEDOUT == oob_status)||(OOB_SERVER_NOT_AVAILABLE == oob_status))
                    {
                        pl_oob_grid_window.error_code = STATUS_OOB_SERVER_NOT_AVAILABLE;
                    }
                    else
                    {
                        pl_oob_grid_window.error_code = NOT_OK;
                    }
                    if((status = CMIMemoryLock(asynch_si_obj_list[obj_list_index].resp_tag, (void**)&grid_info_ex_res)) == OK)
                    {
                        if((status = CMIMemoryLock(grid_info_ex_res->grid_serv_mem_tag, (void **)&grid_serv)) == OK)
                        {
                            service_index = 0;
                            while(service_index < grid_info_ex_res->num_services)
                            {
                                CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                                grid_serv++;
                                service_index++;
                            }

                            CMIMemoryUnlock(grid_info_ex_res->grid_serv_mem_tag);
                            CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);
                        }
                        CMIMemoryUnlock(asynch_si_obj_list[obj_list_index].resp_tag);
                        CMIMemoryRelease(&asynch_si_obj_list[obj_list_index].resp_tag);
                    }

                    ReleaseAsyncSiSessionObject(&asynch_si_obj_list[obj_list_index]);
                }
                break;
            }
        }
    }
    /* Post Event to Appl with req_id and error_code as payload*/
    status = OSQEasyPost((void *)&pl_oob_grid_window,
            sizeof(PL_OOB_GRID_WINDOW),
            APP_EV_QUEUE,
            OSGetTaskID(),
            APP_TASK,
            EV_OOB_GRID_RESP);
    return status;
}

/***********************************************************************************
 *
 *  Function Name : OobPartialGridWindowCallback
 *
 *  Description   : This function is called as a CallBack when OOB response comes
 *                  for Grid Window request and posts an event to app task informing
 *                  about it when all the events are received in the current window
 *                  duration
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
/*CQ1273560: IPTV window size changes */
static STATUS OobPartialGridWindowCallback(
        OOB_STATUS oob_status,
        MEMORY_TAG resp_tag,
        OOB_REQ_ID oob_req_id)
{
    STATUS status = NOT_OK;
    PL_OOB_GRID_WINDOW pl_oob_grid_window = {0};
    ASYNC_SI_SESSION *async_session = NULL;
    BOOLEAN total_response_received = FALSE;
    BOOLEAN post_response_to_app_task = FALSE;

    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobPartialGridWindowCallback",
                "oob_req_id = %u",oob_req_id));

    pl_oob_grid_window.error_code = NOT_OK;
    pl_oob_grid_window.req_id = 0xFFFF;

    if(resp_tag != NULL)
    {
        async_session = GetAsyncSessionObjectByRequestID(oob_req_id);
        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobPartialGridWindowCallback",
                    "async_session = %u",async_session));

        if( async_session != NULL )
        {
            if(oob_status == OOB_OK)
            {
                CopyEventsFromRespToTotalResp(async_session,
                        &total_response_received);
                if(TRUE == total_response_received)
                {
                    post_response_to_app_task = TRUE;
                    async_session->resp_tag = async_session->total_resp_tag;
                    pl_oob_grid_window.req_id = async_session->si_req_id;
                    pl_oob_grid_window.error_code = OK;

                }
            }
            else
            {
                post_response_to_app_task = TRUE;
                if((OOB_RECV_TIMEDOUT == oob_status)||(OOB_SERVER_NOT_AVAILABLE == oob_status))
                {
                    pl_oob_grid_window.error_code = STATUS_OOB_SERVER_NOT_AVAILABLE;
                }
                else
                {
                    pl_oob_grid_window.error_code = NOT_OK;
                }
                ReleaseGridMemory(&async_session->resp_tag);
                ReleaseGridMemory(&async_session->total_resp_tag);


                ReleaseAsyncSiSessionObject(async_session);
            }
        }


    }
    if(post_response_to_app_task)
    {
        OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OobPartialGridWindowCallback",
                    "posting error_code = %u, req_id = %u to APP_TASK",
                    pl_oob_grid_window.error_code,
                    pl_oob_grid_window.req_id));


        /* Post Event to Appl with req_id and error_code as payload*/
        status = OSQEasyPost((void *)&pl_oob_grid_window,
                sizeof(PL_OOB_GRID_WINDOW),
                APP_EV_QUEUE,
                OSGetTaskID(),
                APP_TASK,
                EV_OOB_GRID_RESP);
    }
    return status;

}

/***********************************************************************************
 *
 *  Function Name : GetAsyncSessionObjectByRequestID
 *
 *  Description   : This function is called as a CallBack when OOB response comes
 *                  for Grid Window request and posts an event to app task informing
 *                  about it.
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
static ASYNC_SI_SESSION* GetAsyncSessionObjectByRequestID(OOB_REQ_ID oob_req_id)
{
    USHORT obj_list_index = 0;
    ASYNC_SI_SESSION *async_obj = NULL;

    for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
    {
        if(asynch_si_obj_list[obj_list_index].si_req_id == oob_req_id)
        {
            async_obj = &asynch_si_obj_list[obj_list_index];
            break;
        }
    }
    return async_obj;
}

/***********************************************************************************
 *
 *  Function Name : CopyEventsFromRespToTotalResp
 *
 *  Description   : This function is called to copy response to total response
 *                  It also updates *total_response_received to TRUE when all
 *                  the responses are received.
 *  Parameters    : Input-   async_session              : async_session object
 *                  OUTPUT-  total_response_received    : updated to TRUE when

 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
static void CopyEventsFromRespToTotalResp(ASYNC_SI_SESSION *async_session,
        BOOLEAN *total_response_received)
{
    STATUS status = OK;
    MEMORY_TAG resp_tag = async_session->resp_tag;
    MEMORY_TAG total_resp_tag = async_session->total_resp_tag;
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_res = NULL;
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_total_res = NULL;
    UBYTE event_index = 0;
    GRID_SERV *grid_serv = NULL;
    GRID_SERV *total_grid_serv = NULL;
    GRID_EV *grid_event = NULL;
    GRID_EV *total_grid_event = NULL;
    USHORT stored_no_of_events =0;
    TIME_STAMP event_start_time = 0;
    TIME_STAMP event_end_time = 0;
    TIME_STAMP request_end_time = 0;

    UBYTE events_copied = 0;
    NDS_TIME event_time = {0,0};
    GRID_WINDOW_REQ grid_req = {0};
    GRID_WINDOW_RESP grid_resp = {0};
    GRID_SERVICE_INFO grid_resp_serv = {0};
    ULONG remaining_window_duration=0;
    UBYTE grid_flags=0;
    USHORT minimum_duration = 0;

    memset(&grid_req, 0, sizeof(GRID_WINDOW_REQ));
    memset(&grid_resp, 0, sizeof(GRID_WINDOW_RESP));
    memset(&grid_resp_serv, 0, sizeof(GRID_SERVICE_INFO));

    request_end_time = ConvertNdsTimeToTimeStamp(&async_session->start_date_time) + async_session->window_duration;
    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                "request_end_time = %u",
                request_end_time));


    if((CMIMemoryLock(resp_tag, (void**)&grid_info_ex_res) == OK) &&
            (CMIMemoryLock(total_resp_tag, (void**)&grid_info_ex_total_res) == OK))
    {
        grid_info_ex_total_res->num_services = grid_info_ex_res->num_services;
        grid_info_ex_total_res->private_data_len = grid_info_ex_res->private_data_len;

        if(grid_info_ex_res->private_data_len > 0)
        {
            memcpy(grid_info_ex_total_res->private_data_byte,
                    grid_info_ex_res->private_data_byte,
                    grid_info_ex_res->private_data_len);
        }
        if((CMIMemoryLock(grid_info_ex_res->grid_serv_mem_tag, (void **)&grid_serv) == OK) &&
                (CMIMemoryLock(grid_info_ex_total_res->grid_serv_mem_tag, (void **)&total_grid_serv) == OK))
        {

            memcpy(&total_grid_serv->serv_ref, &grid_serv->serv_ref, sizeof(SERVICE_REF));
            memcpy(&grid_resp_serv.serv_ref, &grid_serv->serv_ref, sizeof(SERVICE_REF));

            OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                        "serv_ref is net_id = 0x%x, ts_id = 0x%x, service_id = 0x%x",
                        total_grid_serv->serv_ref.original_network_id,
                        total_grid_serv->serv_ref.transport_stream_id,
                        total_grid_serv->serv_ref.service_id));

            total_grid_serv->private_data_len = grid_serv->private_data_len;

            if(grid_serv->private_data_len > 0)
            {
                memcpy(total_grid_serv->private_data_byte,
                        grid_serv->private_data_byte,
                        grid_serv->private_data_len);
            }

            if((CMIMemoryLock(grid_serv->grid_ev_mem_tag, (void **)&grid_event) == OK) &&
                    (CMIMemoryLock(total_grid_serv->grid_ev_mem_tag, (void **)&total_grid_event) == OK))
            {
                stored_no_of_events = total_grid_serv->no_of_events;
                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                            "stored_no_of_events = %u",
                            stored_no_of_events));

                while(stored_no_of_events)
                {
                    total_grid_event++;
                    stored_no_of_events--;
                }

                if( 0 == grid_serv->no_of_events )
                {
                    *total_response_received = TRUE;
                }

                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                            "grid_serv->no_of_events = %u",
                            grid_serv->no_of_events));

                while(event_index < grid_serv->no_of_events)
                {
                    event_time.mjd = grid_event->start_date_time.mjd;
                    event_time.mutc = grid_event->start_date_time.mutc;

                    /* Convert event start date and time to timestamp */
                    event_start_time = ConvertNdsTimeToTimeStamp(&event_time);

                    /* calculate event end time and convert to timestamp */
                    (void)AddSecondsToNdsTime(&event_time,
                            (LONG)grid_event->event_duration);

                    event_end_time = ConvertNdsTimeToTimeStamp(&event_time);


                    /* Here we copy the event only if it ends before req. end time
                       OR it has started before req_end time but ends after that */

                    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                                "request_end_time = %u",
                                request_end_time));

                    OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                                "event_start_time = %u, event_end_time = %u",
                                event_start_time, event_end_time));

                    if(event_start_time < request_end_time)
                    {
                        events_copied ++;
                        CopyEventInfo(total_grid_event, grid_event);
                        event_index++;
                        total_grid_event++;
                        grid_event++;


                    }
                    else
                    {
                        *total_response_received = TRUE;
                        break;
                    }
                }/*end of inner while loop*/

                CMIMemoryUnlock(grid_serv->grid_ev_mem_tag);
                CMIMemoryUnlock(total_grid_serv->grid_ev_mem_tag);
                CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);

            }
            else
            {
                CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                            "CMIMemoryLock Failed for grid_event!!!"));
                status = NOT_OK;
            }

            total_grid_serv->no_of_events += events_copied;
            OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                        "total_grid_serv->no_of_events = %u",
                        total_grid_serv->no_of_events));

            CMIMemoryUnlock(grid_info_ex_res->grid_serv_mem_tag);
            CMIMemoryUnlock(grid_info_ex_total_res->grid_serv_mem_tag);
            CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);


        }
        else
        {
            CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                        "CMIMemoryLock Failed for grid_serv!!!"));
            status = NOT_OK;
        }
        CMIMemoryUnlock(resp_tag);
        CMIMemoryUnlock(total_resp_tag);
        CMIMemoryRelease(&async_session->resp_tag);

    }
    else
    {
        CMIMemoryRelease(&async_session->resp_tag);
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                    "CMIMemoryLock Failed for grid_info_ex!!!"));
        status = NOT_OK;
    }

    if( status == OK )
    {
        if(*total_response_received == FALSE)
        {
            ConvertTimeStampToNdsTime(event_end_time, &grid_req.start_date_time);
            OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                        "request_start_time = %u",
                        event_end_time));

            remaining_window_duration = (request_end_time-event_end_time)/(60*60);
            OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CopyEventsFromRespToTotalResp",
                        "remaining_window_duration = %u",
                        remaining_window_duration));

            if(0 == remaining_window_duration)
            {
                *total_response_received = TRUE;
            }
            else
            {
                minimum_duration = MIN(remaining_window_duration,MAX_HOUR);
                if(minimum_duration == remaining_window_duration)
                {
                    minimum_duration++;
                }
                grid_req.window_duration = minimum_duration*60*60;
                grid_req.include_current_event = async_session->include_current_event;
                grid_req.flag = async_session->info_req_flag;
                grid_flags = async_session->flag;

                grid_resp.num_services = 1;
                grid_resp.no_of_events = OOB_MAX_GRID_EVENTS;
                grid_resp.grid_resp_serv = &grid_resp_serv;

                OOB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CopyEventsFromRespToTotalResp",
                            "Start date time=>mutc = %u, mjd = %u  window_duration = %u",
                            grid_req.start_date_time.mutc,
                            grid_req.start_date_time.mjd,
                            grid_req.window_duration));

                GetOobGridWindowEvents(grid_flags,
                        &grid_req,
                        &grid_resp,
                        &async_session->resp_tag,
                        &async_session->si_req_id,
                        NULL,
                        OobPartialGridWindowCallback);
            }

        }
    }
}


/***********************************************************************************
 *
 *  Function Name : CopyEventInfo
 *
 *  Description   : This function copies the event info
 *                  for Grid Window request and posts an event to app task informing
 *                  about it.
 *  Parameters    : INPUT -   grid_event       : source event info
 *                  OUTPUT-   total_grid_event : destination event info
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
static void CopyEventInfo(GRID_EV *total_grid_event, GRID_EV *grid_event)
{
    total_grid_event->event_id = grid_event->event_id;

    total_grid_event->start_date_time.mjd = grid_event->start_date_time.mjd;
    total_grid_event->start_date_time.mutc = grid_event->start_date_time.mutc;

    total_grid_event->event_duration = grid_event->event_duration;

    total_grid_event->event_rating = grid_event->event_rating;

    /*Below two inverse copy of user_nibble to event_content and vice versa is intentional
      as OIG treats these parameters in reverse*/
    total_grid_event->event_content = grid_event->user_nibble;
    total_grid_event->user_nibble = grid_event->event_content;

    total_grid_event->event_title_length = grid_event->event_title_length;
    memcpy(total_grid_event->event_title,
            grid_event->event_title,
            grid_event->event_title_length);

    total_grid_event->synopsis_included = grid_event->synopsis_included;
    total_grid_event->synopsis_len = grid_event->synopsis_len;
    memcpy(total_grid_event->synopsis,
            grid_event->synopsis,
            grid_event->synopsis_len);

    memcpy(&total_grid_event->crid_info,
            &grid_event->crid_info,
            sizeof(CRID_INFO));


}

/**************************************************************************************
 *
 *  Function Name : CopyOigGridResp
 *
 *  Description   : This function copies the grid window oig response to the application
 *                  response structure in case of async request
 *
 *  Parameters    : USHORT async_si_req_id - req id to identify the async request
 *                  GRID_WINDOW_RESP *grid_resp - appl. response structure to which the
 *                                                actual response be copied
 *                  USHORT info_req_flag - indicates if we need to copy the synopsis
 *                  and the CRID information
 *  Changes       : GRID_WINDOW_RESP *grid_resp - Is filled with grid window response
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 *************************************************************************************/

static STATUS CopyOigGridResp(GRID_WINDOW_RESP *grid_resp,
        MEMORY_TAG resp_tag,
        USHORT info_req_flag,
        NDS_TIME start_date_time,
        ULONG window_duration)
{
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_res = NULL;
    GRID_SERV *grid_serv = NULL;
    GRID_EV *grid_event = NULL;
    GRID_SERVICE_INFO *grid_resp_serv = NULL;
    GRID_EVENT_INFO *p_grid_event = NULL;
    STATUS status = NOT_OK;
    UBYTE event_index = 0;
    USHORT service_index = 0;
    UBYTE useable_name_length;
    TIME_STAMP event_end_time = 0;
    TIME_STAMP request_end_time = 0;
    TIME_STAMP event_start_time = 0;
    UBYTE events_copied = 0;
    NDS_TIME event_time = {0,0};

    request_end_time = ConvertNdsTimeToTimeStamp(&start_date_time) + window_duration;

    if((status = CMIMemoryLock(resp_tag, (void**)&grid_info_ex_res)) == OK)
    {
        grid_resp->num_services = grid_info_ex_res->num_services;
        grid_resp->private_data_len = grid_info_ex_res->private_data_len;

        if(grid_info_ex_res->private_data_len > 0)
        {
            if(grid_resp->private_data_byte != NULL)
            {
                memcpy(grid_resp->private_data_byte,
                        grid_info_ex_res->private_data_byte,
                        grid_info_ex_res->private_data_len);
            }
        }
        grid_resp_serv = grid_resp->grid_resp_serv;

        if((status = CMIMemoryLock(grid_info_ex_res->grid_serv_mem_tag, (void **)&grid_serv)) == OK)
        {
            while(service_index < grid_info_ex_res->num_services)
            {
                memcpy(&grid_resp_serv->serv_ref, &grid_serv->serv_ref, sizeof(SERVICE_REF));

                grid_resp_serv->private_data_len = grid_serv->private_data_len;

                if(grid_serv->private_data_len > 0)
                {
                    if(grid_resp_serv->private_data_byte != NULL)
                    {
                        memcpy(grid_resp_serv->private_data_byte,
                                grid_serv->private_data_byte,
                                grid_serv->private_data_len);
                    }
                }


                p_grid_event = grid_resp_serv->p_grid_event;

                if((status = CMIMemoryLock(grid_serv->grid_ev_mem_tag, (void **)&grid_event)) == OK)
                {
                    event_index = 0;
                    events_copied = 0;

                    while((event_index < grid_serv->no_of_events) && (event_index < grid_resp->no_of_events))
                    {
                        event_time.mjd = grid_event->start_date_time.mjd;
                        event_time.mutc = grid_event->start_date_time.mutc;

                        /* Convert event start date and time to timestamp */
                        event_start_time = ConvertNdsTimeToTimeStamp(&event_time);

                        /* calculate event end time and convert to timestamp */
                        (void)AddSecondsToNdsTime(&event_time,
                                (LONG)grid_event->event_duration);

                        event_end_time = ConvertNdsTimeToTimeStamp(&event_time);


                        /* Here we copy the event only if it ends before req. end time
                           OR it has started before req_end time but ends after that */

                        if((request_end_time >= event_end_time)
                                || (event_start_time < request_end_time))
                        {
                            events_copied ++;

                            p_grid_event->event_id = grid_event->event_id;

                            p_grid_event->start_date_time.mjd = grid_event->start_date_time.mjd;
                            p_grid_event->start_date_time.mutc = grid_event->start_date_time.mutc;
                            p_grid_event->event_duration = grid_event->event_duration;

                            p_grid_event->event_rating = grid_event->event_rating;

                            /*Below two inverse copy of user_nibble to event_content and vice versa is intentional
                              as OIG treats these parameters in reverse*/
                            p_grid_event->event_content = grid_event->user_nibble;
                            p_grid_event->user_nibble = grid_event->event_content;

                            if(p_grid_event->event_title != NULL)
                            {
                                p_grid_event->event_title[0] = STRING_TERMINATOR;

                                if(grid_event->event_title_length > 0)
                                {
                                    if(grid_event->event_title_length >= grid_resp->max_title_length)
                                    {
                                        useable_name_length = grid_resp->max_title_length - 1;
                                    }
                                    else
                                    {
                                        useable_name_length = (UBYTE)(grid_event->event_title_length);
                                    }

                                    memcpy(p_grid_event->event_title,
                                            grid_event->event_title,
                                            useable_name_length);

                                    p_grid_event->event_title[useable_name_length] = STRING_TERMINATOR;
                                }
                            }
                            if(p_grid_event->synopsis != NULL)
                            {
                                p_grid_event->synopsis[0] = STRING_TERMINATOR;

                                /* copying the synopsis only if the client asked for it in the flag during requesting*/
                                if( (grid_event->synopsis_included) && (info_req_flag & OOB_EI_IX_INCLUDE_SYNOPSIS) )
                                {
                                    if(grid_resp->max_synopsis_length > 0)
                                    {
                                        if(grid_event->synopsis_len >= grid_resp->max_synopsis_length)
                                        {
                                            useable_name_length = grid_resp->max_synopsis_length - 1;
                                        }
                                        else
                                        {
                                            useable_name_length = (UBYTE)grid_event->synopsis_len;
                                        }

                                        memcpy(p_grid_event->synopsis,
                                                grid_event->synopsis,
                                                useable_name_length);

                                        p_grid_event->synopsis[useable_name_length] = STRING_TERMINATOR;
                                    }
                                }
                            }

                            /* copying the crid information, has engine allocated mem for this?? */
                            if(p_grid_event->event_crid_info != NULL)
                            {
                                memset(p_grid_event->event_crid_info, 0, sizeof(grid_event->crid_info));
                                if(info_req_flag & INCLUDE_CRID_INFO)
                                {
                                    memcpy(p_grid_event->event_crid_info, &(grid_event->crid_info), sizeof(CRID_INFO));
                                }

                            }
                            event_index++;
                            p_grid_event++;
                            grid_event++;
                        }
                        else
                        {
                            /* If we reach here it means we have got a event
                               which starts at or after the end of window duration
                               which should not be copied so break */
                            break;
                        }
                    }/*end of inner while loop*/

                    CMIMemoryUnlock(grid_serv->grid_ev_mem_tag);
                    CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                }
                else
                {
                    OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyOigGridResp",
                                "CMIMemoryLock Failed!!! with status = %d",status));
                }

                grid_resp_serv->no_of_events = events_copied;
                service_index++;
                grid_resp_serv++;
                grid_serv++;
            }/*end of outer while loop*/

            CMIMemoryUnlock(grid_info_ex_res->grid_serv_mem_tag);
            CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);
        }
        else
        {
            OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyOigGridResp",
                        "CMIMemoryLock Failed!!! with status = %d",status));
        }

        CMIMemoryUnlock(resp_tag);
        CMIMemoryRelease(&resp_tag);
    }
    else
    {
        OOB_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CopyOigGridResp",
                    "CMIMemoryLock Failed!!! with status = %d",status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CheckAndProcessInbandEvInfoByEventId
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF if the event belongs to
 *                : Inband Schedule else wil check if it is an OOB event and
 *                : accordingly sets the oob_event_flag
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                : TIME_STAMP event_start_time
 *                : ULONG event_duration
 *                : BOOLEAN *oob_event_flag
 *
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CheckAndProcessInbandEvInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info,
        TIME_STAMP event_start_time,
        ULONG event_duration,
        BOOLEAN *oob_event_flag)
{
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
    STATUS status = NOT_OK;
    BOOLEAN last_event_flag = TRUE;
    NDS_TIME nds_time;
    TIME_STAMP last_event_end_time;
    TIME_STAMP event_end_time;
#if defined(CDB_USED) && defined (STORE_EITSC_ONLY_IN_CDB)
    SERVICE_REF serv_ref;
    USHORT      num_events;
    USHORT      event_id;
#endif

#if defined(CDB_USED) && defined (STORE_EITSC_ONLY_IN_CDB)
    if((event_info != NULL) && (dvb_event_ref != NULL))
    {
        event_id    = dvb_event_ref->event_id;
        num_events  = 1;

        serv_ref.service_id = dvb_event_ref->service_id;
        serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
        serv_ref.original_network_id    = dvb_event_ref->original_network_id;

        status = (CDB_CCI_SchGetEventInfoForEventIdList(
                    &event_id,
                    &num_events,
                    &serv_ref,
                    event_info,
                    MAX_DVB_TITLE));
    }
#else

    if((event_info != NULL) &&
            (dvb_event_ref != NULL))
    {
        if(event_info->event_name != NULL)
        {
            event_info->event_name[0] = STRING_TERMINATOR;
        }

        event_end_time = event_start_time + event_duration;

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
            tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            status = LocateFirstEitScSubTable(&access, &tid_extensions);

            while(status == OK)
            {
                last_event_flag = FALSE;

                status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date);

                if(status == OK)
                {
                    /* initialise start date - will get updated in CheckAndGetInbandEventByEventId() */
                    event_info->event_start_day = start_date;

                    /*Returns Event Info if availbale in cache
                      else set start time and duration of last event in cache to event_info structure*/

                    status = CheckAndGetInbandEventByEventId(norm_data_header,
                            event_info,
                            dvb_event_ref->event_id,&last_event_flag);
                    UnlockEitSubtableData(&access);
                }
                else
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                    if(status == OK)
                    {
                        /* initialise start date  - will get updated in CheckAndGetInbandInterEventByEventId() */
                        event_info->event_start_day = start_date;

                        /*Returns Event Info if availbale in intermediate cache
                          else set start time and duration of last event in cache to event_info structure*/

                        status = CheckAndGetInbandInterEventByEventId(inter_data_header,
                                event_info,
                                dvb_event_ref->event_id,&last_event_flag);

                        UnlockEitSubtableInterData(&access);
                    }
                    /* CQ867192: When there are no events present in subtable, last_event_flag
                     * shouldn't be set. So removed else condition here which sets last_event_flag.
                     */
                }

                if(status != OK)
                {
                    /* If event_info structure was updated with the last event in near_schedule/cache */
                    if(last_event_flag == TRUE)
                    {
                        nds_time.mjd = event_info->event_start_day;
                        nds_time.mutc = event_info->event_start_time;
                        last_event_end_time = ConvertNdsTimeToTimeStamp(&nds_time)
                            + event_info->event_duration;
                        /* If requested  events does not fall later than
                           the last event in near_schedule/cache then it is not OOB event */
                        if(event_end_time < last_event_end_time)
                        {
                            *oob_event_flag = FALSE;
                        }
                    }
                    status = LocateNextEitScSubTable(&access, &tid_extensions);
                }
                else
                {
                    break;
                }
            }

            CloseTable(&access);
        }
    }
#endif
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchGetInbandEventInfoByEventId
 *  Description   : This function will return the event information for an
 *                : event referenced by a DVB_EVENT_REF if available else if it is
 *                : an OOB event then will set the same values passed as input if
 *                : monitor type is TRUE/Event_Info
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GENRE_SCH_GRID_EVENT *event_info
 *                : BOOLEAN monitor_type
 *                : TIME_STAMP event_start_time
 *                : ULONG event_duration
 *
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetInbandEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
        GENRE_SCH_GRID_EVENT *event_info,
        BOOLEAN monitor_type,
        TIME_STAMP event_start_time,
        ULONG event_duration)
{
    STATUS status = NOT_OK;
    BOOLEAN oob_event_flag = TRUE;
    NDS_TIME nds_time;

    /*Check If the event belongs to Inband or OOB Schedule
      and get the event info if an inband event */

    status = CheckAndProcessInbandEvInfoByEventId(dvb_event_ref, event_info,
            event_start_time,
            event_duration, &oob_event_flag);

    /* Check If the event info not available because event belongs to far/OOB schedule */
    if((status != OK) && (oob_event_flag == TRUE))
    {
        /*If monitor type is TRUE(get event info type)then pass the same info set by XTV
          and set status as OK to notify change to XTV so that XTV can get the event info later*/
        if (monitor_type == TRUE)
        {
            ConvertTimeStampToNdsTime(event_start_time, &nds_time);

            event_info->event_start_day = nds_time.mjd;
            event_info->event_start_time = nds_time.mutc;
            event_info->event_duration = event_duration;
            event_info->event_name[0] = 0;
            status = OK;
        }
        /* If monitor type is false , no need to notify XTV that event
           is not available in cache as it is an OOB event*/
        else
        {
            status = DB_REQUEST_SI_ON_DEMAND;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndProcessInbandEvInfoExByEventId
 *  Description   : This function will return complete event information for an
 *                : event referenced by a DVB_EVENT_REF if availbale in cache
 *                : else will check if it is an OOB event and accordingly
 *                : sets the oob_event_flag
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GRID_EVENT_INFO *event_info
 *                : TIME_STAMP event_start_time
 *                : ULONG event_duration
 *                : BOOLEAN *oob_event_flag
 *                : USHORT info_req_flag
 *
 *  Changes       : event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CheckAndProcessInbandEvInfoExByEventId(DVB_EVENT_REF *dvb_event_ref,
        GRID_EVENT_INFO *event_info,
        TIME_STAMP event_start_time,
        ULONG event_duration,
        BOOLEAN *oob_event_flag,
        USHORT info_req_flag)
{
    TID_EXTENSIONS tid_extensions;
    EIT_NORM_DATA_HEADER *norm_data_header;
    EIT_INTERMEDIATE_DATA_HEADER *inter_data_header;
    DB_ACCESS_CONTROL access;
    USHORT start_date;
    STATUS status = NOT_OK;
    BOOLEAN last_event_flag = TRUE;
    NDS_TIME nds_time;
    TIME_STAMP last_event_end_time;
    TIME_STAMP event_end_time;

#if defined(CDB_USED) && defined (STORE_EITSC_ONLY_IN_CDB)
    return (CDB_CCI_SchGetEventInfoForEventIdList(dvb_event_ref, event_info));
#else

    if((event_info != NULL) &&
            (dvb_event_ref != NULL))
    {
        if(event_info->event_title != NULL)
        {
            event_info->event_title[0] = STRING_TERMINATOR;
        }

        event_end_time = event_start_time + event_duration;

        if(OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            tid_extensions.table_id_extension_1 = dvb_event_ref->service_id;
            tid_extensions.table_id_extension_2 = dvb_event_ref->transport_stream_id;
            tid_extensions.table_id_extension_3 = dvb_event_ref->original_network_id;
            tid_extensions.sub_table_id_mask = EXTENSIONS_123;

            status = LocateFirstEitScSubTable(&access, &tid_extensions);

            while(status == OK)
            {
                last_event_flag = FALSE;

                status = LockEitSubtableData(&access, (void**)&norm_data_header, &start_date);

                if(status == OK)
                {
                    /* initialise start date - will get updated in CheckAndGetInbandEventExInfoByEvId() */
                    event_info->start_date_time.mjd = start_date;

                    /*Returns Extended/Complete Event Info if availbale in cache
                      else set start time and duration of last event in cache to event_info structure*/

                    status = CheckAndGetInbandEventExInfoByEvId(norm_data_header,
                            event_info,
                            dvb_event_ref->event_id,&last_event_flag,info_req_flag);

                    UnlockEitSubtableData(&access);
                }
                else
                {
                    status = LockEitSubtableInterData(&access, (void**)&inter_data_header, &start_date);
                    if(status == OK)
                    {
                        /* initialise start date  - will get updated in CheckAndGetInbandInterEventExInfoByEvId() */
                        event_info->start_date_time.mjd = start_date;

                        /*Returns Extended/Complete Event Info if availbale in intermediate cache
                          else set start time and duration of last event in cache to event_info structure*/

                        status = CheckAndGetInbandInterEventExInfoByEvId(inter_data_header,
                                event_info,
                                dvb_event_ref->event_id,&last_event_flag,info_req_flag);

                        UnlockEitSubtableInterData(&access);
                    }
                    /* CQ867192: When there are no events present in subtable, last_event_flag
                     * shouldn't be set. So removed else condition here which sets last_event_flag.
                     */
                }

                if(status != OK)
                {
                    /* If event_info structure was updated with the last event in near_schedule/cache */
                    if(last_event_flag == TRUE)
                    {
                        nds_time.mjd = event_info->start_date_time.mjd;
                        nds_time.mutc = event_info->start_date_time.mutc;
                        last_event_end_time = ConvertNdsTimeToTimeStamp(&nds_time)
                            + event_info->event_duration;
                        /* If requested  events does not fall later than
                           the last event in near_schedule/cache then it is not OOB event */

                        if(event_end_time < last_event_end_time)
                        {
                            *oob_event_flag = FALSE;
                        }
                    }
                    status = LocateNextEitScSubTable(&access, &tid_extensions);
                }
                else
                {
                    break;
                }
            }

            CloseTable(&access);
        }
    }
    return (status);
#endif
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchGetEventInfoExByEventId
 *  Description   : This function will return the complete event information if
 *                : available in cache else if it is OOB event then gets event info
 *                : from OIG server for an event referenced by a DVB_EVENT_REF
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : GRID_EVENT_INFO *p_event_info
 *                : TIME_STAMP event_start_time
 *                : ULONG event_duration
 *  Changes       : p_event_info
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessSchGetEventInfoExByEventId(DVB_EVENT_REF *dvb_event_ref,
        GRID_EVENT_INFO *p_event_info,
        TIME_STAMP event_start_time,
        ULONG event_duration)
{
    STATUS status = NOT_OK;
    BOOLEAN oob_event_flag = TRUE;
    NDS_TIME nds_time;


    /* setting the flags that are required to get both the synopsis as well as the crid information */
    USHORT info_req_flag = (OOB_EI_IX_INCLUDE_SYNOPSIS | INCLUDE_CRID_INFO);


    /*Check If the event belongs to Inband or OOB Schedule
      and get the complete event info if an inband event */

    status = CheckAndProcessInbandEvInfoExByEventId(dvb_event_ref, p_event_info,
            event_start_time,
            event_duration, &oob_event_flag, info_req_flag);

    /* If the event is an OOB event, get the event info from OIG server*/
    if((status != OK) && (oob_event_flag == TRUE))
    {
        ConvertTimeStampToNdsTime(event_start_time, &nds_time);

        p_event_info->start_date_time.mjd = nds_time.mjd;
        p_event_info->start_date_time.mutc = nds_time.mutc;
        p_event_info->event_duration = event_duration;

        status = SemsSendOIGSIExtendedEventInfoExReq(p_event_info, dvb_event_ref);

    }
    return (status);
}

#endif

/*******************************************************************************
 *  Function Name : APICancelGridWindowRequest
 *  Description   : This fuction cancels the specified request or all the requests
 *                          made to in-band query.
 *
 *  Parameters    :IN flag
 *                : IN *request_handle
 *  Returns       : Status
 ******************************************************************************/
STATUS APICancelGridWindowRequest(UBYTE flag,TAG *request_handle)
{

    STATUS status = NOT_OK;

    status = APISchCancelGridWindowEventsRequest(flag,request_handle);

    return status;
}


/*******************************************************************************
 *  Function Name : APISchCancelGridWindowEventsRequest
 *  Description   : This fuction cancels the specified request or all the requests
 *                          made to in-band query.
 *
 *  Parameters    :IN flag
 *                : IN *request_handle
 *  Returns       : Status
 ******************************************************************************/
STATUS APISchCancelGridWindowEventsRequest(
        UBYTE flag,
        TAG *request_handle)
{

    STATUS status = NOT_OK;
#ifdef ENABLE_OOB_SUPPORT
    OIG_SI_GET_GRID_INFO_EX_RES *grid_info_ex_res = NULL;
    GRID_SERV *grid_serv = NULL;
    UBYTE service_index;
    USHORT obj_list_index = 0;
    USHORT oob_req_id;
    ASYNC_SI_SESSION *async_session;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchCancelGridWindowEventsRequest",
                "Called by task %03lu, flag is %u",
                CORE_GET_TASK_ID,
                flag));

    if(flag == CANCEL_SPECIFIED_REQ)
    {
        if(request_handle != NULL)
        {
            /*CQ1273560: IPTV window size changes */
            async_session = GetAsyncSessionObjectByRequestID(*((USHORT *)((void *)request_handle)));
            if(async_session != NULL)
            {
                ReleaseGridMemory(&async_session->resp_tag);
                if(async_session->total_resp_tag != NULL)
                {
                    ReleaseGridMemory(&async_session->total_resp_tag);
                }
                oob_req_id = asynch_si_obj_list[obj_list_index].si_req_id;

                ReleaseAsyncSiSessionObject(&asynch_si_obj_list[obj_list_index]);

                API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchCancelGridWindowEventsRequest: CANCEL_SPECIFIED_REQ",
                            "Calling OOB_CancelRequest for oob_req_id = %u",
                            oob_req_id));

                status = (STATUS)OOB_CancelRequest(oob_req_id);
            }
        }
    }
    else
    {
        for(obj_list_index = 0; obj_list_index < MAX_NUM_ASYNC_REQUESTS; obj_list_index++)
        {
            if(asynch_si_obj_list[obj_list_index].si_req_id != OOB_ILLEGAL_REQUEST_ID)
            {
                if((status = CMIMemoryLock(asynch_si_obj_list[obj_list_index].resp_tag,
                                (void**)&grid_info_ex_res)) == OK)
                {
                    if((status = CMIMemoryLock(grid_info_ex_res->grid_serv_mem_tag,
                                    (void **)&grid_serv)) == OK)
                    {
                        service_index = 0;

                        while(service_index < grid_info_ex_res->num_services)
                        {
                            CMIMemoryRelease(&grid_serv->grid_ev_mem_tag);
                            grid_serv++;
                            service_index++;
                        }
                        CMIMemoryUnlock(grid_info_ex_res->grid_serv_mem_tag);
                    }
                    CMIMemoryRelease(&grid_info_ex_res->grid_serv_mem_tag);

                    CMIMemoryUnlock(asynch_si_obj_list[obj_list_index].resp_tag);
                }
                CMIMemoryRelease(&asynch_si_obj_list[obj_list_index].resp_tag);

                oob_req_id = asynch_si_obj_list[obj_list_index].si_req_id;

                ReleaseAsyncSiSessionObject(&asynch_si_obj_list[obj_list_index]);

                API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchCancelGridWindowEventsRequest: CANCEL_ALL_REQ",
                            "Calling OOB_CancelRequest for oob_req_id = %u",
                            oob_req_id));


                status = (STATUS)OOB_CancelRequest(oob_req_id);
            }
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchCancelGridWindowEventsRequest",
                "Exit with status: 0x%X", status));
#elif defined (IP_CMDC_SI_CLIENT)

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "APISchCancelGridWindowEventsRequest",
                "calling Cal_SchCancelGridWindowEventsRequest"));

    status = Cal_SchCancelGridWindowEventsRequest(flag, request_handle);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif
    return status;

}

