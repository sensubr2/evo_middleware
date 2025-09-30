/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DataPacker                                          *
*  Task/Module Name    :  SI Event Query Module                               *
*  File Name           :  IBSI_DVBEIM.c                                       *
*  Author              :  Veerakumar S, Rekha Devi and Sunil Kumar R          *
*  Originated          :  13-Sep-2016                                         *
*                                                                             *
*  Description         :This file exposes the interfaces to fetch the event   *
*                             information from MHSI (Fetching the PF event    *
*                             info will still be going to core)               *
*                                                                             *
*                                                                             *
*******************************************************************************
*                                                                             *
******************************************************************************/
/*lint -e641*/

#include <time.h>
#include "string.h"

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "pne_log.h"
#include "pkn_query.h"
#include "sienq.h"
#include "si_nq.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "enqutils.h"
#include "dvbeim_api.h"
#include "apimhsi.h"
#include "apimhsi_search.h"
#include "apidbm.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_event_property.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "content_util.h"
#include "locator.h"
#include "appeng_mutex.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "corestubs.h"
#include "cfg.h"
#include "stream.h"
#include "transportstream.h"
#include "istorage.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "profile.h"
#include "eitschscanstore.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "servicequery.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#include "context.h"
#include "rtc.h"

/* For Logger */
#include "applog.h"
#include "diag_log.h"

/* LPS */
#include "lpsapi_book.h"

/* internal includes */
#include "ibsi_dvbeim.h"

#if 0
#define PNE_LOG_PARAMS(_x_) printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_ERROR(_x_)  printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO1(_x_)  printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO2(_x_)  printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO3(_x_)  printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG(_x_)        printf ("\n ibsi_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#endif

/*
 * Note 1: This file will be compiled only when EMD & MHSI/IBSI are compiled 'on' together.Currently,
 * this file will support the APIs on need basis depending on the user stories.
 * If your feature/user story is going to use any of the API, please implement them as required.
 * Note 2: Do not remove any APIs since it will result in linker error. Just return an appropriate error.
 * Note 3: If any new API is implemented in dvbeim.c(AppEngine/code) or in dp_dvbeim.c(data_provider/packer/native/event/src),
 * the API has to be added as a stub into this file. Currently, this has to be manually tracked.
 * Note 4: Any information needed from IBSI db can be retrieved using the existing MHSI_API_XYZ() APIs.
 * */
UBYTE g_dvbeim_ext_evt_desc[MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL] = {0};

DIAG_LOG_uiSegmentId_t g_pne_logging_id;

#define SINGLE  (1)
#define MAX_GRID_ROW    (1)
#define PRESENT_FOLLOWING     (2)
#define MAX_GRID_QUERY_SUPPORTED    5

typedef enum _EVENT_GRID_TYPE
{
    EVENT_GRID_TYPE_DVB_NORMAL  = 0,
    EVENT_GRID_TYPE_DVB_REF  = 1,
    EVENT_GRID_TYPE_DVB_TS  = 2
}EVENT_GRID_TYPE;

typedef enum _GRID_MERGE_TYPE
{
    MERGE_TYPE_EVENT_REF_NONE = 0,
    MERGE_TYPE_EVENT_REF_BASED = 1,
    MERGE_TYPE_EVENT_OVERLAP_BASED = 2,
    MERGE_TYPE_EMPTY_SCHEDULE = 3
}GRID_MERGE_TYPE;

typedef struct _EVENT_GRID
{
    EVENT_GRID_TYPE    evt_grid_type;
    LOCATOR    evt_grid_serv_loc;
    DVB_EVENT_FILTER    evt_grid_filter;
    SCHEDULE_EVENT    *evt_grid;
    USHORT              evt_num_in_grid_list;
} EVENT_GRID ;

typedef struct _EVENT_LIST
{
    LOCATOR    evt_svc_loc;
    DVB_EVENT_FILTER    evt_list_filter;
    DVB_EVENT_LIST    evt_list;
    BOOLEAN    valid_evt_list;
} EVENT_LIST ;

typedef union _EVENT_GRID_CACHE
{
    GRID_EVENT_INFO    evt_grid[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    GENRE_SCH_GRID_EVENT    evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    NVOD_GENRE_REF_EVENT    nvod_evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    NVOD_TIME_SHIFT_EVENT   nvod_ts_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
} EVENT_GRID_CACHE;

typedef struct _GRID_CACHE_DATA
{
    BOOLEAN    same_request;
    GRID_WINDOW_RESP    grid_window_resp;
}GRID_CACHE_DATA;

typedef struct tag_pf_grid_event_info
{
    CRID_INFO    event_crid_info;     /* Will not be available for PF */
    NDS_TIME    start_date_time;
    ULONG    event_duration;
    USHORT    event_id;
    USHORT    price;
    USHORT    private_data_len;
    UBYTE    private_data_byte[1]; /* Will not be available for PF */
    UBYTE    additional_info[1];      /* Will not be available for PF */
    UBYTE    event_title[EPGE_NV_MAX_EVENT_NAME_SIZE];
    UBYTE    synopsis[SYNOPSIS_MAX_SIZE];
    UBYTE    event_rating;
    UBYTE    event_content;
    UBYTE    user_nibble;
    UBYTE    flag;/* synopsis_included , is_ippv , is_oppv , reserved */
}PF_GRID_EVENT_INFO;

typedef struct _DVB_CURRENT_EVENT
{
    DVB_EVENT_REF   event_ref;
    BOOLEAN         is_valid;
} DVB_CURRENT_EVENT;

/****************************Grid Window**************************************/
static GRID_SERVICE_INFO    f_ext_evt_grid[EPGE_MAX_GRID_SERVICES];
static GRID_CACHE_DATA    f_grid_cache_data = {FALSE, {0}};
static GRID_QUERY f_grid_query_array[MAX_GRID_QUERY_SUPPORTED];
static EVENT_GRID_CACHE    f_evt_grid_cache;
static  UBYTE    f_event_title[EPGE_MAX_TITLE_LENGTH];
static  UBYTE    f_event_synposis[EPGE_MAX_SYNOPSIS_LENGTH];
static CRID_INFO    f_event_crid_info[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
static EVENT_PROPERTY    f_event_property[SYSTEM_MAX_NUM_DVB_EVENT_CACHE*EPGE_MAX_EVENT_PROPERTY] = {{(EVENT_PROPERTY_TYPE)0,{0}}};
static PF_GRID_EVENT_INFO    f_pf_grid_event_info[PRESENT_FOLLOWING];

/******************************PF Events**************************************/
static LOCATOR    f_pf_name_event_locator = {0};
static LOCATOR    f_pf_desc_event_locator  = {0};
static LOCATOR    f_evt_info_event_locator = {0};
static LOCATOR    f_ext_evt_info_event_locator = {0};
static DVB_CURRENT_EVENT f_current_event_ref;
static EVENT_LIST    f_evt_list = {{{{0}}}};;
static DVB_EVENT_REF    f_evt_ref_list[SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW];
static EVENT_GRID    f_evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};

/****************************Static Functions ********************************/
static STATUS SetGridQueryData(_in_ ULONG grid_resp,_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter);
static STATUS GetCurrentEventReference(_in_    SERVICE_REF *   serv_ref,_out_   DVB_EVENT_REF * event_ref);
static STATUS GetEventInfoByEventLocator(_in_    LOCATOR *evt_loc,_out_   MHSI_API_EVENT_INFO *event_info);
static STATUS GetGridWindowResponse(_in_ GRID_WINDOW_REQ *grid_req, _in_out_ GRID_WINDOW_RESP *grid_resp);
static STATUS InitializeEventInfoForGrid(void);
static STATUS GetEitPfEventFromCore(_in_out_ EVENT_GRID *evt_grid,_in_out_ USHORT *num_element, _in_ ULONG start_time);
static STATUS GetDVBEitPFEventDescription(_in_ LOCATOR *evt_loc,UBYTE **pf_event_synopsis);
static STATUS GetDVBEventInfoAndCache(_in_ LOCATOR *evt_loc, _in_out_ SCHEDULE_EVENT *evt_info);
static STATUS GetDVBEitPFEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_name);
static STATUS IsTunedService(_in_ LOCATOR *evt_loc);
static STATUS ResetGridQueryData(_in_ ULONG grid_resp, _in_ UBYTE reset_mask);
static STATUS InitGridWindowForCore(_in_out_ GRID_SERVICE_INFO *event_grid, _in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter,
                        _out_ GRID_WINDOW_RESP **grid_window_resp, _out_ GRID_WINDOW_REQ *grid_window_req);
static STATUS PopulateGridSIDataListCache(_in_ ULONG tag, _in_ GRID_WINDOW_RESP *grid_resp,
                        _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services);
static STATUS OverwritePFEventOntoGridResposne(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index,
                        _in_out_ GRID_SERVICE_INFO *grid_resp_serv, _in_ UBYTE reference_index, _in_ ULONG start_time,_in_ ULONG window_duration);
static STATUS PopulateGridEventInfoFromPF(_in_ USHORT pf_evt_id, _in_ LOCATOR *evt_grid_serv_loc,_in_ GRID_MERGE_TYPE merge_type,
                         _in_ ULONG window_start_time, _in_ ULONG window_duration, _in_out_ GRID_EVENT_INFO *grid_event);
static STATUS UpdateGridEventInfoWithPF(_in_ LOCATOR serv_locator, _in_ UBYTE current_serv_idx, _in_ ULONG start_time,
                        _in_ ULONG window_duration, _in_out_ GRID_WINDOW_RESP *grid_resp);
static STATUS GetDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);
static STATUS GetCurrentEventRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *event_ref);
static STATUS GetExtendedEventInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);
static STATUS GetMHSIEpgInformation(SERVICE_REF *service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length);
static STATUS GetMHSIEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref, GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size);
static STATUS CreateEventList(_in_out_ EVENT_LIST *evt_list);
static STATUS GetMHSIEventInfo(SERVICE_REF *service_reference,UBYTE max_size,GENRE_SCH_GRID_EVENT *grid_event,UBYTE *num_events);
static STATUS FilterEventGridList(_in_out_ EVENT_LIST *evt_list, _in_out_ EVENT_GRID *evt_grid,_in_ USHORT grid_start_index, _in_out_ USHORT *num_element);
static BOOLEAN IsMergeRequiredInPseudoPFCase(void);
static BOOLEAN IsTunedServicePartOfSIQueryRequest(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *service_list_data,
                        _in_ USHORT num_services, _out_ UBYTE *service_index, _out_ LOCATOR *serv_locator);
static BOOLEAN IsPFMergeRequired(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *list_data,
                        _in_ USHORT service_list_size, _in_ ULONG start_time);
static BOOLEAN NeedPFEventBeInserted(_in_ GENRE_SCH_GRID_EVENT *pf_event,
                        _in_ GRID_SERVICE_INFO *grid_resp_serv,  _in_ UBYTE reference_index, _in_ ULONG req_start_time);
static BOOLEAN IsValidEventList(_in_ EVENT_LIST *event_list);
static BOOLEAN IsEqualEventListFilter(_in_ DVB_EVENT_FILTER *filter_1,_in_ DVB_EVENT_FILTER *filter_2);
static USHORT GetServiceTypeFromEventLocator(_in_ LOCATOR *evt_loc);
static UBYTE RemoveConflictingEventsFromGridResponse(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,_in_ UBYTE evt_index);
static void FillPFEventInfoToCache(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index);
static void PopulateDVBEventRefFromServiceRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *evt_ref);
static void InsertPFEventsIntoGridResposne(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,
                    _in_ UBYTE curr_evt_index, _in_ UBYTE pf_ins_count, _in_ UBYTE max_events);
static void UpdateGridEventOldInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
                    _in_ LOCATOR *evt_loc, _in_ GRID_MERGE_TYPE merge_type, _in_out_ GRID_EVENT_INFO *grid_event);
static void InitializeEventList(_in_out_ EVENT_LIST *event_list, _in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter, _in_ DVB_EVENT_REF evt_ref_list[]);


/*************************External Functions Exposed**************************/

/* Return the Event cache list */
/* Note : API will Create the event cache list if required */
STATUS ENGAPIDvbEimGetEventListCache(_in_ LOCATOR *serv_loc,
    _in_ DVB_EVENT_FILTER * evt_filter, _out_ DVB_EVENT_LIST * evt_list)
{
    STATUS status = OK;
    BOOLEAN is_valid = FALSE;
    BOOLEAN is_equal = FALSE;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventListCache");
    PNE_LOG_FN_ENTRY();

    is_valid = IsValidEventList(&f_evt_list);

    if(is_valid == TRUE)
    {
        ENGAPIAppBaseEqualLocator(&(f_evt_list.evt_svc_loc), serv_loc, &is_equal);

        if(is_equal == TRUE)
        {
            is_equal = IsEqualEventListFilter(&(f_evt_list.evt_list_filter), evt_filter);
        }
    }

    if (is_equal == FALSE)
    {
        InitializeEventList(&f_evt_list, serv_loc, evt_filter, f_evt_ref_list);

        status = CreateEventList(&f_evt_list);

        PNE_LOG_INFO1(("ENGAPIDvbEimGetEventListCache:createEventList returns [%d]",status));
    }

    if(status == OK)
    {
        *evt_list = f_evt_list.evt_list;
        PNE_LOG_INFO1(("ENGAPIDvbEimGetEventListCache evt_list.evt_ref_list_size [%d]",evt_list->evt_ref_list_size));
    }

    PNE_LOG_FN_EXIT(status);

    return status;
}


/* Destroy the event list cache */
STATUS ENGAPIDvbEimDestroyEventListCache(
            _in_    LOCATOR *           srv_loc,
            _in_    DVB_EVENT_FILTER *  evt_filter)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimDestroyEventListCache");
    PNE_LOG_FN_ENTRY();

    f_evt_list.valid_evt_list = FALSE;

    PNE_LOG_FN_EXIT(OK);
    return OK;
}

STATUS ENGAPIDvbEimGetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name,
    _in_out_ USHORT *size)
{
    STATUS    status = ERROR;
    EXTENDED_EVENT_INFO    evt_ext_info = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventName");
    PNE_LOG_FN_ENTRY();

    if ((NULL != evt_loc) && (NULL != evt_name) && (NULL != size))
    {
        if(OK != status)
        {
            status = GetExtendedEventInfo(evt_loc, &evt_ext_info);
        }

        if (status == OK)
        {
            if(*size > evt_ext_info.event_title_length)
            {
                *size = evt_ext_info.event_title_length;
            }
            APIStrnCpy(evt_name, evt_ext_info.event_title, *size);
            PNE_LOG_INFO1(("ENGAPIDvbEimGetEventName: name: [%s]", evt_ext_info.event_title));
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetContentID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     contentID,
            _in_out_    USHORT *    size)
{
    return ERROR;
}

STATUS ENGAPIDvbEimGetInstanceID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     instanceID,
            _in_out_    USHORT *    size)
{
    return ERROR;
}

STATUS ENGAPIDvbEimGetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventDescription");
    PNE_LOG_FN_ENTRY();

    status = DvbEimGetEventDescription(evt_loc, evt_desc, size);

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetEventInfo(_in_ LOCATOR * evt_loc, _out_ SCHEDULE_EVENT *sch_event_info)
{
    STATUS    status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((evt_loc != NULL) && (sch_event_info != NULL))
    {
        status = GetDVBEventInfoAndCache(evt_loc, sch_event_info);
        PNE_LOG_INFO3(("ENGAPIDvbEimGetEventInfo status[%d]",status));
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimIsSeriesEvent(_in_ LOCATOR * evt_loc, _out_ BOOLEAN *is_series)
{
    STATUS      status      = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimIsSeriesEvent");
    PNE_LOG_FN_ENTRY();

    status = DVBEIM_GetSeriesInfo(evt_loc,is_series, NULL);

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* Retrieve the Event information from core */
STATUS ENGAPIDvbEimGetEventContent(
            _in_    UBYTE * si_data,
            _out_   UBYTE * content)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventContent");
    PNE_LOG_FN_ENTRY();

    if((si_data != NULL) && (content != NULL))
    {
        *content = *si_data & CONTENT_SI_CONTENT_DATA;
    }

    PNE_LOG_FN_EXIT(OK);
    return OK;
}

    /* Retrieve the Event information from core */
STATUS ENGAPIDvbEimGetEventSIFlags(_in_ UBYTE * si_data, _out_ UBYTE * si_flag_mask)
{
    STATUS    status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventSIFlags");
    PNE_LOG_FN_ENTRY();


    if((si_data != NULL) && (si_flag_mask != NULL))
    {
        *si_flag_mask = *si_data & CONTENT_SI_FLAG_DATA;
        *si_flag_mask = (*si_flag_mask >> 4);
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetEPGInfoBits(_in_ LOCATOR *event_locator,_in_ UBYTE num_bytes,_out_ UBYTE *epg_info)
{
    SERVICE_REF    service_ref = {0};
    DVB_EVENT_REF    event_ref  = {0};
    USHORT    event_id = 0;
    STATUS    status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEPGInfoBits");
    PNE_LOG_FN_ENTRY();

    event_ref = event_locator->loc.evt_ref;
    event_id                        = event_ref.event_id;
    service_ref.service_id          = event_ref.service_id;
    service_ref.original_network_id = event_ref.original_network_id;
    service_ref.transport_stream_id = event_ref.transport_stream_id;
    status = GetMHSIEpgInformation(&service_ref, event_id, epg_info, num_bytes);

    PNE_LOG_FN_EXIT(status);

    return status;
}

/* Retrieve the Record Replay info bytes from CORE for the given Event. */
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(
                _in_    LOCATOR *   evt_loc,
                _out_   UBYTE *     rec_rep_info,
                _in_ UBYTE num_bytes)
{
    return ERROR;
}

/* Get Current Live Event */
STATUS ENGAPIDvbEimGetCurrentEventInfo(_in_out_ LOCATOR* locator)
{
    STATUS    status = ERROR;
    LOCATOR    srv_loc = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetCurrentEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((f_current_event_ref.event_ref.original_network_id == locator->loc.srv_ref.original_network_id) &&
        (f_current_event_ref.event_ref.service_id == locator->loc.srv_ref.service_id) &&
        (f_current_event_ref.event_ref.transport_stream_id == locator->loc.srv_ref.transport_stream_id)  &&
        (f_current_event_ref.is_valid   == TRUE) )
    {
        locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
        locator->loc.evt_ref = f_current_event_ref.event_ref;
        status = OK;
        PNE_LOG_INFO1(("ENGAPIDvbEimGetCurrentEventInfo: Current event id = %d, current service id= %d",
            f_current_event_ref.event_ref.event_id,f_current_event_ref.event_ref.service_id));
    }
    else
    {
        srv_loc.loc.srv_ref.service_id             = locator->loc.srv_ref.service_id;
        srv_loc.loc.srv_ref.transport_stream_id    = locator->loc.srv_ref.transport_stream_id;
        srv_loc.loc.srv_ref.original_network_id    = locator->loc.srv_ref.original_network_id;

        status = DVBEIM_GetCurrentEventLocator(&srv_loc,locator);

        PNE_LOG_INFO1(("ENGAPIDvbEimGetCurrentEventInfo: status = %d, Current event id = %d, current service id= %d",
            status, locator->loc.evt_ref.event_id,locator->loc.evt_ref.service_id));
    }
    PNE_LOG_FN_EXIT(status);

    return status;
}


 STATUS ENGAPIDvbEimGetDVBEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ SCHEDULE_EVENT *evt_info)
{
    STATUS    status = ERROR;
    STATUS    Pfret  = ERROR;
    SERVICE_REF    ser_ref = {0};
    NDS_TIME    Pftime = {0};
    ULONG    Pfdur  = 0;
    USHORT    Pfev_id = 0;
    BOOLEAN    is_pfsch = FALSE;
    UBYTE    Pfuser_nibbles = 0;
    UBYTE    Pfevent_content = 0;
    UBYTE    Pfevent_rating = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetDVBEitPFInfo");
    PNE_LOG_FN_ENTRY();

    /* Note: The same kind of functionality is done in lps_dvbeim.c (getDVBEitPFInfo), so please
        ensure changes in this function and corresponding static function calls required in LPS or not */
    ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    status = APIPfCommenceEventPFEnquiry();

    if(status == OK)
    {
        /* Present Event */
        APIPfEvent(&ser_ref, (UBYTE)0,&Pftime,&Pfdur,&Pfev_id);

        if(Pfev_id == evt_loc->loc.evt_ref.event_id)
        {
            is_pfsch = TRUE;
        }
        else
        {
            /* Following Event */
            Pftime.mjd = 0;
            Pftime.mutc = 0;
            Pfdur = 0;
            Pfev_id = 0;
            APIPfEvent(&ser_ref, (UBYTE)1,&Pftime,&Pfdur,&Pfev_id);
            if(Pfev_id == evt_loc->loc.evt_ref.event_id)
            {
                is_pfsch = TRUE;
            }
            else
            {
                is_pfsch = FALSE;
            }
        }

        if(is_pfsch)
        {

            evt_info->evt_grid_item.event_duration = Pfdur;
            evt_info->evt_grid_item.event_start_time = Pftime.mutc;
            evt_info->evt_grid_item.event_start_day = Pftime.mjd;
            evt_info->evt_grid_item.event_id = Pfev_id;
            Pfret = GetDVBEitPFEventName(evt_loc, &(evt_info->evt_grid_item.event_name));
            status = APIPfEventRating(&(evt_loc->loc.evt_ref), &Pfevent_rating);
            evt_info->evt_grid_item.event_rating = Pfevent_rating;
            status = APIPfEventContent(&(evt_loc->loc.evt_ref), &Pfevent_content, &Pfuser_nibbles);
            evt_info->evt_grid_item.event_content = Pfuser_nibbles;
            evt_info->evt_grid_item.event_genre = Pfevent_content;

            if(Pfret == OK)
            {
                status = OK;
            }

            if (GetServiceTypeFromEventLocator(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
            {
                status = OK;
                /* Although event name is present the Core returns 0xDB15 = SECTION_UNAVAILABLE
                   for enquiries into APIEventRating or content. Music channels have no rating.
                   To get round this, for radio services (music or radio) so long as the event name
                   has been obtained set the status to OK so that the banner is drawn.
                 */
            }
        }
        else
        {
            status = ERROR;
            PNE_LOG(("ENGAPIDvbEimGetDVBEitPFInfo : This event not in EIT-PF may be in eitsch?"));
        }
        APIPfFinishEventPFEnquiry();
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimSendGridSIQueryRequest(
    _in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter, _out_   SI_QUERY_RESPONSE *query_resp)
{
    STATUS    status = ERROR;
    GRID_WINDOW_RESP    *grid_resp  = NULL  ;
    GRID_WINDOW_REQ    grid_window_req = {{0}} ;
    TAG    tag = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimSendGridSIQueryRequest");
    PNE_LOG_FN_ENTRY();

    if ( (request_filter != NULL) && (query_resp != NULL))
    {
        memset(&f_ext_evt_grid, 0, (sizeof(GRID_SERVICE_INFO) * EPGE_MAX_GRID_SERVICES));
        status = InitGridWindowForCore(&(f_ext_evt_grid[0]), request_filter, &grid_resp, &grid_window_req);

        if (OK == status)
        {
            status = GetGridWindowResponse(&grid_window_req, grid_resp);
            PNE_LOG_INFO3(("ENGAPIDvbEimSendGridSIQueryRequest: GetGridWindowResponse Status: [%d] tag: [%u]", status, tag));

            if ((OK != status) && (TRUE == IsPFMergeRequired(&(request_filter->service_list_data),
                request_filter->service_loc_list.loc_list_size, request_filter->evt_filter.start_time)))
            {
                status = OK;
            }
        }
        if (OK == status)
        {
            query_resp->resp_status = (USHORT)status;
            query_resp->resp_tag = (ULONG)tag;
            SetGridQueryData((ULONG)tag, request_filter);
        }
     }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimCreateGridSiDataListCache(
    _in_ ULONG tag, _out_ DVB_EVENT_LIST  *dvb_event_list,_in_out_ USHORT *retrive_services )
{
    STATUS    status = ERROR ;
    GRID_WINDOW_RESP    *grid_resp = NULL;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimCreateGridSiDataListCache");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimCreateGridSiDataListCache: tag[%u] same_req[%d]",tag,f_grid_cache_data.same_request));

    if ((dvb_event_list != NULL) && (retrive_services != NULL))
    {
        grid_resp = &(f_grid_cache_data.grid_window_resp);

        status = PopulateGridSIDataListCache(tag, grid_resp, dvb_event_list, retrive_services);
        f_grid_cache_data.same_request = TRUE;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(_in_ ULONG grid_resp,
    _out_ GRID_QUERY **grid_query_data)
{
    STATUS    status = ERROR;
    USHORT    query_index  = 0;

    PNE_DECLARE_FUNCTION(" ENGAPIDvbEimGetGridQueryDataThroughGridResponse ");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimGetGridQueryDataThroughGridResponse: Get grid_resp[%d]",grid_resp));

    for ( ; query_index < MAX_GRID_QUERY_SUPPORTED ;query_index++)
    {
        if ((f_grid_query_array[query_index].in_used == TRUE)&&(f_grid_query_array[query_index].grid_resp == grid_resp))
        {
            *grid_query_data = &f_grid_query_array[query_index];
            status = OK;
            break;
        }
    }
    PNE_LOG_INFO1(("ENGAPIDvbEimGetGridQueryDataThroughGridResponse: out status [%d]",status));

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimDestroyGridSiDataListCache(_in_ ULONG tag)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimDestroyGridSiDataListCache");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimDestroyGridSiDataListCache: Request Tag: %u", tag));

    f_grid_cache_data.same_request = FALSE;

    /* As destroying specific Grid si data list cache, so reset should be done specifically. */
    ResetGridQueryData( tag, CANCEL_SPECIFIED_REQ );

    return OK;
}

STATUS ENGAPIDvbEimCancelGridSiQuery(
        _in_ SI_QUERY_TYPE   siquery_type,_in_ ULONG req_tag)
{
    STATUS status = ERROR;
    UBYTE  flag   = CANCEL_ALL_REQ;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimCancelGridSiQuery");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimCancelGridSiQuery: Request Tag: %u", req_tag));

    /* When tag = 0, it is interpreted as a CANCEL_ALL_REQ request otherwise CANCEL_SPECIFIED_REQ request. */
    flag = (req_tag != 0) ? CANCEL_SPECIFIED_REQ : CANCEL_ALL_REQ;
    PNE_LOG_INFO3(("ENGAPIDvbEimCancelGridSiQuery: flag: %d", flag));

    status = ResetGridQueryData( req_tag, flag );

    PNE_LOG_INFO1(("ENGAPIDvbEimCancelGridSiQuery: APISchCancelGridWindowEventsRequest() return Status: %d", status));

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENAPIDvbEimSendMetaDataRequest(
                _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                _out_   ULONG *                         req_handle)
{
    return ERROR;
}

STATUS ENGAPIDvbEimCancelMetaDataRequest( _in_ ULONG request_handle)
{
    return ERROR;
}

void ENGAPIDvbEimRegisterMetaDataResponseListener(
        _in_ MetadataEventPropertyClbkHandler request_handler)
{
}

STATUS ENGAPIDvbEimGetEventProperties(
            _in_        LOCATOR *           loc,
            _in_out_    EVENT_PROPERTY *    event_property,
            _in_out_    UBYTE *             num_properties)
{
    return ERROR;
}

STATUS ENGAPIDvbEimGetLinkedEventLocator(_in_ LOCATOR *evt_loc, _out_ LOCATOR *linked_locator)
{
    STATUS    status = ERROR;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    LOCATOR_CREATION_PARAM      param = {0};
    CRID_INFO    crid_info = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetLinkedEventLocator");
    PNE_LOG_FN_ENTRY();

    if (OK == DVBEIM_GetCRIDInfoFromEvent(evt_loc, &crid_info))
    {
        param.loc_type = LOCATOR_TYPE_LINK_EVENT;
        param.origin_type = ORIGIN_TYPE_REMOTE_NETWORK;

        /* upid would be held as Other Identifier in content_identifier. It would a string in format "upid~<UPID>". */
        sprintf(param.other_identifier,"%s%u", CONTENT_OTHER_ID_UPID_PREFIX, crid_info.upid);
        evt_loc->loc_type = LOCATOR_TYPE_LINK_EVENT;
        evt_loc->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
        status = ENGAPIAppBaseGetContentIdentifierFromLocatorParam(&param, linked_locator->content_identifier);
    }
    else
    {
        PNE_LOG_INFO1(("ENGAPIDvbEimGetLinkedEventLocator: Not able to find the Crid info"));
    }
#endif

    PNE_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_EVENT_REPEAT_INFO
/*Retrieve the future telecast time for the current event*/
STATUS ENGAPIDvbEimGetDVBEventRepeatInfo(
                _in_    LOCATOR *                       evt_loc,
                _out_   DVB_EVENT_REPEAT_INFO_LIST *    event_repeat_info_list)
{
    return ERROR;
}
#endif /* FEATURE_EVENT_REPEAT_INFO */

/*Finalizer native call implementation for DVB event object*/
void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
}

/*Finalizer native call implementation for DVB event object count*/
void ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{
}

XSTATUS ENGAPIDvbEimIsEvtIdEqual(
                _in_    EVT_ID_TYPE     dvb_evt_id_1,
                _in_    EVT_ID_TYPE     dvb_evt_id_2,
                _out_   BOOLEAN *       is_equal)
{
    return XSTATUS_ERROR;
}

STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(_in_ SERVICE_REF *srv_ref,
    _in_ UBYTE present_following, _out_ PROGRAM_EVENT_INFO *program_event_info)
{
    STATUS    status  = ERROR;
    NDS_TIME    Pftime = {0};
    LOCATOR    evt_loc = {0};
    UBYTE    *event_name = NULL;
    UBYTE    *event_synopsis = NULL;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetDVBEitPFProgramEventInfo");
    PNE_LOG_FN_ENTRY();

    status = APIPfCommenceEventPFEnquiry();

    if(status == OK)
    {
        status = APIPfEvent(srv_ref, present_following,&Pftime,&program_event_info->event_duration,&program_event_info->event_id);
        if (status == OK)
        {
            evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
            evt_loc.loc.evt_ref.event_id = program_event_info->event_id;
            evt_loc.loc.evt_ref.service_id = srv_ref->service_id;
            evt_loc.loc.evt_ref.transport_stream_id = srv_ref->transport_stream_id;
            evt_loc.loc.evt_ref.original_network_id = srv_ref->original_network_id;

            APINdsTimeToAnsiTimeType(&Pftime, &program_event_info->event_startTime);

            GetDVBEitPFEventName(&evt_loc, &event_name);
            APIStrnCpy(program_event_info->event_name, event_name, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

            GetDVBEitPFEventDescription(&evt_loc, &event_synopsis);
            APIStrnCpy(program_event_info->event_synopsis, event_synopsis, SYNOPSIS_MAX_SIZE);

            APIPfEventContent(&(evt_loc.loc.evt_ref), &(program_event_info->event_content), &(program_event_info->user_nibbles));
        }
        APIPfFinishEventPFEnquiry();
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetRecordReplayInfo(_in_ LOCATOR *evt_locator,
    _out_ UBYTE *epg_info)
{
    return ERROR;
}

/* Wrapper for VWS JSPA: Get the Current Event Locator */
STATUS ENGAPIDvbEimGetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
{
    return DVBEIM_GetCurrentEventLocator(srv_loc, event_loc);
}

STATUS ENGAPIDvbEimGetSeriesEventInfo(
            _in_    SERVICE_REF *   serv_ref,
            _in_    UBYTE           present_following,
             _in_   ULONG           curr_time,
            _out_   CR_EVENT_DATA*  cr_event_data)
{
    return ERROR;
}

#ifdef FEATURE_EXT_EVENT_INFO
/* API to Retrieve the Event Extended Information from core. This gives long description
(EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN chars, defined in memcfg.h) about the event. */
STATUS ENGAPIDvbEimGetExtendedEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE **    ext_event_desc,
            _in_out_    USHORT *    size,
            _in_        ULONG       evt_start_time)
{
    return ERROR;
}
#endif /* FEATURE_EXT_EVENT_INFO */

/******************Internal Functions For AppEngine *********************/

/* Function to initialize unitialized global variables */
void DVBEIM_InitGlobals(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PNE_DECLARE_FUNCTION("DVBEIM_InitGlobals");
    PNE_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        PNE_LOG_FATAL(("DIAG_LOG_Init() failed with 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
        (const char*)PNE_COMP_NAME,(uint32_t)strlen((const char*)PNE_COMP_NAME), NULL,&g_pne_logging_id))))
    {
        PNE_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X",
            PNE_COMP_NAME, return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    memset( f_grid_query_array, 0, MAX_GRID_QUERY_SUPPORTED * sizeof(GRID_QUERY));
    /* for pcLint warning */
    return_status = return_status;

    PNE_LOG_FN_EXIT(return_status);
}

STATUS DvbEimGetEventDescription(_in_ LOCATOR * evt_loc,
    _out_ UBYTE * evt_desc, _in_out_    USHORT *    size)
{
    STATUS    status = ERROR;
    EXTENDED_EVENT_INFO    evt_ext_info = {0};

    PNE_DECLARE_FUNCTION("DvbEimGetEventDescription");
    PNE_LOG_FN_ENTRY();

    if ((evt_loc != NULL) && (evt_desc != NULL) && (size != NULL))
    {
        status = GetExtendedEventInfo(evt_loc, &evt_ext_info);
        if (status == OK)
        {
            if(*size > evt_ext_info.event_synopsis_length)
            {
                *size = evt_ext_info.event_synopsis_length;
            }
            APIStrnCpy(evt_desc, evt_ext_info.event_synopsis, *size);
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS DvbEimGetExtEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size)
{
    return ERROR;
}

STATUS DVBEIM_Handler(
                _in_    ULONG   event,
                _in_    void *  payload)
{
    return ERROR;
}


STATUS DVBEIM_GetCRIDInfoFromEvent(_in_    LOCATOR *   evt_loc, _out_   CRID_INFO * crid_info)
{
    STATUS    status = ERROR;

    if ((evt_loc != NULL) && (crid_info != NULL))
    {
        status = DVBEIM_GetSeriesInfoFromDB(evt_loc->loc.evt_ref, crid_info);
    }

    return status;
}

STATUS DVBEIM_GetOPPVContentIdentifier(_in_ LOCATOR *evt_loc,_out_ UBYTE *oppv_identifier)
{
    STATUS    status  =   ERROR;
    DVB_EVENT_REF    event_ref = {0};
    CONTENT_IDENTIFIER    content_identifier = {{0}};
    MHSI_API_STATUS    mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA    input_criteria;
    MHSI_API_EVENT_INPUT_CONTENT_ID    content_id;
    MHSI_API_EVENT_OUTPUT    output_event = {0};
    MHSI_API_CONTENT_IDENTIFIER    content_output;

    if (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        event_ref = evt_loc->loc.evt_ref;
        status = OK;
    }

    if(OK == status)
    {
       content_id.service_ref.service_id = event_ref.service_id;
       content_id.service_ref.ts_id = event_ref.transport_stream_id;
       content_id.service_ref.network_id = event_ref.original_network_id;
       content_id.event_id = event_ref.event_id;

       memset(&input_criteria, 0, sizeof(MHSI_API_EVENT_INPUT_CRITERIA));
       input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_CONTENT_IDENTIFIER;
       input_criteria.criteria.content_id = &content_id;

       content_output.oppv_identifier = (char*)content_identifier.oppv_content_identifier;
       output_event.elem.content_identifier = &content_output;
       mhsi_status = MHSI_API_GetEventInformation(&input_criteria,&output_event);

       if(MHSI_API_STATUS_OK != mhsi_status){
            status = NOT_OK;
       }
       else{
            status = OK;
            memcpy(oppv_identifier,content_identifier.oppv_content_identifier,OPPV_CONTENT_IDENTIFIER_SIZE);
       }
    }

    return status;
}

STATUS DVBEIM_GetExtendedEventInfo(
        _in_    LOCATOR *               evt_loc,
        _out_   EXTENDED_EVENT_INFO *   sch_event_extended_info)
{
    MHSI_API_EVENT_INFO* event_info = NULL;
    STATUS status = ERROR;
    static UBYTE event_name[MHSI_MAX_EVT_NAME_LEN + 1] = {0};
    static UBYTE event_synopsis[MHSI_MAX_EVT_DESCR_LEN + 1] = {0};
    static UBYTE default_event_name[MHSI_MAX_EVT_NAME_LEN + 1] = {0};
    ULONG length = 0;

    do
    {
        if (NULL == evt_loc || NULL == sch_event_extended_info)
        {
            break;
        }
        event_info = (MHSI_API_EVENT_INFO*)DP_Malloc(sizeof(MHSI_API_EVENT_INFO));
        if (NULL == event_info)
        {
            break;
        }
        if (OK == (status = GetEventInfoByEventLocator(evt_loc, event_info)))
        {
            APIStrnCpy(event_synopsis, event_info->event_description, MHSI_MAX_EVT_DESCR_LEN + 1);
            sch_event_extended_info->event_synopsis = event_synopsis;
            sch_event_extended_info->event_synopsis_length = (event_info->event_description_length > MHSI_MAX_EVT_DESCR_LEN) ? MHSI_MAX_EVT_DESCR_LEN : event_info->event_description_length;

            APIStrnCpy(event_name, event_info->event_name, MHSI_MAX_EVT_NAME_LEN + 1);
            sch_event_extended_info->event_title = event_name;
            sch_event_extended_info->event_title_length = (event_info->event_name_length > MHSI_MAX_EVT_NAME_LEN) ? MHSI_MAX_EVT_NAME_LEN : event_info->event_name_length;

            sch_event_extended_info->event_content = event_info->user_nibbles;
            sch_event_extended_info->event_duration = event_info->duration;
            sch_event_extended_info->event_genre = event_info->content_nibbles;
            sch_event_extended_info->event_rating = event_info->event_rating;

            if (event_info->default_event_name_length > 0)
            {
                if (sch_event_extended_info->default_event_title_length > MHSI_MAX_EVT_NAME_LEN)
                {
                    sch_event_extended_info->default_event_title_length = MHSI_MAX_EVT_NAME_LEN;
                }
                length = (event_info->default_event_name_length > sch_event_extended_info->default_event_title_length) ? sch_event_extended_info->default_event_title_length : event_info->default_event_name_length;

                APIStrnCpy(default_event_name, event_info->default_event_name, length);
                sch_event_extended_info->default_event_title = default_event_name;
                sch_event_extended_info->default_event_title_length = length;
            }
            else
            {
                sch_event_extended_info->default_event_title_length = 0;
            }
        }
        DP_Free(event_info);
    }while(0);

    return status;
}

BOOLEAN DVBEIM_IsPrimaryComponent(
            _in_    LOCATOR *   loc,
            _in_    ULONG       stream_types)
{
    /* By default we consider the component as primary */
    return FALSE;
}

/* To get parental rating information from the SI. Input - Locator*/
STATUS DVBEIM_GetSIParentalRating(_in_ LOCATOR *loc, _out_ UBYTE *si_parental_rating)
{
    STATUS    status = ERROR;
    GENRE_SCH_GRID_EVENT    schedule_info  = {0};

    PNE_DECLARE_FUNCTION("DVBEIM_GetSIParentalRating");
    PNE_LOG_FN_ENTRY();

    if((NULL != loc) && (NULL != si_parental_rating) && (loc->loc_type == LOCATOR_TYPE_DVB_EVENT))
    {
        *si_parental_rating = 0;
        status = APIPfEventRating(&(loc->loc.evt_ref), si_parental_rating);

        PNE_LOG_INFO3(("DVBEIM_GetSIParentalRating:APIPfEventRating() returned status [%d] and si_parental_rating [%d]", status, *si_parental_rating));
        PNE_LOG_INFO3(("DVBEIM_GetSIParentalRating: Event ref[%d:%d:%d:%d]",
                    loc->loc.evt_ref.event_id,
                    loc->loc.evt_ref.service_id,
                    loc->loc.evt_ref.transport_stream_id,
                    loc->loc.evt_ref.original_network_id));

        if(status != OK)
        {
            status = GetMHSIEventInfoByEventId(&(loc->loc.evt_ref), &schedule_info, 0);
            PNE_LOG_INFO3(("DVBEIM_GetSIParentalRating:GetMHSIEventInfoByEventId() returned status [%d] and si_parental_rating [%d]", status, schedule_info.event_rating));

            if(status == OK)
            {
                *si_parental_rating = schedule_info.event_rating;
            }
        }
    }
    else
    {
        PNE_LOG_ERROR(("DVBEIM_GetSIParentalRating: Invalid parameter passed"));
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

void DVBEIM_UpdateCurrentEventInfo(_in_ LOCATOR *serv_loc)
{
    STATUS    status = ERROR;
    LOCATOR    cur_srv_locator = {0};
    BOOLEAN    is_current_service = TRUE;
    PL_PARENTAL_EVENT    parental_payload = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_ID    context_id = CONTEXT_ID_INVALID;

    PNE_DECLARE_FUNCTION("DVBEIM_UpdateCurrentEventInfo");
    PNE_LOG_FN_ENTRY();

    memset(&f_current_event_ref, 0x00, sizeof(DVB_CURRENT_EVENT));
    status = GetCurrentEventRef(&(serv_loc->loc.srv_ref), &(f_current_event_ref.event_ref));

    if (status == OK)
    {
        f_current_event_ref.is_valid = TRUE;
        status = ENGAPIContextGetPrimaryContextID(&context_id);
    }

    if((status == OK) && (CLIENT_IsParentalCheckingReqdInEventChange() == TRUE))
    {
        STREAMSTATE_GetCurrentLiveLocator(&cur_srv_locator);
        is_current_service = APPBASE_CompareDVBServiceRef(&(cur_srv_locator.loc.srv_ref), &(serv_loc->loc.srv_ref));
        /*In fast channel zapping, EIT PF of previous service can be posted*/
        if(is_current_service == TRUE)
        {
            parental_payload.event = PARENTAL_EVENT_EIT_PF_CHANGE;
            PopulateDVBEventRefFromServiceRef(&(serv_loc->loc.srv_ref), &(parental_payload.evt_ref.loc.evt_ref));
            parental_payload.evt_ref.loc.evt_ref.event_id = f_current_event_ref.event_ref.event_id;
            parental_payload.evt_ref.loc_type = LOCATOR_TYPE_DVB_EVENT;
            parental_payload.private_data= (TAG)(ULONG)context_id;

            VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
        }
    }

    PNE_LOG_FN_EXIT(status);
}

/*Resetting the locator to avoind junk cache during language change*/
void DVBEIM_ResetEventLocatorInfo (void)
{
    memset(&f_pf_name_event_locator, 0, sizeof(LOCATOR));
    memset(&f_pf_desc_event_locator, 0, sizeof(LOCATOR));
    memset(&f_evt_info_event_locator, 0, sizeof(LOCATOR));
    memset(&f_ext_evt_info_event_locator, 0, sizeof(LOCATOR));
}

STATUS DVBEIM_GetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("DVBEIM_GetCurrentEventLocator");
    PNE_LOG_FN_ENTRY();

    if((NULL != srv_loc) && (NULL != event_loc))
    {
        event_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        status = GetCurrentEventReference(&(srv_loc->loc.srv_ref), &(event_loc->loc.evt_ref));
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* Gets the present event id from EIT-PF */
STATUS DVBEIM_GetPFEvent(_in_ SERVICE_REF *srv_ref, _out_ USHORT *event_id,
    _out_   ULONG *         event_end_time)
{
    STATUS status   = ERROR;
    USHORT l_event_id = 0;
    ULONG duration = 0;
    ULONG evt_start_time = 0;
    NDS_TIME evt_time = {0};

    PNE_DECLARE_FUNCTION("DVBEIM_GetPFEvent");
    PNE_LOG_FN_ENTRY();

    if (srv_ref != NULL)
    {
        status = APIPfCommenceEventPFEnquiry();
        status |= APIPfEvent(srv_ref, (UBYTE)0, &evt_time, &duration, &l_event_id);
        APIPfFinishEventPFEnquiry();
    }

    if ((status == OK) && (event_id != NULL))
    {
        *event_id = l_event_id;
    }

    if ((status == OK) && (event_end_time != NULL))
    {
       APINdsTimeToAnsiTimeType(&evt_time, &evt_start_time);
       *event_end_time = evt_start_time + duration;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* To check whether the requested Id is present in the query array. If not present, no notification has to be sent to
 * JavaEPG.  */
BOOLEAN DVBEIM_IsValidGRIDQueryRequest(ULONG request_tag)
{
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    return FALSE;
#else
    return TRUE;
#endif
}

STATUS DVBEIM_GetSeriesInfo( _in_    LOCATOR *   evt_loc,
    _out_   BOOLEAN *   is_series, _out_   USHORT *    series_id)
{
    CRID_INFO    crid_info = {0};
    STATUS    status = ERROR;

     *is_series = FALSE;
    if (evt_loc != NULL)
    {
        status = DVBEIM_GetCRIDInfoFromEvent(evt_loc, &crid_info);
        if (status == OK)
        {
            status = ERROR;
            if (is_series != NULL)
            {
                status = OK;
                *is_series = (BOOLEAN)(crid_info.series_id != ILLEGAL_SERIES_ID);
            }
            if (series_id != NULL)
            {
                status = OK;
                *series_id = crid_info.series_id;
            }
        }
        else if (status == ILLEGAL_FEATURE)
        {
            /* CQ#751601: Series property query in Zapper projects results ILLEGAL_FEATURE So
            this is also treated as Success criteria. */
            status = OK;
        }
    }
    return status;}

/* This function checks that tuned service is available in grid request service list and
    check whether PF info vailable for tuned service. */
BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG grid_resp)
{
/* for EMD program, PF is merged into the Event db during population, so no merge required */
    return FALSE;
}

STATUS DVBEIM_GetSchGridEventInfo(
            _in_    LOCATOR *           evt_loc,
            _out_   GENRE_SCH_GRID_EVENT *    evt_grid_item)
{
    MHSI_API_EVENT_INFO* event_info = NULL;
    STATUS status = ERROR;
    static UBYTE event_name[MHSI_MAX_EVT_NAME_LEN + 1] = {0};
    NDS_TIME nds_start_time = {0};

    do
    {
        if (NULL == evt_loc || NULL == evt_grid_item)
        {
            break;
        }
        event_info = (MHSI_API_EVENT_INFO*)DP_Malloc(sizeof(MHSI_API_EVENT_INFO));
        if (NULL == event_info)
        {
            break;
        }
        if (OK == (status = GetEventInfoByEventLocator(evt_loc, event_info)))
        {
            evt_grid_item->event_content = event_info->user_nibbles;
            evt_grid_item->event_duration = event_info->duration;
            evt_grid_item->event_genre = event_info->content_nibbles;
            evt_grid_item->event_id = event_info->event_id;
            evt_grid_item->event_rating = event_info->event_rating;

            APIAnsiTimeTypeToNdsTime(&event_info->start_date_time, &nds_start_time);
            evt_grid_item->event_start_day = nds_start_time.mjd;
            evt_grid_item->event_start_time = nds_start_time.mutc;

            APIStrnCpy(event_name, event_info->event_name, MHSI_MAX_EVT_NAME_LEN + 1);
            evt_grid_item->event_name= event_name;
        }
        DP_Free(event_info);
    }while(0);
    return status;
}

STATUS DVBEIM_GetEventAllInfoFromDB(DVB_EVENT_REF *event_ref, GRID_EVENT_ALL_INFO *event_info)
{
    return ERROR;
}

STATUS DVBEIM_GetSeriesInfoFromDB(DVB_EVENT_REF event_ref, CRID_INFO *crid_info)
{
    STATUS status = NOT_OK;
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_GROUP_INPUT_CRID_INFO crid_info_loc;
    MHSI_API_GROUP_OUTPUT crid_info_mhsi;
    MHSI_API_CRID_INFO crid_output;
    MHSI_API_STATUS mhsi_status;
    USHORT crid_index = 0;

    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_CRID_INFO;
    crid_info_loc.event_id = event_ref.event_id;
    crid_info_loc.service_ref.service_id = event_ref.service_id;
    crid_info_loc.service_ref.ts_id = event_ref.transport_stream_id;
    crid_info_loc.service_ref.network_id = event_ref.original_network_id;
    input_criteria.criteria.crid_info = &crid_info_loc;
    crid_info_mhsi.elem.crid_info = &crid_output;

    mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&crid_info_mhsi);

    if (MHSI_API_STATUS_OK == mhsi_status)
    {
        if (crid_info_mhsi.num_of_results > 0) /*This means that the event is definately part of a series (or push)*/
        {
            for (crid_index = 0; crid_index < crid_info_mhsi.elem.crid_info->num_of_groups; crid_index++)
            {
                if (crid_info_mhsi.elem.crid_info->group_info[crid_index].group_type == MHSI_API_GROUP_TYPE_SERIES)
                {
                    crid_info->series_id = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_id;
                    crid_info->series_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->group_info[crid_index].group_expiration_time;
                    crid_info->upid = crid_info_mhsi.elem.crid_info->program_id;
                    crid_info->upid_exp_date = (USHORT)crid_info_mhsi.elem.crid_info->program_expiration_time;
                    status = OK;
                }
            }
        }
    }
    return status;
}

STATUS DVBEIM_GetSeriesExtendedInfoFromDB(GROUP_INFO *group_info)
{
    STATUS status = NOT_OK;
    MHSI_API_GROUP_INPUT_CRITERIA input_criteria;
    MHSI_API_GROUP_INPUT_IBSI_GROUP_INFO  group_info_loc;
    MHSI_API_GROUP_OUTPUT group_info_mhsi;
    MHSI_API_STATUS mhsi_status;

    memset((char *)group_info_loc.media_url, '\0', sizeof(group_info_loc.media_url));
    memset((char *)group_info_loc.group_name, '\0', sizeof(group_info_loc.group_name));
    memset((char *)group_info->media_url, '\0', sizeof(group_info->media_url));
    memset((char *)group_info->group_name, '\0', sizeof(group_info->group_name));

    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_IBSI_GROUP_INFO;
    group_info_loc.group_id = group_info->group_id;
    input_criteria.criteria.group_info = &group_info_loc;
    group_info_mhsi.elem.group_info = &group_info_loc;

    mhsi_status = MHSI_API_GetGroupInformation(&input_criteria,&group_info_mhsi);

    if (MHSI_API_STATUS_OK == mhsi_status)
    {
        APIStrCpy((UBYTE *)group_info->media_url, (const UBYTE*)group_info_loc.media_url);
        status = OK;
    }

    return  status;
}

STATUS DVBEIM_GetEventInfoByEventLocator(LOCATOR *evt_loc, DVB_EVENT_IBSI_BOOKING_INFO *event_info)
{
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria = {0};
    MHSI_API_EVENT_INPUT_BY_EVENT_ID event_id = {{0}};
    MHSI_API_IBSI_EVENT_INFO ibsi_event_info = {0};
    MHSI_API_EVENT_OUTPUT output_event = {0};
    STATUS status = ERROR;
    MHSI_API_STATUS stat = MHSI_API_STATUS_NOT_OK;

    /* input param to mhsi */
    event_id.event_id = evt_loc->loc.evt_ref.event_id;
    event_id.service_ref.service_id = evt_loc->loc.evt_ref.service_id;
    event_id.service_ref.ts_id = evt_loc->loc.evt_ref.transport_stream_id;
    event_id.service_ref.network_id = evt_loc->loc.evt_ref.original_network_id;

    input_criteria.criteria.by_event_id = &event_id;
    input_criteria.request_type = MHSI_API_IBSI_EVENT_REQUEST_BY_EVENT_ID;

    /* output param to mhsi */
    output_event.elem.ibsi_event_info = &ibsi_event_info;

    stat = MHSI_API_GetEventInformation(&input_criteria, &output_event);
    if(MHSI_API_STATUS_OK != stat )
    {
        status = WARN_NOT_AVAILABLE;
    }
    else
    {
        event_info->start_date_time         = ibsi_event_info.start_date_time;
        event_info->duration                = ibsi_event_info.duration;
        event_info->event_id                = ibsi_event_info.event_id;
        event_info->event_rating            = ibsi_event_info.event_rating;
        event_info->genre                   = ibsi_event_info.genre;
        event_info->sub_genre               = ibsi_event_info.sub_genre;
        event_info->flags                   = ibsi_event_info.flags;
        event_info->epg_info_bits           = ibsi_event_info.epg_info_bits;
        event_info->content_id              = ibsi_event_info.content_id;
        event_info->content_id_expiry_date  = ibsi_event_info.content_id_expiry_date;
        event_info->group_type              = ibsi_event_info.group_type;
        event_info->group_id                = ibsi_event_info.group_id;
        event_info->group_id_expiry_date    = ibsi_event_info.group_id_expiry_date;
        event_info->event_name_length       = ibsi_event_info.event_name_length;
        event_info->event_description_length       = ibsi_event_info.event_description_length;

        if (ibsi_event_info.event_name_length > 0)
        {
            memcpy(event_info->event_name, ibsi_event_info.event_name, EPGE_NV_MAX_EVENT_NAME_SIZE);
        }
        if (ibsi_event_info.event_description_length > 0)
        {
            memcpy(event_info->event_description, ibsi_event_info.event_description, SYNOPSIS_MAX_SIZE);
        }
        status = OK;
    }

    return status;
}

STATUS DVBEIM_GetRecordReplayInfo(LOCATOR *evt_locator, UBYTE *record_replay_info)
{
    return ERROR;
}

STATUS DVBEIM_GetGridEventInfoFromDB(
            DVB_EVENT_REF *event_ref,
            GENRE_SCH_GRID_EVENT *    evt_grid_item)
{
    return NOT_OK;
}

STATUS DBE_API_GetGroupInformation(
            _in_    INPUT_GROUP_INFO_BY_CRID *info_by_crid,
            _out_   CR_EVENT_DATA_OUTPUT *output)
{
    return ERROR;
}

/***********************Static Function definitions******************************************/
static STATUS GetEventInfoByEventLocator(LOCATOR *evt_loc, MHSI_API_EVENT_INFO *event_info)
{
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria = {0};
    MHSI_API_EVENT_INPUT_BY_EVENT_ID event_id = {{0}};
    MHSI_API_EVENT_OUTPUT output_event = {0};
    STATUS status = ERROR;
    MHSI_API_STATUS stat = MHSI_API_STATUS_NOT_OK;

    output_event.elem.event_info = event_info;

    event_id.event_id = evt_loc->loc.evt_ref.event_id;
    event_id.service_ref.service_id = evt_loc->loc.evt_ref.service_id;
    event_id.service_ref.ts_id = evt_loc->loc.evt_ref.transport_stream_id;
    event_id.service_ref.network_id = evt_loc->loc.evt_ref.original_network_id;
    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
    input_criteria.criteria.by_event_id = &event_id;

    stat = MHSI_API_GetEventInformation(&input_criteria, &output_event);
    if(MHSI_API_STATUS_OK != stat )
    {
        status = WARN_NOT_AVAILABLE;
    }
    else
    {
        status = OK;
    }

    return status;
}

static STATUS GetCurrentEventReference(
    _in_    SERVICE_REF *   serv_ref,_out_   DVB_EVENT_REF * event_ref)
{
    STATUS status = ERROR;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_DATE_TIME event_date_time;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EVENT_INFO* event_info = NULL;
    NDS_TIME current_time = {0};
    UBYTE req_num_events = 1;

    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
    input_criteria.criteria.event_date_time = &event_date_time;

    if(GetUtcNdsCurrentTime(&current_time) == OK)
    {
        event_date_time.start_date_time = MHSI_CONVERT_TO_EPOCH(current_time.mjd, current_time.mutc);
        event_date_time.service_ref.service_id = serv_ref->service_id;
        event_date_time.service_ref.ts_id = serv_ref->transport_stream_id;
        event_date_time.service_ref.network_id = serv_ref->original_network_id;
        event_date_time.num_of_events = req_num_events;

        event_info = (MHSI_API_EVENT_INFO*)DP_Malloc(((req_num_events)* sizeof(MHSI_API_EVENT_INFO)));

        if(NULL != event_info)
        {
            output_event.elem.event_info = event_info;
            memset(event_info, 0, ((req_num_events)* sizeof(MHSI_API_EVENT_INFO)));

            mhsi_status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                status = WARN_NOT_AVAILABLE;
            }
            else
            {
                event_ref->service_id           = serv_ref->service_id;
                event_ref->transport_stream_id  = serv_ref->transport_stream_id;
                event_ref->original_network_id  = serv_ref->original_network_id;
                event_ref->event_id             = event_info[0].event_id;
                status = OK;
            }
            DP_Free(event_info);
        }
    }
    return status;
}

static STATUS GetGridWindowResponse(_in_ GRID_WINDOW_REQ *grid_req, _in_out_ GRID_WINDOW_RESP *grid_resp)
{
    STATUS    status = ERROR;
    MHSI_API_EVENT_INPUT_GRID_WINDOW    grid_window;
    MHSI_API_EVENT_INPUT_CRITERIA    input_criteria;
    MHSI_API_EVENT_OUTPUT    output_event;
    MHSI_API_SERVICE_REF*    service_references = NULL;
    MHSI_API_GRID_EVENT_INFO*    mhsi_event_info = NULL;
    MHSI_API_GRID_EVENT_INFO*    free_mhsi_event_info = NULL;
    MHSI_API_STATUS    mhsi_status = MHSI_API_STATUS_NOT_OK;
    GRID_SERVICE_INFO *    grid_resp_serv = NULL;
    GRID_EVENT_INFO *    p_grid_event = NULL;
    TIME_STAMP    event_end_time = 0;
    TIME_STAMP    request_end_time = 0;
    BOOLEAN    add_event = TRUE;
    UBYTE    number_of_services = 0;
    UBYTE    total_events_per_service = 0;
    UBYTE    srv_index = 0;
    UBYTE    evt_index = 0;

    PNE_DECLARE_FUNCTION("GetGridWindowResponse");
    PNE_LOG_FN_ENTRY();

    /* Fill the Input Criteria for grid Windowing */
    input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
    input_criteria.criteria.grid_window = &grid_window;
    number_of_services = grid_resp->num_services;
    service_references = (MHSI_API_SERVICE_REF*)DP_Malloc(number_of_services * sizeof(MHSI_API_SERVICE_REF));
    total_events_per_service = grid_resp->no_of_events;

    if(service_references != NULL)
    {
        /* Fill all services requested to MHSI request structure */
        for(srv_index = 0; srv_index < number_of_services; srv_index++)
        {
            service_references[srv_index].service_id = grid_resp->grid_resp_serv[srv_index].serv_ref.service_id;
            service_references[srv_index].ts_id = grid_resp->grid_resp_serv[srv_index].serv_ref.transport_stream_id;
            service_references[srv_index].network_id = grid_resp->grid_resp_serv[srv_index].serv_ref.original_network_id;
        }

        grid_window.service_ref = service_references;
        grid_window.num_of_services = number_of_services;
        grid_window.win_start_time = MHSI_CONVERT_TO_EPOCH(grid_req->start_date_time.mjd, grid_req->start_date_time.mutc);
        grid_window.win_end_time = grid_window.win_start_time + grid_req->window_duration;
        grid_window.max_no_of_events_per_service = grid_resp->no_of_events;

        mhsi_event_info = (MHSI_API_GRID_EVENT_INFO*)DP_Malloc(number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO));
        if(mhsi_event_info)
        {
            /* This pointer is to free the memory as the other will be moving */
            free_mhsi_event_info = mhsi_event_info;
            memset(mhsi_event_info, 0, (number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO)));
            output_event.elem.grid_event_info = mhsi_event_info;

            mhsi_status = MHSI_API_GetEventInformation(&input_criteria,&output_event);
            if(MHSI_API_STATUS_OK != mhsi_status)
            {
                PNE_LOG_INFO3(("GetGridWindowResponse MHSI_API_GetEventInformation: status ERR %u",mhsi_status));
                status = WARN_EVENT_NOT_AVAILABLE;
            }
            else
            {
                grid_resp_serv = grid_resp->grid_resp_serv;
                request_end_time = ConvertNdsTimeToTimeStamp(&grid_req->start_date_time) + grid_req->window_duration;

                for(srv_index = 0; srv_index < number_of_services; srv_index++)
                {
                    if(grid_resp_serv != NULL)
                    {
                        evt_index = 0U;
                        add_event = TRUE;
                        if((p_grid_event = grid_resp_serv->p_grid_event) != NULL)
                        {
                            while(mhsi_event_info->sref.service_id == grid_resp_serv->serv_ref.service_id)
                            {
                                event_end_time = mhsi_event_info->start_date_time +mhsi_event_info->duration;
                                /*1. read only the max number of events
                                   2. The events start time should be less than the Window end time,
                                       should not be equal to [as we will get extra event if we use =] */

                                if((evt_index < total_events_per_service) &&
                                    (mhsi_event_info->start_date_time < grid_window.win_end_time) && (add_event == TRUE))
                                {
                                    if(p_grid_event->event_title)
                                    {
                                        (void)CopyDvbStringToBuffer(p_grid_event->event_title,(UBYTE*)(mhsi_event_info->event_name),
                                                mhsi_event_info->event_name_length, grid_resp->max_title_length);
                                        p_grid_event->event_id = mhsi_event_info->event_id;
                                    }
                                    if((p_grid_event->synopsis) && (grid_req->flag & OOB_EI_IX_INCLUDE_SYNOPSIS))
                                    {
                                        (void)CopyDvbStringToBuffer(p_grid_event->synopsis,(UBYTE*)(mhsi_event_info->event_description),
                                                mhsi_event_info->event_description_length,grid_resp->max_synopsis_length);
                                    }

                                    p_grid_event->event_duration = mhsi_event_info->duration;
                                    p_grid_event->start_date_time.mjd = (USHORT)MHSI_EPOCH_TO_MJD(mhsi_event_info->start_date_time);
                                    p_grid_event->start_date_time.mutc = MHSI_EPOCH_TO_SEC(mhsi_event_info->start_date_time);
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

                                    if(p_grid_event->additional_info != NULL)
                                    {
                                        *(p_grid_event->additional_info) = mhsi_event_info->epg_info_bits;
                                    }

                                    PNE_LOG_INFO3(("GetGridWindowResponse NAME %s SYN %s upid %u upid_ex %u ser_id %u ser_ex %u",
                                                p_grid_event->event_title,
                                                p_grid_event->synopsis,
                                                p_grid_event->event_crid_info->upid,
                                                p_grid_event->event_crid_info->upid_exp_date,
                                                p_grid_event->event_crid_info->series_id,
                                                p_grid_event->event_crid_info->series_exp_date));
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
                                    PNE_LOG_ERROR(("GetGridWindowResponse Event can not fit"));
                                }
                                mhsi_event_info++;
                            }
                        }
                        grid_resp_serv->no_of_events = evt_index;
                        grid_resp_serv++;
                    }
                }
                status = OK;
            }
            DP_Free(free_mhsi_event_info);
            DP_Free(service_references);
        }
        else
        {
            DP_Free(service_references);
            PNE_LOG_ERROR(("GetGridWindowResponse : Memory UnAvailable For %u",
                (number_of_services * total_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO))));
        }
    }
    else
    {
            PNE_LOG_ERROR(("GetGridWindowResponse : Memory UnAvailable For %u",
                    (number_of_services * sizeof(MHSI_API_SERVICE_REF))));
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

static STATUS InitializeEventInfoForGrid(void)
{
    STATUS    status = ERROR;
    CRID_INFO    *crid_info    = NULL;
    USHORT    title_length = 0;
    USHORT    synopsis_length = 0;
    USHORT    evt_count = 0;
    USHORT    evt_prop_index = 0;
    USHORT    evt_prop_count = 0;
    USHORT    evt_prop_type = 0;
    UBYTE    *buf_ptr = NULL;

    if(EPGE_MAX_TITLE_LENGTH > SINGLE && EPGE_MAX_SYNOPSIS_LENGTH > SINGLE)
    {
        memset(&f_event_crid_info[0], 0x0, (sizeof(CRID_INFO) * SYSTEM_MAX_NUM_DVB_EVENT_CACHE));
        memset(&f_event_property[0], 0x0, (sizeof(EVENT_PROPERTY) * SYSTEM_MAX_NUM_DVB_EVENT_CACHE * EPGE_MAX_EVENT_PROPERTY));
        memset(&f_event_title[0], 0x0, EPGE_MAX_TITLE_LENGTH);
        memset(&f_event_synposis[0], 0x0, EPGE_MAX_SYNOPSIS_LENGTH);

        for(evt_count=0; evt_count<SYSTEM_MAX_NUM_DVB_EVENT_CACHE; evt_count++)
        {
            buf_ptr = f_evt_grid_cache.evt_grid[evt_count].event_title = &(f_event_title[title_length]);
            *buf_ptr = '\0';
            buf_ptr = f_evt_grid_cache.evt_grid[evt_count].synopsis    = &(f_event_synposis[synopsis_length]);
            *buf_ptr = '\0';
            crid_info = f_evt_grid_cache.evt_grid[evt_count].event_crid_info = &(f_event_crid_info[evt_count]);

            /* one event can have multiple property so Engine need to assign different different property type for each event*/
            evt_prop_type = CATCH_UP_AVAILABILITY;

            for(evt_prop_count = 0; evt_prop_count < EPGE_MAX_EVENT_PROPERTY; evt_prop_count++)
            {
                f_event_property[evt_prop_index + evt_prop_count].type = evt_prop_type++;
            }
            f_evt_grid_cache.evt_grid[evt_count].private_data_byte    = (UBYTE*)&(f_event_property[evt_prop_index]);
            f_evt_grid_cache.evt_grid[evt_count].private_data_len  = EPGE_MAX_EVENT_PROPERTY;

            evt_prop_index += EPGE_MAX_EVENT_PROPERTY;
            title_length += (EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            synopsis_length += (SYNOPSIS_MAX_SIZE);
        }

        status = OK;
    }

    return status;
}

static STATUS InitGridWindowForCore(_in_out_ GRID_SERVICE_INFO *event_grid,
        _in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter,
        _out_ GRID_WINDOW_RESP **grid_window_resp, _out_ GRID_WINDOW_REQ *grid_window_req)
{
    STATUS status = ERROR ;
    USHORT grid_index = 0 ;
    USHORT grid_evt_cache_index = 0 ;
    USHORT max_num_event = 0 ;
    USHORT event_index = 0 ;
    USHORT grid_service_count = 0 ;

    grid_service_count = ((EPGE_MAX_GRID_SERVICES >
   request_filter->service_loc_list.loc_list_size) ?
   request_filter->service_loc_list.loc_list_size : EPGE_MAX_GRID_SERVICES);

    if(0U == grid_service_count)
    {
        return ERROR;
    }

    status = InitializeEventInfoForGrid();

    if(((request_filter->evt_filter.filter_mask) & DVB_EVENT_FILTER_NUM_EVENT_MASK) == DVB_EVENT_FILTER_NUM_EVENT_MASK)
    {
        max_num_event = (USHORT) request_filter->evt_filter.num_required_events;
    }
    else if(((request_filter->evt_filter.filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) == DVB_EVENT_FILTER_DURATION_MASK)
    {
        max_num_event =(USHORT) (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/ grid_service_count);
    }

    /* max_num_event shouldn't exceeds 255 since Core supports maximum 255 events.
       if number of max_num_event is >255 then since max_num_event is assign to UBYTE
       that can lead to 2's complemet value [data loss]. Below check is to avoid the same. */
    if (max_num_event >= SYSTEM_MAX_NUM_DVB_EVENT_CACHE)
    {
        max_num_event = SYSTEM_MAX_NUM_DVB_EVENT_CACHE - 1;
    }

    for (grid_index = 0; grid_index < grid_service_count; grid_index++)
    {
        for(event_index = 0; event_index < max_num_event; event_index++)
        {
             f_evt_grid_cache.evt_grid[grid_evt_cache_index + event_index].event_crid_info = &(f_event_crid_info[
                grid_evt_cache_index + event_index]);
        }
        ((GRID_SERVICE_INFO *)(event_grid + grid_index))->serv_ref
                    = request_filter->service_loc_list.loc_list[grid_index].service_locator.loc.srv_ref;

        ((GRID_SERVICE_INFO *)(event_grid + grid_index))->p_grid_event
                    = &(f_evt_grid_cache.evt_grid[grid_evt_cache_index]);

        grid_evt_cache_index += max_num_event;
        if( (grid_evt_cache_index + max_num_event) > SYSTEM_MAX_NUM_DVB_EVENT_CACHE )
        {
            grid_index++;
            break;
        }
    }

    APIAnsiTimeTypeToNdsTime(&(request_filter->evt_filter.start_time), &(grid_window_req->start_date_time));
    grid_window_req->window_duration = request_filter->evt_filter.duration;
    grid_window_req->flag |= OOB_EI_IX_INCLUDE_SYNOPSIS;
    /* This flag is added for deciding whether to include CRID info(series related identifier information) for Grid window requests.
       This flag will be applicable/used for both in-band and OOB requests.*/
    grid_window_req->flag |= INCLUDE_CRID_INFO;

    *grid_window_resp = &(f_grid_cache_data.grid_window_resp);
    ((GRID_WINDOW_RESP*)(*grid_window_resp))->grid_resp_serv        = event_grid;
    ((GRID_WINDOW_RESP*)(*grid_window_resp))->num_services          = grid_index;
    ((GRID_WINDOW_RESP*)(*grid_window_resp))->no_of_events          = max_num_event;
    ((GRID_WINDOW_RESP*)(*grid_window_resp))->max_title_length      = (UBYTE)(EPGE_NV_MAX_EVENT_NAME_SIZE+1);
    ((GRID_WINDOW_RESP*)(*grid_window_resp))->max_synopsis_length   = (UBYTE)(SYNOPSIS_MAX_SIZE);

    return status;
}

static STATUS SetGridQueryData(_in_ ULONG grid_resp,_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter)
{
    STATUS status       = ERROR ;
    USHORT query_index  = 0;

    for( ; query_index < MAX_GRID_QUERY_SUPPORTED ;query_index++)
    {
        if( f_grid_query_array[query_index].in_used == FALSE )
        {
            f_grid_query_array[query_index].grid_resp     = grid_resp;
            f_grid_query_array[query_index].in_used       = TRUE;
            f_grid_query_array[query_index].service_list_data  = request_filter->service_list_data;
            f_grid_query_array[query_index].start_time = request_filter->evt_filter.start_time; /* Windows start time */
            f_grid_query_array[query_index].duration = request_filter->evt_filter.duration;
            f_grid_query_array[query_index].filter_mask = request_filter->evt_filter.filter_mask;
            f_grid_query_array[query_index].serv_ref_list_size = request_filter->service_loc_list.loc_list_size;
            status = OK;
            break;
        }
    }
    return status;
}

/* This function resets the Grid query array based on the input reset mask. */
static STATUS ResetGridQueryData(_in_ ULONG resp_tag, _in_ UBYTE reset_mask)
{
    STATUS    status = ERROR;
    USHORT    loop_index = 0;

    if(CANCEL_ALL_REQ == reset_mask)
    {
        for( ; loop_index < MAX_GRID_QUERY_SUPPORTED ;loop_index++)
        {
           if( f_grid_query_array[loop_index].in_used == TRUE )
           {
               f_grid_query_array[loop_index].in_used = FALSE;
               status = OK;
           }
        }
    }
    else if(CANCEL_SPECIFIED_REQ == reset_mask)
    {
        for( ; loop_index < MAX_GRID_QUERY_SUPPORTED ;loop_index++)
        {
            if( f_grid_query_array[loop_index].in_used == TRUE )
            {
                if(f_grid_query_array[loop_index].grid_resp == resp_tag)
                {
                    f_grid_query_array[loop_index].in_used = FALSE;
                    status = OK;
                    break;
                }
            }
        }
    }
    else
    {
        PNE_LOG(("ResetGridQueryData: Unknown reset mask %d", reset_mask));
    }

    return status;
}

static BOOLEAN IsMergeRequiredInPseudoPFCase(void)
{
    BOOLEAN    is_required = TRUE;

#ifdef FEATURE_PSEUDO_PF
    if (DISABLE_EITPF_SCHEDULING == CLIENT_GetPsuedoPFSchedulingMode())
    {
        is_required = FALSE;
    }
#endif
    PNE_LOG(("IsMergeRequiredInPseudoPFCase is_required:%d",is_required));
    return is_required;
}

static BOOLEAN IsPFMergeRequired(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *list_data,
    USHORT service_list_size, ULONG start_time)
{
    LOCATOR    serv_locator = {0};
    EVENT_GRID    evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};
    SCHEDULE_EVENT    sch_event[PRESENT_FOLLOWING + 1] = {{{0}}};
    /* +1 is required because GetEitPfEventFromCore will try to fill start time for third index*/
    USHORT    num_pf_items = 0;
    BOOLEAN    required = FALSE;
    UBYTE idx = 0;

    if ((TRUE == IsMergeRequiredInPseudoPFCase()) &&
        (TRUE == IsTunedServicePartOfSIQueryRequest(list_data, service_list_size,&idx, &serv_locator)))
    {
        evt_grid.evt_grid_serv_loc = serv_locator;
        evt_grid.evt_grid = (SCHEDULE_EVENT *)sch_event;
        GetEitPfEventFromCore(&evt_grid, &num_pf_items, start_time);

        if (num_pf_items > 0)
        {
            required = TRUE;
        }
    }

    PNE_LOG(("IsPFMergeRequired: required[%d]",required));

    return required;
}

/* This function checks whether current tuned service is available in SI query service list */
static BOOLEAN IsTunedServicePartOfSIQueryRequest(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *service_list_data,
    _in_ USHORT num_services, _out_ UBYTE *service_index, _out_ LOCATOR *serv_locator)
{
    STATUS    status = ERROR;
    BOOLEAN    tuned_service_available = FALSE;
    EPG_SERVICE_INFO    service_info = {{0}};
    USHORT    idx = 0;

    if((service_list_data->list_id) < EPGE_MAX_EPG_SERVICE_LIST)
    {
        for (idx = 0; idx < num_services; idx++)
        {
            status = ENGAPIServiceQueryGetServiceInfoAtIndex(service_list_data->list_id,
                            service_list_data->service_index[idx], &service_info);

            if ((OK == status) && (OK == IsTunedService(&(service_info.serv_locator))))
            {
                tuned_service_available = TRUE;
                *service_index = idx;
                *serv_locator = service_info.serv_locator;
                break;
            }
        }
    }
    PNE_LOG(("IsTunedServicePartOfSIQueryRequest tuned_service_available[%d]",tuned_service_available));

    return tuned_service_available;
}

/* Function to skip past events from the grid event list and return the index
for current event */
static UBYTE GetCurrentEventIndexFromGridEventList(_in_ GRID_SERVICE_INFO *grid_resp_serv)
{
    STATUS    status = ERROR;
    UBYTE    grid_cnt = 0;
    NDS_TIME    event_end_time = {0};
    NDS_TIME    current_time = {0};

    /* Find time difference between current time and grid event start time*/
    for (grid_cnt = 0; grid_cnt < grid_resp_serv->no_of_events; grid_cnt++)
    {
        event_end_time = grid_resp_serv->p_grid_event[grid_cnt].start_date_time;
        status = APIAddSecondsToNdsTime(&event_end_time, grid_resp_serv->p_grid_event[grid_cnt].event_duration);
        status = APIGetUtcNdsCurrentTime(&current_time);

        if (APPBASE_TimeDiff(current_time,event_end_time) < 0)
        {
            break;
        }
    }

    return grid_cnt;
}

static void PopulateDVBEventRefFromServiceRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *evt_ref)
{
    evt_ref->original_network_id = srv_ref->original_network_id;
    evt_ref->transport_stream_id = srv_ref->transport_stream_id;
    evt_ref->service_id = srv_ref->service_id;
}

static void UpdateGridEventOldInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
    _in_ LOCATOR *evt_loc, _in_ GRID_MERGE_TYPE merge_type, _in_out_ GRID_EVENT_INFO *grid_event)
{
    UBYTE    *evt_synopsis = NULL;

    grid_event->start_date_time.mjd = sch_grid_event->event_start_day;
    grid_event->start_date_time.mutc = sch_grid_event->event_start_time;
    grid_event->event_duration = sch_grid_event->event_duration;
    grid_event->event_content = sch_grid_event->event_content;
    grid_event->event_rating = sch_grid_event->event_rating;
    grid_event->user_nibble = sch_grid_event->event_genre;
    grid_event->event_id = sch_grid_event->event_id;
    APIStrCpy(grid_event->event_title, sch_grid_event->event_name);

    /* Reset other values in case events are different*/
    if (merge_type == MERGE_TYPE_EVENT_OVERLAP_BASED)
    {
        if (grid_event->private_data_byte != NULL)
        {
            memset(grid_event->private_data_byte, 0, grid_event->private_data_len);
        }
        if (grid_event->event_crid_info != NULL)
        {
            memset(grid_event->event_crid_info, 0, sizeof(CRID_INFO));
        }
        if (grid_event->synopsis != NULL)
        {
            memset(grid_event->synopsis, 0, SYNOPSIS_MAX_SIZE);
        }
        grid_event->price = 0;
        grid_event->private_data_len = 0;
        grid_event->flag = 0;
    }
    /* get event description. Optional property no need to check status */
    if (OK == GetDVBEitPFEventDescription(evt_loc, &evt_synopsis))
    {
        APIStrCpy(grid_event->synopsis, evt_synopsis);
    }
}

static void FillPFGridEventInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
    _in_ LOCATOR *evt_loc, _in_out_ PF_GRID_EVENT_INFO *pf_grid_event)
{
    UBYTE    *evt_synopsis = NULL;

    pf_grid_event->start_date_time.mjd = sch_grid_event->event_start_day;
    pf_grid_event->start_date_time.mutc = sch_grid_event->event_start_time;
    pf_grid_event->event_duration = sch_grid_event->event_duration;
    pf_grid_event->event_content = sch_grid_event->event_content;
    pf_grid_event->event_rating = sch_grid_event->event_rating;
    pf_grid_event->user_nibble = sch_grid_event->event_genre;
    pf_grid_event->event_id = sch_grid_event->event_id;
    APIStrCpy(pf_grid_event->event_title, sch_grid_event->event_name);

    memset(pf_grid_event->private_data_byte, 0, pf_grid_event->private_data_len);
    memset(&pf_grid_event->event_crid_info, 0, sizeof(CRID_INFO));
    memset(pf_grid_event->synopsis, 0, SYNOPSIS_MAX_SIZE);
    pf_grid_event->price = 0;
    pf_grid_event->private_data_len = 0;
    pf_grid_event->flag = 0; /* ToDo - Vj: Check this*/

    /* get event description. Optional property no need to check status */
    if (OK == GetDVBEitPFEventDescription(evt_loc, &evt_synopsis))
    {
        APIStrCpy(pf_grid_event->synopsis, evt_synopsis);
    }
}

static STATUS PopulateGridEventInfoFromPF(_in_ USHORT pf_evt_id,
    _in_ LOCATOR *evt_grid_serv_loc, _in_ GRID_MERGE_TYPE merge_type,
    _in_ ULONG window_start_time, _in_ ULONG window_duration,
    _in_out_ GRID_EVENT_INFO *grid_event)
{
    STATUS    status = ERROR;
    SCHEDULE_EVENT    schedule_evt = {{0}};
    LOCATOR    evt_loc = {0};
    NDS_TIME    nds_time = {0};
    ULONG    evt_start_time = 0;

    PNE_DECLARE_FUNCTION("PopulateGridEventInfoFromPF");
    PNE_LOG_FN_ENTRY();

    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    evt_loc.loc.evt_ref.event_id = pf_evt_id;
    PopulateDVBEventRefFromServiceRef(&(evt_grid_serv_loc->loc.srv_ref), &(evt_loc.loc.evt_ref));

    status = GetDVBEventInfoAndCache(&evt_loc, &schedule_evt);
    if (OK == status)
    {
        nds_time.mjd = schedule_evt.evt_grid_item.event_start_day;
        nds_time.mutc = schedule_evt.evt_grid_item.event_start_time;
        APINdsTimeToAnsiTimeType(&nds_time, &evt_start_time);

        /* Check and copy the event which are lies in GRID window */
        if ((window_duration == 0) || (evt_start_time < (window_start_time + window_duration)))
        {
            UpdateGridEventOldInfo(&(schedule_evt.evt_grid_item), &evt_loc, merge_type, grid_event);
        }
        else
        {
            status = ERROR;
            PNE_LOG(("PopulateGridEventInfoFromPF: Event not lies in window"));
        }
    }
    PNE_LOG(("PopulateGridEventInfoFromPF status[%d]",status));

    PNE_LOG_FN_EXIT((status));
    return status;
}


/* Function to update the PF events in schedule event list for currently tuned service.
    present & following events are compared with first and second events of grid event list.
    The update logic is based on
    1.Event reference comparision
    2. If first case fails check the EIT-PF events falls with in grid events. */
static STATUS UpdateGridEventInfoWithPF(_in_ LOCATOR serv_locator,
    _in_ UBYTE current_serv_idx, _in_ ULONG start_time,
    _in_ ULONG window_duration, _in_out_ GRID_WINDOW_RESP *grid_resp)
{
    BOOLEAN    need_pf_insertion = TRUE;
    STATUS    status = OK;
    USHORT    num_element = 0;
    USHORT    pf_evt_id = 0;
    UBYTE    num_pf_items = 0;
    UBYTE    grid_cnt = 0;
    UBYTE    pf_index = 0;
    UBYTE    merge_count = 0;
    UBYTE    reference_index = 0;
    UBYTE    curr_evt_index = 0;
    UBYTE    pf_ins_count = 0;
    UBYTE    n_conflict_events = 0;
    EVENT_GRID    evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};
    /* +1 is required because GetEitPfEventFromCore will try to fill start time for third index*/
    SCHEDULE_EVENT    sch_event[PRESENT_FOLLOWING + 1] = {{{0}}};
    GRID_SERVICE_INFO *grid_resp_serv = (GRID_SERVICE_INFO *)(&(grid_resp->grid_resp_serv[current_serv_idx]));

    PNE_DECLARE_FUNCTION("UpdateGridEventInfoWithPF");
    PNE_LOG_FN_ENTRY();

    evt_grid.evt_grid_serv_loc = serv_locator;
    evt_grid.evt_grid = (SCHEDULE_EVENT *)sch_event;

    status = GetEitPfEventFromCore(&evt_grid, &num_element, start_time);
    PNE_LOG_INFO3(("UpdateGridEventInfoWithPF: GetEitPfEventFromCore: status = %d, num_pf_items = %d",status, num_element));

    if (num_element > 0)
    {
        PNE_LOG(("UpdateGridEventInfoWithPF: no_of_events = %d\n",grid_resp_serv->no_of_events));
        status = OK;
        num_pf_items = (UBYTE)num_element;

        /* If the Present event is there and the Following event is not there then also we have to proceed and update. */
        if (grid_resp_serv->no_of_events == 0)
        {
            /* Tuned service EIT-SCH list is not available. Directly add PF events*/
            for(grid_cnt = 0, pf_index = 0; pf_index < num_pf_items && pf_ins_count < grid_resp->no_of_events; pf_index++)
            {
                pf_evt_id = (&((evt_grid.evt_grid)->evt_grid_item))[pf_index].event_id;
                if (OK == PopulateGridEventInfoFromPF(pf_evt_id,&(evt_grid.evt_grid_serv_loc),
                        MERGE_TYPE_EMPTY_SCHEDULE, start_time, window_duration,
                        &(grid_resp_serv->p_grid_event[grid_cnt])))
                {
                    pf_ins_count++;
                    grid_cnt++;
                }
            }
        }
        else
        {
            /* Skip events from past. Example catchup TV scenario */
            curr_evt_index = GetCurrentEventIndexFromGridEventList(grid_resp_serv);

            for (pf_index = 0, reference_index = curr_evt_index; pf_index < num_pf_items; pf_index++)
            {

               /* We check first for present event insertion and then for future event */
                if(need_pf_insertion && NeedPFEventBeInserted(&(&evt_grid.evt_grid->evt_grid_item)[pf_index], grid_resp_serv, reference_index, start_time))
                {
                    pf_ins_count++;
                    /* Fill PF_Event into cache. */
                    FillPFEventInfoToCache(&evt_grid, pf_index);
                }
                else
                {
                    /* No need to insert this PF event, so overwrite it */
                    status = OverwritePFEventOntoGridResposne(&evt_grid, pf_index, grid_resp_serv, reference_index, start_time, window_duration);
                    if ((status == OK) && (grid_resp_serv->no_of_events <= pf_index))
                    {
                        /* A case wherein Grid response has only 1 event and PF has 2.
                        We just overwrite 2nd PF event onto next free slot in Grid Response.*/
                        merge_count++;
                    }
                    reference_index++;
                    need_pf_insertion = FALSE;
                }
            }

            if (pf_ins_count > 0)
            {
                InsertPFEventsIntoGridResposne(grid_resp_serv, curr_evt_index, pf_ins_count, grid_resp->no_of_events);
            }
            /* Check if any conflicting events for same time introduced due to PF insertion or overwrite */
            n_conflict_events = RemoveConflictingEventsFromGridResponse(grid_resp_serv,(curr_evt_index +pf_ins_count + merge_count-1));
                /*array index pointing to the latest inserted or merge PF event*/
        }
        /* Update number of events after PF merging / insertion and removal of conflicts */
        grid_resp_serv->no_of_events += pf_ins_count + merge_count - n_conflict_events;
        status = OK;
    }

    PNE_LOG_FN_EXIT((status));

    return status;
}

static STATUS GetEitPfEventFromCore(_in_out_ EVENT_GRID *evt_grid,_in_out_ USHORT *num_element, _in_ ULONG start_time)
{
    STATUS    status = ERROR;
    NDS_TIME    Pftime = {0};
    NDS_TIME    nds_time = {0};
    DVB_EVENT_REF    dvb_event_ref = {0};
    ULONG    Pfdur = 0;
    ULONG    evt_start_time= 0;
    USHORT    Pfev_id = 0;
    USHORT    evt_index = 0;
    USHORT    grid_start_index = 0;
    UBYTE    content = 0;
    UBYTE    user = 0;

    while(evt_index < PRESENT_FOLLOWING)
    {
        status = APIPfCommenceEventPFEnquiry();
        if(status == OK)
        {
            status = APIPfEvent(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), (UBYTE)evt_index, &Pftime,&Pfdur,&Pfev_id);
            APIPfFinishEventPFEnquiry();

            /*Check is made for future events so as not to provide any information*/
            APINdsTimeToAnsiTimeType(&Pftime, &evt_start_time);
            if((grid_start_index < PRESENT_FOLLOWING) &&(status == OK && (start_time) < (Pfdur + evt_start_time)))
            {
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_id = Pfev_id;
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_duration = Pfdur;
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_start_time = Pftime.mutc;
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_start_day = Pftime.mjd;
                nds_time.mjd = (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_start_day;
                nds_time.mutc = (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_start_time;
                APIAddSecondsToNdsTime(&nds_time, (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_duration);
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index + 1].event_start_time = nds_time.mutc;
                (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index + 1].event_start_day = nds_time.mjd;
                (*num_element)++;

                dvb_event_ref.event_id=Pfev_id;
                PopulateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), &dvb_event_ref);
                status = APIPfEventContent(&dvb_event_ref,&content, &user);
                if( status == OK )
                {
                    (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_genre = content;
                }
                else
                {
                    /* ULive00492708:The Genere is a optional property.The Event List creation
                        should not throw exception if genre information is not aquired from CORE.
                    */
                    status = OK;
                }
                grid_start_index++;
            }
            else
            {
                status = ERROR;
            }
        }
        evt_index ++;
    }

    PNE_LOG(("GetEitPfEventFromCore status[%d]\n",status));

    return status;
}

/* It is not required to check for currently tuned service, if EITPF Others is scheduled.
    If EITPF Others support is not there, we need check for currently tuned service.
    Compares sent service locator & current decoder service locator */
static STATUS IsTunedService(_in_ LOCATOR *evt_loc)
{
    STATUS    status      = ERROR;
    LOCATOR    service_loc = {0};
    SERVICE_REF    service_ref = {0};
    XCONNECTION    xconnection = XCONNECTION_INVALID;
    STREAM_TYPE    stream_type = STREAM_TYPE_NONE;
    CONTEXT_ID    context_id_list[MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT    used_no_contexts = 0;
    USHORT    list_index = 0;

    /* Get the context id list of all used context */
    if (ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts) == OK)
    {
        /* Loop through all the context and find whether the service is tuned in any of the context */
        for (list_index = 0; list_index < used_no_contexts; list_index++)
        {
            stream_type = STREAM_TYPE_NONE;
            xconnection = XCONNECTION_INVALID;

            ENGAPIStreamStateGetCurrentDecoderInfoEx(
                context_id_list[list_index], &xconnection, &stream_type);

            /* Compare the service locator only if stream_type is STREAM_TYPE_LIVE
                or STREAM_TYPE_REVIEWBUFFER_PLAYBACK */
            if (stream_type == STREAM_TYPE_LIVE ||stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
            {
                switch(evt_loc->loc_type)
                {
                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
                case LOCATOR_TYPE_DVB_TS_EVENT:
                    service_ref.service_id          = evt_loc->loc.evt_ref.service_id;
                    service_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
                    service_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
                    break;

                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                case LOCATOR_TYPE_DVB_TS_SERVICE:
                    service_ref.service_id          = evt_loc->loc.srv_ref.service_id;
                    service_ref.transport_stream_id = evt_loc->loc.srv_ref.transport_stream_id;
                    service_ref.original_network_id = evt_loc->loc.srv_ref.original_network_id;
                    break;

                default:
                    break;
                }

                /* ULive00677442  if stream type is STREAM_TYPE_LIVE or STREAM_TYPE_REVIEWBUFFER_PLAYBACK
                    then only we need to query for the current decoder service locator,
                    This is the appropriate API to get current decoding service locator. */
                if (STREAMSTATE_GetCurrentLiveLocatorEx(context_id_list[list_index],
                        &service_loc) == XSTATUS_OK)
                {
                    if (APPBASE_CompareDVBServiceRef(&service_loc.loc.srv_ref,
                            &service_ref) == TRUE)
                    {
                        status = OK;
                        break;
                    }
                }
            }
        }
    }
    return status;
}

static STATUS PopulateGridSIDataListCache(_in_ ULONG tag, _in_ GRID_WINDOW_RESP *grid_resp,
    _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services)
{
    STATUS status  = ERROR;
    LOCATOR serv_locator = {0};
    GRID_QUERY *grid_query_data = NULL;
    EPG_SERVICE_INFO serv_info = {{0}};
    USHORT grd_idx = 0;
    UBYTE idx = 0;
    ULONG window_duration = 0;

    PNE_DECLARE_FUNCTION("PopulateGridSIDataListCache");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("PopulateGridSIDataListCache same_request[%d]",f_grid_cache_data.same_request));

    /* CQ: ULive01255483. Find and replace events in grid query for current service with PF events */
    if ((TRUE == IsMergeRequiredInPseudoPFCase()) && (f_grid_cache_data.same_request != TRUE)  &&
        (OK == ENGAPIDvbEimGetGridQueryDataThroughGridResponse(tag, &grid_query_data)))
    {
        if (TRUE == IsTunedServicePartOfSIQueryRequest(&(grid_query_data->service_list_data),
                                (USHORT)grid_resp->num_services, &idx, &serv_locator))
        {
            /* Assigning the window duration passed */
            window_duration = ((grid_query_data->filter_mask & DVB_EVENT_FILTER_DURATION_MASK) ==
                DVB_EVENT_FILTER_DURATION_MASK) ? grid_query_data->duration : 0;

            UpdateGridEventInfoWithPF(serv_locator, idx,
                grid_query_data->start_time, window_duration, grid_resp);
        }
    }

    for(grd_idx = 0; (grd_idx < *retrive_services) && (grd_idx < grid_resp->num_services); grd_idx++)
    {
        dvb_event_list[grd_idx].evt_ref_list_size = grid_resp->grid_resp_serv[grd_idx].no_of_events;
        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt = grid_resp->grid_resp_serv[grd_idx].p_grid_event;

        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.loc.srv_ref = grid_resp->grid_resp_serv[grd_idx].serv_ref;
        /* ULive01471507 - CLONE of 1469682: "Booking Failed" error on booking Reminders for any event on FTA Services */
        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&(dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc),&serv_info);
        if(status == OK)
        {
            dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.extra_info.cache_info.cache_type = serv_info.serv_locator.extra_info.cache_info.cache_type;
            dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.extra_info.cache_info.cache_index = serv_info.serv_locator.extra_info.cache_info.cache_index;
        }
    }

    if(grd_idx > 0)
    {
        *retrive_services = grid_resp->num_services;
        status = OK;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

static void InsertPFEventsIntoGridResposne(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,
        UBYTE curr_evt_index, UBYTE pf_ins_count, _in_ UBYTE max_events)
{
    UBYTE    pf_index = 0;
    UBYTE    n_events_to_shift = 0;

    if (grid_resp_serv->no_of_events + pf_ins_count >= max_events)
    {
        n_events_to_shift = grid_resp_serv->no_of_events - curr_evt_index - pf_ins_count;
    }
    else
    {
        n_events_to_shift = grid_resp_serv->no_of_events - curr_evt_index;
    }

    memmove(&(grid_resp_serv->p_grid_event[curr_evt_index+pf_ins_count]),
                    &(grid_resp_serv->p_grid_event[curr_evt_index]),
                    sizeof(GRID_EVENT_INFO) * n_events_to_shift);

    for (pf_index = 0; pf_index < pf_ins_count; pf_index++, curr_evt_index++)
    {
        grid_resp_serv->p_grid_event[curr_evt_index].event_crid_info = &f_pf_grid_event_info[pf_index].event_crid_info;
        grid_resp_serv->p_grid_event[curr_evt_index].start_date_time =  f_pf_grid_event_info[pf_index].start_date_time;
        grid_resp_serv->p_grid_event[curr_evt_index].event_duration =  f_pf_grid_event_info[pf_index].event_duration;
        grid_resp_serv->p_grid_event[curr_evt_index].event_id =  f_pf_grid_event_info[pf_index].event_id;
        grid_resp_serv->p_grid_event[curr_evt_index].price =  f_pf_grid_event_info[pf_index].price;
        grid_resp_serv->p_grid_event[curr_evt_index].private_data_len = f_pf_grid_event_info[pf_index].private_data_len;
        grid_resp_serv->p_grid_event[curr_evt_index].private_data_byte =  f_pf_grid_event_info[pf_index].private_data_byte;
        grid_resp_serv->p_grid_event[curr_evt_index].additional_info =  f_pf_grid_event_info[pf_index].additional_info;
        grid_resp_serv->p_grid_event[curr_evt_index].event_title =  f_pf_grid_event_info[pf_index].event_title;
        grid_resp_serv->p_grid_event[curr_evt_index].synopsis =  f_pf_grid_event_info[pf_index].synopsis;
        grid_resp_serv->p_grid_event[curr_evt_index].event_rating =  f_pf_grid_event_info[pf_index].event_rating;
        grid_resp_serv->p_grid_event[curr_evt_index].event_content =  f_pf_grid_event_info[pf_index].event_content;
        grid_resp_serv->p_grid_event[curr_evt_index].user_nibble =  f_pf_grid_event_info[pf_index].user_nibble;
        grid_resp_serv->p_grid_event[curr_evt_index].flag =  f_pf_grid_event_info[pf_index].flag;
    }
}

static UBYTE RemoveConflictingEventsFromGridResponse(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,_in_ UBYTE evt_index)

{
    NDS_TIME    ref_event_endtime = {0};
    NDS_TIME    grid_event_endtime = {0};
    LONG    event_duration = 0;
    UBYTE    event_count = 0;
    UBYTE    n_events_to_shift = 0;
    UBYTE    n_conflict_events = 0;

    ref_event_endtime =  grid_resp_serv->p_grid_event[evt_index].start_date_time;
    event_duration =  grid_resp_serv->p_grid_event[evt_index].event_duration;
    APIAddSecondsToNdsTime(&ref_event_endtime , event_duration);

    for(event_count = evt_index+1; event_count < grid_resp_serv->no_of_events; event_count++)
    {
        grid_event_endtime =  grid_resp_serv->p_grid_event[event_count].start_date_time;
        event_duration =  grid_resp_serv->p_grid_event[event_count].event_duration;
        APIAddSecondsToNdsTime(&grid_event_endtime , event_duration);

        if (APPBASE_TimeDiff(ref_event_endtime, grid_event_endtime) < 0)
        {
            break;
        }
    }
    n_conflict_events = event_count - evt_index - 1;
    /* Check if there were any conflicting events in Grid*/
    if (n_conflict_events > 0)
    {
        /* Remove the conflicting events */
        n_events_to_shift = grid_resp_serv->no_of_events - event_count;
        memmove(&(grid_resp_serv->p_grid_event[evt_index+1]),
                        &(grid_resp_serv->p_grid_event[event_count]),
                        sizeof(GRID_EVENT_INFO) * n_events_to_shift);
        /*  No need to reset duplicate events tail end of the grid,
             as grid_resp_serv->no_of_events updated properly! */
    }

    return n_conflict_events;
}

static BOOLEAN NeedPFEventBeInserted(_in_ GENRE_SCH_GRID_EVENT *pf_event,
                _in_ GRID_SERVICE_INFO *grid_resp_serv,  _in_ UBYTE reference_index, _in_ ULONG req_start_time)
{
    BOOLEAN    need_to_insert = FALSE;
    NDS_TIME    pf_event_start_time = {0};
    NDS_TIME    pf_event_end_time = {0};
    NDS_TIME    req_window_start_time = {0};

    pf_event_start_time.mjd = pf_event->event_start_day;
    pf_event_start_time.mutc = pf_event->event_start_time;

    pf_event_end_time = pf_event_start_time;
    APIAddSecondsToNdsTime(&pf_event_end_time, pf_event->event_duration);

    APIAnsiTimeTypeToNdsTime(&req_start_time, &req_window_start_time);

    /* Check if PF event end time falls in between Request Window Start time and
        Grid response event start time. If so, we need to insert this PF event. */

    if ((APPBASE_TimeDiff(req_window_start_time, pf_event_end_time) < 0) &&
        (APPBASE_TimeDiff(pf_event_end_time, grid_resp_serv->p_grid_event[reference_index].start_date_time) <= 0))
    {
        need_to_insert = TRUE;
    }

    return need_to_insert;
}


static STATUS OverwritePFEventOntoGridResposne(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index,
    _in_out_ GRID_SERVICE_INFO *grid_resp_serv, _in_ UBYTE reference_index, _in_ ULONG start_time,
    _in_ ULONG window_duration)
{
    STATUS    status = ERROR;
    GRID_MERGE_TYPE merge_type = MERGE_TYPE_EVENT_REF_NONE;
    GENRE_SCH_GRID_EVENT *pf_event = &evt_grid->evt_grid[pf_index].evt_grid_item;

    merge_type = (pf_event->event_id == grid_resp_serv->p_grid_event[reference_index].event_id)?
                                    MERGE_TYPE_EVENT_REF_BASED : MERGE_TYPE_EVENT_OVERLAP_BASED;
    status = PopulateGridEventInfoFromPF(pf_event->event_id, &evt_grid->evt_grid_serv_loc, merge_type,
                            start_time, window_duration,&(grid_resp_serv->p_grid_event[reference_index]));

    return status;
}

static void FillPFEventInfoToCache(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index)
{
    STATUS    status = ERROR;
    SCHEDULE_EVENT    schedule_evt = {{0}};
    LOCATOR    evt_loc = {0};
    GENRE_SCH_GRID_EVENT    *pf_event = &evt_grid->evt_grid[pf_index].evt_grid_item; /* Read carefully! :) */

    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    evt_loc.loc.evt_ref.event_id = pf_event->event_id;
    PopulateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), &(evt_loc.loc.evt_ref));
    status = GetDVBEventInfoAndCache(&evt_loc, &schedule_evt);
    FillPFGridEventInfo(&schedule_evt.evt_grid_item, &evt_loc, &f_pf_grid_event_info[pf_index]);
}

static STATUS GetDVBEitPFEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_synopsis)
{
    static UBYTE    pf_event_description[SYNOPSIS_MAX_SIZE] = {0};
    STATUS    status  = OK;
    BOOLEAN    is_same_locator = FALSE;

    ENGAPIAppBaseEqualLocator(&(f_pf_desc_event_locator), evt_loc, &is_same_locator);
    if(is_same_locator == FALSE)
    {
        status = APIPfEventDescription(&(evt_loc->loc.evt_ref), pf_event_description, SYNOPSIS_MAX_SIZE);
    }

    if(status == OK && !is_same_locator)
    {
        memcpy(&f_pf_desc_event_locator, evt_loc, sizeof(LOCATOR));
    }
    else if(status == ERROR)
    {
        memset(&f_pf_desc_event_locator, 0, sizeof(LOCATOR));
    }

    *pf_event_synopsis = &(pf_event_description[0]);

    return status;
}

static STATUS GetDVBEventInfoAndCache(_in_ LOCATOR *evt_loc, _in_out_ SCHEDULE_EVENT *evt_info)
{
    static SCHEDULE_EVENT event_general_info = {{0}};
    static UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
    STATUS status = ERROR;
    BOOLEAN is_equal = FALSE;

    PNE_DECLARE_FUNCTION("GetDVBEventInfoAndCache");
    PNE_LOG_FN_ENTRY();

    /* Note: The same kind of functionality is done in lps_dvbeim.c (getDVBEitPFInfo), so please
        ensure changes in this function and corresponding static function calls required in LPS or not */
    status = ENGAPIAppBaseEqualLocator(evt_loc, &f_evt_info_event_locator, &is_equal);
    PNE_LOG_INFO3(("GetDVBEventInfoAndCache: ENGAPIAppBaseEqualLocator: is_equal[%d] status[%d]", is_equal, status));

    if((status == OK) && (is_equal == FALSE))
    {
        status = ERROR;
        memset(event_title, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));
        memset(&event_general_info, 0, sizeof(SCHEDULE_EVENT));
        if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            (evt_info->evt_grid_item).event_name = NULL;
            status = ENGAPIDvbEimGetDVBEitPFInfo(evt_loc, evt_info);
            if(status != OK)
            {
                status = GetMHSIEventInfoByEventId(&(evt_loc->loc.evt_ref), (GENRE_SCH_GRID_EVENT *)evt_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            }
        }

        if(status == OK)
        {
            f_evt_info_event_locator = *evt_loc;
            event_general_info = *evt_info;
            APIStrnCpy(event_title, evt_info->evt_grid_item.event_name, EPGE_NV_MAX_EVENT_NAME_SIZE+1);
            event_general_info.evt_grid_item.event_name = event_title;
            PNE_LOG_INFO3(("GetDVBEventInfoAndCache: Event Name: [%s]", event_general_info.evt_grid_item.event_name));
        }
        else
        {
            memset(&f_evt_info_event_locator, 0, sizeof(LOCATOR));
        }
    }

    /* copy the data */
    if(status == OK)
    {
        *evt_info = event_general_info;
        PNE_LOG_INFO3(("GetDVBEventInfoAndCache: Name returned: [%s]", evt_info->evt_grid_item.event_name));
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

static STATUS GetDVBEitPFEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_name)
{
    static UBYTE    event_name[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
    STATUS    status = OK;
    BOOLEAN    is_same_locator = FALSE;

    PNE_DECLARE_FUNCTION("GetDVBEitPFEventName");
    PNE_LOG_FN_ENTRY();

    ENGAPIAppBaseEqualLocator(&(f_pf_name_event_locator), evt_loc, &is_same_locator);
    PNE_LOG_INFO3(("GetDVBEitPFEventName: ENGAPIAppBaseEqualLocator: is_equal[%d] status[%d]",
        is_same_locator, status));
    if(is_same_locator == FALSE)
    {
        memset(event_name, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE +1));
        status = APIPfEventName(&(evt_loc->loc.evt_ref), event_name, EPGE_NV_MAX_EVENT_NAME_SIZE +1);
        PNE_LOG_INFO3(("GetDVBEitPFEventName: event_name: [%s]", event_name));

        if(status == OK)
        {
            memcpy(&f_pf_name_event_locator, evt_loc, sizeof(LOCATOR));
        }
        else
        {
            memset(&f_pf_name_event_locator, 0, sizeof(LOCATOR));
        }
    }

    *pf_event_name = &(event_name[0]);

    return status;
}

static USHORT GetServiceTypeFromEventLocator(_in_ LOCATOR *evt_loc)
{
    LOCATOR    srv_loc = {0};
    DVB_SERVICE_INFO    service_info = {0};

    /* Note: The same kind of functionality is done in lps_dvbeim.c (getDVBEitPFInfo), so please
        ensure changes in this function and corresponding static function calls required in LPS or not */
    switch(evt_loc->loc_type)
    {
    case LOCATOR_TYPE_DVB_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        break;
    case LOCATOR_TYPE_DVB_REF_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
        break;
    case LOCATOR_TYPE_DVB_TS_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_TS_SERVICE;
        break;
    }
    srv_loc.loc.srv_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    srv_loc.loc.srv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    srv_loc.loc.srv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    ENGAPIDvbSimGetServiceInfo(&srv_loc, &service_info);

    return service_info.serv_type;
}

static STATUS CreateEventList(_in_out_ EVENT_LIST *evt_list)
{
    STATUS status = ERROR;
    USHORT evt_index = 0;
    USHORT num_items = 0;
    USHORT approx_num_item = 0;
    DVB_EVENT_FILTER *event_filter = NULL  ;
    GENRE_SCH_GRID_EVENT *sch_grid_item_address = NULL ;
    NDS_TIME temp_time;

    event_filter = &(evt_list->evt_list_filter);

    if(IsTunedService(&(evt_list->evt_svc_loc)) == OK)
    {
        status = GetEitPfEventFromCore(&f_evt_grid,&num_items, evt_list->evt_list_filter.start_time);
        if ( (num_items > 0) && (status != OK))
        {
            /***
                ULive00413834.
                The Present event is there but the Following
                event is not there.If the event list size is
                greater than 1 then the event list creation
                should not throw exception.
            */
            status = OK;
        }
        evt_index += num_items;
    }

    if(f_evt_grid.evt_num_in_grid_list >= evt_index)
    {
        approx_num_item = f_evt_grid.evt_num_in_grid_list - evt_index;
    }
    else
    {
        approx_num_item = 0;
        evt_index = f_evt_grid.evt_num_in_grid_list;
    }

    if(approx_num_item >= (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW))
    {
        num_items = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) - 1;
    }
    else
    {
        num_items = approx_num_item;
    }

    sch_grid_item_address = (GENRE_SCH_GRID_EVENT *)& ((f_evt_grid.evt_grid)->evt_grid_item);
    sch_grid_item_address +=evt_index;

    if( 0 < num_items )
    {
        if ( 0 < evt_index)
        {
            temp_time.mjd = sch_grid_item_address[evt_index-1].event_start_day;
            temp_time.mutc = sch_grid_item_address[evt_index-1].event_start_time;
            (void)AddSecondsToNdsTime(&temp_time, (LONG)sch_grid_item_address[evt_index-1].event_duration);
            sch_grid_item_address[evt_index].event_start_day = temp_time.mjd;
            sch_grid_item_address[evt_index].event_start_time = temp_time.mutc;
        }
        status = GetMHSIEventInfo(&(f_evt_grid.evt_grid_serv_loc.loc.srv_ref),
                                0,
                                (sch_grid_item_address + evt_index),
                                &num_items);
    }

    if(status == OK)
    {
        num_items += evt_index;
        f_evt_grid.evt_num_in_grid_list = num_items;
        evt_index = 0;
        status = FilterEventGridList(evt_list, &f_evt_grid, evt_index, &num_items);
        if(status == OK)
        {
            evt_list->valid_evt_list = TRUE;
            evt_list->evt_list_filter = f_evt_grid.evt_grid_filter;
            evt_list->evt_svc_loc = f_evt_grid.evt_grid_serv_loc;
            evt_list->evt_list.evt_ref_list_size = num_items;
        }
    }

    return status;
}

static STATUS GetMHSIEventInfo(SERVICE_REF *service_reference,
    UBYTE max_size, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *num_events)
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

    event_info = (MHSI_API_EVENT_INFO*)DP_Malloc(((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

    if(NULL != event_info)
    {
        output_event.elem.event_info = event_info;
        /* ULive01144387 - Series link icon is seen for events which is not a series event
            after tuning from series event service to non series event service */
        memset(event_info, 0, ((*num_events)* sizeof(MHSI_API_EVENT_INFO)));

        mhsi_status = MHSI_API_GetEventInformation( &input_criteria, &output_event);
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
        DP_Free(event_info);
    }
    return(status);
}

static void InitializeEventList( _in_out_ EVENT_LIST *event_list,
    _in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter, _in_ DVB_EVENT_REF evt_ref_list[])
{
    NDS_TIME nds_time = {0};

    f_evt_grid.evt_grid_serv_loc = event_list->evt_svc_loc = *serv_loc;
    f_evt_grid.evt_grid_filter = event_list->evt_list_filter = *evt_filter;

    APIAnsiTimeTypeToNdsTime(&(event_list->evt_list_filter.start_time), &nds_time);

    f_evt_grid.evt_grid = (SCHEDULE_EVENT *)&f_evt_grid_cache;

    if(serv_loc->loc_type == LOCATOR_TYPE_DVB_SERVICE)
    {
        memset(f_evt_grid_cache.evt_grid_item, 0,SYSTEM_MAX_NUM_DVB_EVENT_CACHE*sizeof(GENRE_SCH_GRID_EVENT));
        f_evt_grid.evt_grid_type = EVENT_GRID_TYPE_DVB_NORMAL;
        f_evt_grid.evt_grid->evt_grid_item.event_start_day = nds_time.mjd;
        f_evt_grid.evt_grid->evt_grid_item.event_start_time = nds_time.mutc;
    }

    f_evt_grid.evt_num_in_grid_list = (USHORT)f_evt_grid.evt_grid_filter.num_required_events;

    event_list->evt_list.evt_ref_list.dvb_evt_ref = evt_ref_list;
    event_list->evt_list.evt_ref_list_size = 0;
    event_list->valid_evt_list = FALSE;
}

/* Checks for the validity */
static BOOLEAN IsValidEventList(_in_ EVENT_LIST *event_list)
{
    BOOLEAN  ret = FALSE;

    if(event_list->valid_evt_list == TRUE)
    {
        ret = TRUE;
    }

    return ret;
}

/* Checks the equality of the filter */
static BOOLEAN IsEqualEventListFilter(_in_ DVB_EVENT_FILTER *filter_1,_in_ DVB_EVENT_FILTER *filter_2)
{
    BOOLEAN ret = TRUE;

    if(filter_1->start_time != filter_2->start_time )
    {
        if((filter_2->filter_mask & DVB_EVENT_FILTER_DURATION_MASK) ==
                   DVB_EVENT_FILTER_DURATION_MASK)
        {
            if(filter_1->duration != filter_2->duration)
            {
                ret = FALSE;
            }

        }
        else if((filter_2->filter_mask & DVB_EVENT_FILTER_NUM_EVENT_MASK) ==
                DVB_EVENT_FILTER_NUM_EVENT_MASK)
        {
            if(filter_2->num_required_events != filter_2->num_required_events)
            {
                ret = FALSE;
            }
        }

        if((filter_2->filter_mask & DVB_EVENT_FILTER_EVT_CATEGORY_MASK) ==
             DVB_EVENT_FILTER_EVT_CATEGORY_MASK)
        {
            if(filter_1->genre_type != filter_2->genre_type)
            {
                ret = FALSE;
            }
        }

        if(filter_2->filter_mask == DVB_EVENT_FILTER_NONE_MASK)
        {
            if(filter_2->num_required_events != filter_2->num_required_events)
            {
                ret = FALSE;
            }
        }
    }
    return ret;
}

/* Filters the Event grid */
static STATUS  FilterEventGridList(_in_out_ EVENT_LIST *evt_list, _in_out_ EVENT_GRID *evt_grid,
    _in_ USHORT grid_start_index, _in_out_ USHORT *num_element)
{
    STATUS status = ERROR;
    USHORT evt_index = 0;
    USHORT read_index = 0;
    USHORT filter_evt_genre = 0;
    UBYTE core_evt_genre = 0;
    GENRE_SCH_GRID_EVENT *sch_grid_item_address = NULL ;
    USHORT evt_genre_mask = 0;

    filter_evt_genre = evt_list->evt_list_filter.genre_type;
    evt_genre_mask = evt_list->evt_list_filter.genre_mask;

    if(evt_grid->evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)
    {
        for(evt_index = grid_start_index; read_index < *num_element; read_index++)
        {
            /* copy the event id data to the list */
            sch_grid_item_address = ((GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item)) + read_index;
            core_evt_genre = sch_grid_item_address->event_genre;

            if(MATCH_GENRE(filter_evt_genre, core_evt_genre, evt_genre_mask))
            {
                evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].event_id =
                    (&((evt_grid->evt_grid)->evt_grid_item))[read_index].event_id;

                PopulateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
                &(evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index]));

                evt_index++;
            }
        }
        status = OK;
    }
    *num_element = evt_index;
    return status;
}

static STATUS GetDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
{
    STATUS    status = ERROR;
    STATUS    Pfret = ERROR;
    NDS_TIME    Pftime  = {0};
    SERVICE_REF    ser_ref = {0};
    ULONG    Pfdur = 0;
    USHORT    Pfev_id = 0;
    USHORT    str_len = 0;
    BOOLEAN    is_pfsch = FALSE;
    UBYTE    Pfuser_nibbles = 0;
    UBYTE    Pfevent_content = 0;
    UBYTE    Pfevent_rating = 0;
    UBYTE    *evt_name = NULL;
    UBYTE    *evt_synopsis = NULL;

    ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    status = APIPfCommenceEventPFEnquiry();

    if(status == OK)
    {
        /* Present Event */
        APIPfEvent(&ser_ref, (UBYTE)0,&Pftime,&Pfdur,&Pfev_id);
        if(Pfev_id == evt_loc->loc.evt_ref.event_id)
        {
            is_pfsch = TRUE;
        }
        else
        {
            /* Following Event */
            Pftime.mjd = 0;
            Pftime.mutc = 0;
            Pfdur = 0;
            Pfev_id = 0;
            APIPfEvent(&ser_ref, (UBYTE)1,&Pftime,&Pfdur,&Pfev_id);

            if(Pfev_id == evt_loc->loc.evt_ref.event_id)
            {
                is_pfsch = TRUE;
            }
            else
            {
                is_pfsch = FALSE;
            }
        }

        if(is_pfsch)
        {
            evt_ext_info->event_duration = Pfdur;

            /* get event name */
            Pfret = GetDVBEitPFEventName(evt_loc, &evt_name);

            if(Pfret == OK)
            {
                APIStrCpy( evt_ext_info->event_title, (const UBYTE*)evt_name);
            }

            APIStrLen(evt_ext_info->event_title, &(str_len));
            evt_ext_info->event_title_length = (UBYTE)str_len;

            /* TODO:: Default Event Name will not be available in EiTPF*/
            evt_ext_info->default_event_title_length = 0;

            /* get event rating */
            status = APIPfEventRating(&(evt_loc->loc.evt_ref), &Pfevent_rating);
            evt_ext_info->event_rating = Pfevent_rating;

            /*  get event content */
            status = APIPfEventContent(&(evt_loc->loc.evt_ref), &Pfevent_content, &Pfuser_nibbles);

            evt_ext_info->event_content = Pfuser_nibbles;
            evt_ext_info->event_genre = Pfevent_content;

            /*get event description*/
            Pfret = GetDVBEitPFEventDescription(evt_loc, &evt_synopsis);

            if(Pfret == OK)
            {
                APIStrCpy( evt_ext_info->event_synopsis, (const UBYTE*)evt_synopsis);
            }

            APIStrLen(evt_ext_info->event_synopsis, &(str_len));
            evt_ext_info->event_synopsis_length = (UBYTE)str_len;

            if(Pfret == OK)
            {
                status = OK;
            }

            if (GetServiceTypeFromEventLocator(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
            {
                status = OK;
                /* Although event name is present the Core returns 0xDB15 = SECTION_UNAVAILABLE
                   for enquiries into APIEventRating or content. Music channels have no rating.
                   To get round this, for radio services (music or radio) so long as the event name
                   has been obtained set the status to OK so that the banner is drawn. */
            }
        }
        else
        {
            status = ERROR;
            PNE_LOG(("GetDVBExtendedEitPFInfo: Event not found in EITPF"));
        }

        APIPfFinishEventPFEnquiry();
    }

    return status;

}

static STATUS GetExtendedEventInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
{
    static EXTENDED_EVENT_INFO    event_extended_info = {0};
    static UBYTE    event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    static UBYTE    event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
    static UBYTE    default_event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};

    STATUS    status = ERROR;
    BOOLEAN    is_equal = FALSE;
    USHORT    len_1 = 0;
    USHORT    len_2 = 0;

    APIStrLen(event_title, &len_1);
    APIStrLen(event_synposis, &len_2);

    status = ENGAPIAppBaseEqualLocator(evt_loc, &f_ext_evt_info_event_locator, &is_equal);
    if((status == OK) && ( (is_equal == FALSE) || (len_1 <= 2) ||(len_2 <= 2)) )
    {
        memset(event_title, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));
        memset(event_synposis, 0, (SYNOPSIS_MAX_SIZE + 1));
        memset(&event_extended_info, 0, sizeof(EXTENDED_EVENT_INFO));
        memset(default_event_title, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));

        evt_ext_info->event_title = event_title;
        evt_ext_info->event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
        evt_ext_info->event_synopsis = event_synposis;
        evt_ext_info->event_synopsis_length = SYNOPSIS_MAX_SIZE;
        evt_ext_info->default_event_title = default_event_title;
        evt_ext_info->default_event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;

        if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            status = IsTunedService(evt_loc);
            if(status == OK)
            {
                status = GetDVBExtendedEitPFInfo(evt_loc, evt_ext_info);
            }

            if(status != OK)
            {
                status = DVBEIM_GetExtendedEventInfo(evt_loc, evt_ext_info);
            }
            PNE_LOG_INFO3(("GetExtendedEventInfo: default_event_title_length: %d evt_title[%s] status[0x%X]", evt_ext_info->default_event_title_length, evt_ext_info->default_event_title, status));
        }
        if(status == OK)
        {
            f_ext_evt_info_event_locator =  *evt_loc;
            event_extended_info = *evt_ext_info;
        }
        else
        {
            memset(&f_ext_evt_info_event_locator, 0, sizeof(LOCATOR));
        }
    }

    if(status == OK)
    {
        *evt_ext_info = event_extended_info;    /* copy the data */
    }

    return status;
}

static STATUS GetCurrentEventRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *event_ref)
{
    STATUS    status = ERROR;
    USHORT    event_id = 0;
    NDS_TIME    evt_time = {0};
    ULONG    duration = 0;
    NDS_TIME    curr_time = {0};
    ULONG    evt_start_time = 0;
    ULONG    evt_end_time = 0;
    ULONG    curr_ansi_time = 0;
    BOOLEAN    is_valid_eitpf = TRUE;
    STATUS    sys_time_status = ERROR;
    USHORT    eit_pf_tolerance_time = CLIENT_GetEitPFEventStartTimeTolerance();

    status = APIPfCommenceEventPFEnquiry();

    sys_time_status = APIGetUtcNdsCurrentTime(&curr_time);
    APINdsTimeToAnsiTimeType(&curr_time, &curr_ansi_time);

    status |= APIPfEvent(srv_ref, (UBYTE)0, &evt_time, &duration, &event_id);
    APIPfFinishEventPFEnquiry();

    if (status == OK)
    {
        APINdsTimeToAnsiTimeType(&evt_time, &evt_start_time);
        evt_end_time = evt_start_time + duration;
        evt_start_time = evt_start_time - eit_pf_tolerance_time;
        if ((sys_time_status == OK) && (!(evt_start_time <= curr_ansi_time && evt_end_time >= curr_ansi_time)))
        {
            is_valid_eitpf = FALSE;
        }
    }

    if (status != OK || is_valid_eitpf != TRUE)
    {
        status = GetCurrentEventReference(srv_ref, event_ref);
    }
    else
    {
        event_ref->event_id             = event_id;
        event_ref->service_id           = srv_ref->service_id;
        event_ref->transport_stream_id  = srv_ref->transport_stream_id;
        event_ref->original_network_id  = srv_ref->original_network_id;
    }

    return status;
}

static STATUS GetMHSIEpgInformation(SERVICE_REF *service_reference, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length)
{
    STATUS status = NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_EPG_INFO_BITS epg_info_input;
    MHSI_API_EVENT_OUTPUT output_event = {0};
    MHSI_API_EPG_INFO_BITS epg_info_bits;

    if((NULL != service_reference) && (NULL != epg_info))
    {
        epg_info_input.event_id = event_id;
        epg_info_input.service_ref.network_id = service_reference->original_network_id;
        epg_info_input.service_ref.service_id = service_reference->service_id;
        epg_info_input.service_ref.ts_id = service_reference->transport_stream_id;

        memset(&input_criteria, 0, sizeof(MHSI_API_EVENT_INPUT_CRITERIA));
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_EPG_INFO_BITS;
        input_criteria.criteria.epg_info_bits = &epg_info_input;

        output_event.elem.epg_info_bits = &epg_info_bits;

        mhsi_status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
        if (MHSI_API_STATUS_OK != mhsi_status)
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

    return (status);
}

static STATUS GetMHSIEventInfoByEventId(DVB_EVENT_REF *dvb_event_ref,
    GENRE_SCH_GRID_EVENT *event_info, UBYTE max_size)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria;
    MHSI_API_EVENT_INPUT_BY_EVENT_ID by_event_id;
    MHSI_API_EVENT_OUTPUT output_event;
    MHSI_API_EVENT_INFO* mhsi_event_info = NULL;
    STATUS status = NOT_OK;

    if((NULL != dvb_event_ref) && (NULL != event_info))
    {
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        input_criteria.criteria.by_event_id = &by_event_id;

        by_event_id.event_id = dvb_event_ref->event_id;
        by_event_id.service_ref.service_id = dvb_event_ref->service_id;
        by_event_id.service_ref.ts_id = dvb_event_ref->transport_stream_id;
        by_event_id.service_ref.network_id = dvb_event_ref->original_network_id;

        mhsi_event_info = (MHSI_API_EVENT_INFO*)DP_Malloc(sizeof(MHSI_API_EVENT_INFO));
        if(mhsi_event_info)
        {
            output_event.elem.event_info = mhsi_event_info;
            /* ULive01144387 - Series link icon is seen for events which is not a series event
               after tuning from series event service to non series event service */
            memset(mhsi_event_info, 0, sizeof(MHSI_API_EVENT_INFO));

            mhsi_status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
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
                    (void)CopyDvbStringToBuffer(event_info->event_name,(UBYTE*)(mhsi_event_info->event_name),
                            mhsi_event_info->event_name_length, max_size);
                }
                status = OK;
            }
            DP_Free(mhsi_event_info);
        }
    }

    return status;

}

