/******************************************************************************
*            Copyright (c) 2006         : NDS - News Digital Systems          *
*                                                                             *
*             P R O P R I E T A R Y         C O N F I D E N T I A L           *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Event Search Module                                 *
*  File Name           :  ExtEvtSearch.c                                      *
*  Author              :  Dipankar D                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with listing of Ext               *
*                         Events                                              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <string.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

/* XTV Module includes */
#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apigui.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appevent.h"
#include "appbase.h"
#include "corestubs.h"

/* AppEngine Includes */
#include "dvbsim.h"
#include "azlisting.h"
#include "dvbeim.h"
#include "parental.h"
#include "videoguard.h"
#include "extevtsearch.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "autofav.h"
#include "onsim.h"
#include "servicequery.h"
#include "applog.h"

/* macro to generalize HIDEF Logger macro */
#if (defined _DEBUG  || defined WIN32)
         #define EPGE_DBG(params)  EPGE_EXTEVTSEARCH_DBG(params)

#else
    #define EPGE_DBG(params)

#endif

/*
 * Assume events are 15 mins length (worst case),
 * required to calculate the approx number of events
 * to be asked to Core.
 */
#define APPROX_EVENT_DUR (900)

/************************************************************************/
/*        Default filter properties to get the the event list           */
/*        This are used locally by this file                            */
/************************************************************************/
#define DEFAULT_EVT_DURATION                (10 * 60 * 60)
#define DEFAULT_EVT_FILTER_MASK             (1)
#define DEFAULT_EVT_NUM_REQUIRED_EVENTS     (10)

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))

#define INVALID_REQUEST_HANDLE (0xFFFF)

#define MAX_TITLE_LENGTH ((EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT) * (EPGE_NV_MAX_EVENT_NAME_SIZE + 1))

static  UBYTE    event_title[MAX_TITLE_LENGTH];

static GENRE_SCH_GRID_LIST_EX
    f_cache_grid_list[EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT];

/* It holds the request handle value which is update on start and stop search */
static USHORT f_request_handle = INVALID_REQUEST_HANDLE;

#else /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

/* This is to check whether */
static SEARCH_FILTER f_search_filter;

static USHORT f_service_cnt;

static USHORT f_event_cnt;

#endif /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

/* It holds the box office movies list */
static SEARCH_ITEM_REF
    f_search_list[EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT];

/* It holds the box office movies list size */
static USHORT
    f_ex_evt_ref_list_size ;

/* To identify whether the search is requested for spacial kind of search or only event genre based search */
static UBYTE
    f_curr_search_type = SEARCH_TYPE_NONE;

static BOOLEAN
    has_more_event_in_queue = FALSE;

/* Local cache to application callback function */
static    eventSearchCallback
    f_event_search_handler     =     NULL;

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
static void
    InitializeEventName(GENRE_SCH_GRID_LIST_EX *p_grid_list);

/*Method starts advance search for requested search filter*/
static STATUS StartAdvanceSearch(_in_ SEARCH_FILTER *search_filter);

/*Method gets the service reference list*/
static STATUS GetServiceRefList(_in_ SEARCH_FILTER *search_filter,
    _in_out_ SERVICE_REF *srv_ref_list, _in_ ULONG *num_of_services);

/*Method initiate the search with Core.*/
static STATUS    SendQuery(_in_ SEARCH_FILTER *search_filter,
    _in_ SERVICE_REF *srv_ref_list, _in_ ULONG num_of_services);

/*This is a callback function which is registered with core on APIContentListRequest call*/
static void ContentListCallback(_in_ CONTENT_LIST_REQ_STATUS request_status,
    _in_ USHORT request_handle);

#else /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

/*Method to start the search.*/
static STATUS StartLegacySearch(_in_ SEARCH_FILTER *search_filter, _in_ BOOLEAN is_update);

/* It creates the event filter from Search Filter */
static STATUS
    CreateEventFilterFromExtEventFilter(SEARCH_FILTER *search_filter, DVB_EVENT_FILTER *event_filter);

/* Creates and cache the box office movies list */
static STATUS
    ProcessAndUpdateExtEventList(_in_ DVB_EVENT_LIST evt_list, _in_ LOCATOR *svc_loc,
        _in_ UBYTE epg_info_bits_mask, _in_out_ USHORT *window_number_events);

#ifndef ENABLE_IBSI_SUPPORT
/* Checkes whether the event is a box office event or not */
static BOOLEAN
    IsEventABoxOfficeEvent (_in_ LOCATOR *svc_loc, _in_ USHORT event_id, _in_ UBYTE epg_info_bits_mask);

static STATUS
    GetEventStartTime(_in_ ULONG svc_type, _in_ DVB_EVENT_REF *evt, _out_ ULONG *evt_start_time);
#endif

/* Routine for Bubble sort */
static void
    BubbleSort(void);
#endif /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

/************************* Functions exposed to EpgEngine ***************************/
STATUS
    ENGAPIExtEvtSearchRegisterEventSearchHandler(_in_ eventSearchCallback handler)
    {
        EPGE_ENTRY_DBG((" ENGAPIExtEvtSearchRegisterEventSearchHandler "));
        f_event_search_handler    =  handler;
        EPGE_EXIT_DBG((" ENGAPIExtEvtSearchRegisterEventSearchHandler "));

        return OK;
    }

STATUS
    ENGAPIExtEvtSearchStartSearch(_in_ SEARCH_FILTER *search_filter, _in_ BOOLEAN is_update)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG((" ENGAPIExtEvtSearchStartSearch "));

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
        status =StartAdvanceSearch(search_filter);
#else
        status = StartLegacySearch(search_filter, is_update);
#endif /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

        EPGE_DBG(("ENGAPIExtEvtSearchStartSearch status[%d]", status));
        EPGE_EXIT_DBG((" ENGAPIExtEvtSearchStartSearch "));
        return status;
    }

USHORT
    ENGAPIExtEvtSearchGetExtEventListCacheSize()
    {
        return f_ex_evt_ref_list_size;
    }

STATUS
    ENGAPIExtEvtSearchDestoryExtEventListCache()
    {
        EPGE_ENTRY_DBG((" ENGAPIExtEvtSearchDestoryExtEventListCache "));
        f_ex_evt_ref_list_size = 0;
        EPGE_EXIT_DBG((" ENGAPIExtEvtSearchDestoryExtEventListCache "));
        return OK;
    }

STATUS ENGAPIExtEvtSearchStopSearch()
{
#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
    STATUS status = ERROR;
#endif/*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

    EPGE_ENTRY_DBG((" ENGAPIExtEvtSearchStopSearch "));

    /* Reseting global varibale f_curr_search_type */
    f_curr_search_type = SEARCH_TYPE_NONE;

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
    if (f_request_handle != INVALID_REQUEST_HANDLE)
    {
        status = APICancelContentListRequest(f_request_handle);
        EPGE_DBG(("ENGAPIExtEvtSearchStopSearch : APICancelContentListRequest status[%d]", status));
        /* Reseting global varibale f_request_handle */
        f_request_handle = INVALID_REQUEST_HANDLE;
    }
#endif

    EPGE_EXIT_DBG((" ENGAPIExtEvtSearchStopSearch "));
    return OK;
}

STATUS
    ENGAPIExtEvtSearchGetExtEvent(_in_ USHORT event_index, _out_ LOCATOR *locator)
    {
        STATUS    status = ERROR ;

        EPGE_ENTRY_DBG((" ENGAPIExtEvtSearchGetExtEvent "));
        if(f_ex_evt_ref_list_size > 0)
        {
            locator->loc_type        = LOCATOR_TYPE_DVB_EVENT;

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
            locator->extra_info.cache_info.cache_type  = LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB;
            locator->extra_info.cache_info.cache_index = event_index;

            locator->loc.evt_ref.event_id
                            = f_cache_grid_list[event_index].event_id;
            locator->loc.evt_ref.service_id
                            = f_cache_grid_list[event_index].service_ref.service_id;
            locator->loc.evt_ref.transport_stream_id
                            = f_cache_grid_list[event_index].service_ref.transport_stream_id;
            locator->loc.evt_ref.original_network_id
                            = f_cache_grid_list[event_index].service_ref.original_network_id;
#else
            locator->loc.evt_ref    = f_search_list[event_index].dvb_event_ref;
#endif
            status = OK;
        }
        EPGE_EXIT_DBG((" ENGAPIExtEvtSearchGetExtEvent "));
        return status;
    }

BOOLEAN
    ENGAPIExtEvtSearchHasMoreEventInQueue()
    {
        return has_more_event_in_queue;
    }

STATUS
    ENGAPIExtEvtSearchGetEventInfo(_in_ LOCATOR *loc, _out_ SCHEDULE_EVENT *sch_event_info)
    {
        STATUS              status              = ERROR         ;

#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
        USHORT                evt_index            = 0             ;

        evt_index = (USHORT)loc->extra_info.cache_info.cache_index;
        if((evt_index < f_ex_evt_ref_list_size) && (sch_event_info != NULL))
        {
            sch_event_info->evt_grid_item.event_id = f_cache_grid_list[evt_index].event_id;
            sch_event_info->evt_grid_item.event_start_day = f_cache_grid_list[evt_index].event_start_day;
            sch_event_info->evt_grid_item.event_start_time = f_cache_grid_list[evt_index].event_start_time;
            sch_event_info->evt_grid_item.event_duration = f_cache_grid_list[evt_index].event_duration;
            sch_event_info->evt_grid_item.event_genre = f_cache_grid_list[evt_index].event_genre;
            sch_event_info->evt_grid_item.event_content = f_cache_grid_list[evt_index].event_content;
            sch_event_info->evt_grid_item.event_rating = f_cache_grid_list[evt_index].event_rating;
            sch_event_info->evt_grid_item.event_name = f_cache_grid_list[evt_index].event_name;

            EPGE_DBG(("ENGAPIExtEvtSearchGetEventInfo index %d event_id %d, day %u, time %u\n", evt_index,
                f_cache_grid_list[evt_index].event_id, f_cache_grid_list[evt_index].event_start_day,
                f_cache_grid_list[evt_index].event_start_time));
            status = OK;
        }
#endif
        return status;
    }

/************************* Internal functions to AppEngine ***************************/

/* Function to initialize unitialized global variables */
void
    EXTEVTSEARCH_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" EXTEVTSEARCH_InitGlobals "));

    memset( f_search_list, 0, EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT * sizeof(SEARCH_ITEM_REF));

    EPGE_EXIT_DBG((" EXTEVTSEARCH_InitGlobals "));
}

STATUS EXTEVTSEARCH_Handler(_in_ ULONG event,_in_ void *payload)
{
    UBYTE status = (UBYTE)ERROR;

    BOOLEAN notify = FALSE;
#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
    PL_GENRE_SEARCH_COMPLETE *status_payload = NULL;
#endif/*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

    EPGE_ENTRY_DBG((" EXTEVTSEARCH_Handler "));

    if(f_event_search_handler != NULL)
    {
        switch(event)
        {
            case AP_EV_MISC_EXT_SEARCH_RESULT_READY:
                if(f_curr_search_type != SEARCH_TYPE_NONE)
                {
                    status = OK;
                }
                notify = TRUE;
                break;

            case AP_EV_MISC_GENRE_SEARCH_COMPLETE_EVENT:
#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
                status_payload = (PL_GENRE_SEARCH_COMPLETE*)payload;
                if (status_payload != NULL)
                {
                    /*If cached request handle and search type is not invalid and none respectively
                    then only process the event, as these two values are been reseted in STOP search
                    so it means STOP search is not being called by EPG and they are still interested in
                    search notification which they had started*/
                    if ((f_request_handle != INVALID_REQUEST_HANDLE) &&
                        (f_request_handle == status_payload->request_handle) &&
                        (f_curr_search_type != SEARCH_TYPE_NONE))
                    {
                        status = status_payload->request_status.status;
                        if (status == ADV_SEARCH_STATUS_SUCCESS)
                        {
                            f_ex_evt_ref_list_size = status_payload->request_status.max_events;
                        }
                        else
                        {
                            /*If core notifies search status other than ADV_SEARCH_STATUS_SUCCESS
                            then Engine treats as a search failure(ADV_SEARCH_STATUS_FAILURE).*/
                            status = ADV_SEARCH_STATUS_FAILURE;
                        }
                        notify = TRUE;
                    }
                }
#endif /*((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/
                break;

            default :
                break;
        }
        EPGE_ERROR_DBG(("EXTEVTSEARCH_Handler : Notifying status = %d",status));

        if (notify == TRUE)
        {
            f_event_search_handler(status);
        }
    }
    else
    {
        EPGE_ERROR_DBG((" EXTEVTSEARCH_Handler : Callback Handler is invalid = %d",status));
    }

    EPGE_EXIT_DBG((" EXTEVTSEARCH_Handler "));
    return OK;
}

/*************************static functions***************************/
#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))
static void
    InitializeEventName(GENRE_SCH_GRID_LIST_EX *p_grid_list)
    {
        USHORT  title_length = 0;
        USHORT  evt_count = 0;

        memset(&(event_title[0]),0,MAX_TITLE_LENGTH);
        for(evt_count = 0; (evt_count < EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT); evt_count++)
        {
            ((GENRE_SCH_GRID_LIST_EX*)(p_grid_list + evt_count))->event_name = &(event_title[title_length]);
            ((GENRE_SCH_GRID_LIST_EX*)(p_grid_list + evt_count))->event_name_length = EPGE_NV_MAX_EVENT_NAME_SIZE;
            title_length += (EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
        }
    }

static STATUS StartAdvanceSearch(_in_ SEARCH_FILTER *search_filter)
{
    STATUS status = ERROR;
    SERVICE_REF *srv_ref_list = NULL;
    ULONG num_of_services = 0;

    EPGE_DBG(("StartAdvanceSearch : f_request_handle[%d]", f_request_handle));

    /*A new search will be started only when cached request handle and search type are invalid
    and none respectively. Both are updated on getting valid core status in SendQuery and are
    reseted after posting the self post event and on stop search call respectively.*/
    if ((f_request_handle == INVALID_REQUEST_HANDLE) && (f_curr_search_type == SEARCH_TYPE_NONE))
    {
        if(search_filter->table_type == SEARCH_TABLE_TYPE_BAT)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if(PROFILE_IsProfileModeActive() == TRUE)
            {
                num_of_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
            }
            else
#endif
            {
                num_of_services = EPGE_DVBSIM_MAX_NUM_SERVICES;
            }
        }
        else if(search_filter->table_type == SEARCH_TABLE_TYPE_FAVOURITES)
        {
            num_of_services = ENGAPIFavouritesGetListSize(search_filter->user_id, FAVOURITES_LIST);
        }
        srv_ref_list = (SERVICE_REF*)APIMalloc((size_t)(num_of_services * sizeof (SERVICE_REF)));

        if (srv_ref_list != NULL)
        {
            status = GetServiceRefList(search_filter, srv_ref_list, &num_of_services);
            if (status == OK)
            {
                status = SendQuery(search_filter, srv_ref_list, num_of_services);
            }
            APIFree(srv_ref_list);
        }
    }

    EPGE_DBG(("StartAdvanceSearch : status[%d]", status));
    return status;
}

static STATUS GetServiceRefList(_in_ SEARCH_FILTER *search_filter,
    _in_out_ SERVICE_REF *srv_ref_list, _in_ ULONG *num_of_services)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    DVB_SERVICE_LIST srv_list = {0};
#endif

    EPGE_DBG(("GetServiceRefList : num_of_services[%d]", *num_of_services));

    SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter(
        &(search_filter->dvb_service_filter), &epg_serv_filter);

    f_ex_evt_ref_list_size = 0;

    if(search_filter->table_type == SEARCH_TABLE_TYPE_BAT)
    {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        /*If profile servie list is supported for project then genre search
        should be done for profile services.*/
        if(PROFILE_IsProfileModeActive() == TRUE)
        {
            srv_list.serv_ref_list = srv_ref_list;
            status = PROFILE_GetServiceListForActiveProfile(&srv_list);
            *num_of_services = srv_list.serv_ref_list_size;
        }
        else
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */
        {
            status = DVBSIM_GetServiceRefList(&epg_serv_filter, srv_ref_list, num_of_services);
        }
    }
    else if(search_filter->table_type == SEARCH_TABLE_TYPE_FAVOURITES)
    {
        status = FAVOURITES_GetServiceRefList(search_filter->user_id,
            srv_ref_list, num_of_services);
    }

    EPGE_DBG(("GetServiceRefList : status[%d]", status));
    return status;
}

static STATUS SendQuery(_in_ SEARCH_FILTER *search_filter,
    _in_ SERVICE_REF *srv_ref_list, _in_ ULONG num_of_services)
{
    STATUS status = ERROR;
    ULONG ansi_time = 0;
    ULONG end_time = 0;
    UBYTE p_loc_title[] = {'\0'};
    USHORT request_handle = 0;
    NDS_TIME start_nds_time = {0};
    NDS_TIME end_nds_time = {0};
    USHORT include_sub_genre = OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2;

    memset(f_cache_grid_list, 0, (EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT * sizeof(GENRE_SCH_GRID_LIST_EX)));

    /* Do the name pointer initialization */
    InitializeEventName(&(f_cache_grid_list[0]));
    /* ULive00761885: [Oslo] Recorded events appear in all pages for event genre.
    As per API-API-075-On-Demand_Schedule_API, For a 'by time' first request as indicated by
    0 for loc_start_date_time, the located event shall be the earliest event that has an
    end_time > now. Include_current flag shall be ignored. Thus if EPG request for the event list
    corresponding to today's date, loc_start_date_time shall be passed as zero. */
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&ansi_time);
    if (ansi_time < search_filter->event_start_time)
    {
        /* EPG has requested for events starting some time later than current. */
        APIAnsiTimeTypeToNdsTime(&(search_filter->event_start_time), &start_nds_time);
    }
    if(((search_filter->window_filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) ==
        DVB_EVENT_FILTER_DURATION_MASK)
    {
        search_filter->window_number_of_events = EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT;
        end_time = search_filter->event_start_time + search_filter->window_duration;
        APIAnsiTimeTypeToNdsTime(&end_time, &end_nds_time);
    }

    /* Extended sub genre conversion had been already done in Native layer. Need to check the
     event genre condition, whether to filter based on sub-genre or only only based on event-genre.
    ULive00789889 - CLONE of 672965: [Porting to Main]CLONE of 653695: Inconsistency in
    Event genre information - Lots of events are missing wh ....*/
    if(search_filter->event_genre_condition == CHECK_EVENTGENRE_IGNORE_SUBGENRE)
    {
        include_sub_genre = 0; /* Exclude sub genre criteria from search query */
    }

    status = APIContentListRequest(&(f_cache_grid_list[0]),
        search_filter->window_number_of_events,
        (OOB_EI_GL_SORT_BY_TIME|include_sub_genre|OOB_EI_GL_INCLUDE_CURRENT),
        search_filter->event_genre, &start_nds_time, &end_nds_time, &(srv_ref_list[0]),
        srv_ref_list, num_of_services, p_loc_title, &request_handle,ContentListCallback);

    if (status == STATUS_ASYNCHRONOUS)
    {
        f_request_handle = request_handle;
        f_curr_search_type = search_filter->search_type;
        status = OK;
        EPGE_DBG(("SendQuery : Updated : f_request_handle[%d] f_curr_search_type[%d] ",
            f_request_handle, f_curr_search_type));
    }
    else
    {
        /*APIContentListRequest API returns the status as STATUS_ASYNCHRONOUS,INVALID_PARAMETER
        and NOT_OK so to throw  proper exception to application changing the status to ERROR
        in invalid cases*/
        status = ERROR;
    }

    EPGE_DBG(("SendQuery : status[%d]", status));
    return status;
}

static void ContentListCallback(_in_ CONTENT_LIST_REQ_STATUS request_status,
    _in_ USHORT request_handle)
{
    PL_GENRE_SEARCH_COMPLETE payload = {{0}, 0};

    EPGE_DBG(("ContentListCallback: max_events [%d] status [%d] request_handle [%d]",
        request_status.max_events, request_status.status, request_handle));

    payload.request_status.max_events = request_status.max_events;
    payload.request_status.status = request_status.status;
    payload.request_handle = request_handle;

    APISendSelfEvent(AP_EV_MISC_GENRE_SEARCH_COMPLETE_EVENT, &payload, sizeof(payload));

}

#else /*#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

static STATUS StartLegacySearch(_in_ SEARCH_FILTER *search_filter, _in_ BOOLEAN is_update)
{
    STATUS status = ERROR ;
    USHORT window_number_events = 0;
    LOCATOR serv_loc = {0};
    DVB_EVENT_FILTER evt_filter = {0};
    DVB_EVENT_LIST evt_list = {{{{0}}}};
    SERVICE_TYPE svc_type = 0;
    PL_AZ_DATA_AVAILABLE payload = {0};
    USHORT max_fav = 0;
    DVB_SERVICE_LIST srv_list = {0};

#ifdef ENABLE_IBSI_SUPPORT
    GRID_SI_QUERY_REQUEST_FILTER grid_request_filter = {{0}};
    SI_QUERY_RESPONSE query_response = {0};
    DVB_SERVICE_LOCATOR grid_srv_loc = {{0}};
    USHORT retrive_services = 1;
#endif

    EPGE_DBG((" StartLegacySearch "));

    if( f_curr_search_type == SEARCH_TYPE_NONE || is_update )
    {
        /* Duration mask and max event mask are mutually exclusive.
        * So we need to set the max event value from memcfg.h file, while
        * mask is set as DURATION
        */
        if ((search_filter->window_filter_mask & DVB_EVENT_FILTER_DURATION_MASK)
            == DVB_EVENT_FILTER_DURATION_MASK)
        {
            search_filter->window_number_of_events = EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT;
        }

        has_more_event_in_queue = FALSE;
        window_number_events = search_filter->window_number_of_events;

        if(is_update)
        {
            *search_filter = f_search_filter;
        }
        else
        {
            f_ex_evt_ref_list_size = 0;
            f_service_cnt = 0;
            f_event_cnt = 0;
            f_search_filter = *search_filter;
        }

        if(search_filter->table_type == SEARCH_TABLE_TYPE_BAT)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            /*If profile servie list is supported for project then genry search should be done for profile services.*/
            if(PROFILE_IsProfileModeActive() == TRUE)
            {
                srv_list.serv_ref_list  =  (DVB_SERVICE_REF*)APIMalloc((size_t)(EPGE_NV_MAX_NUM_PROFILE_SERVICES * sizeof (DVB_SERVICE_REF)));
                if( srv_list.serv_ref_list != NULL )
                {
                    srv_list.serv_ref_list_size = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
                    status = PROFILE_GetServiceListForActiveProfile(&srv_list);
                }
            }
            else
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */
            {
                EPGE_DBG(("StartLegacySearch filter_mask [0x%x]", search_filter->dvb_service_filter.filter_mask));
                status = ENGAPIDvbSimGetServiceListCache(&(search_filter->dvb_service_filter), &srv_list);
            }
        }
        else if(search_filter->table_type == SEARCH_TABLE_TYPE_FAVOURITES)
        {
            max_fav = ENGAPIFavouritesGetListSize(search_filter->user_id, FAVOURITES_LIST);
            srv_list.serv_ref_list  =  (DVB_SERVICE_REF*)APIMalloc((size_t)(max_fav * sizeof (DVB_SERVICE_REF)));
            if( srv_list.serv_ref_list != NULL )
            {
                status = ENGAPIFavouritesGetServiceListCache(search_filter->user_id, &srv_list, max_fav);
            }
        }

        if(status == OK)
        {
            f_curr_search_type = search_filter->search_type;
            EPGE_DBG(("Current Search type is changed to [%d]",f_curr_search_type));

            CreateEventFilterFromExtEventFilter(search_filter, &evt_filter);

            for(; (f_service_cnt<srv_list.serv_ref_list_size) && window_number_events; f_service_cnt++)
            {
                serv_loc.loc.srv_ref = srv_list.serv_ref_list[f_service_cnt].serv_ref;

                ENGAPIDvbSimGetServiceType(&serv_loc, &svc_type);

                switch(svc_type)
                {
                    case SRVC_TYPE_NVOD_REFERENCE:
                    serv_loc.loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
                    break;

                    case SRVC_TYPE_NVOD_TIME_SHIFT:
                    serv_loc.loc_type = LOCATOR_TYPE_DVB_TS_SERVICE;
                    break;

                    default:
                    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    break;
                }

#ifdef ENABLE_IBSI_SUPPORT
                /* This change is to enhance showcase listing by using below GRID API's to fetch details from IBSI
                   schema with minimum iterations/call to MHSI/IBSI */
                grid_srv_loc.service_locator = serv_loc;
                grid_request_filter.service_loc_list.loc_list =  &grid_srv_loc;
                grid_request_filter.service_loc_list.loc_list_size = 1;             /* Query for event list per service */
                grid_request_filter.service_list_data.list_id = 0xFF;               /* To avoid IsPFMergeRequired */
                grid_request_filter.request_filter_type = SI_QUERY_TYPE_GRID;
                grid_request_filter.evt_filter = evt_filter;

                status = ENGAPIDvbEimSendGridSIQueryRequest(&grid_request_filter,&query_response);

                if(status == OK)
                {
                    status = ENGAPIDvbEimCreateGridSiDataListCache(query_response.resp_tag, &evt_list, &retrive_services);
                }

                if(status == OK)
                {
                    status = ENGAPIDvbEimDestroyGridSiDataListCache(query_response.resp_tag);
                }
#else
                status = ENGAPIDvbEimGetEventListCache(&serv_loc, &evt_filter, &evt_list);
#endif

                if(status == OK)
                {
                    status = ProcessAndUpdateExtEventList(evt_list, &serv_loc,
                    search_filter->epg_info_bit, &window_number_events);
                    ENGAPIDvbEimDestroyEventListCache(&serv_loc, &evt_filter);
                    if(!has_more_event_in_queue)
                    {
                        f_event_cnt = 0;
                        EPGE_DBG(("StartLegacySearch f_event_cnt [%d]",f_event_cnt));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("\n Invalid EventList cache [%d]",status));
                }
            }

            if(f_ex_evt_ref_list_size > 0)
            {
                BubbleSort();
                status = OK;
                f_search_filter = *search_filter;
            }
            else
            {
                f_curr_search_type = SEARCH_TYPE_NONE;
                EPGE_ERROR_DBG(("Invalid Search type f_curr_search_type [%d]",f_curr_search_type));
            }

            if(!is_update)
            {
                APISendSelfEvent(AP_EV_MISC_EXT_SEARCH_RESULT_READY, &payload, sizeof(payload));
            }
        }
    }
    else
    {
        status = AZ_SEARCH_IN_PROGRESS;
        EPGE_DBG(("StartLegacySearch  status [%d]",status));
    }
    if(search_filter->table_type == SEARCH_TABLE_TYPE_FAVOURITES)
    {
        if (srv_list.serv_ref_list != NULL)
        {
            APIFree(srv_list.serv_ref_list);
        }
    }
    else if (search_filter->table_type == SEARCH_TABLE_TYPE_BAT)
    {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if ((PROFILE_IsProfileModeActive() == TRUE) && (srv_list.serv_ref_list != NULL))
        {
            APIFree(srv_list.serv_ref_list);
        }
#endif
    }
    EPGE_DBG((" StartLegacySearch : returned : status [%d]", status));
    return status;
}

#ifndef ENABLE_IBSI_SUPPORT
static BOOLEAN
    IsEventABoxOfficeEvent (LOCATOR *svc_loc,USHORT event_id, UBYTE epg_info_bits_mask)
    {
        UBYTE   epg_info_bits = 0;
        STATUS  status = ERROR;
        BOOLEAN is_a_box_office_event = FALSE;

        status = APIGetSchEpgInformation (svc_loc->loc.srv_ref, event_id, &epg_info_bits, MAX_NUM_EPG_INFO_BYTES);
        EPGE_DBG(("IsEventABoxOfficeEvent::APIGetSchEpgInformation() status = %d",status));
        if ((status == OK) && ((epg_info_bits & epg_info_bits_mask) == epg_info_bits_mask))
        {
            is_a_box_office_event = TRUE;
        }

        return is_a_box_office_event;
    }
#endif

#ifdef ENABLE_IBSI_SUPPORT
static void populateDVBEventRefFromServiceRef(
                    _in_    SERVICE_REF *   srv_ref,
                    _out_   DVB_EVENT_REF * evt_ref)
{
    evt_ref->original_network_id = srv_ref->original_network_id;
    evt_ref->transport_stream_id = srv_ref->transport_stream_id;
    evt_ref->service_id = srv_ref->service_id;
}
#endif

static STATUS
    ProcessAndUpdateExtEventList(_in_ DVB_EVENT_LIST evt_list, _in_ LOCATOR *serv_loc,
                        _in_ UBYTE epg_info_bits_mask, _in_out_ USHORT *window_number_events)
    {
        STATUS status = ERROR;
        DVB_EVENT_REF evt_ref = {0};
        USHORT current_evt_index = 0;

#ifdef ENABLE_IBSI_SUPPORT
        GRID_EVENT_INFO grid_event_info = {0};
#endif

        if(evt_list.evt_ref_list_size > 0 && f_curr_search_type != SEARCH_TYPE_NONE)
        {
            /* Start storing the events from where the previous search results stored */
            current_evt_index = f_ex_evt_ref_list_size;

            if(f_curr_search_type == SEARCH_TYPE_EPG_INFO)     /*   This is for spacial searching like Box Office Movies etc     */
            {
                for(; f_event_cnt<evt_list.evt_ref_list_size; f_event_cnt++)
                {
#ifdef ENABLE_IBSI_SUPPORT
                    grid_event_info = evt_list.evt_ref_list.dvb_grid_evt.dvb_evt[f_event_cnt];
                    if((*(grid_event_info.additional_info) & epg_info_bits_mask) == epg_info_bits_mask)
#else
                    evt_ref = evt_list.evt_ref_list.dvb_evt_ref[f_event_cnt];
                    if(IsEventABoxOfficeEvent(serv_loc, evt_ref.event_id, epg_info_bits_mask))
#endif
                    {
                        if(current_evt_index < EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT)
                        {
                            if(*window_number_events != 0)
                            {
#ifdef ENABLE_IBSI_SUPPORT
                                APINdsTimeToAnsiTimeType(&(grid_event_info.start_date_time), &(f_search_list[current_evt_index].event_start_time));
                                evt_ref.event_id = grid_event_info.event_id;
                                populateDVBEventRefFromServiceRef(&(serv_loc->loc.srv_ref), &evt_ref);
#else
                                GetEventStartTime(serv_loc->loc_type, &evt_ref, &(f_search_list[current_evt_index].event_start_time));
#endif
                                memcpy( &(f_search_list[current_evt_index].dvb_event_ref), &evt_ref, sizeof(DVB_EVENT_REF));

                                current_evt_index ++;
                                --*window_number_events;
                            }
                            else
                            {
                                has_more_event_in_queue = TRUE;
                                break;
                            }
                        }
                        else
                        {
                            break;
                        }
                    }
                }
            }
            else    /*    This is only for event Genre based search  */
            {
                for( ; ((f_event_cnt < evt_list.evt_ref_list_size) &&
                    (current_evt_index < EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT)); f_event_cnt++)
                {
                    if(*window_number_events != 0)
                    {
#ifdef ENABLE_IBSI_SUPPORT
                        grid_event_info = evt_list.evt_ref_list.dvb_grid_evt.dvb_evt[f_event_cnt];
                        APINdsTimeToAnsiTimeType(&(grid_event_info.start_date_time), &(f_search_list[current_evt_index].event_start_time));
                        evt_ref.event_id = grid_event_info.event_id;
                        populateDVBEventRefFromServiceRef(&(serv_loc->loc.srv_ref), &evt_ref);
#else
                        evt_ref = evt_list.evt_ref_list.dvb_evt_ref[f_event_cnt];
                        GetEventStartTime(serv_loc->loc_type, &evt_ref, &(f_search_list[current_evt_index].event_start_time));
#endif
                        memcpy( &(f_search_list[current_evt_index].dvb_event_ref), &evt_ref, sizeof(DVB_EVENT_REF));

                        current_evt_index ++;
                        --*window_number_events;
                    }
                    else
                    {
                        has_more_event_in_queue = TRUE;
                        break;
                    }
                }
            }
            f_ex_evt_ref_list_size = current_evt_index;
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("\n Event list size and search type are invalid"));
        }

        return status;
    }

static STATUS
    CreateEventFilterFromExtEventFilter(SEARCH_FILTER *search_filter, DVB_EVENT_FILTER *event_filter)
    {
        event_filter->genre_type            = search_filter->event_genre;
        event_filter->start_time            = search_filter->event_start_time;
        event_filter->duration              = search_filter->window_duration;
        event_filter->filter_mask           = search_filter->window_filter_mask;
        event_filter->num_required_events   = search_filter->window_number_of_events;
        event_filter->genre_mask            = search_filter->genre_mask;

        return OK;
    }

static void BubbleSort()
{
    USHORT          pass                = 0;
    USHORT          sort_index          = 0;
    BOOLEAN         is_sorted           = TRUE;
    SEARCH_ITEM_REF temp_search_item    = {{0},0};

    if(f_ex_evt_ref_list_size <= EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT)
    {
        for(pass = 0; pass < (f_ex_evt_ref_list_size - 1); pass++)
        {
            for(sort_index = 0; sort_index < ((f_ex_evt_ref_list_size - 1) - pass); sort_index++)
            {
                if(f_search_list[sort_index].event_start_time > f_search_list[sort_index+1].event_start_time)
                {
                    temp_search_item       = f_search_list[sort_index];
                    f_search_list[sort_index]   = f_search_list[sort_index+1];
                    f_search_list[sort_index+1] = temp_search_item;
                    is_sorted = FALSE;
                }
            }
            if(is_sorted)
            {
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("BubbleSort() list size: %u greater than EPGE_EXTEVTSEARCH_MAX_SEARCH_EVENT", f_ex_evt_ref_list_size));
    }
}

#ifndef ENABLE_IBSI_SUPPORT
static STATUS
    GetEventStartTime(_in_ ULONG svc_type, _in_ DVB_EVENT_REF *dvb_evt_ref, _out_ ULONG *evt_start_time)
    {
        STATUS status = ERROR;
        LOCATOR loc = {0};
        SCHEDULE_EVENT evt_info = {{0}};
        NDS_TIME nds_time = {0};

        switch(svc_type)
        {
            case LOCATOR_TYPE_DVB_REF_SERVICE:
                loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
                break;
            case LOCATOR_TYPE_DVB_TS_SERVICE:
                loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
                break;
            default:
                loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
                break;
        }

        loc.loc.evt_ref.event_id            = dvb_evt_ref->event_id;
        loc.loc.evt_ref.original_network_id = dvb_evt_ref->original_network_id;
        loc.loc.evt_ref.service_id          = dvb_evt_ref->service_id;
        loc.loc.evt_ref.transport_stream_id = dvb_evt_ref->transport_stream_id;

        status = ENGAPIDvbEimGetEventInfo(&loc, &evt_info);

        if(status == OK)
        {
            nds_time.mjd = evt_info.evt_grid_item.event_start_day;
            nds_time.mutc = evt_info.evt_grid_item.event_start_time;
            APINdsTimeToAnsiTimeType(&nds_time, evt_start_time);
        }
        else
        {
            EPGE_ERROR_DBG(("\n Invalid event information is Retrieved"));
        }

        return status;
    }
#endif

#endif /*#if ((defined FEATURE_IPTV) || (defined FEATURE_HYBRID_SERVICE_LIST))*/

