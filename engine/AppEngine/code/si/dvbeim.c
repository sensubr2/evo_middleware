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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Event Module                                     *
*  File Name           :  DVBEIM.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.38  $$Author:   dipankard  $$Date:   Jul 20 2007 10:32:48  $*
*                                                                             *
******************************************************************************/
#include <time.h>
#include "string.h"

/* API includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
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
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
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

/* For Logger */
#include "applog.h"

UBYTE g_dvbeim_ext_evt_desc[MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL] = {0};

/* generalization of debug macro for this file specific macro */
#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_DVBEIM_DBG(params)
#else
    #define EPGE_DBG(params)

#endif


/*********************************************/
/*****          local Definition        ******/
/*********************************************/
#define SINGLE  (1)

#define INVALID_REQUEST_HANDLE (0xFFFFFFFF)

#define MAX_META_DATA_SUPPORTED_SERVICE  (1)

#define MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE (1)

#define MAX_META_DATA_SUPPORTED_EVENT  (MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE * MAX_META_DATA_SUPPORTED_SERVICE)

#define ENG_MAX_SYNOPSIS_LEN (MAX_META_DATA_SUPPORTED_EVENT * MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL)

/* For the event belongs to pure satellite service engine gets extended synopsis synchronously and
request made by JEPG is Async hence creating own request handle to give response in asynchronously */
#define ENGINE_REQUEST_HANDLE 0xFFFFFFF7

#ifdef EVENT_CACHE_SUPPORTED
    #define MAX_GRID_ROW            (8)
#else
    #define MAX_GRID_ROW            (1)
#endif


typedef enum
    _EVENT_GRID_TYPE
    {
        EVENT_GRID_TYPE_DVB_NORMAL  = 0,
        EVENT_GRID_TYPE_DVB_REF     = 1,
        EVENT_GRID_TYPE_DVB_TS      = 2
    }EVENT_GRID_TYPE;

typedef enum
    _GRID_MERGE_TYPE
    {
        MERGE_TYPE_EVENT_REF_NONE = 0,
        MERGE_TYPE_EVENT_REF_BASED = 1,
        MERGE_TYPE_EVENT_OVERLAP_BASED = 2,
        MERGE_TYPE_EMPTY_SCHEDULE = 3
    }GRID_MERGE_TYPE;

typedef struct
    _EVENT_GRID
    {
        EVENT_GRID_TYPE     evt_grid_type           ;
        LOCATOR             evt_grid_serv_loc       ;
        DVB_EVENT_FILTER    evt_grid_filter         ;
        SCHEDULE_EVENT      *evt_grid               ;
        USHORT              evt_num_in_grid_list    ;
    } EVENT_GRID ;

typedef struct
    _EVENT_LIST
    {
        LOCATOR             evt_svc_loc             ;
        DVB_EVENT_FILTER    evt_list_filter         ;
        DVB_EVENT_LIST      evt_list                ;
        BOOLEAN             valid_evt_list          ;
    } EVENT_LIST ;

typedef union
    _EVENT_GRID_CACHE
    {
        GRID_EVENT_INFO         evt_grid[SYSTEM_MAX_NUM_DVB_EVENT_CACHE]                ;
        GENRE_SCH_GRID_EVENT    evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE]           ;
        NVOD_GENRE_REF_EVENT    nvod_evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE]      ;
        NVOD_TIME_SHIFT_EVENT   nvod_ts_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE]       ;
    } EVENT_GRID_CACHE;

typedef struct
    _DVB_CURRENT_EVENT
    {
        DVB_EVENT_REF   event_ref;
        BOOLEAN         is_valid;
    } DVB_CURRENT_EVENT;

typedef struct
    _GRID_CACHE_DATA
    {
        BOOLEAN             same_request    ;
        GRID_WINDOW_RESP    grid_window_resp;
    }GRID_CACHE_DATA;

#ifdef EVENT_CACHE_SUPPORTED

typedef struct
    _GRID_CACHE
    {
        LOCATOR             svc_loc         ;
        SCHEDULE_EVENT      *event_grid_cache;
    }GRID_CACHE;

typedef struct
    _WINDOW_EVENT_LIST
    {
        GRID_CACHE  grid_cache_list[MAX_GRID_ROW]   ;
        USHORT      grid_cache_index                ;
    }WINDOW_EVENT_LIST;

static WINDOW_EVENT_LIST
    f_window_event_list = {{{{0}}},0};

#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

#define MAX_GRID_QUERY_SUPPORTED     5

/* Array holds the EPG service list query info which is part GRDI SI Event data query */
static GRID_QUERY f_grid_query_array[MAX_GRID_QUERY_SUPPORTED];

#endif /* End FEATURE_OPTIMIZED_SERVICE_LIST */

typedef struct _EV_PROPERTY
{
    EVENT_PROPERTY_SERVICE service_list[MAX_META_DATA_SUPPORTED_SERVICE];
    EVENT_PROPERTY_LIST event_list[MAX_META_DATA_SUPPORTED_EVENT];
    EVENT_PROPERTY event_property_list[MAX_META_DATA_SUPPORTED_EVENT * MAX_META_DATA_SUPPORTED_EVENT_PROPRETY];
    EVENT_STRING_PROPERTY event_str_property[MAX_META_DATA_SUPPORTED_EVENT];
    UBYTE event_synopsis[ENG_MAX_SYNOPSIS_LEN];
}EV_PROPERTY;

typedef struct _SI_METADATA_EVENT_RESPONSE_PL
{
    EVENT_PROPERTY_RESPONSE response;
    ULONG request_handle;
}SI_METADATA_EVENT_RESPONSE_PL;

typedef struct tag_pf_grid_event_info
{
    CRID_INFO   event_crid_info; /* Will not be available for PF */
    NDS_TIME    start_date_time;
    ULONG       event_duration;
    USHORT      event_id;
    USHORT      price;
    USHORT      private_data_len;
    UBYTE       private_data_byte[1]; /* Will not be available for PF */
    UBYTE       additional_info[1];   /* Will not be available for PF */
    UBYTE       event_title[EPGE_NV_MAX_EVENT_NAME_SIZE];
    UBYTE       synopsis[SYNOPSIS_MAX_SIZE];
    UBYTE       event_rating;
    UBYTE       event_content;
    UBYTE       user_nibble;
    UBYTE       flag;               /* synopsis_included , is_ippv , is_oppv , reserved */
}PF_GRID_EVENT_INFO;
#define ILLEGAL_SERIES_ID       (0)
#define PRESENT_FOLLOWING       (2)

/*******local variables*******/

/* It holds the current service list table entry */
static DVB_EVENT_REF
    f_evt_ref_list[SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW];

static EVENT_GRID_CACHE
    f_evt_grid_cache;

static EVENT_LIST
    f_evt_list;

static EVENT_GRID
    f_evt_grid              = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};

/****************** Windowing API ******************/

static GRID_SERVICE_INFO
    f_ext_evt_grid[EPGE_MAX_GRID_SERVICES];

static GRID_CACHE_DATA
    f_grid_cache_data = {FALSE, {0}};

static  UBYTE
    f_event_title[EPGE_MAX_TITLE_LENGTH];

static  UBYTE
    f_event_synposis[EPGE_MAX_SYNOPSIS_LENGTH];

static CRID_INFO
    f_event_crid_info[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];

static  UBYTE
    f_event_epg_info_bits[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];

static EVENT_PROPERTY
    f_event_property[SYSTEM_MAX_NUM_DVB_EVENT_CACHE*EPGE_MAX_EVENT_PROPERTY] = {{(EVENT_PROPERTY_TYPE)0,{0}}};

static PF_GRID_EVENT_INFO f_pf_grid_event_info[PRESENT_FOLLOWING];
/*************************************************/

static DVB_CURRENT_EVENT
    f_current_event_ref;

/***************static variable for Event property response*****/
static EV_PROPERTY f_ev_property;

static SI_METADATA_EVENT_RESPONSE_PL f_si_md_evt_response;

static MetadataEventPropertyClbkHandler f_notify_si_md_response;

#ifdef FEATURE_EVENT_REPEAT_INFO
static DVB_EVENT_REPEAT_INFO_LIST
    f_event_repeat_info_list;
#endif /*FEATURE_EVENT_REPEAT_INFO*/

/* These static variables are moved to file level from the function level, as
 * these values should be reset while changing the box language. By resetting the
 * locator, This will avoid the junk value cache after the box language change.
 */
static LOCATOR  f_pf_name_event_locator         = {0};
static LOCATOR  f_pf_desc_event_locator         = {0};
static LOCATOR  f_ext_evt_info_event_locator    = {0};
static LOCATOR  f_evt_info_event_locator        = {0};

static STATUS
    GetCurrentEventRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *event_ref);

static STATUS
    initializeEventInfoForGrid(void);

static STATUS
    createEventList(_in_out_ EVENT_LIST *evt_list);

static STATUS
    getExtendedEventInfo(_in_ LOCATOR *evt_loc,
        _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);

static STATUS
    getDVBEventInfo(_in_ LOCATOR *evt_loc,
        _in_out_ SCHEDULE_EVENT *evt_info);

static BOOLEAN
    IsValidEventList(_in_ EVENT_LIST *event_list);

static BOOLEAN
    IsEqualEventListFilter(_in_ DVB_EVENT_FILTER *filter_1,
        _in_ DVB_EVENT_FILTER *filter_2);

static void
    InitializeEventList(_in_out_ EVENT_LIST *event_list,
        _in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter,
        _in_ DVB_EVENT_REF evt_ref_list[]);

static STATUS
    initGridWindowForCore(_in_out_ GRID_SERVICE_INFO *event_grid,
            _in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter,
            _out_ GRID_WINDOW_RESP**grid_window_resp,
            _out_ GRID_WINDOW_REQ *grid_window_req);

static void
    DestroyEventList(_in_out_ EVENT_LIST *evt_list);

static STATUS
    getEventServiceGroupFromCore(_in_out_ EVENT_GRID *evt_grid,
        _in_ USHORT grid_start_index, _in_out_ USHORT *num_element);

static STATUS
    getEitPfEventFromCore(_in_out_ EVENT_GRID *evt_grid, _in_out_ USHORT *num_element, _in_ ULONG start_time);

static STATUS
    FilterEventGridList(_in_out_ EVENT_LIST *evt_list,
        _in_out_ EVENT_GRID *evt_grid, _in_ USHORT grid_start_index,
        _in_out_ USHORT *num_element);

static STATUS
    IsTunedService(_in_ LOCATOR *evt_loc);

static STATUS
    getDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);


static STATUS
    getDVBCommenceEitPFEnquiry(_in_ SERVICE_REF *ser_ref);

static STATUS
    getDVBEitPFEvent(_in_ SERVICE_REF *ser_ref, _in_ UBYTE present_following, _out_ NDS_TIME *PFtime, _out_ ULONG *PFdur, _out_ USHORT * PFEvent_ID);

static STATUS
    getDVBEitPFEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_name);

static STATUS
    getDVBEitPFEventRating(_in_ LOCATOR *locator, _in_ DVB_EVENT_REF *ev_ref,UBYTE *PFEvent_rating);

static STATUS
    getDVBEitPFEventContent(_in_ LOCATOR *locator, _out_ UBYTE *PFEvent_content, _out_ UBYTE *PFEvent_nibbles);

static STATUS
    getDVBFinishEitPFEnquiry(_in_ SERVICE_REF *ser_ref);

static STATUS
    getDVBEitPFEventDescription(_in_ LOCATOR *evt_loc,UBYTE **pf_event_synopsis);

static USHORT
    getServiceType(_in_ LOCATOR *evt_loc);

static STATUS
    populateGridSIDataListCache(_in_ ULONG tag, _in_ GRID_WINDOW_RESP *grid_resp,
        _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services);

static void PopulateDVBEventRefFromServiceRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *evt_ref);

#ifdef FEATURE_EXT_EVENT_INFO
static STATUS
    getExtendedEventDescription(_in_ LOCATOR *evt_loc, _in_ UBYTE *event_ext_descr,_in_out_  USHORT *size,_in_ ULONG evt_start_time);
#endif /*FEATURE_EXT_EVENT_INFO*/

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS
    createEventRepeatInfoListCache(LOCATOR *evtLoc);
#endif /*FEATURE_EVENT_REPEAT_INFO*/

#ifdef EVENT_CACHE_SUPPORTED

static void
    initializeEventCache(SCHEDULE_EVENT **p_evt_grid_cache, USHORT grid_index);

static STATUS
    getEventNameFromCache(_in_ LOCATOR *evt_loc,
    _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);

static void
    clearCacheForSameRequest(_in_ LOCATOR *svc_loc);

static STATUS
    searchEventInfoInCache(_in_ LOCATOR *event_loc, _out_ GENRE_SCH_GRID_EVENT **genre_sch_grid_event);

static STATUS
    searchEventListInCache(_in_ LOCATOR *svc_loc, _out_ SCHEDULE_EVENT **event_grid_cache);

#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS
    SetGridQueryData(_in_ ULONG grid_resp,_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter);

static STATUS
    ResetGridQueryData(_in_ ULONG grid_resp, _in_ UBYTE reset_mask);

static STATUS PopulateGridEventInfoFromPF(_in_ USHORT pf_evt_id,
    _in_ LOCATOR *evt_grid_serv_loc, _in_ GRID_MERGE_TYPE merge_type,
    _in_ ULONG window_start_time, _in_ ULONG window_duration,
    _in_out_ GRID_EVENT_INFO *grid_event);

static STATUS UpdateGridEventInfoWithPF(_in_ LOCATOR serv_locator,
    _in_ UBYTE current_serv_idx, _in_ ULONG start_time,
    _in_ ULONG window_duration, _in_out_ GRID_WINDOW_RESP *grid_resp);

static UBYTE GetCurrentEventIndexFromGridEventList(_in_ GRID_SERVICE_INFO *grid_resp_serv);


static BOOLEAN IsTunedServicePartOfSIQueryRequest(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *service_list_data,
    _in_ USHORT num_services, _out_ UBYTE *service_index, _out_ LOCATOR *serv_locator);

static void UpdateGridEventOldInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
    _in_ LOCATOR *evt_loc, _in_ GRID_MERGE_TYPE merge_type, _in_out_ GRID_EVENT_INFO *grid_event);

static BOOLEAN IsMergeRequiredInPseudoPFCase(void);

static BOOLEAN IsPFMergeRequired(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *list_data,
    USHORT service_list_size, ULONG start_time);

#endif

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Method tells whether currently IP front end is supported or not.*/
static BOOLEAN IsIPFrontEndSupported(void);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

static void InitEventMetaDataResponse(_in_ SERVICE_REF *serv_ref ,
    _in_ EVENT_PROPERTY_TYPE *prop_list);

static STATUS ProcessEventMetaDataPayload(_in_ void* payload);

static void MetaDataEventPropertyClbk (STATUS request_status, ULONG request_handle);

static void SetEventMetaDataRequestParams(_in_ EVENT_METADATA_REQUEST_INFO *event_md_req_info,
    _out_ EVENT_PROPERTY_REQUEST *evt_property);

static STATUS GetEPGServiceInfoFromEventLocator(_in_ LOCATOR *event_loc,
    _out_ EPG_SERVICE_INFO *epg_serv_info);

static STATUS HandleIPService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ ULONG *req_handle,_in_ SERVICE_REF *serv_ref);

static STATUS HandleSatelliteService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ SERVICE_REF *serv_ref, _in_ ULONG *req_handle);

static STATUS HandleHybridService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ LOCATOR *serv_loc,_in_ EPG_SERVICE_INFO epg_serv_info, _out_ ULONG *req_handle);
static BOOLEAN NeedPFEventBeInserted(_in_ GENRE_SCH_GRID_EVENT *pf_event,
                _in_ GRID_SERVICE_INFO *grid_resp_serv,  _in_ UBYTE reference_index, _in_ ULONG req_start_time);
static void FillPFEventInfoToCache(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index);
static STATUS OverwritePFEventOntoGridResposne(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index,
        _in_out_ GRID_SERVICE_INFO *grid_resp_serv, _in_ UBYTE reference_index, _in_ ULONG start_time,
    _in_ ULONG window_duration);
static UBYTE RemoveConflictingEventsFromGridResponse(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,_in_ UBYTE evt_index);
static void InsertPFEventsIntoGridResposne(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,
        UBYTE curr_evt_index, UBYTE pf_ins_count, _in_ UBYTE max_events);
static void FillPFGridEventInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
    _in_ LOCATOR *evt_loc, _in_out_ PF_GRID_EVENT_INFO *pf_grid_event);

/**********************External Functions Exposed**************************/

/* Return the Event cache list */
/* Note : API will Create the event cache list if required */
STATUS
    ENGAPIDvbEimGetEventListCache(_in_ LOCATOR *serv_loc,
        _in_ DVB_EVENT_FILTER *evt_filter, _out_ DVB_EVENT_LIST *evt_list)
    {
        STATUS              status              = OK         ;
        BOOLEAN             is_valid            = FALSE         ;
        BOOLEAN             is_equal            = FALSE         ;

        BOOLEAN             is_eit_access_allowed = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventListCache"));
        DVBEIM_MODULE_LOCK;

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
#ifdef FEATURE_EIT_CACHE_IN_FLASH
            is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
            EPGE_DBG(("ENGAPIDvbEimGetEventListCache  EITSCHSCANSTORE_IsEITAccessAllowed retun is_eit_access_allowed = %d",is_eit_access_allowed));
#endif
            /*ULive01121269 - The flag "is_eit_access_allowed" is checked only if
              the event list is not created.Retuns error if creation failed*/
            if (is_eit_access_allowed == TRUE)
            {

                InitializeEventList(&f_evt_list, serv_loc, evt_filter, f_evt_ref_list);
                status = createEventList(&f_evt_list);
                EPGE_DBG(("ENGAPIDvbEimGetEventListCache:createEventList returns [%d]",status));
            }
            else
            {
                EPGE_DBG(("ENGAPIDvbEimGetEventListCache:is_eit_access_allowed is FALSE and list can not be created"));
                status = ERROR;
            }
        }
        if(status == OK)
        {
            *evt_list = f_evt_list.evt_list;
            EPGE_DBG(("ENGAPIDvbEimGetEventListCache evt_list.evt_ref_list_size [%d]",evt_list->evt_ref_list_size));
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventListCache status=%d",status));
        
        return status;
    }

/* Destroy the event list cache */
STATUS
    ENGAPIDvbEimDestroyEventListCache(_in_ LOCATOR *srv_loc,
        _in_ DVB_EVENT_FILTER *evt_filter)
    {
        EPGE_ENTRY_DBG(("ENGAPIDvbEimDestroyEventListCache"));
        DVBEIM_MODULE_LOCK;

        DestroyEventList(&f_evt_list);

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimDestroyEventListCache"));
        
        return OK;
    }

/* Retrieve the Event name from core */
STATUS
    ENGAPIDvbEimGetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name,
        _in_out_ USHORT *size)
    {
        STATUS              status              = ERROR         ;
        EXTENDED_EVENT_INFO evt_ext_info        = {0}           ;
        BOOLEAN             is_eit_access_allowed = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventName"));
        DVBEIM_MODULE_LOCK;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (evt_name != NULL) && (size != NULL))
        {
#ifdef EVENT_CACHE_SUPPORTED
            evt_ext_info.event_title = evt_name;
            status = getEventNameFromCache(evt_loc, &evt_ext_info);
#endif
            if(status != OK)
            {
                status = getExtendedEventInfo(evt_loc, &evt_ext_info);
            }

            if (status == OK)
            {
                if(*size > evt_ext_info.event_title_length)
                {
                    *size = evt_ext_info.event_title_length;
                }

                APIStrnCpy(evt_name, evt_ext_info.event_title, *size);
                EPGE_DBG(("ENGAPIDvbEimGetEventName: name: [%s]", evt_ext_info.event_title));
            }
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventName status = %d",status));

        return status;
    }

/* Retrieve the Event description from core */
STATUS
    ENGAPIDvbEimGetEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_desc,
        _in_out_ USHORT *size)
    {
        STATUS              status              = ERROR         ;
        EXTENDED_EVENT_INFO evt_ext_info        = {0}           ;
        BOOLEAN             is_eit_access_allowed = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventDescription"));
        DVBEIM_MODULE_LOCK;
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (evt_desc != NULL) && (size != NULL))
        {
            status = getExtendedEventInfo(evt_loc, &evt_ext_info);
            if (status == OK)
            {
                if(*size > evt_ext_info.event_synopsis_length)
                {
                    *size = evt_ext_info.event_synopsis_length;
                }
                APIStrnCpy(evt_desc, evt_ext_info.event_synopsis, *size);
            }
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventDescription status = %d",status));

        return status;
    }

/* Retrieve the Event information from core */
STATUS
    ENGAPIDvbEimGetEventInfo(_in_ LOCATOR *evt_loc, _out_ SCHEDULE_EVENT *sch_event_info)
    {
        STATUS              status              = ERROR         ;
        BOOLEAN             is_eit_access_allowed = TRUE;

        /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetEventInfo),
         * so please ensure changes in this function and corresponding static function calls
         * required in LPS or not
         */
        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventInfo"));
        DVBEIM_MODULE_LOCK;
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (sch_event_info != NULL))
        {
            status = getDVBEventInfo(evt_loc, sch_event_info);
        }
        EPGE_DBG(("ENGAPIDvbEimGetEventInfo: Return status %d",status));

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventInfo status = %d",status));

        return status;
    }

STATUS
    ENGAPIDvbEimIsSeriesEvent(_in_ LOCATOR *evt_loc, _out_ BOOLEAN *is_series)
    {
        STATUS      status      = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimIsSeriesEvent"));
        DVBEIM_MODULE_LOCK;

        status = DVBEIM_GetSeriesInfo(evt_loc,is_series, NULL);


        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimIsSeriesEvent status = %d",status));
        return status;
    }

/* Retrieve the Event information from core */
STATUS
    ENGAPIDvbEimGetEventContent(_in_ UBYTE *si_data, _out_ UBYTE *content)
    {
        STATUS              status              = ERROR         ;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventContent"));
        DVBEIM_MODULE_LOCK;

        if((si_data != NULL) && (content != NULL))
        {
            *content = *si_data & CONTENT_SI_CONTENT_DATA;
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventContent status = %d",status));
        
        return status;
    }

    /* Retrieve the Event information from core */
STATUS
    ENGAPIDvbEimGetEventSIFlags(_in_ UBYTE *si_data, _out_ UBYTE *si_flag_mask)
    {
        STATUS              status              = ERROR         ;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventSIFlags"));
        DVBEIM_MODULE_LOCK;

        if((si_data != NULL) && (si_flag_mask != NULL))
        {
            *si_flag_mask = *si_data & CONTENT_SI_FLAG_DATA;
            *si_flag_mask = (*si_flag_mask >> 4);
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventSIFlags status = %d",status));

        return status;
    }

STATUS
    ENGAPIDvbEimGetEPGInfoBits(_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes, _out_ UBYTE* epg_info)
    {
        SERVICE_REF     service_ref     = {0};
        DVB_EVENT_REF   event_ref       = {0};
        USHORT          event_id        = 0;
        STATUS          status          = ERROR;
        BOOLEAN         is_eit_access_allowed = TRUE;

        /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetEPGInfoBits),
         * so please ensure changes in this function and corresponding static function calls
         * required in LPS or not
         */
        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEPGInfoBits"));
        DVBEIM_MODULE_LOCK;

        event_ref = event_locator->loc.evt_ref;

        event_id                        = event_ref.event_id;
        service_ref.service_id          = event_ref.service_id;
        service_ref.original_network_id = event_ref.original_network_id;
        service_ref.transport_stream_id = event_ref.transport_stream_id;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if (is_eit_access_allowed == TRUE)
        {
            status = APIGetSchEpgInformation(service_ref, event_id, epg_info, num_bytes);
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetEPGInfoBits status = %d",status));

        return status;

    }

/* Retrieve the Record Replay info bytes from CORE for the given Event. */
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(_in_ LOCATOR *evt_loc,
                                            _out_ UBYTE *rec_rep_info,
                                             _in_ UBYTE num_bytes)
{
    STATUS              status          = ERROR;
    DESC_INPUT_DATA     desc_input      = {0, 0, {0}};
    TABLE_TYPE          table_type      = EIT_SCHED;

    EPGE_ENTRY_DBG(("ENGAPIDvbEimGetEventRecordReplayInfo"));
    DVBEIM_MODULE_LOCK;

    if((evt_loc != NULL) && (rec_rep_info != NULL))
    {
        desc_input.type.event_ref = &(evt_loc->loc.evt_ref);
        desc_input.tag = (UBYTE)(evt_loc->loc_type);

        status = APIPfGetRecordReplayAccessInfo (desc_input, rec_rep_info, num_bytes);
        EPGE_DBG(("APIPfGetRecordReplayAccessInfo() returned status [%d], RecordReplay_Info [0x%x]", status, *rec_rep_info));

        if (OK != status)
        {
            status = APIGetRecordReplayAccessInfoEx(table_type, desc_input, rec_rep_info, num_bytes);
            EPGE_DBG(("APIGetRecordReplayAccessInfoEx() returned status [%d], RecordReplay_Info [0x%x]", status, *rec_rep_info));
        }
    }

    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIDvbEimGetEventRecordReplayInfo status = %d",status));

    return status;
}

/* Get Current Live Event */
STATUS
    ENGAPIDvbEimGetCurrentEventInfo(_in_out_ LOCATOR* locator)
    {
        STATUS              status          = ERROR;
        LOCATOR             srv_loc         = {0};

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetCurrentEventInfo"));
        DVBEIM_MODULE_LOCK;

        if ((f_current_event_ref.event_ref.original_network_id == locator->loc.srv_ref.original_network_id) &&
            (f_current_event_ref.event_ref.service_id == locator->loc.srv_ref.service_id) &&
            (f_current_event_ref.event_ref.transport_stream_id == locator->loc.srv_ref.transport_stream_id)  &&
            (f_current_event_ref.is_valid   == TRUE) )
        {
            /* Get the event info from the cache (f_current_event_ref) */
            locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
            locator->loc.evt_ref = f_current_event_ref.event_ref;
            status = OK;
            EPGE_DBG(("ENGAPIDvbEimGetCurrentEventInfo: Current event id = %d, current service id= %d",
                f_current_event_ref.event_ref.event_id,f_current_event_ref.event_ref.service_id));
        }
        else
        {
            EPGE_DBG(("ENGAPIDvbEimGetCurrentEventInfo: cache data is not valid"));
            srv_loc.loc.srv_ref.service_id             = locator->loc.srv_ref.service_id;
            srv_loc.loc.srv_ref.transport_stream_id    = locator->loc.srv_ref.transport_stream_id;
            srv_loc.loc.srv_ref.original_network_id    = locator->loc.srv_ref.original_network_id;

            /* Cache data is not valid so query for it */
            status = DVBEIM_GetCurrentEventLocator(&srv_loc,locator);

            EPGE_DBG(("ENGAPIDvbEimGetCurrentEventInfo: status = %d, Current event id = %d, current service id= %d",
                status, locator->loc.evt_ref.event_id,locator->loc.evt_ref.service_id));
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetCurrentEventInfo status = %d",status));
        return status;
    }

/*Retrieve and cache the EITPF Info from the core if it has/is PF*/
 STATUS
    ENGAPIDvbEimGetDVBEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ SCHEDULE_EVENT *evt_info)
    {
        BOOLEAN             is_pfsch                = FALSE;
        STATUS              status                  = ERROR;
        STATUS              Pfret                   = ERROR;
        NDS_TIME            Pftime                  = {0};
        ULONG               Pfdur                   = 0;
        USHORT              Pfev_id                 = 0;
        UBYTE               Pfuser_nibbles          = 0;
        UBYTE               Pfevent_content         = 0;
        UBYTE               Pfevent_rating          = 0;
        SERVICE_REF         ser_ref                 = {0};

        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetDVBEitPFInfo"));
        DVBEIM_MODULE_LOCK;

        /* \note: The same kind of functionality done in lps_dvbeim.c(getDVBEitPFInfo),
         * so please ensure changes in this function and corresponding static function calls
         * required in LPS or not
         */
        ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
        ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
        ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

        status = getDVBCommenceEitPFEnquiry(&ser_ref);

        if(status == OK)
        {
            /* Present Event */
            getDVBEitPFEvent(&ser_ref, (UBYTE)0,&Pftime,&Pfdur,&Pfev_id);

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
                getDVBEitPFEvent(&ser_ref, (UBYTE)1,&Pftime,&Pfdur,&Pfev_id);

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

                /* get event name */
                    Pfret = getDVBEitPFEventName(evt_loc, &(evt_info->evt_grid_item.event_name));

                /* get event rating */
                status = getDVBEitPFEventRating(evt_loc, &(evt_loc->loc.evt_ref),&Pfevent_rating);

                evt_info->evt_grid_item.event_rating = Pfevent_rating;

                /*  get event content */
                status = getDVBEitPFEventContent(evt_loc, &Pfevent_content, &Pfuser_nibbles);

                evt_info->evt_grid_item.event_content = Pfuser_nibbles;
                evt_info->evt_grid_item.event_genre = Pfevent_content;

                if(Pfret == OK)
                {
                    status = OK;
                }

                /* Service Reference */
                if (getServiceType(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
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
                EPGE_DBG(("ENGAPIDvbEimGetDVBEitPFInfo : This event not in EIT-PF may be in eitsch?"));
            }

            getDVBFinishEitPFEnquiry(&ser_ref);
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetDVBEitPFInfo status = %d",status));
        return status;
    }

STATUS
    ENGAPIDvbEimSendGridSIQueryRequest(_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp)
    {
        STATUS              status = ERROR                  ;
        UBYTE               flag   = GRID_FLAG_BAD_FLAG     ;
        TAG                 tag    = 0                      ;
        BOOLEAN             is_eit_access_allowed = TRUE    ;
        GRID_WINDOW_RESP    *grid_resp      = NULL          ;
        GRID_WINDOW_REQ     grid_window_req = {{0}}         ;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimSendGridSIQueryRequest"));
        DVBEIM_MODULE_LOCK;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif

        if ((is_eit_access_allowed == TRUE) && (request_filter != NULL) && (query_resp != NULL))
        {
            memset(&f_ext_evt_grid, 0, (sizeof(GRID_SERVICE_INFO) * EPGE_MAX_GRID_SERVICES));
            status = initGridWindowForCore(&(f_ext_evt_grid[0]), request_filter, &grid_resp, &grid_window_req);
#ifdef FEATURE_HYBRID_SERVICE_LIST
            /*This condition checks whether currently IP_FRONTEND is supported or not if yes
            then set the flag to GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC else set it to
            GRID_FLAG_IN_BAND | GRID_FLAG_SYNC.*/
            if (TRUE == IsIPFrontEndSupported())
            {
                flag = GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC;
            }
            else
            {
                flag = GRID_FLAG_IN_BAND | GRID_FLAG_SYNC;
            }
#else
            CLIENT_GetGridRequestMode(&flag);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
        }

        if(status == OK)
        {
            flag = flag | request_filter->event_list_flag | request_filter->scroll_direction;
            status = APISchGridWindowEventsRequest(flag, &grid_window_req, &tag, grid_resp);
            EPGE_DBG(("ENGAPIDvbEimSendGridSIQueryRequest: APISchGridWindowEventsRequest Status: %d, resp_tag: %u", status, tag));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            /* If service list contains currently tuned service  and
               APISchGridWindowEventsRequest returned status as NOT_OK
               We need to get PF data and update in grid event info for current event */
            if ((status == NOT_OK) && (TRUE == IsPFMergeRequired(&(request_filter->service_list_data),
                request_filter->service_loc_list.loc_list_size, request_filter->evt_filter.start_time)))
            {
                status = OK;
            }
#endif
        }

        /* ULive01913839 */
        if((status == OK) || (status == STATUS_ASYNCHRONOUS))
        {
            query_resp->resp_status = (USHORT)status;
            query_resp->resp_tag = (ULONG)tag;
            status = OK;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            SetGridQueryData((ULONG)tag, request_filter);
#endif
        }
        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimSendGridSIQueryRequest status = %d",status));
        return status;
    }

STATUS
    ENGAPIDvbEimCreateGridSiDataListCache(_in_ ULONG tag, _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services)
    {
        STATUS                  status          = ERROR ;
        UBYTE                   flag            = 0     ;
        GRID_WINDOW_RESP        *grid_resp      = NULL  ;
        BOOLEAN                 is_eit_access_allowed = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimCreateGridSiDataListCache"));
        DVBEIM_MODULE_LOCK;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (dvb_event_list != NULL) && (retrive_services != NULL))
        {
            status = OK;
            grid_resp = &(f_grid_cache_data.grid_window_resp);

            if((tag != 0) && (FALSE == f_grid_cache_data.same_request)) /* INVALID means the data retrived from INBAND */
            {
                status = initializeEventInfoForGrid();
                if(status == OK)
                {
#ifdef FEATURE_HYBRID_SERVICE_LIST
            /*This condition checks whether currently IP_FRONTEND is supported or not if yes
            then set the flag to GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC else set it to
            GRID_FLAG_IN_BAND | GRID_FLAG_SYNC.*/
            if (TRUE == IsIPFrontEndSupported())
            {
                flag = GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC;
            }
            else
            {
                flag = GRID_FLAG_IN_BAND | GRID_FLAG_SYNC;
            }
#else
                    CLIENT_GetGridRequestMode(&flag);
#endif
                    status = APISchGridWindowEventsRequest(flag, (GRID_WINDOW_REQ*)NULL, (TAG*)&tag, grid_resp);
                    EPGE_DBG(("ENGAPIDvbEimCreateGridSiDataListCache: APISchGridWindowEventsRequest Status: %d tag: %u", status, tag));
                    if ((NOT_OK == status) && (TRUE == DVBEIM_IsPFToScheduleMergeRequired(tag)))
                    {
                         /*Set status as OK. Even asynch request fails, Engine should provide
                           EIT-PF information for current service */
                        status = OK;
                    }
                }
            }

            if(status == OK)
            {
                status = populateGridSIDataListCache(tag, grid_resp, dvb_event_list, retrive_services);
                f_grid_cache_data.same_request = TRUE;
            }
        }
        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimCreateGridSiDataListCache status = %d",status));
        return status;
    }

STATUS
    ENGAPIDvbEimDestroyGridSiDataListCache(_in_ ULONG tag)
    {
        f_grid_cache_data.same_request = FALSE;

        DVBEIM_MODULE_LOCK;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        /* As destroying specific Grid si data list cache, so reset should be done specifically. */
        ResetGridQueryData( tag, CANCEL_SPECIFIED_REQ );
#endif
        DVBEIM_MODULE_UNLOCK;
        return OK;
}

STATUS
    ENGAPIDvbEimCancelGridSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG req_tag)
    {
        STATUS status = ERROR;
        UBYTE  flag   = CANCEL_ALL_REQ;
        BOOLEAN is_eit_access_allowed = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIDvbEimCancelGridSiQuery"));
        DVBEIM_MODULE_LOCK;

        EPGE_DBG(("ENGAPIDvbEimCancelGridSiQuery: Request Tag: %u", req_tag));

        /* When tag = 0, it is interpreted as a CANCEL_ALL_REQ request otherwise CANCEL_SPECIFIED_REQ request. */
        flag = (req_tag != 0) ? CANCEL_SPECIFIED_REQ : CANCEL_ALL_REQ;
        EPGE_DBG(("ENGAPIDvbEimCancelGridSiQuery: flag: %d", flag));

#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if (is_eit_access_allowed == TRUE)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            ResetGridQueryData( req_tag, flag );
#endif
            status = APISchCancelGridWindowEventsRequest(flag, (TAG*)&req_tag);
            EPGE_DBG(("ENGAPIDvbEimCancelGridSiQuery: APISchCancelGridWindowEventsRequest() return Status: %d", status));
        }

        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimCancelGridSiQuery Status: %d",status));
        return status;
    }

STATUS ENAPIDvbEimSendMetaDataRequest(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _out_ ULONG *req_handle)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    EPGE_DBG(("ENAPIDvbEimSendMetaDataRequest req_handle =%u",f_si_md_evt_response.request_handle));
    DVBEIM_MODULE_LOCK;

    if ((metadata_event_request != NULL) && (req_handle != NULL))
    {
        if (f_si_md_evt_response.request_handle == INVALID_REQUEST_HANDLE)
        {
            status = GetEPGServiceInfoFromEventLocator(&(metadata_event_request->locator),
                 &epg_serv_info);
            if (status == OK)
            {
                 switch (epg_serv_info.hybrid_serv_info.delivery_type_mask)
                {
                    case HYBRID_SERVICE:
                        status = HandleHybridService(metadata_event_request,
                                        &(epg_serv_info.serv_locator), epg_serv_info, req_handle);
                        break;
                    case SERVICE_DELIVERY_TYPE_SAT:
                        status = HandleSatelliteService(metadata_event_request,
                         &(epg_serv_info.serv_locator.loc.srv_ref),req_handle);
                        if (status != OK)
                        {
                            f_si_md_evt_response.request_handle = *req_handle = ENGINE_REQUEST_HANDLE;
                            MetaDataEventPropertyClbk(status, *req_handle);
                            status = OK;
                        }
                        break;
                    case SERVICE_DELIVERY_TYPE_IP:
                        status = HandleIPService(metadata_event_request,req_handle,
                                                    &(epg_serv_info.serv_locator.loc.srv_ref));
                        break;
                    default:
                        status  = ERROR;
                        break;
                }
            }
        }
        else
        {
            status = MD_RET_STATUS_MEMORY_UNAVAILABLE;
            EPGE_DBG((" ENAPIDvbEimSendMetaDataRequest: MAX no of requests reached!!!"));
        }
    }
    DVBEIM_MODULE_UNLOCK;
    EPGE_DBG((" ENAPIDvbEimSendMetaDataRequest status =%d",status));
    return status;
}

STATUS ENGAPIDvbEimCancelMetaDataRequest( _in_ ULONG request_handle)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPIDvbEimCancelMetaDataRequest: request_handle: %u",request_handle));
    DVBEIM_MODULE_LOCK;

    if ((f_si_md_evt_response.request_handle != INVALID_REQUEST_HANDLE) &&
        (f_si_md_evt_response.request_handle == request_handle) &&
        (f_si_md_evt_response.request_handle != ENGINE_REQUEST_HANDLE))
    {
        status = APICancelEventPropertyRequest(request_handle);
    }
    f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;
    DVBEIM_MODULE_UNLOCK;
    return status;
}

void ENGAPIDvbEimRegisterMetaDataResponseListener(
    _in_ MetadataEventPropertyClbkHandler request_handler)
{
    EPGE_ENTRY_DBG(("ENGAPIDvbEimRegisterMetaDataResponseListener"));
    DVBEIM_MODULE_LOCK;
    EPGE_DBG(("ENGAPIDvbEimRegisterMetaDataResponseListener: registered"
        " handler [%x]", request_handler));
    f_notify_si_md_response = request_handler;
    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIDvbEimRegisterMetaDataResponseListener"));
}

STATUS ENGAPIDvbEimGetEventProperties(_in_ LOCATOR *loc,
        _in_out_ EVENT_PROPERTY *event_property, _in_out_ UBYTE *num_properties)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPIDvbEimGetEventProperties"));
    DVBEIM_MODULE_LOCK;

    if ((loc != NULL) && (event_property != NULL) &&
        (num_properties != NULL) && (*num_properties != 0))
    {
        if ((loc->loc_type == LOCATOR_TYPE_DVB_EVENT) ||
            (loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT) ||
            (loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT))
        {
            status = APIGetEventPropertySync(loc->loc.evt_ref, event_property, num_properties);
        }
    }
    DVBEIM_MODULE_UNLOCK;
    EPGE_DBG((" ENGAPIDvbEimGetEventProperties status =%d",status));
    return status;
}

STATUS ENGAPIDvbEimGetLinkedEventLocator(_in_ LOCATOR *evt_loc, _out_ LOCATOR *linked_locator)
{
    STATUS                      status          = ERROR;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    LOCATOR_CREATION_PARAM      param           = {0};
    CRID_INFO                   crid_info       = {0};

    DVBEIM_MODULE_LOCK;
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
        EPGE_DBG(("ENGAPIDvbEimGetLinkedEventLocator: Not able to find the Crid info"));
    }
#endif
    DVBEIM_MODULE_UNLOCK;
    EPGE_DBG(("ENGAPIDvbEimGetLinkedEventLocator: ret status[%d]",
                        status));
    return status;
}

static STATUS populateGridSIDataListCache(_in_ ULONG tag, _in_ GRID_WINDOW_RESP *grid_resp,
        _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services)
    {
        STATUS status  = ERROR;
        USHORT grd_idx = 0;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        LOCATOR serv_locator = {0};
        UBYTE idx = 0;
        GRID_QUERY *grid_query_data = NULL;
        ULONG window_duration = 0;
#endif
        EPG_SERVICE_INFO serv_info = {{0}};

        /* CQ: ULive01255483. Find and replace events in grid query for current service with PF events */
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if ((TRUE == IsMergeRequiredInPseudoPFCase()) &&
            (f_grid_cache_data.same_request != TRUE)  &&
            (OK == ENGAPIDvbEimGetGridQueryDataThroughGridResponse(tag, &grid_query_data)))
        {
            if (TRUE == IsTunedServicePartOfSIQueryRequest(&(grid_query_data->service_list_data), (USHORT)grid_resp->num_services,
                &idx, &serv_locator))
            {
                /* Assigning the window duration passed */
                window_duration = ((grid_query_data->filter_mask & DVB_EVENT_FILTER_DURATION_MASK) ==
                    DVB_EVENT_FILTER_DURATION_MASK) ? grid_query_data->duration : 0;

                UpdateGridEventInfoWithPF(serv_locator, idx,
                    grid_query_data->start_time, window_duration, grid_resp);
            }
        }
#endif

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

        return status;
    }

static STATUS
    initGridWindowForCore(_in_out_ GRID_SERVICE_INFO *event_grid,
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

        status = initializeEventInfoForGrid();

        if(((request_filter->evt_filter.filter_mask) & DVB_EVENT_FILTER_NUM_EVENT_MASK) == DVB_EVENT_FILTER_NUM_EVENT_MASK)
        {
            max_num_event = (USHORT) request_filter->evt_filter.num_required_events;
        }
        else if(((request_filter->evt_filter.filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) == DVB_EVENT_FILTER_DURATION_MASK)
        {
            max_num_event =(USHORT) (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/ grid_service_count);
        }

        /* max_num_event shouldn't exceeds 255 since Core supports maximum 255 events.
           if number of max_num_event is >255 then since max_num_event is
           assign to UBYTE that can lead to 2's complemet value [data loss].
           below check is to avoid the same. */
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

        /* Covert the time to nds format */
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

#ifdef FEATURE_EVENT_REPEAT_INFO
/*Retrieve the future telecast time for the current event*/
STATUS
    ENGAPIDvbEimGetDVBEventRepeatInfo(_in_ LOCATOR *evt_loc,
             _out_ DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list)
{
    STATUS status = ERROR;
    BOOLEAN is_equal                = FALSE;
    BOOLEAN is_eit_access_allowed   = TRUE;
    static LOCATOR event_locator    = {0};
    static BOOLEAN is_list_valid    = FALSE;


    EPGE_ENTRY_DBG(("ENGAPIDvbEimGetDVBEventRepeatInfo"));
    DVBEIM_MODULE_LOCK;
#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
    if (is_eit_access_allowed == TRUE)
    {
        if(is_list_valid == TRUE)
        {
            ENGAPIAppBaseEqualLocator(evt_loc, &event_locator, &is_equal);
        }
        if( is_equal == FALSE)
        {
            status = createEventRepeatInfoListCache(evt_loc);
            if(status == OK && f_event_repeat_info_list.evt_repeat_info_list_size != 0)
            {
                is_list_valid   = TRUE;
                event_locator = *evt_loc;
            }
        }
        else
        {
            status = OK;
            is_list_valid   = FALSE;
        }
        *event_repeat_info_list = f_event_repeat_info_list;
    }

    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIDvbEimGetDVBEventRepeatInfo status = %d",status));
    return status;
}
#endif /*FEATURE_EVENT_REPEAT_INFO*/

/*Finalizer native call implementation for DVB event object*/
void
    ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{

    EPGE_ENTRY_DBG(("ENGAPIDvbEimDVBEventFinalizer"));

        /*Yet to enhance for MOR project code*/
    EPGE_EXIT_DBG(("ENGAPIDvbEimDVBEventFinalizer"));
}

/*Finalizer native call implementation for DVB event object count*/
void
    ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{

    EPGE_ENTRY_DBG(("ENGAPIDvbEimUpdateDVBEventHandleCount"));

        /*Yet to enhance for MOR project code*/

    EPGE_EXIT_DBG(("ENGAPIDvbEimUpdateDVBEventHandleCount"));
}

XSTATUS
    ENGAPIDvbEimIsEvtIdEqual(_in_ EVT_ID_TYPE dvb_evt_id_1,
                             _in_ EVT_ID_TYPE dvb_evt_id_2,
                             _out_ BOOLEAN    *is_equal )
{
    EPGE_ENTRY_DBG(("ENGAPIDvbEimIsEvtIdEqual"));
    DVBEIM_MODULE_LOCK;

    if (is_equal != NULL)
    {
        *is_equal = FALSE;

        if( dvb_evt_id_1 == dvb_evt_id_2 )
        {
            *is_equal   = TRUE;
        }
    }
    else
    {
        /* MISRA */
    }

    DVBEIM_MODULE_UNLOCK;
    EPGE_ENTRY_DBG(("ENGAPIDvbEimIsEvtIdEqual"));

    return XSTATUS_OK;

}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(_in_ ULONG grid_resp,
    _out_ GRID_QUERY **grid_query_data)
{
    STATUS status       = ERROR   ;
    USHORT query_index  = 0;
    EPGE_ENTRY_DBG((" ENGAPIDvbEimGetGridQueryDataThroughGridResponse "));
    DVBEIM_MODULE_LOCK;
    EPGE_DBG(("ENGAPIDvbEimGetGridQueryDataThroughGridResponse: Get grid_resp[%d]",grid_resp));
    for ( ; query_index < MAX_GRID_QUERY_SUPPORTED ;query_index++)
    {
        if ((f_grid_query_array[query_index].in_used == TRUE)&&(f_grid_query_array[query_index].grid_resp == grid_resp))
        {
            *grid_query_data = &f_grid_query_array[query_index];
            status = OK;
            break;
        }
    }
    EPGE_DBG(("ENGAPIDvbEimGetGridQueryDataThroughGridResponse: out status [%d]",status));

    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG((" ENGAPIDvbEimGetGridQueryDataThroughGridResponse "));
    return status;
}

#endif

/*Retrieve and cache the EITPF ProgramEvent Info from the core*/
STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(_in_ SERVICE_REF *srv_ref,
    _in_ UBYTE present_following, _out_ PROGRAM_EVENT_INFO *program_event_info)
{
    STATUS              status                  = ERROR;
    NDS_TIME            Pftime                  = {0};
    LOCATOR             evt_loc             = {0};
    UBYTE               *event_name      = NULL;
    UBYTE               *event_synopsis = NULL;

    EPGE_ENTRY_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo"));
    DVBEIM_MODULE_LOCK;

    status = getDVBCommenceEitPFEnquiry(srv_ref);

    if(status == OK)
    {
        status = getDVBEitPFEvent(srv_ref, present_following,&Pftime,&program_event_info->event_duration,&program_event_info->event_id);
        if (status == OK)
        {
            evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
            evt_loc.loc.evt_ref.event_id = program_event_info->event_id;
            evt_loc.loc.evt_ref.service_id = srv_ref->service_id;
            evt_loc.loc.evt_ref.transport_stream_id = srv_ref->transport_stream_id;
            evt_loc.loc.evt_ref.original_network_id = srv_ref->original_network_id;

            APINdsTimeToAnsiTimeType(&Pftime, &program_event_info->event_startTime);

            /* get event name */
            getDVBEitPFEventName(&evt_loc, &event_name);
            APIStrnCpy(program_event_info->event_name, event_name, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

            /*get event description*/
            getDVBEitPFEventDescription(&evt_loc, &event_synopsis);
            APIStrnCpy(program_event_info->event_synopsis, event_synopsis, SYNOPSIS_MAX_SIZE);

            /*  get event content */
            getDVBEitPFEventContent(&evt_loc, &(program_event_info->event_content), &(program_event_info->user_nibbles));

            /*TODO: get the event_language_code and event_freeCAmode from core. */
        }
        getDVBFinishEitPFEnquiry(srv_ref);
    }

    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo status = %d",status));

    return status;
}

STATUS
    ENGAPIDvbEimGetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
    {
        STATUS              status          = ERROR;
        EPGE_ENTRY_DBG(("ENGAPIDvbEimGetCurrentEventLocator"));
        DVBEIM_MODULE_LOCK;
        status = DVBEIM_GetCurrentEventLocator(srv_loc, event_loc);
        DVBEIM_MODULE_UNLOCK;
        EPGE_EXIT_DBG(("ENGAPIDvbEimGetCurrentEventLocator status = %d",status));
        return status;
    }


/******************Internal Functions For AppEngine *********************/

/* Function to initialize unitialized global variables */
void
    DVBEIM_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" DVBEIM_InitGlobals "));

    memset( f_evt_ref_list, 0, (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) * sizeof(DVB_EVENT_REF));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

    memset( f_grid_query_array, 0, MAX_GRID_QUERY_SUPPORTED * sizeof(GRID_QUERY));

#endif
    f_notify_si_md_response = NULL;
    memset(&f_si_md_evt_response.response , 0, sizeof(EVENT_PROPERTY_RESPONSE));
    f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;
    memset (&f_ev_property, 0,sizeof(EV_PROPERTY));

    EPGE_EXIT_DBG((" DVBEIM_InitGlobals "));
}

STATUS DVBEIM_Handler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;

    EPGE_DBG((" DVBEIM_Handler :Event[%x]",event));
    switch (event)
    {
        case AP_EV_MISC_SI_METADATA_EVENT:
            status = ProcessEventMetaDataPayload(payload);
            break;
        default:
            break;
    }
    return status;
}

STATUS
    DVBEIM_GetCRIDInfoFromEvent(_in_ LOCATOR *evt_loc, _out_ CRID_INFO *crid_info)
    {
        STATUS      status      = ERROR;
        BOOLEAN     is_eit_access_allowed = TRUE;

/* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetCRIDInfoFromEvent),
 * so please ensure changes in this function and corresponding static function calls
 * required in LPS or not
 */
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (crid_info != NULL))
        {
            status = APISchGetSeriesCridInfo(evt_loc->loc.evt_ref, crid_info);
        }

        return status;
    }

STATUS
    DVBEIM_GetOPPVContentIdentifier(_in_ LOCATOR *evt_loc, _out_ UBYTE* oppv_identifier)
    {
        STATUS              status      =   ERROR;
        DVB_EVENT_REF       event_ref   =   {0};
        SERVICE_REF         service_ref =   {0};
        CONTENT_IDENTIFIER  content_id = {{0}};
        BOOLEAN             is_eit_access_allowed = TRUE;

        if (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            event_ref = evt_loc->loc.evt_ref;
            status = OK;
        }
#ifdef FEATURE_NVOD
        else if (evt_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
        {
            event_ref = evt_loc->extra_info.ts_evt_ref;
            status = OK;
        }
#endif /* FEATURENVOD */
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (OK == status))
        {
            service_ref.original_network_id = event_ref.original_network_id;
            service_ref.service_id          = event_ref.service_id;
            service_ref.transport_stream_id = event_ref.transport_stream_id;

            status = APISchGetContentIdentifier(event_ref.event_id,
                                                service_ref,
                                                OPPV_CONTENT_IDENTIFIER,
                                                &content_id);
        }

        if (OK == status)
        {
            memcpy(oppv_identifier,
                    content_id.oppv_content_identifier,
                    OPPV_CONTENT_IDENTIFIER_SIZE);
        }

        return status;

    }



STATUS
    DVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
        _out_ EXTENDED_EVENT_INFO *sch_event_extended_info)
    {
        STATUS              status              = ERROR         ;
        BOOLEAN             is_eit_access_allowed = TRUE;

    /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetExtendedEventInfo),
     * so please ensure changes in this function and corresponding static fution calls
     * required in LPS or not
     */
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
        if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (sch_event_extended_info != NULL))
        {
            status = getExtendedEventInfo(evt_loc, sch_event_extended_info);
        }

        return status;

    }

BOOLEAN
    DVBEIM_IsPrimaryComponent(_in_ LOCATOR *loc, _in_ ULONG stream_types)
    {
        /* By default we consider the component as primary */
        BOOLEAN                     is_primary          = TRUE;
        LOCATOR                     svc_loc             = {0};
        SERVICE_TYPE                service_type        = SERV_TYPE_MASK_UNKNOWN;

        if(loc != NULL)
        {
            svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            ((svc_loc.loc).srv_ref).original_network_id = ((loc->loc).evt_ref).original_network_id  ;
            ((svc_loc.loc).srv_ref).service_id          = ((loc->loc).evt_ref).service_id           ;
            ((svc_loc.loc).srv_ref).transport_stream_id = ((loc->loc).evt_ref).transport_stream_id  ;

            ENGAPIDvbSimGetServiceType(&svc_loc, &service_type);

            if(stream_types != 0)
            {
                if(service_type == SRVC_TYPE_PURE_INTERACTIVE)
                {
                    if((stream_types & CA_STREAM_TYPE_DSMCC_MASK) == 0)
                    {
                        is_primary = FALSE;
                    }
                }
                else if((service_type == SRVC_TYPE_DIGITAL_RADIO) || (service_type == SRVC_TYPE_FM_RADIO))
                {
                    if((stream_types & CA_STREAM_TYPE_AUDIO_MASK) == 0)
                    {
                        is_primary = FALSE;
                    }
                }
                else
                {
                    if((stream_types & CA_STREAM_TYPE_VIDEO_MASK) == 0)
                    {
                        is_primary = FALSE;
                    }
                }
            }
        }

        return is_primary;
}

/* To get parental rating information from the SI. Input - Locator*/
STATUS
    DVBEIM_GetSIParentalRating(_in_ LOCATOR *loc, _out_ UBYTE *si_parental_rating)
    {
        STATUS                  status         = ERROR;
        GENRE_SCH_GRID_EVENT    schedule_info  = {0};
#if API==31
        SERVICE_REF ser_ref = {0};
#endif


        EPGE_ENTRY_DBG(("DVBEIM_GetSIParentalRating"));

        if((NULL != loc) && (NULL != si_parental_rating) && (loc->loc_type == LOCATOR_TYPE_DVB_EVENT))
        {

            *si_parental_rating = 0;
#if API==31
                    ser_ref.original_network_id =   loc->loc.evt_ref.original_network_id;
                    ser_ref.service_id          =   loc->loc.evt_ref.service_id;
                    ser_ref.transport_stream_id =   loc->loc.evt_ref.transport_stream_id;

                    status = APIEventRating(ser_ref, loc->loc.evt_ref.event_id, si_parental_rating);
#else
                    status = APIPfEventRating(&(loc->loc.evt_ref), si_parental_rating);
#endif /*API==31*/
                EPGE_DBG(("DVBEIM_GetSIParentalRating: APIPfEventRating status[%d]",
                        status));

                EPGE_DBG(("DVBEIM_GetSIParentalRating:APIPfEventRating() returned status [%d] and si_parental_rating [%d]", status, *si_parental_rating));
                EPGE_DBG(("DVBEIM_GetSIParentalRating: Event ref[%d:%d:%d:%d]",
                        loc->loc.evt_ref.event_id,
                        loc->loc.evt_ref.service_id,
                        loc->loc.evt_ref.transport_stream_id,
                        loc->loc.evt_ref.original_network_id));

                if(status != OK)
                {
                    status = APISchGetEventInfoByEventId(&(loc->loc.evt_ref), &schedule_info, 0);

                    EPGE_DBG(("DVBEIM_GetSIParentalRating: APISchGetEventInfoByEventId status[%d]",
                            status));

                    EPGE_DBG(("DVBEIM_GetSIParentalRating:APISchGetEventInfoByEventId() returned status [%d] and si_parental_rating [%d]", status, schedule_info.event_rating));
                    if(status == OK)
                    {
                        *si_parental_rating = schedule_info.event_rating;
                    }
                    else
                    {
                        /*MISRA*/
                    }
                }
                else
                {
                    /*MISRA*/
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DVBEIM_GetSIParentalRating: Invalid parameter passed"));
            }

            EPGE_DBG(("DVBEIM_GetSIParentalRating: return status[%d]",status));
            return status;
    }


void
    DVBEIM_UpdateCurrentEventInfo(_in_ LOCATOR *serv_loc)
    {
        STATUS                  status          = ERROR;
        LOCATOR             cur_srv_locator     = {0};
        BOOLEAN             is_current_service  = TRUE;
        PL_PARENTAL_EVENT   parental_payload = {(PARENTAL_EVENT)0,{0}};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        memset(&f_current_event_ref, 0x00, sizeof(DVB_CURRENT_EVENT));
        status = GetCurrentEventRef(&(serv_loc->loc.srv_ref), &(f_current_event_ref.event_ref));

        if (status == OK)
        {
            f_current_event_ref.is_valid = TRUE;
        }
        else
        {
            /*MISRA*/
        }

        if (OK == status)
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
        }

        if((status == OK) && (CLIENT_IsParentalCheckingReqdInEventChange() == TRUE))
        {
            STREAMSTATE_GetCurrentLiveLocator(&cur_srv_locator);
            is_current_service = APPBASE_CompareDVBServiceRef(&(cur_srv_locator.loc.srv_ref), &(serv_loc->loc.srv_ref));
            /*In fast channel zapping, EIT PF of previous service can be posted*/
            if(is_current_service == TRUE)
            {
                parental_payload.event                                   = PARENTAL_EVENT_EIT_PF_CHANGE;
                PopulateDVBEventRefFromServiceRef(&(serv_loc->loc.srv_ref), &(parental_payload.evt_ref.loc.evt_ref));
                parental_payload.evt_ref.loc.evt_ref.event_id            = f_current_event_ref.event_ref.event_id;
                parental_payload.evt_ref.loc_type                        = LOCATOR_TYPE_DVB_EVENT;
                parental_payload.private_data= (TAG)(ULONG)context_id;
                EPGE_DBG(("DVBEIM_UpdateCurrentEventInfo:Evt_Loc[%d:%d:%d:%d]",
                        parental_payload.evt_ref.loc.evt_ref.event_id,
                        parental_payload.evt_ref.loc.evt_ref.service_id,
                        parental_payload.evt_ref.loc.evt_ref.transport_stream_id,
                        parental_payload.evt_ref.loc.evt_ref.original_network_id));

                VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
            }
            else
            {
                EPGE_DBG(("DVBEIM_UpdateCurrentEventInfo:EITPF notification is not for currently tuned service"));
            }

        }
        else
        {
            /*MISRA*/
        }
        EPGE_DBG(("DVBEIM_UpdateCurrentEventInfo status[%d]" ,status));

    }

/*Resetting the locator to avoind junk cache during language change*/
void
    DVBEIM_ResetEventLocatorInfo (void)
    {
        memset(&f_pf_name_event_locator, 0, sizeof(LOCATOR));
        memset(&f_pf_desc_event_locator, 0, sizeof(LOCATOR));
        memset(&f_ext_evt_info_event_locator, 0, sizeof(LOCATOR));
        memset(&f_evt_info_event_locator, 0, sizeof(LOCATOR));
    }

STATUS
    DVBEIM_GetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
    {
        STATUS status = ERROR;

        if((NULL != srv_loc) && (NULL != event_loc))
        {
            event_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
            status = GetCurrentEventRef(&(srv_loc->loc.srv_ref), &(event_loc->loc.evt_ref));
        }

        return status;
    }

/* Gets the present event id from EIT-PF */
STATUS DVBEIM_GetPFEvent(_in_ SERVICE_REF *srv_ref, _out_ USHORT *event_id,
      _out_ ULONG *event_end_time)
{
    STATUS status   = ERROR;
    USHORT l_event_id = 0;
    ULONG duration = 0;
    ULONG evt_start_time = 0;
    NDS_TIME evt_time = {0};

    if (srv_ref != NULL)
    {
        status = getDVBCommenceEitPFEnquiry(srv_ref);
        status |= APIPfEvent(srv_ref, (UBYTE)0, &evt_time, &duration, &l_event_id);
        getDVBFinishEitPFEnquiry(srv_ref);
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

    EPGE_DBG(("DVBEIM_GetPFEvent: status: %d", status));
    return status;
}

/* To check whether the requested Id is present in the query array. If not present, no notification has to be sent to
 * JavaEPG.  */
BOOLEAN
    DVBEIM_IsValidGRIDQueryRequest(ULONG request_tag)
{
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    BOOLEAN is_valid = FALSE;
    USHORT loop_index   = 0;

    EPGE_DBG(("DVBEIM_IsValidGRIDQueryRequest: RequestTag: %u", request_tag));

    for ( ; loop_index < MAX_GRID_QUERY_SUPPORTED ;loop_index++)
    {
        if ( (f_grid_query_array[loop_index].in_used == TRUE ) && (f_grid_query_array[loop_index].grid_resp ==
               request_tag))
        {
            is_valid = TRUE;
            break;
        }
    }

    EPGE_DBG(("DVBEIM_IsValidGRIDQueryRequest: is_valid: %d", is_valid));

    return is_valid;
#else
    return TRUE;
#endif
}


STATUS DVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                            _out_ USHORT *series_id)
{
    CRID_INFO crid_info = {0};
    BOOLEAN is_eit_access_allowed = TRUE;
    STATUS status = ERROR;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
     *is_series = FALSE;
    if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL))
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
    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* This function checks that tuned service is available in
grid request servuice list and check whether PF info vailable for
tuned service. */
BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG grid_resp)
{
    BOOLEAN required = FALSE;
    GRID_QUERY *grid_query_data = NULL;

    if (OK == ENGAPIDvbEimGetGridQueryDataThroughGridResponse(grid_resp, &grid_query_data))
    {
        required = IsPFMergeRequired(&(grid_query_data->service_list_data),
            grid_query_data->serv_ref_list_size, grid_query_data->start_time);
    }

    return required;
}
#endif
/*************************static functions***************************/

static STATUS
    GetCurrentEventRef(_in_ SERVICE_REF *srv_ref, _out_ DVB_EVENT_REF *event_ref)
    {
        STATUS                  status          = ERROR;
        USHORT                  event_id        = 0;
        NDS_TIME                evt_time            = {0};
        ULONG                   duration        = 0;
        GENRE_SCH_GRID_EVENT    schedule_info   = {0};
        NDS_TIME                curr_time = {0};
#if API == 31
        ULONG                   ansi_time       =  0;
        USHORT                  mjd             = 0;
        UBYTE                   max_events      = 1;
#endif
        ULONG evt_start_time = 0;
        ULONG evt_end_time = 0;
        ULONG curr_ansi_time = 0;
        BOOLEAN is_valid_eitpf = TRUE;
        STATUS sys_time_status = ERROR;
        USHORT eit_pf_tolerance_time = CLIENT_GetEitPFEventStartTimeTolerance();

        status = getDVBCommenceEitPFEnquiry(srv_ref);

        sys_time_status = APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time, &curr_ansi_time);

        EPGE_DBG(("GetCurrentEventRef ansi_curr_time[0x%x] mutc[0x%x] mjd[0x%x]",
                curr_ansi_time,
                curr_time.mutc,
                curr_time.mjd));
#if API == 31
            status |= APIPFEvent(*srv_ref, (UBYTE)0, &mjd, &ansi_time, &duration, &event_id);
            status |= APIAnsiTimeTypeToNdsTime(&ansi_time, &evt_time);
#else
            status |= APIPfEvent(srv_ref, (UBYTE)0, &evt_time, &duration, &event_id);
#endif
            getDVBFinishEitPFEnquiry(srv_ref);

            EPGE_DBG(("GetCurrentEventRef: APIPfEvent status[%d]",
                    status));

            if (status == OK)
            {
                APINdsTimeToAnsiTimeType(&evt_time, &evt_start_time);
                evt_end_time = evt_start_time + duration;

                EPGE_DBG(("GetCurrentEventRef APIPfEvent ansi_start_time[0x%x] current_time[0x%x]  dur[%d] mutc[0x%x] mjd[0x%x]",
                        evt_start_time, curr_ansi_time, duration,
                        evt_time.mutc, evt_time.mjd));

                /*CQ#626869: Adjust the event start time to consider tolerance time. This changes done
                    as in some scenario EIT-PF event was received before its actual start time and was
                    resulting in failure of event validation */
                evt_start_time = evt_start_time - eit_pf_tolerance_time;

                EPGE_DBG(("GetCurrentEventRef tolerance time = [0x%X] Modified evt start time with tolerance = [0x%X]",
                    eit_pf_tolerance_time, evt_start_time));

                if ((sys_time_status == OK) && (!(evt_start_time <= curr_ansi_time && evt_end_time >= curr_ansi_time)))
                {
                    is_valid_eitpf = FALSE;
                }

                EPGE_DBG(("GetCurrentEventRef is_valid_eitpf[%d]",
                        is_valid_eitpf));
            }

            /* Use the current event on the given service */
            if (status != OK || is_valid_eitpf != TRUE)
            {
                schedule_info.event_start_time = curr_time.mutc;
                schedule_info.event_start_day = curr_time.mjd;
#if API == 31
                status = APISchEventServiceGroup(srv_ref, (UBYTE)0, (UBYTE)0, &schedule_info, &max_events, TRUE);
#else
                status = APISchGetEventInfoByTime(srv_ref, (UBYTE)0, (UBYTE)0, &schedule_info);
#endif
                EPGE_DBG(("GetCurrentEventRef: APISchEventServiceGroup status[%d]",
                        status));

                if (status == OK)
                {
                    event_id = schedule_info.event_id;
                }
                else
                {
                    EPGE_ERROR_DBG(("GetCurrentEventRef:APISchGetEventInfoByTime Failed: return [%d]",status));
                }
            }
            else
            {
                /*MISRA*/
            }

            if(status == OK)
            {
                event_ref->event_id             = event_id;
                event_ref->service_id           = srv_ref->service_id;
                event_ref->transport_stream_id  = srv_ref->transport_stream_id;
                event_ref->original_network_id  = srv_ref->original_network_id;
            }
            else
            {
                EPGE_ERROR_DBG(("GetCurrentEventRef:Failed to get event ref: return [%d]",status));
            }

            EPGE_DBG(("GetCurrentEventRef:event_ref[%d %d %d %d]",event_ref->event_id,event_ref->service_id,event_ref->transport_stream_id,event_ref->original_network_id));
            return status;
    }

/* Destroy the service list */
static void
    DestroyEventList(_in_out_ EVENT_LIST *evt_list)
    {
        evt_list->valid_evt_list = FALSE;
    }


/* Checks for the validity */
static BOOLEAN
    IsValidEventList(_in_ EVENT_LIST *event_list)
    {
        BOOLEAN             ret                 = FALSE         ;

        if(event_list->valid_evt_list == TRUE)
        {
            ret = TRUE;
        }

        return ret;
    }

static STATUS
    initializeEventInfoForGrid(void)
    {
        STATUS  status          = ERROR;
        USHORT  title_length    = 0;
        USHORT  synopsis_length = 0;
        USHORT  evt_count       = 0;
        USHORT  evt_prop_index  = 0;
        USHORT  evt_prop_count  = 0;
        USHORT  evt_prop_type   = 0;

        UBYTE   *buf_ptr        = NULL;
        CRID_INFO *crid_info    = NULL;
        {
            if(EPGE_MAX_TITLE_LENGTH > SINGLE && EPGE_MAX_SYNOPSIS_LENGTH > SINGLE)
            {
                /* Initialize the crid_info, title,synopsis and event property buffer. */
                memset(&f_event_crid_info[0], 0x0, (sizeof(CRID_INFO) * SYSTEM_MAX_NUM_DVB_EVENT_CACHE));
                memset(&f_event_epg_info_bits[0], 0x0, SYSTEM_MAX_NUM_DVB_EVENT_CACHE);
                memset(&f_event_property[0], 0x0, (sizeof(EVENT_PROPERTY) * SYSTEM_MAX_NUM_DVB_EVENT_CACHE * EPGE_MAX_EVENT_PROPERTY));
                memset(&f_event_title[0], 0x0, EPGE_MAX_TITLE_LENGTH);
                memset(&f_event_synposis[0], 0x0, EPGE_MAX_SYNOPSIS_LENGTH);

                for(evt_count=0; evt_count<SYSTEM_MAX_NUM_DVB_EVENT_CACHE; evt_count++)
                {
                    buf_ptr =
                        f_evt_grid_cache.evt_grid[evt_count].event_title = &(f_event_title[title_length]);
                    *buf_ptr = '\0';
                    buf_ptr =
                        f_evt_grid_cache.evt_grid[evt_count].synopsis    = &(f_event_synposis[synopsis_length]);
                    *buf_ptr = '\0';

                    crid_info =
                        f_evt_grid_cache.evt_grid[evt_count].event_crid_info = &(f_event_crid_info[evt_count]);

                    f_evt_grid_cache.evt_grid[evt_count].additional_info = &(f_event_epg_info_bits[evt_count]);

                    /* one event can have multiple property so Engine need to assign different different
                    property type for each event*/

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
        }

        return status;
    }

/* Initialise the cache list parameters */
static void
    InitializeEventList(_in_out_ EVENT_LIST *event_list, _in_ LOCATOR *serv_loc,
        _in_ DVB_EVENT_FILTER *evt_filter, _in_ DVB_EVENT_REF evt_ref_list[])
    {
        NDS_TIME            nds_time            = {0}           ;

#ifdef EVENT_CACHE_SUPPORTED

        SCHEDULE_EVENT  **p_evt_grid_cache   = NULL;

        clearCacheForSameRequest(serv_loc);

        if(f_window_event_list.grid_cache_index < MAX_GRID_ROW )
        {
            p_evt_grid_cache = &(f_window_event_list.grid_cache_list[f_window_event_list.grid_cache_index].event_grid_cache);
        }
        else
        {
            p_evt_grid_cache = &(f_window_event_list.grid_cache_list[0].event_grid_cache);
            f_window_event_list.grid_cache_index = 0;
        }

        initializeEventCache(p_evt_grid_cache, f_window_event_list.grid_cache_index);

        f_evt_grid.evt_grid_serv_loc =
            f_window_event_list.grid_cache_list[f_window_event_list.grid_cache_index++].svc_loc =
            event_list->evt_svc_loc = *serv_loc;

        f_evt_grid.evt_grid = *p_evt_grid_cache;

#else
        f_evt_grid.evt_grid_serv_loc = event_list->evt_svc_loc = *serv_loc;
#endif

        f_evt_grid.evt_grid_filter = event_list->evt_list_filter = *evt_filter;

        /* Covert the time to nds format */
        APIAnsiTimeTypeToNdsTime(&(event_list->evt_list_filter.start_time), &nds_time);

        f_evt_grid.evt_grid = (SCHEDULE_EVENT *)&f_evt_grid_cache;

        if(serv_loc->loc_type == LOCATOR_TYPE_DVB_SERVICE)
        {
            memset(f_evt_grid_cache.evt_grid_item, 0,SYSTEM_MAX_NUM_DVB_EVENT_CACHE*sizeof(GENRE_SCH_GRID_EVENT));
            f_evt_grid.evt_grid_type = EVENT_GRID_TYPE_DVB_NORMAL;
            f_evt_grid.evt_grid->evt_grid_item.event_start_day = nds_time.mjd;
            f_evt_grid.evt_grid->evt_grid_item.event_start_time = nds_time.mutc;
        }
#ifdef FEATURE_NVOD
        else if (serv_loc->loc_type == LOCATOR_TYPE_DVB_REF_SERVICE)
        {
            memset(f_evt_grid_cache.nvod_evt_grid_item, 0,SYSTEM_MAX_NUM_DVB_EVENT_CACHE*sizeof(NVOD_GENRE_REF_EVENT));
            f_evt_grid.evt_grid_type = EVENT_GRID_TYPE_DVB_REF;
            f_evt_grid.evt_grid->nvod_evt_grid_item.ref_event_start_day = nds_time.mjd;
            f_evt_grid.evt_grid->nvod_evt_grid_item.ref_event_start_time = nds_time.mutc;
        }
        else if(serv_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
        {
            memset(f_evt_grid_cache.nvod_ts_grid_item, 0,SYSTEM_MAX_NUM_DVB_EVENT_CACHE*sizeof(NVOD_TIME_SHIFT_EVENT));
            f_evt_grid.evt_grid_type = EVENT_GRID_TYPE_DVB_TS;
            f_evt_grid.evt_grid->nvod_ts_grid_item.ts_event_start_day = nds_time.mjd;
            f_evt_grid.evt_grid->nvod_ts_grid_item.ts_event_start_time = nds_time.mutc;
        }
#endif /* FEATURE_NVOD */

        f_evt_grid.evt_num_in_grid_list = (USHORT)f_evt_grid.evt_grid_filter.num_required_events;

        event_list->evt_list.evt_ref_list.dvb_evt_ref = evt_ref_list;
        event_list->evt_list.evt_ref_list_size = 0;

        event_list->valid_evt_list = FALSE;

    }


/* Checks the equality of the filter */
static BOOLEAN
    IsEqualEventListFilter(_in_ DVB_EVENT_FILTER *filter_1,
        _in_ DVB_EVENT_FILTER *filter_2)
    {
        BOOLEAN             ret                 = TRUE          ;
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

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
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
    STATUS status = ERROR   ;
    USHORT loop_index   = 0;

    if(reset_mask == CANCEL_ALL_REQ)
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
    else if(reset_mask == CANCEL_SPECIFIED_REQ)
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
        EPGE_ERROR_DBG(("ResetGridQueryData: Unknown reset mask %d", reset_mask));
    }

    return status;
}

static BOOLEAN IsMergeRequiredInPseudoPFCase(void)
{
    BOOLEAN is_required = TRUE;
#ifdef FEATURE_PSEUDO_PF
    if (DISABLE_EITPF_SCHEDULING == CLIENT_GetPsuedoPFSchedulingMode())
    {
        is_required = FALSE;
    }
#endif
    return is_required;
}

static BOOLEAN IsPFMergeRequired(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *list_data,
    USHORT service_list_size, ULONG start_time)
{
    BOOLEAN required = FALSE;
    LOCATOR serv_locator = {0};
    EVENT_GRID evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};
    SCHEDULE_EVENT sch_event[PRESENT_FOLLOWING + 1] = {{{0}}}; /* +1 is required because getEitPfEventFromCore
                                                           will try to fill start time for third index*/
    USHORT num_pf_items = 0;
    UBYTE idx = 0;

    if ((TRUE == IsMergeRequiredInPseudoPFCase()) &&
        (TRUE == IsTunedServicePartOfSIQueryRequest(list_data, service_list_size,&idx, &serv_locator)))
    {
        evt_grid.evt_grid_serv_loc = serv_locator;
        evt_grid.evt_grid = (SCHEDULE_EVENT *)sch_event;
        getEitPfEventFromCore(&evt_grid, &num_pf_items, start_time);
        if (num_pf_items > 0)
        {
            required = TRUE;  /*  Set status as OK and PF updation is handled in ENGAPIDvbEimCreateGridSiDataListCache */
        }
    }

    return required;
}

/* This function checks whether current tuned service is available in
SI query service list */
static BOOLEAN IsTunedServicePartOfSIQueryRequest(_in_ SI_QUERY_EPG_SERVICE_LIST_DATA *service_list_data,
    _in_ USHORT num_services, _out_ UBYTE *service_index, _out_ LOCATOR *serv_locator)
{
    STATUS status = ERROR;
    BOOLEAN tuned_service_available = FALSE;
    EPG_SERVICE_INFO service_info = {{0}};
    USHORT idx = 0;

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

    return tuned_service_available;
}

/* Function to skip past events from the grid event list and return the index
for current event */
static UBYTE GetCurrentEventIndexFromGridEventList(_in_ GRID_SERVICE_INFO *grid_resp_serv)
{
    STATUS status = ERROR;
    UBYTE grid_cnt = 0;
    NDS_TIME event_end_time = {0};
    NDS_TIME current_time = {0};

    /* Find time difference between current time and grid event start time*/
    for (grid_cnt = 0; grid_cnt < grid_resp_serv->no_of_events; grid_cnt++)
    {
        event_end_time = grid_resp_serv->p_grid_event[grid_cnt].start_date_time;
        status = APIAddSecondsToNdsTime(&event_end_time,
            grid_resp_serv->p_grid_event[grid_cnt].event_duration);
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
    UBYTE *evt_synopsis = NULL;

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
    if (OK == getDVBEitPFEventDescription(evt_loc, &evt_synopsis))
    {
        APIStrCpy(grid_event->synopsis, evt_synopsis);
    }
}
static void FillPFGridEventInfo(_in_ GENRE_SCH_GRID_EVENT *sch_grid_event,
    _in_ LOCATOR *evt_loc, _in_out_ PF_GRID_EVENT_INFO *pf_grid_event)
{
    UBYTE *evt_synopsis = NULL;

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
    if (OK == getDVBEitPFEventDescription(evt_loc, &evt_synopsis))
    {
        APIStrCpy(pf_grid_event->synopsis, evt_synopsis);
    }
  }

/* merge PF events in schedule */
static STATUS PopulateGridEventInfoFromPF(_in_ USHORT pf_evt_id,
    _in_ LOCATOR *evt_grid_serv_loc, _in_ GRID_MERGE_TYPE merge_type,
    _in_ ULONG window_start_time, _in_ ULONG window_duration,
    _in_out_ GRID_EVENT_INFO *grid_event)
{
    STATUS status = ERROR;
    SCHEDULE_EVENT schedule_evt = {{0}};
    LOCATOR evt_loc = {0};
    NDS_TIME nds_time = {0};
    ULONG evt_start_time = 0;

    /* Popultae PF event locator */
    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    evt_loc.loc.evt_ref.event_id = pf_evt_id;
    PopulateDVBEventRefFromServiceRef(&(evt_grid_serv_loc->loc.srv_ref), &(evt_loc.loc.evt_ref));

    status = ENGAPIDvbEimGetEventInfo(&evt_loc, &schedule_evt);

    if (OK == status)
    {
        nds_time.mjd = schedule_evt.evt_grid_item.event_start_day;
        nds_time.mutc = schedule_evt.evt_grid_item.event_start_time;
        APINdsTimeToAnsiTimeType(&nds_time, &evt_start_time);

        EPGE_DBG(("PopulateGridEventInfoFromPF: evt_start_time[%d] "
            "window_start_time[%d] window_duration[%d]",
            evt_start_time, window_start_time, window_duration));

        /* Check and copy the event which are lies in GRID window */
        if ((window_duration == 0) ||
            (evt_start_time < (window_start_time + window_duration)))
        {
            UpdateGridEventOldInfo(&(schedule_evt.evt_grid_item),
                &evt_loc, merge_type, grid_event);
        }
        else
        {
            status = ERROR;
            EPGE_DBG(("PopulateGridEventInfoFromPF: Event not lies in window"));
        }
    }

    EPGE_DBG(("PopulateGridEventInfoFromPF: status = %d",status));
    return status;
}


/* Function to update the PF events in schedule event list for currently tuned service.
present and following events are compared respectively with first and second events
of grid event list.
The update logic is based on 1.Event reference comparision 2. If first case fails
check the EIT-PF events falls with in grid events. */
static STATUS UpdateGridEventInfoWithPF(_in_ LOCATOR serv_locator,
    _in_ UBYTE current_serv_idx, _in_ ULONG start_time,
    _in_ ULONG window_duration, _in_out_ GRID_WINDOW_RESP *grid_resp)
{
    BOOLEAN need_pf_insertion = TRUE;
    STATUS status = OK;
    USHORT num_element = 0;
    USHORT pf_evt_id = 0;
    UBYTE num_pf_items = 0;
    UBYTE grid_cnt = 0;
    UBYTE pf_index = 0;
    UBYTE merge_count = 0;
    UBYTE reference_index = 0;
    UBYTE curr_evt_index = 0;
    UBYTE pf_ins_count = 0;
    UBYTE n_conflict_events = 0;
    UBYTE latest_evt_index = 0;
    EVENT_GRID evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};
    SCHEDULE_EVENT sch_event[PRESENT_FOLLOWING + 1] = {{{0}}}; /* +1 is required because getEitPfEventFromCore
                                                           will try to fill start time for third index*/

    GRID_SERVICE_INFO *grid_resp_serv = (GRID_SERVICE_INFO *)(&(grid_resp->grid_resp_serv[current_serv_idx]));

    evt_grid.evt_grid_serv_loc = serv_locator;
    evt_grid.evt_grid = (SCHEDULE_EVENT *)sch_event;

    /* Get PF events */
    status = getEitPfEventFromCore(&evt_grid, &num_element, start_time);
    EPGE_DBG(("UpdateGridEventInfoWithPF: getEitPfEventFromCore: status = %d, num_pf_items = %d",status, num_element));

    if (num_element > 0)
    {
        status = OK;
        /* [1st if condition]-> The Present event is there but the Following
            event is not there then also we have to proceed and update. */

        num_pf_items = (UBYTE)num_element;

        EPGE_DBG(("UpdateGridEventInfoWithPF: no_of_events = %d",grid_resp_serv->no_of_events));

        if (grid_resp_serv->no_of_events == 0)
        {
            /* Tuned service EIT-SCH list is not available. Directly add PF events*/
            for(grid_cnt = 0, pf_index = 0; pf_index < num_pf_items && pf_ins_count < grid_resp->no_of_events; pf_index++)
            {
                pf_evt_id = (&((evt_grid.evt_grid)->evt_grid_item))[pf_index].event_id;
                if (OK == PopulateGridEventInfoFromPF(pf_evt_id,
                        &(evt_grid.evt_grid_serv_loc),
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
        if ((pf_ins_count != 0) || (merge_count != 0) || (curr_evt_index != 0))
        {
            latest_evt_index = curr_evt_index +pf_ins_count + merge_count-1;
        }
            /* Check if any conflicting events for same time introduced due to PF insertion or overwrite */
            n_conflict_events = RemoveConflictingEventsFromGridResponse(grid_resp_serv, latest_evt_index);/*array index pointing to the latest inserted or merge PF event*/
        }
        /* Update number of events after PF merging / insertion and removal of conflicts */
        grid_resp_serv->no_of_events += pf_ins_count + merge_count - n_conflict_events;
        status = OK;
    }

    EPGE_DBG(("UpdateGridEventInfoWithPF: status = %d",status));

    return status;
}
#endif

static void InsertPFEventsIntoGridResposne(_in_out_ GRID_SERVICE_INFO *grid_resp_serv,
        UBYTE curr_evt_index, UBYTE pf_ins_count, _in_ UBYTE max_events)
{
    UBYTE pf_index = 0;
    UBYTE n_events_to_shift = 0;
    /* Create empty slots for PF info */

    /* Take care of boundary conditions */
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

    /* Cautioulsy commented below code. Clearing the current contents not required, as we are overwriting immediately. */
    /* memset(&(grid_resp_serv->p_grid_event[curr_evt_index]), 0, sizeof(GRID_EVENT_INFO) * pf_ins_count); */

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
    NDS_TIME ref_event_endtime = {0};
    NDS_TIME grid_event_endtime = {0};
    LONG event_duration = 0;
    UBYTE event_count = 0;
    UBYTE n_events_to_shift = 0;
    UBYTE n_conflict_events = 0;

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
        /*  No need to reset duplicate events tail end of the grid, as grid_resp_serv->no_of_events
            updated properly! */
    }

    return n_conflict_events;
}

static BOOLEAN NeedPFEventBeInserted(_in_ GENRE_SCH_GRID_EVENT *pf_event,
                _in_ GRID_SERVICE_INFO *grid_resp_serv,  _in_ UBYTE reference_index, _in_ ULONG req_start_time)
{
    BOOLEAN need_to_insert = FALSE;
    NDS_TIME pf_event_start_time = {0};
    NDS_TIME pf_event_end_time = {0};
    NDS_TIME req_window_start_time = {0};

    pf_event_start_time.mjd = pf_event->event_start_day;
    pf_event_start_time.mutc = pf_event->event_start_time;

    pf_event_end_time = pf_event_start_time;
    APIAddSecondsToNdsTime(&pf_event_end_time, pf_event->event_duration);

    APIAnsiTimeTypeToNdsTime(&req_start_time, &req_window_start_time);

    /* Check if PF event end time falls in between Request Window Start time and Grid response event start time.
        If so, we need to insert this PF event. */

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
    STATUS status = ERROR;

    GRID_MERGE_TYPE merge_type = MERGE_TYPE_EVENT_REF_NONE;

    GENRE_SCH_GRID_EVENT *pf_event = &((&evt_grid->evt_grid->evt_grid_item)[pf_index]); /* Read carefully! :) */

    merge_type = (pf_event->event_id == grid_resp_serv->p_grid_event[reference_index].event_id)?
                                    MERGE_TYPE_EVENT_REF_BASED : MERGE_TYPE_EVENT_OVERLAP_BASED;
    status = PopulateGridEventInfoFromPF(pf_event->event_id,
                            &evt_grid->evt_grid_serv_loc, merge_type,
                            start_time, window_duration,
                            &(grid_resp_serv->p_grid_event[reference_index]));

    return status;
}

static void FillPFEventInfoToCache(_in_ EVENT_GRID *evt_grid, _in_ UBYTE pf_index)
{
    STATUS status = ERROR;
    SCHEDULE_EVENT schedule_evt = {{0}};
    LOCATOR evt_loc = {0};
    GENRE_SCH_GRID_EVENT *pf_event = &((&evt_grid->evt_grid->evt_grid_item)[pf_index]); /* Read carefully! :) */
     /* Popultae PF event locator */
    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    evt_loc.loc.evt_ref.event_id = pf_event->event_id;
    PopulateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), &(evt_loc.loc.evt_ref));

    status = ENGAPIDvbEimGetEventInfo(&evt_loc, &schedule_evt);

    FillPFGridEventInfo(&schedule_evt.evt_grid_item, &evt_loc, &f_pf_grid_event_info[pf_index]);

}

/* get the event list from the core */
static STATUS
    getEventServiceGroupFromCore(_in_out_ EVENT_GRID *evt_grid, _in_ USHORT grid_start_index,
        _in_out_ USHORT *num_element)
    {
        STATUS              status                  = ERROR                 ;
        UBYTE               max_element             = 0                     ;
        UBYTE               max_element_on_error    = 0                     ;

        BOOLEAN             use_on_demand_requests  = FALSE                 ;

#ifdef EVENT_CACHE_SUPPORTED
        USHORT              max_evt_name_size       = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
#else
        USHORT              max_evt_name_size       = 0                     ;
#endif

        GENRE_SCH_GRID_EVENT    *sch_grid_item_base_address         = NULL  ;
#ifdef FEATURE_NVOD
        NVOD_GENRE_REF_EVENT    *nvod_grid_item_base_address        = NULL  ;
        NVOD_TIME_SHIFT_EVENT   *nvod_ts_grid_item_base_address     = NULL  ;
#endif /* FEATURE_NVOD */

        max_element =(UBYTE) *num_element;

        use_on_demand_requests = CLIENT_EnableOnDemandRequests();

        if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)
        {
            /* Normal Event */
            sch_grid_item_base_address = ( GENRE_SCH_GRID_EVENT *)&((evt_grid->evt_grid)->evt_grid_item);
            status = APISchEventServiceGroup(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
                                            PRESENT_EVENT_INCLUDED, max_evt_name_size, sch_grid_item_base_address + grid_start_index,
                                            &max_element, use_on_demand_requests);

            if(status != OK)
            {
                /* NOTE: This change has been added as a workaround for core. CQ 123167.
                         Once the Core fix is available this piece of code needs to removed */

                /* Start Work around to fix CQ 123167 */

                /*if(max_element < (UBYTE) *num_element)
                {
                    max_element_on_error = 1;
                    status = APISchEventServiceGroup(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
                                                     PRESENT_EVENT_EXCLUDED, 0,
                                                     sch_grid_item_base_address + grid_start_index + max_element,
                                                     &max_element_on_error, FALSE);
                    max_element += max_element_on_error;
                }*/
                /* End Work around to fix CQ 123167 */

                if(max_element < (UBYTE) *num_element)
                {
                    max_element_on_error = (UBYTE) *num_element - max_element;
                    status = APISchEventServiceGroup(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
                                                     PRESENT_EVENT_EXCLUDED, max_evt_name_size,
                                                     sch_grid_item_base_address + grid_start_index + max_element,
                                                     &max_element_on_error, use_on_demand_requests);
                }

                max_element += max_element_on_error;
                status = OK;
            }
        }
#ifdef FEATURE_NVOD
        else if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_REF)
        {
            /* NVOD Ref Event */
            nvod_grid_item_base_address = (NVOD_GENRE_REF_EVENT *)&((f_evt_grid.evt_grid->nvod_evt_grid_item));
            status = APISchRefEventServiceGroup(&(f_evt_grid.evt_grid_serv_loc.loc.srv_ref),
                                            PRESENT_EVENT_INCLUDED, max_evt_name_size, nvod_grid_item_base_address + grid_start_index,
                                            &max_element, use_on_demand_requests);
        }
        else
        {
            /* NVOD TS Event */
            nvod_ts_grid_item_base_address = (NVOD_TIME_SHIFT_EVENT *)&((f_evt_grid.evt_grid)->nvod_ts_grid_item);
            status = APISchTsEventServiceGroup(&(f_evt_grid.evt_grid_serv_loc.loc.evt_ref),
                                                PRESENT_EVENT_INCLUDED, nvod_ts_grid_item_base_address + grid_start_index,
                                                &max_element, use_on_demand_requests);
        }
#endif /* FEATURE_NVOD */

        *num_element = max_element;

        return status;
    }

static STATUS
    getEitPfEventFromCore(_in_out_ EVENT_GRID *evt_grid,_in_out_ USHORT *num_element, _in_ ULONG start_time)
    {
        STATUS              status                  = ERROR;
        NDS_TIME            Pftime                  = {0};
        ULONG               Pfdur                   = 0;
        USHORT              Pfev_id                 = 0;
        USHORT              evt_index                   = 0;
        ULONG               evt_start_time          = 0;
        USHORT              grid_start_index        = 0;
        NDS_TIME            nds_time                = {0};
        DVB_EVENT_REF       dvb_event_ref           = {0};
        UBYTE               content                 = 0;
        UBYTE               user                    = 0;
        while(evt_index < PRESENT_FOLLOWING)
        {
            status = getDVBCommenceEitPFEnquiry(&(evt_grid->evt_grid_serv_loc.loc.srv_ref));
            if(status == OK)
            {
                status = getDVBEitPFEvent(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), (UBYTE)evt_index, &Pftime,&Pfdur,&Pfev_id);
                getDVBFinishEitPFEnquiry(&(evt_grid->evt_grid_serv_loc.loc.srv_ref));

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
                    EPGE_DBG(("getEitPfEventFromCore[APIPfEventContent]: Return status %d",status));
                    if( status == OK )
                    {
                        (&((evt_grid->evt_grid)->evt_grid_item))[grid_start_index].event_genre = content;
                    }
                    else
                    {
                        /***
                            ULive00492708
                            The Genere is a optional property.
                            The Event List creation should not throw exception if genre information
                            is not aquired from CORE.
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

        return status;
    }

/* Filters the Event grid */
static STATUS
    FilterEventGridList(_in_out_ EVENT_LIST *evt_list, _in_out_ EVENT_GRID *evt_grid,
    _in_ USHORT grid_start_index, _in_out_ USHORT *num_element)
    {
        STATUS              status              = ERROR         ;
        USHORT              evt_index               = 0             ;
        USHORT              read_index          = 0             ;
        USHORT              filter_evt_genre            = 0             ;
        UBYTE               core_evt_genre          = 0             ;

        GENRE_SCH_GRID_EVENT    *sch_grid_item_address          = NULL          ;
#ifdef FEATURE_NVOD
        NVOD_GENRE_REF_EVENT    *nvod_grid_item_address         = NULL          ;
#endif /* FEATURE_NVOD */
        USHORT              evt_genre_mask                      = 0;

        filter_evt_genre = evt_list->evt_list_filter.genre_type;
        evt_genre_mask      = evt_list->evt_list_filter.genre_mask;

         if(evt_grid->evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)
         {
             for(evt_index = grid_start_index; read_index < *num_element; read_index++)
             {
            /* copy the event id data to the list */
                sch_grid_item_address = ((GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item)) + read_index;
                core_evt_genre  = sch_grid_item_address->event_genre;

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
#ifdef FEATURE_NVOD
            else if(evt_grid->evt_grid_type == EVENT_GRID_TYPE_DVB_REF)
            {
                for(evt_index = grid_start_index; read_index < *num_element; read_index++)
                {
                    nvod_grid_item_address = ((NVOD_GENRE_REF_EVENT *)&((f_evt_grid.evt_grid)->nvod_evt_grid_item)) + read_index;
                    core_evt_genre  = nvod_grid_item_address->event_genre;
                    if(MATCH_GENRE(filter_evt_genre, core_evt_genre, evt_genre_mask))
                    {
                        evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].event_id =
                            (&((evt_grid->evt_grid)->nvod_evt_grid_item))[read_index].ref_event_id;

                        PopulateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
                            &(evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index]));

                        evt_index++;
                    }

                }
                 status = OK;
            }
            else if(evt_grid->evt_grid_type == EVENT_GRID_TYPE_DVB_TS)
            {
                for(evt_index = grid_start_index; read_index < *num_element; read_index++)
                {
                    evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].event_id =
                            (&((evt_grid->evt_grid)->nvod_ts_grid_item))[read_index].ts_event_id;

                    evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].original_network_id =
                        (&((evt_grid->evt_grid)->nvod_ts_grid_item))[read_index].ts_service_ref.original_network_id;

                    evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].transport_stream_id =
                        (&((evt_grid->evt_grid)->nvod_ts_grid_item))[read_index].ts_service_ref.transport_stream_id;

                    evt_list->evt_list.evt_ref_list.dvb_evt_ref[evt_index].service_id =
                        (&((evt_grid->evt_grid)->nvod_ts_grid_item))[read_index].ts_service_ref.service_id;

                    evt_index++;
                }
                status = OK;
            }
#endif /* FEATURE_NVOD */

        *num_element = evt_index;

        return status;
    }

/* Create the list in the cache */
static STATUS
    createEventList(_in_out_ EVENT_LIST *evt_list)
    {
        STATUS              status              = ERROR         ;
        USHORT              evt_index           = 0             ;
        USHORT              num_items           = 0             ;
        ULONG               filter_end_time     = 0             ;
        ULONG               grid_end_time       = 0             ;
        NDS_TIME            nds_time            = {0}           ;
        NDS_TIME            next_event_nds_time = {0}           ;
        USHORT              approx_num_item     = 0;

        DVB_EVENT_FILTER        *event_filter               = NULL  ;
        GENRE_SCH_GRID_EVENT    *sch_grid_item_address      = NULL  ;
#ifdef FEATURE_NVOD
        NVOD_GENRE_REF_EVENT    *nvod_grid_item_address     = NULL  ;
        NVOD_TIME_SHIFT_EVENT   *nvod_ts_grid_item_address  = NULL  ;
#endif /* FEATURE_NVOD */

        event_filter = &(evt_list->evt_list_filter);

#ifndef FEATURE_EITPF_OTHERS
        if(IsTunedService(&(evt_list->evt_svc_loc)) == OK)
#endif  /*FEATURE_EITPF_OTHERS*/
        {
            status = getEitPfEventFromCore(&f_evt_grid,&num_items, evt_list->evt_list_filter.start_time);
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
        if(((event_filter->filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) == DVB_EVENT_FILTER_DURATION_MASK)
        {
            /* Assume events are 30 mins length */
            approx_num_item =(USHORT) ((evt_list->evt_list_filter.duration)/(1800) + 1);
            filter_end_time = evt_list->evt_list_filter.start_time + evt_list->evt_list_filter.duration;
        }
        else
        {
            if(f_evt_grid.evt_num_in_grid_list >= evt_index)
            {
                approx_num_item = f_evt_grid.evt_num_in_grid_list - evt_index;
            }
            else
            {
                approx_num_item = 0;
                evt_index = f_evt_grid.evt_num_in_grid_list;
            }
        }

        if(approx_num_item >= (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW))
        {
            num_items = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) - 1;
        }
        else
        {
            num_items = approx_num_item;
        }

        while(evt_index < (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW))
        {
            if(num_items > 0)
            {
                if((evt_index + num_items) > (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW))
                {
                    num_items = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) - evt_index;
                }
                status = getEventServiceGroupFromCore(&f_evt_grid, evt_index, &num_items);
            }

            if((status == OK) && (num_items != 0))
            {
                evt_index += num_items;
            }
            else if (status != OK)
            {
                break;
            } /* In case number of events returned from schedulre is zero. Don't break
               immediately here. Instead make sure that grid end time is less then
               filter end time for the events collected from EIT-PF.
               CQ - ULive00784984*/

            if((((event_filter->filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) ==
                DVB_EVENT_FILTER_DURATION_MASK)&&(0 < evt_index))
            {
                if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)
                {
                    sch_grid_item_address = (GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item);
                    nds_time.mjd = sch_grid_item_address[evt_index-1].event_start_day;
                    nds_time.mutc = sch_grid_item_address[evt_index-1].event_start_time;

                    next_event_nds_time = nds_time;
                    APIAddSecondsToNdsTime(&next_event_nds_time, sch_grid_item_address[evt_index-1].event_duration);
                    sch_grid_item_address[evt_index].event_start_day = next_event_nds_time.mjd;
                    sch_grid_item_address[evt_index].event_start_time = next_event_nds_time.mutc;
                }
#ifdef FEATURE_NVOD
                else if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_REF)
                {
                    nvod_grid_item_address = (NVOD_GENRE_REF_EVENT *)&((f_evt_grid.evt_grid->nvod_evt_grid_item));
                    nds_time.mjd = nvod_grid_item_address[evt_index-1].ref_event_start_day;
                    nds_time.mutc = nvod_grid_item_address[evt_index-1].ref_event_start_time;

                    next_event_nds_time = nds_time;
                    APIAddSecondsToNdsTime(&next_event_nds_time, nvod_grid_item_address[evt_index-1].ref_event_duration);
                    nvod_grid_item_address[evt_index].ref_event_start_day = next_event_nds_time.mjd;
                    nvod_grid_item_address[evt_index].ref_event_start_time = next_event_nds_time.mutc;
                }
                else if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_TS)
                {
                    nvod_ts_grid_item_address = (NVOD_TIME_SHIFT_EVENT *)&((f_evt_grid.evt_grid)->nvod_ts_grid_item);
                    nds_time.mjd = nvod_ts_grid_item_address[evt_index-1].ts_event_start_day;
                    nds_time.mutc = nvod_ts_grid_item_address[evt_index-1].ts_event_start_time;

                    next_event_nds_time = nds_time;
                    APIAddSecondsToNdsTime(&next_event_nds_time, nvod_ts_grid_item_address[evt_index-1].ts_event_duration);
                    nvod_ts_grid_item_address[evt_index].ts_event_start_day = next_event_nds_time.mjd;
                    nvod_ts_grid_item_address[evt_index].ts_event_start_day = (USHORT)next_event_nds_time.mutc;
                }
#endif /* FEATURE_NVOD */

                /* GRID end time should be the last event's end time */
                APINdsTimeToAnsiTimeType(&next_event_nds_time, &grid_end_time);

                if((grid_end_time > filter_end_time) && (f_evt_grid.evt_grid_type != EVENT_GRID_TYPE_DVB_REF))
                {
                    /* Recalculate the GRID end time to return the last event in GRID query */
                    APINdsTimeToAnsiTimeType(&nds_time, &grid_end_time);
                    while((grid_end_time > filter_end_time) && (evt_index > 0))
                    {
                        evt_index--;

                        if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)
                        {
                            nds_time.mjd = sch_grid_item_address[evt_index-1].event_start_day;
                            nds_time.mutc = sch_grid_item_address[evt_index-1].event_start_time;
                        }
#ifdef FEATURE_NVOD
                        /* TODO: Do the proper fix. */
                        /*else if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_REF)
                                        {
                                            nds_time.mjd = nvod_grid_item_address[index-1].ref_event_start_day;
                                            nds_time.mutc = nvod_grid_item_address[index-1].ref_event_start_time;
                                        }*/
                        else if(f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_TS)
                        {
                            nds_time.mjd = nvod_ts_grid_item_address[evt_index-1].ts_event_start_day;
                            nds_time.mutc = nvod_ts_grid_item_address[evt_index-1].ts_event_start_time;
                        }
#endif /* FEATURE_NVOD */

                        APINdsTimeToAnsiTimeType(&nds_time, &grid_end_time);
                    }

                    break;
                }
                /* The number of events returned from scheduler is zero. Break */
                if (num_items == 0)
                {
                    break;
                }
            }
            else if( ((((event_filter->filter_mask) & DVB_EVENT_FILTER_NUM_EVENT_MASK) ==
                        DVB_EVENT_FILTER_NUM_EVENT_MASK) && (evt_index >= f_evt_grid.evt_num_in_grid_list)) ||
                        (f_evt_grid.evt_grid_type != EVENT_GRID_TYPE_DVB_NORMAL) )
            {
                break;
            }
            else if((((event_filter->filter_mask) & DVB_EVENT_FILTER_NUM_EVENT_MASK) ==
                        DVB_EVENT_FILTER_NUM_EVENT_MASK) && (evt_index < f_evt_grid.evt_num_in_grid_list))
            {
                /* The number of events returned from scheduler is zero. Break */
                if (num_items == 0)
                {
                    break;
                }
                if((f_evt_grid.evt_grid_type == EVENT_GRID_TYPE_DVB_NORMAL)&&(evt_index > 0))
                {
                    num_items = f_evt_grid.evt_num_in_grid_list - evt_index;
                    sch_grid_item_address = (GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item);
                    nds_time.mjd = sch_grid_item_address[evt_index-1].event_start_day;
                    nds_time.mutc = sch_grid_item_address[evt_index-1].event_start_time;

                    next_event_nds_time = nds_time;
                    APIAddSecondsToNdsTime(&next_event_nds_time, sch_grid_item_address[evt_index-1].event_duration);
                    sch_grid_item_address[evt_index].event_start_day = next_event_nds_time.mjd;
                    sch_grid_item_address[evt_index].event_start_time = next_event_nds_time.mutc;
                }
                /** to do check for other grid types */
                else
                {
                    break;
                }
            }
            if (num_items == 0)
            {
                break;
            }
        } /* End while (evt_index < SYSTEM_MAX_NUM_DVB_EVENT_CACHE)  */

        if(status == OK)
        {
            num_items = evt_index;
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

/* Reterive and cache the event information from the core */
static STATUS
    getDVBEventInfo(_in_ LOCATOR *evt_loc, _in_out_ SCHEDULE_EVENT *evt_info)
    {

        static SCHEDULE_EVENT event_general_info = {{0}};
        static UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
        STATUS status = ERROR;
        BOOLEAN is_equal = FALSE;

#ifdef EVENT_CACHE_SUPPORTED
        SCHEDULE_EVENT      *evt_info_temp      = NULL              ;
#endif /*EVENT_CACHE_SUPPORTED*/

        /* \note: The same kind of functionality done in lps_dvbeim.c(getDVBEventInfo),
         * so please ensure changes in this function and corresponding static function calls
         * required in LPS or not
         */
        /* compare a locator */
        status = ENGAPIAppBaseEqualLocator(evt_loc, &f_evt_info_event_locator, &is_equal);
        EPGE_DBG(("getDVBEventInfo: ENGAPIAppBaseEqualLocator: is_equal[%d] status[%d]",
            is_equal, status));
        if((status == OK) && (is_equal == FALSE))
        {
            status = ERROR;
            memset(event_title, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));
            memset(&event_general_info, 0, sizeof(SCHEDULE_EVENT));
            if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
            {
                (evt_info->evt_grid_item).event_name = NULL;

#ifndef FEATURE_EITPF_OTHERS
                status = IsTunedService(evt_loc);
                /*Currently tuned service*/
                if(status == OK)
#endif  /*FEATURE_EITPF_OTHERS*/
                {
                    status = ENGAPIDvbEimGetDVBEitPFInfo(evt_loc, evt_info);
                }
#ifdef EVENT_CACHE_SUPPORTED
                if(status != OK)
                {
                    /* Try to get the event info from Engine cache */
                    status = searchEventInfoInCache(evt_loc, (GENRE_SCH_GRID_EVENT **)&evt_info_temp);
                    if(status == OK)
                    {
                        *evt_info = *evt_info_temp;
                    }
                }
#endif
                if(status != OK)
                {
                    /* get the event info from core */
                    status = APISchGetEventInfoByEventId(&(evt_loc->loc.evt_ref), (GENRE_SCH_GRID_EVENT *)evt_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
                }
            }
#ifdef FEATURE_NVOD
            else if(evt_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
            {
                (evt_info->nvod_evt_grid_item).event_name = NULL;
                /* get the event info from core */
                status = APISchGetRefEventInfoByEventId(&(evt_loc->loc.evt_ref),
                                                            (NVOD_GENRE_REF_EVENT *)evt_info);
            }
            else if(evt_loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
            {
                status = APISchGetTsEventInfoByEventId(&(evt_loc->loc.evt_ref), &(evt_loc->extra_info.ts_evt_ref),
                                                        (NVOD_TIME_SHIFT_EVENT *)evt_info);
            }
#endif /* FEATURE_NVOD */

            if(status == OK)
            {
                f_evt_info_event_locator = *evt_loc;
                event_general_info = *evt_info;
                APIStrnCpy(event_title, evt_info->evt_grid_item.event_name, EPGE_NV_MAX_EVENT_NAME_SIZE+1);
                event_general_info.evt_grid_item.event_name = event_title;
                EPGE_DBG(("getDVBEventInfo: Event Name: [%s]", event_general_info.evt_grid_item.event_name));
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
            EPGE_DBG(("getDVBEventInfo: Name returned: [%s]", evt_info->evt_grid_item.event_name));
        }

        return status;
    }

/* Reterive and cache the extended event information from the core */
static STATUS
    getExtendedEventInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
    {
        static EXTENDED_EVENT_INFO              event_extended_info             = {0}       ;
        static UBYTE                            event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]        = {0}   ;
        static UBYTE                            event_synposis[SYNOPSIS_MAX_SIZE + 1]       = {0}   ;

        STATUS              status              = ERROR             ;
        SERVICE_REF         serv_ref            = {0}               ;
        BOOLEAN             is_equal            = FALSE             ;
        USHORT len_1 = 0, len_2 = 0;

        /* \note: The same kind of functionality done in lps_dvbeim.c(getExtendedEventInfo),
         * so please ensure changes in this function and corresponding static fution calls
         * required in LPS or not
         */
        APIStrLen(event_title, &len_1);
        APIStrLen(event_synposis, &len_2);

        /* compare a locator */
        status = ENGAPIAppBaseEqualLocator(evt_loc, &f_ext_evt_info_event_locator, &is_equal);
        EPGE_DBG(("getExtendedEventInfo: ENGAPIAppBaseEqualLocator: is_equal[%d] status[%d]",
            is_equal, status));
        if((status == OK) && ( (is_equal == FALSE) || (len_1 <= 2) ||(len_2 <= 2)) )
        {
            memset(event_title, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));
            memset(event_synposis, 0, (SYNOPSIS_MAX_SIZE + 1));
            memset(&event_extended_info, 0, sizeof(EXTENDED_EVENT_INFO));

            /* prepare it for the core query */
            serv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
            serv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
            serv_ref.service_id = evt_loc->loc.evt_ref.service_id;

            evt_ext_info->event_title = event_title;
            evt_ext_info->event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
            evt_ext_info->event_synopsis = event_synposis;
            evt_ext_info->event_synopsis_length = SYNOPSIS_MAX_SIZE;

            /* get the extended event info from the core */
            if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
            {
#ifndef FEATURE_EITPF_OTHERS
                status = IsTunedService(evt_loc);
                /*Currently tuned service*/
                if(status == OK)
#endif  /*FEATURE_EITPF_OTHERS*/
                {
                    status = getDVBExtendedEitPFInfo(evt_loc, evt_ext_info);
                }

                if(status != OK)
                {
                    status = APIGetExtendedEventInfo(&serv_ref, evt_loc->loc.evt_ref.event_id, evt_ext_info);
                }
            }
#ifdef FEATURE_NVOD
            else if(evt_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
            {
                status = APIGetExtendedRefEventInfo(&serv_ref, evt_loc->loc.evt_ref.event_id, evt_ext_info);
            }
#endif /* FEATURE_NVOD */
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

        /* copy the data */
        if(status == OK)
        {
            *evt_ext_info = event_extended_info;
            EPGE_DBG(("getExtendedEventInfo: Returning Name: [%s]", event_extended_info.event_title));
        }

        return status;
    }


/* It is not required to check for currently tuned service if EITPF Others is scheduled.
 * If EITPF Others support is not there, we need check for currently tuned service.
 */
/* Compares sent service locator & current decoder service locator */
static STATUS IsTunedService(_in_ LOCATOR *evt_loc)
{
    STATUS          status      = ERROR;
    LOCATOR         service_loc = {0};
    SERVICE_REF     service_ref = {0};
    XCONNECTION     xconnection = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    CONTEXT_ID      context_id_list[MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT          used_no_contexts = 0;
    USHORT          list_index = 0;

    /* Get the context id list of all used context */
    if (ENGAPIStreamStateGetContextIDList(context_id_list,
            &used_no_contexts) == OK)
    {
        /* Loop through all the context and find whether the service is
         * tuned in any of the context */
        for (list_index = 0; list_index < used_no_contexts; list_index++)
        {
            stream_type = STREAM_TYPE_NONE;
            xconnection = XCONNECTION_INVALID;

            ENGAPIStreamStateGetCurrentDecoderInfoEx(
                context_id_list[list_index], &xconnection, &stream_type);

            /* Compare the service locator only if stream_type is STREAM_TYPE_LIVE
               or STREAM_TYPE_REVIEWBUFFER_PLAYBACK */
            if (stream_type == STREAM_TYPE_LIVE ||
                    stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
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

                /* ULive00677442  if stream type is STREAM_TYPE_LIVE or
                   STREAM_TYPE_REVIEWBUFFER_PLAYBACK then only we need to query
                   for the current decoder service locator, this is the appropriate
                   API to get current decoding service locator. */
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

static USHORT
    getServiceType(_in_ LOCATOR *evt_loc)
    {
        LOCATOR             srv_loc = {0};
        DVB_SERVICE_INFO    service_info = {0};

        /* \note: The same kind of functionality done in lps_dvbeim.c(getServiceType),
         * so please ensure changes in this function and corresponding static fution calls
         * required in LPS or not
         */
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

/*Retrieve and cache the Extended EITPF Info from the core if it has/is PF*/

static STATUS
    getDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
    {
        BOOLEAN             is_pfsch                = FALSE;
        STATUS              status                  = ERROR;
        STATUS              Pfret                   = ERROR;
        NDS_TIME            Pftime                  = {0};
        ULONG               Pfdur                   = 0;
        USHORT              Pfev_id                 = 0;
        UBYTE               Pfuser_nibbles          = 0;
        UBYTE               Pfevent_content         = 0;
        UBYTE               Pfevent_rating          = 0;
        USHORT              str_len                 = 0;
        SERVICE_REF         ser_ref                 = {0};
        UBYTE               *evt_name               = NULL;
        UBYTE               *evt_synopsis           = NULL;

        /* \note: The same kind of functionality done in lps_dvbeim.c(getDVBExtendedEitPFInfo),
         * so please ensure changes in this function and corresponding static fution calls
         * required in LPS or not
         */
        ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
        ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
        ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

        status = getDVBCommenceEitPFEnquiry(&ser_ref);

        if(status == OK)
        {
            /* Present Event */
            getDVBEitPFEvent(&ser_ref, (UBYTE)0,&Pftime,&Pfdur,&Pfev_id);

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
                getDVBEitPFEvent(&ser_ref, (UBYTE)1,&Pftime,&Pfdur,&Pfev_id);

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
                Pfret = getDVBEitPFEventName(evt_loc, &evt_name);

                if(Pfret == OK)
                {
                    APIStrCpy( evt_ext_info->event_title, (const UBYTE*)evt_name);
                }

                APIStrLen(evt_ext_info->event_title, &(str_len));
                evt_ext_info->event_title_length = (UBYTE)str_len;

                /* get event rating */
                status = getDVBEitPFEventRating(evt_loc, &(evt_loc->loc.evt_ref),&Pfevent_rating);

                evt_ext_info->event_rating = Pfevent_rating;

                /*  get event content */
                status = getDVBEitPFEventContent(evt_loc, &Pfevent_content, &Pfuser_nibbles);

                evt_ext_info->event_content = Pfuser_nibbles;
                evt_ext_info->event_genre = Pfevent_content;

                /*get event description*/
                Pfret = getDVBEitPFEventDescription(evt_loc, &evt_synopsis);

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

                if (getServiceType(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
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
                EPGE_DBG(("getDVBExtendedEitPFInfo: Event not found in EITPF"));
            }

            getDVBFinishEitPFEnquiry(&ser_ref);
        }

        return status;

    }

static STATUS
    getDVBCommenceEitPFEnquiry(_in_ SERVICE_REF *ser_ref)
    {
        STATUS status = ERROR;

#if API==31
        status = APICommenceEventPFEnquiry(*(ser_ref));

#else
        status = APIPfCommenceEventPFEnquiry();
#endif

        return status;
    }

static STATUS
    getDVBEitPFEvent(_in_ SERVICE_REF *ser_ref, _in_ UBYTE present_following, _out_ NDS_TIME *PFtime, _out_ ULONG *PFdur, _out_ USHORT * PFEvent_ID)
    {
        STATUS status = ERROR;

            #if API==31
                status = APIPFEvent(*(ser_ref), present_following,PFtime->mjd,PFtime->mutc,PFdur,PFEvent_ID);
            #else
                status = APIPfEvent(ser_ref, present_following,PFtime,PFdur,PFEvent_ID);
            #endif

        return status;
    }

static STATUS
    getDVBEitPFEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_name)
    {
        static UBYTE    event_name[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
        STATUS          status                            = OK;
        BOOLEAN         is_same_locator                   = FALSE;
#if API==31
        SERVICE_REF     ser_ref                           = {0};
#endif
        ENGAPIAppBaseEqualLocator(&(f_pf_name_event_locator), evt_loc, &is_same_locator);
        EPGE_DBG(("getDVBEitPFEventName: ENGAPIAppBaseEqualLocator: is_equal[%d] status[%d]",
            is_same_locator, status));
        if(is_same_locator == FALSE)
        {
            memset(event_name, 0, (EPGE_NV_MAX_EVENT_NAME_SIZE +1));
#if API==31
            ser_ref.original_network_id         =   evt_loc->loc.evt_ref.original_network_id;
            ser_ref.service_id                  =   evt_loc->loc.evt_ref.service_id;
            ser_ref.transport_stream_id         =   evt_loc->loc.evt_ref.transport_stream_id;

            status = APIEventName(ser_ref, evt_loc->loc.evt_ref.event_id, event_name, EPGE_NV_MAX_EVENT_NAME_SIZE +1);
#else
            status = APIPfEventName(&(evt_loc->loc.evt_ref), event_name, EPGE_NV_MAX_EVENT_NAME_SIZE +1);
#endif
            EPGE_DBG(("getDVBEitPFEventName: event_name: [%s]", event_name));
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

static STATUS
    getDVBEitPFEventRating(_in_ LOCATOR *locator, _in_ DVB_EVENT_REF *ev_ref,UBYTE *PFEvent_rating)
    {
        STATUS status = ERROR;
#if API==31
        SERVICE_REF ser_ref = {0};

        ser_ref.original_network_id     =   locator->loc.evt_ref.original_network_id;
        ser_ref.service_id              =   locator->loc.evt_ref.service_id;
        ser_ref.transport_stream_id     =   locator->loc.evt_ref.transport_stream_id;

        status = APIEventRating(ser_ref, locator->loc.evt_ref.event_id, PFEvent_rating);
#else
        status = APIPfEventRating(&(locator->loc.evt_ref), PFEvent_rating);
#endif

        return status;
    }

static STATUS
    getDVBEitPFEventContent(_in_ LOCATOR *locator, _out_ UBYTE *PFEvent_content, _out_ UBYTE *PFEvent_nibbles)
    {
        STATUS status = ERROR;
#if API==31
        SERVICE_REF ser_ref = {0};

        ser_ref.original_network_id     =   locator->loc.evt_ref.original_network_id;
        ser_ref.service_id              =   locator->loc.evt_ref.service_id;
        ser_ref.transport_stream_id     =   locator->loc.evt_ref.transport_stream_id;

        status = APIEventContent(ser_ref, locator->loc.evt_ref.event_id, PFEvent_content, PFEvent_nibbles);
#else
        status = APIPfEventContent(&(locator->loc.evt_ref), PFEvent_content, PFEvent_nibbles);
#endif

        return status;
    }

static STATUS
    getDVBFinishEitPFEnquiry(_in_ SERVICE_REF *ser_ref)
    {
        STATUS status = ERROR;

#if API==31

        status = APIFinishEventPFEnquiry(*(ser_ref));

#else
        status = APIPfFinishEventPFEnquiry();
#endif

        return status;
    }

static STATUS
    getDVBEitPFEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **pf_event_synopsis)
    {
        static UBYTE    pf_event_description[SYNOPSIS_MAX_SIZE] = {0};

        STATUS          status                                  = OK;
        BOOLEAN         is_same_locator                         = FALSE;
#if API==31
        SERVICE_REF     ser_ref                                 = {0};
#endif

        ENGAPIAppBaseEqualLocator(&(f_pf_desc_event_locator), evt_loc, &is_same_locator);
        if(is_same_locator == FALSE)
        {
#if API==31

        ser_ref.original_network_id     =   locator->loc.evt_ref.original_network_id;
        ser_ref.service_id              =   locator->loc.evt_ref.service_id;
        ser_ref.transport_stream_id     =   locator->loc.evt_ref.transport_stream_id;

        status = APIEventDescription(ser_ref, evt_loc->loc.evt_ref.event_id, pf_event_description, SYNOPSIS_MAX_SIZE);
#else
        status = APIPfEventDescription(&(evt_loc->loc.evt_ref), pf_event_description, SYNOPSIS_MAX_SIZE);
#endif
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

#ifdef FEATURE_EXT_EVENT_INFO
/* API to Retrieve the Event Extended Information from core. This gives long description
(EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN chars, defined in memcfg.h) about the event. */
STATUS ENGAPIDvbEimGetExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **ext_event_desc,
        _in_out_ USHORT *size, _in_ ULONG evt_start_time)
{
    STATUS  status  = ERROR;
    BOOLEAN is_eit_access_allowed = TRUE;

    /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetExtendedEventDescription),
     * so please ensure changes in this function and corresponding static function calls
     * required in LPS or not
     */
    EPGE_ENTRY_DBG(("ENGAPIDvbEimGetExtendedEventDescription"));
    DVBEIM_MODULE_LOCK;
#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
    if (is_eit_access_allowed == TRUE)
    {
        if ((ext_event_desc != NULL) && (evt_loc!=NULL) && (size != NULL))
        {
            *ext_event_desc = g_dvbeim_ext_evt_desc;
            memset(*ext_event_desc,0,MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL);
            status = getExtendedEventDescription(evt_loc, *ext_event_desc,size,evt_start_time);
            if(status !=OK)
            {
                EPGE_ERROR_DBG(("ENGAPIDvbEimGetExtendedEventDescription: Failed to get extended synopsis, status[%d] !",status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDvbEimGetExtendedEventDescription:Invalid parameter passed!"));
        }
    }
    DVBEIM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIDvbEimGetExtendedEventDescription: status = %d",status));
    return status;
}


static STATUS
    getExtendedEventDescription(_in_ LOCATOR *evt_loc, _in_ UBYTE *event_ext_descr,_in_out_ USHORT *size,_in_ ULONG evt_start_time)
    {
        DVB_EVENT_REF dvb_event_ref = {0};
        NDS_TIME evt_time={0};
        BOOLEAN time_search=FALSE;
        STATUS status = ERROR;

        /* \note: The same kind of functionality done in lps_dvbeim.c(getExtendedEventDescription),
         * so please ensure changes in this function and corresponding static function calls
         * required in LPS or not
         */
        dvb_event_ref= evt_loc->loc.evt_ref;
        EPGE_DBG(("getExtendedEventDescription: Get info for event id[%d]service id[%d]",dvb_event_ref.event_id,dvb_event_ref.service_id));
        *size = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
        if(evt_start_time!= 0)
        {
            status = APIAnsiTimeTypeToNdsTime(&evt_start_time,&evt_time);
            if(status == OK)
            {
                time_search=TRUE;
            }
        }
        status = APIRetrieveExtendedEventInfo((const DVB_EVENT_REF*)&dvb_event_ref,&evt_time,event_ext_descr,size,time_search);
        if(status != OK)
        {
            EPGE_ERROR_DBG(("getExtendedEventDescription: Failed to get extended info from core, status[%d]",status));
        }
        return status;
    }
#endif /*FEATURE_EXT_EVENT_INFO*/
  /*********************************************************************************************************/

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS
    createEventRepeatInfoListCache(LOCATOR *evtLoc)
    {
        STATUS          status                                  = OK;
        static EVENT_REPEAT_INFO evt_repeat_info_list[MAX_NUM_DVB_REPEAT_EVENTS] = {{0}};

            f_event_repeat_info_list.evt_repeat_info_list_size = MAX_NUM_DVB_REPEAT_EVENTS;
        f_event_repeat_info_list.evt_repeat_info_list      = &(evt_repeat_info_list[0]);
            status = APIGetEventRepeatInfo( ((DVB_EVENT_REF *)&(evtLoc->loc)),  &(f_event_repeat_info_list.evt_repeat_info_list_size)
                                            , f_event_repeat_info_list.evt_repeat_info_list);

        return status;
    }
#endif /*FEATURE_EVENT_REPEAT_INFO*/


#ifdef EVENT_CACHE_SUPPORTED

static void
    initializeEventCache(SCHEDULE_EVENT **p_evt_grid_cache, USHORT grid_index)
    {

        USHORT  title_length    = 0;
        USHORT  max_events      = 0;
        USHORT  evt_index       = 0;
        USHORT  evt_count       = 0;
        UBYTE   *buf_ptr        = NULL;
        {
            max_events = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW);
            evt_index = ( max_events * grid_index);
            *p_evt_grid_cache = (SCHEDULE_EVENT*)(&f_evt_grid_cache.evt_grid_item[evt_index]);

            title_length = (evt_index * (EPGE_NV_MAX_EVENT_NAME_SIZE + 1));
            for(evt_count=0; evt_count<max_events; evt_count++)
            {
                buf_ptr =
                    ((GENRE_SCH_GRID_EVENT*)*p_evt_grid_cache)[evt_index++].event_name = &(f_event_title[title_length]);
                *buf_ptr = '\0';
                title_length += (EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            }
        }
    }

static void
    clearCacheForSameRequest(_in_ LOCATOR *svc_loc)
    {
        USHORT  svc_list_index  = 0     ;
        BOOLEAN is_equals       = FALSE ;

        if(NULL != svc_loc)
        {
            for(svc_list_index=0; svc_list_index<MAX_GRID_ROW; svc_list_index++)
            {
                ENGAPIAppBaseEqualLocator(svc_loc, &(f_window_event_list.grid_cache_list[svc_list_index].svc_loc), &is_equals);
                if(TRUE == is_equals)
                {
                    memset(&(f_window_event_list.grid_cache_list[svc_list_index].svc_loc), 0, sizeof(LOCATOR));
                    break;
                }
            }
        }
    }

static STATUS
    getEventNameFromCache(_in_ LOCATOR *evt_loc, _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
    {
        STATUS              status              = ERROR             ;
        SERVICE_REF         serv_ref            = {0}               ;
        USHORT              len                 = 0                 ;

        GENRE_SCH_GRID_EVENT    *genre_sch_grid_event = NULL;

        /* prepare it for the core query */
        serv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
        serv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
        serv_ref.service_id = evt_loc->loc.evt_ref.service_id;

        /* get the extended event info from the core */
        if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
#ifndef FEATURE_EITPF_OTHERS
            status = IsTunedService(evt_loc);
            /*Currently tuned service*/
            if(status == OK)
#endif  /*FEATURE_EITPF_OTHERS*/
            {
                status = getDVBExtendedEitPFInfo(evt_loc, evt_ext_info);
            }
            if(status != OK)
            {
                /* Try to get the event info from Engine cache */
                status = searchEventInfoInCache(evt_loc, (GENRE_SCH_GRID_EVENT **)&genre_sch_grid_event);
                if(status == OK)
                {
                    evt_ext_info->event_title = &(genre_sch_grid_event->event_name[0]);
                    APIStrLen(evt_ext_info->event_title, &len);
                    evt_ext_info->event_title_length = (UBYTE)len;
                }
            }
        }

        return status;
    }

static STATUS
    searchEventInfoInCache(_in_ LOCATOR *event_loc, _out_ GENRE_SCH_GRID_EVENT **genre_sch_grid_event)
    {
        STATUS  status      = ERROR ;
        USHORT  event_index = 0     ;
        USHORT  event_id    = 0     ;
        LOCATOR svc_loc     = {0}   ;
        NDS_TIME time1      = {0};
        NDS_TIME time2      = {0};

        SCHEDULE_EVENT *event_grid_cache = NULL;

        if(NULL != event_loc && genre_sch_grid_event != NULL)
        {
            svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            svc_loc.loc.srv_ref.service_id          = event_loc->loc.evt_ref.service_id;
            svc_loc.loc.srv_ref.transport_stream_id = event_loc->loc.evt_ref.transport_stream_id;
            svc_loc.loc.srv_ref.original_network_id = event_loc->loc.evt_ref.original_network_id;

            status = searchEventListInCache(&svc_loc, &event_grid_cache);
            if(status == OK)
            {
                status = ERROR;
                event_id = event_loc->loc.evt_ref.event_id;
                for(event_index = 0; (event_index < (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW)); event_index++)
                {
                    if(((GENRE_SCH_GRID_EVENT*)event_grid_cache)[event_index].event_id == event_id)
                    {
                        *genre_sch_grid_event = &(((GENRE_SCH_GRID_EVENT*)event_grid_cache)[event_index]);
                        status = OK;
                        break;
                    }
                }
            }
        }

        if(status == OK)
        {
            time1.mjd = (*genre_sch_grid_event)->event_start_day;
            time1.mutc = (*genre_sch_grid_event)->event_start_time;

            TIMEUTIL_GetUtcNdsCurrentTime(&time2);
            APIAddSecondsToNdsTime(&time1, (*genre_sch_grid_event)->event_duration);

            if(APPBASE_TimeDiff(time2 , time1) > 0)
            {
                /* Event is expired */
                memset(*genre_sch_grid_event,  0, sizeof(GENRE_SCH_GRID_EVENT));
                status = ERROR;
            }
        }

        return status;
    }

static STATUS
    searchEventListInCache(_in_ LOCATOR *svc_loc, _out_ SCHEDULE_EVENT **event_grid_cache)
    {
        STATUS  status          = ERROR ;
        USHORT  svc_list_index  = 0     ;
        BOOLEAN is_equals       = FALSE ;

        if((NULL != svc_loc) && (NULL != event_grid_cache))
        {
            for(svc_list_index=0; svc_list_index<MAX_GRID_ROW; svc_list_index++)
            {
                ENGAPIAppBaseEqualLocator(svc_loc, &(f_window_event_list.grid_cache_list[svc_list_index].svc_loc), &is_equals);
                if(TRUE == is_equals)
                {
                    *event_grid_cache = f_window_event_list.grid_cache_list[svc_list_index].event_grid_cache;
                    status = OK;
                    break;
                }
            }
        }

        return status;
    }

#endif

static void MetaDataEventPropertyClbk (STATUS request_status, ULONG request_handle)
{
    PL_EVENT_METADATA payload = {0};

    payload.request_status = request_status;
    payload.request_handle = request_handle;

    EPGE_DBG(("MetaDataEventPropertyClbk status[%d] handle[%u]",request_status,request_handle));
    APISendSelfEvent(AP_EV_MISC_SI_METADATA_EVENT, &payload, sizeof(payload));
}

static STATUS ProcessEventMetaDataPayload(_in_ void* payload)
{
    UBYTE req_status = SI_METADATA_REQUEST_STATUS_FAILURE;
    PL_EVENT_METADATA *property_payload = (PL_EVENT_METADATA *)payload;

    if (property_payload != NULL)
    {
        EPGE_DBG(("ProcessEventMetaDataPayload: req_handle:[%u]"
            ",request_status [%d]", property_payload->request_handle,
            property_payload->request_status));
        if ((f_notify_si_md_response != NULL) &&
            (f_si_md_evt_response.request_handle == property_payload->request_handle))
        {
            if (property_payload->request_status == OK)
            {
                req_status = SI_METADATA_REQUEST_STATUS_SUCCESS;
            }
            f_notify_si_md_response(req_status, property_payload->request_handle,
                (void*)(f_si_md_evt_response.response.service_list));
            EPGE_DBG(("ProcessEventMetaDataPayload NOTIFIED DONE"));

            /* Assigning request handle to INVALID_REQUEST_HANDLE after notification*/
            if (f_si_md_evt_response.request_handle != INVALID_REQUEST_HANDLE)
            {
                f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;
            }
        }
        else
        {
            EPGE_DBG(("ProcessEventMetaDataPayload: Request handle in the payload doesn't"
                "match with request handle given when creating request ..!!"));
        }
    }
    return OK;
}

/* This function initialise structure f_si_md_evt_response with given event
properties and also allocates memory for all given properties. Also core will fill the data in same sturcture*/
static void InitEventMetaDataResponse(_in_ SERVICE_REF *serv_ref ,
    _in_ EVENT_PROPERTY_TYPE *prop_list)
{
    ULONG len = 0;
    USHORT serv_indx = 0;
    USHORT ev_indx = 0;
    USHORT prop_indx = 0;
    USHORT serv_counter = 0;
    USHORT event_counter = 0;
    EVENT_PROPERTY *evt_prop_list = NULL;
    EVENT_STRING_PROPERTY *string_prop = NULL;

    memset(&f_si_md_evt_response.response, 0, sizeof(EVENT_PROPERTY_RESPONSE));
    memset(&f_ev_property,0,sizeof(EV_PROPERTY));

    f_si_md_evt_response.response.num_of_services = MAX_META_DATA_SUPPORTED_SERVICE;
    f_si_md_evt_response.response.service_list = f_ev_property.service_list;
    for (serv_indx = 0; serv_indx < MAX_META_DATA_SUPPORTED_SERVICE; serv_indx++)
    {
        memcpy(&f_si_md_evt_response.response.service_list[serv_indx].service_ref, serv_ref, sizeof(SERVICE_REF));
        f_si_md_evt_response.response.service_list[serv_indx].num_of_events = MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE;
        f_si_md_evt_response.response.service_list[serv_indx].event_list = &(f_ev_property.event_list[serv_counter]);

        for (ev_indx = 0; ev_indx < MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE; ev_indx++)
        {
            f_si_md_evt_response.response.service_list[serv_indx].event_list[ev_indx].num_of_properties = MAX_META_DATA_SUPPORTED_EVENT_PROPRETY;
            f_si_md_evt_response.response.service_list[serv_indx].event_list[ev_indx].event_property_list = \
            &(f_ev_property.event_property_list[event_counter]);
            evt_prop_list = f_si_md_evt_response.response.service_list[serv_indx].event_list[ev_indx].event_property_list;

            for (prop_indx = 0; prop_indx < MAX_META_DATA_SUPPORTED_EVENT_PROPRETY; prop_indx++)
            {
                evt_prop_list[prop_indx].type = prop_list[prop_indx];
                if (prop_list[prop_indx] == EVENT_PROPERTY_LONG_SYNOPSIS)
                {
                    evt_prop_list[prop_indx].property_val.void_ptr = \
                    (void*)&f_ev_property.event_str_property[prop_indx];
                    string_prop = \
                    (EVENT_STRING_PROPERTY*)evt_prop_list[prop_indx].property_val.void_ptr;
                    string_prop->data = &f_ev_property.event_synopsis[len];
                    string_prop->length = MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL;
                    len += MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL;
                }
            }
            event_counter += MAX_META_DATA_SUPPORTED_EVENT_PROPRETY;
        }
        serv_counter += MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE;
    }
}

static void SetEventMetaDataRequestParams(_in_ EVENT_METADATA_REQUEST_INFO *event_md_req_info,
    _out_ EVENT_PROPERTY_REQUEST *evt_property_request)
{
    evt_property_request->max_events_per_service = MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE;
    evt_property_request->num_of_properties = event_md_req_info->num_of_properties;
    evt_property_request->property_list = (EVENT_PROPERTY_TYPE *)event_md_req_info->property_list;
    evt_property_request->num_of_services = MAX_META_DATA_SUPPORTED_SERVICE;
    evt_property_request->start_date_time = event_md_req_info->start_date_time;
    evt_property_request->window_duration = event_md_req_info->window_duration/1000; /* As core expecting duration in sec hence dividing by 1000 */
    evt_property_request->callback = MetaDataEventPropertyClbk;
}

static STATUS GetEPGServiceInfoFromEventLocator(_in_ LOCATOR *event_loc,
    _out_ EPG_SERVICE_INFO *epg_serv_info)
{
    STATUS status = ERROR;
    LOCATOR service_loc = {0};

    APPBASE_GetServiceLocatorFromEventLocator(event_loc, &service_loc);
    status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&service_loc,
                epg_serv_info);
    EPGE_DBG((" GetEPGServiceInfoFromEventLocator: delivery_type_mask [%d],"
        " delivery_type [%d]", epg_serv_info->hybrid_serv_info.delivery_type_mask,
        epg_serv_info->hybrid_serv_info.delivery_type));

    return status;
}

static STATUS HandleSatelliteService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ SERVICE_REF *serv_ref, _in_ ULONG *req_handle)
{
    STATUS status = ERROR;
    ULONG ansi_time = 0;
    EVENT_STRING_PROPERTY *str_property = NULL;

    InitEventMetaDataResponse(serv_ref,(EVENT_PROPERTY_TYPE*)metadata_event_request->property_list);
    APINdsTimeToAnsiTimeType(&(metadata_event_request->start_date_time), &ansi_time);
    str_property = (EVENT_STRING_PROPERTY *)\
        f_si_md_evt_response.response.service_list->event_list->event_property_list->property_val.void_ptr;

#ifdef FEATURE_EXT_EVENT_INFO
    status = getExtendedEventDescription(&(metadata_event_request->locator),
        str_property->data, (USHORT *) &(str_property->length),ansi_time);
#endif
    status = (status == OK)? status : NOT_OK;
    if (status == OK)
    {
        f_si_md_evt_response.request_handle = *req_handle = ENGINE_REQUEST_HANDLE;
        MetaDataEventPropertyClbk(status, *req_handle);
    }
    return status;
}

static STATUS HandleIPService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ ULONG *req_handle,_in_ SERVICE_REF *serv_ref)
{
    STATUS status = ERROR;
    EVENT_PROPERTY_REQUEST evt_property_request = {{0}};

    SetEventMetaDataRequestParams(metadata_event_request,&evt_property_request);
    InitEventMetaDataResponse(serv_ref, evt_property_request.property_list);
    status = APIRequestEventProperty(&evt_property_request,&(f_si_md_evt_response.response),req_handle);
    EPGE_DBG(("HandleIPService APIRequestEventProperty status=%x,"
        "request handle=%u ",status,*req_handle));
    if (status == STATUS_ASYNCHRONOUS)
    {
        f_si_md_evt_response.request_handle = *req_handle;
        status = OK;
    }
    return status;
}

static STATUS HandleHybridService(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request,
    _in_ LOCATOR *serv_loc,_in_ EPG_SERVICE_INFO epg_serv_info, _out_ ULONG *req_handle)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    if ((serv_loc != NULL) && (metadata_event_request != NULL) && (req_handle != NULL))
    {
        switch(epg_serv_info.hybrid_serv_info.delivery_type)
        {
            case SERVICE_DELIVERY_TYPE_SAT:
                status = HandleSatelliteService(metadata_event_request,&(serv_loc->loc.srv_ref),req_handle);
                if (status != OK)
                {
                    status = DVBSIM_GetServiceLocatorAtIndex(epg_serv_info.hybrid_serv_info.alternate_index,serv_loc);
                    status = HandleIPService(metadata_event_request,req_handle,
                                                &(serv_loc->loc.srv_ref));
                }
                break;
           case SERVICE_DELIVERY_TYPE_IP:
                status = DVBSIM_GetServiceLocatorAtIndex(epg_serv_info.hybrid_serv_info.alternate_index, &locator);
                status = HandleSatelliteService(metadata_event_request,&(locator.loc.srv_ref), req_handle);
                if (status != OK)
                {
                    status = HandleIPService(metadata_event_request,req_handle,
                                                &(serv_loc->loc.srv_ref));
                }
                break;
           default:
                break;
        }
    }
    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Method tells whether currently IP front end is supported or not.*/
static BOOLEAN IsIPFrontEndSupported()
{
    UBYTE count = 0;
    BOOLEAN is_supported = FALSE;
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
    for(count = 0; count < num_of_front_end; count++)
    {
        if (front_end_types[count] == IP_FRONTEND)
        {
            is_supported = TRUE;
            break;
        }
    }
    return is_supported;
}
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/*********************************************************************************************************/


