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
*  Task/Module Name    :  XTV Application XTV PVR Event module                *
*  File Name           :  XtvEim.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   satisha  $$Date:   Aug 13 2007 14:26:02$ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
#include "pcdbif_rmd.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_srs.h"
#include "locator.h"
#include "service_common.h"

#include "appmgr.h"
#include "appmgrevent.h"
#include "appevent.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS Header files */
#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_book.h"
#include "lpsapi_event.h"
#include "lpsapi_util.h"

/* AppEngine specific headers */
#include "appbase.h"
#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
#include "dataretriever.h"
#endif
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "istorage.h"
#include "favourites.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "system.h"
#include "profile.h"
#include "streamstate.h"
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#include "xtvreviewbuffer.h"
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "appeng_mutex.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#include "states.h"
#endif

/*For Logger*/
#include "applog.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xtvtag.h"
#endif

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "content_util.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "vwsc_common.h"
#include "http_client.h"
#include "mgwclient.h"
#include "vwss_util.h"
#include "vwss_sp_util.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

UBYTE   g_xtveim_comp_id = INVALID_COMP_ID;

/* generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XTVEIM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
typedef struct _XTV_EVT_SERVICE_INFO_
{
    ULONG               xprog_id;
    DVB_SERVICE_INFO    service_info;
}XTV_EVT_SERVICE_INFO;

XTV_EVT_SERVICE_INFO f_xtv_evt_service_info = {0};

#define XTV_EVT_SERVICE_INFO_URL_MAX_LEN                        (256)
#define XTV_EVT_SERVICE_INFO_ITEM_MAX_LEN                       (32)
#define XTV_EVT_SERVICE_INFO_URL_STR                            "/contentInstances/PEL:PVR://"
#define XTV_EVT_JSON_FIELD_CHANNEL                              "channel"
#define XTV_EVT_JSON_FIELD_LOGICALCHANNELNUMBER                 "logicalChannelNumber"
#define XTV_EVT_JSON_FIELD_ID                                   "id"
#endif

#ifdef FEATURE_PPVR_SUPPORT

#define MAX_XTV_EVT_INFO_PROP                                   (43)
#define MAX_XTV_EVT_INFO_STR_PROP                               (5)

/* when you change filter columns, don't forget to change "MAX_XTV_EVT_INFO_PROP"
 * and GetXTVEventInfoPropValues order. Fetch from cache and few are YTB extended
 */

#define XTV_EVENT_INFO_FILTER_COLUMNS { \
        EMD_PLANNER_PROP_EVENT_REF, \
        EMD_PLANNER_PROP_TITLE, \
        EMD_PLANNER_PROP_SYNOPSIS, \
        EMD_PLANNER_PROP_EXTENDED_INFO, \
        EMD_PLANNER_PROP_CHANNEL_NAME, \
        EMD_PLANNER_PROP_GENRE, \
        EMD_PLANNER_PROP_EVENT_START_TIME, \
        EMD_PLANNER_PROP_PARENTAL_RATING, \
        EMD_PLANNER_PROP_DURATION, \
        EMD_PLANNER_PROP_RECORDING_START_TIME, \
        EMD_PLANNER_PROP_CONTENT_FLAG, \
        EMD_PLANNER_PROP_CHANNEL_NUMBER, \
        EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY, \
        EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE, \
        EMD_PLANNER_PROP_EXPIRATION_TIME, \
        EMD_PLANNER_PROP_BOOKING_START_TIME, \
        EMD_PLANNER_PROP_BOOKING_TYPE, \
        EMD_PLANNER_PROP_SERIES_ID, \
        EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE, \
        EMD_PLANNER_PROP_SERVICE_TYPE, \
        EMD_PLANNER_PROP_CATCHUP_AVAILABILITY, \
        EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB, \
        EMD_PLANNER_PROP_KEEP_FLAG, \
        EMD_PLANNER_PROP_GROUP_TYPE, \
        EMD_PLANNER_PROP_COPY_STATUS, \
        EMD_PLANNER_PROP_COPIED_STATUS, \
        EMD_PLANNER_PROP_DISK_QUOTA_ID, \
        EMD_PLANNER_PROP_CONTENT_AVAILABILITY_EHDD, \
        EMD_PLANNER_PROP_CLIENT_BITS, \
        EMD_PLANNER_PROP_LAST_PLAYED_POSITION, \
        EMD_PLANNER_PROP_FULLY_VIEWED_FLAG, \
        EMD_PLANNER_PROP_RECORD_REASON, \
        EMD_PLANNER_PROP_PROGRAM_SIZE_KB, \
        EMD_PLANNER_PROP_TEMP_BOOKED, \
        EMD_PLANNER_PROP_IS_REMINDER_SHOWN, \
        EMD_PLANNER_PROP_IS_VIEWED, \
        EMD_PLANNER_PROP_STRATEGY_REMIND, \
        EMD_PLANNER_PROP_STRATEGY_RECORD, \
        EMD_PLANNER_PROP_IS_MANUAL_RECORD, \
        EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, \
        EMD_PLANNER_PROP_IS_AUTO_TUNE, \
        EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,\
        EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED \
}
#endif /* FEATURE_PPVR_SUPPORT */
#define  INVALID_CATALOG_ID   (0)
#define  INVALID_TRANS_ID     (0)

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
#define XTVEIM_MAX_DR_FILTERS  4
#define MAX_FILE_EXTN_LEN  16
#define HDD_SCHEMA_PREFIX ("hdd://")

typedef struct _REQ_INFO_LIST_ENTRY
{
    ULONG   request_id;
    ULONG   xprog_id;
    ULONG   loc_type;
    UBYTE   *file_name;
    LPS_DR_REQUEST_PARAMS req_params;
    struct _REQ_INFO_LIST_ENTRY *next;
} REQ_INFO_LIST_ENTRY;
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
typedef struct TUNER_WINDOW
{
    BOOLEAN is_tuner_busy;
    ULONG window_start_time;
    ULONG window_end_time;
}TUNER_WINDOW;

/* A macro to determine if the given character is a DVB string prefix
 * valid DVB prefixes are 0x01 - 0x1F */
#define GET_DVB_PREFIX(ch) (UBYTE)((((UBYTE)ch>(UBYTE)0x1F) && ((UBYTE)ch != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)ch)

static EVENT_LIST f_xtv_evt_list = {0};

/*PPV History Info List structures*/
static HISTORY_INFO      f_history_info[EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS + 1];
static HISTORY_INFO_LIST f_history_info_list ;
static XPROGRAM_ID f_xtv_evt_id_list[XCATALOG_MAX_SIZE];

#ifdef FEATURE_BOOKMARKS
static XLONG *f_bookmark_list = NULL;
#endif /* FEATURE_BOOKMARKS*/

static LOCATOR  f_service_pseudo_ch_no_locator      = {0};

static SERIES_GROUP_INFO_LIST f_group_list_info;

/* List of transode event locators for a particular recorded program */
#ifdef FEATURE_SYNC_AND_GO
static TRANSCODE_EVENT_LIST f_transcode_event_list = {0};
#endif /* FEATURE_SYNC_AND_GO */

/* CSCux37991: In order to handle the Multi XTV Event deletion, this variable is added.
Value of number of events deleted in single app event context */
static ULONG  f_event_deletion_count_in_one_context      = 0;

#ifdef FEATURE_PPVR_SUPPORT
static void GetXTVEventInfoPropValues(DP_XTV_EVENT_IMPL* xtv_event_obj, DBP_CONTENT_ELEMENT *result);
static XSTATUS GetXTVEventInfo(_in_ LOCATOR* loc, _out_ DP_XTV_EVENT_IMPL* xtv_event_obj);
static void PrintXTVEventInfo(_in_ LOCATOR* loc, _in_ DP_XTV_EVENT_IMPL* xtv_event_obj);

static XSTATUS GetIntegerProperty(_in_ ULONG prog_id,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _out_ ULONG *val);

static XSTATUS
    GetRemoteEventSchedulerEventLocator
        (_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator);
#endif /*FEATURE_PPVR_SUPPORT*/

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
static REQ_INFO_LIST_ENTRY *f_active_req_list = NULL;

extern void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size);

static STATUS AddToActiveRequestList(_in_ REQ_INFO_LIST_ENTRY *req_info);

static REQ_INFO_LIST_ENTRY* GetRequestEntryFromActiveReqList(
    _in_ ULONG request_id);

static void RemoveRequestEntryFromActiveReqList(_in_ ULONG request_id);

static REQ_INFO_LIST_ENTRY* GetRequestEntryFromActiveReqList(
    _in_ ULONG request_id);

static void MetadataResponseHandler(_in_ DR_RESPONSE *response);

#endif
/* FEATURE_RICH_METADATA_STORAGE_IN_DISK || FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK

static XSTATUS UpdatePropReqStatus(
                        _in_ LOCATOR *event_loc,_in_ ULONG prop_req_status);

static STATUS RequestImageData(_in_ DR_DATA *dr_data, _in_ LOCATOR *locator);

#ifdef ENABLE_EMD_SUPPORT
static XSTATUS AddImageFileToXDB(_in_ LOCATOR *xtv_event_loc,
                                 _in_ DP_RMD_MEDIA *media_data);
#else
static XSTATUS AddImageFileToXDB(_in_ LOCATOR *xtv_event_loc,
                                 _in_ PCDB_RMD_MEDIA_DATA *media_data);
#endif

static STATUS RetreiveFileExtnFromURL(_in_ UBYTE *poster_url,  _out_ UBYTE *extn);

static STATUS WriteMediaFileDataToHDD(_in_ UBYTE *file_data, _in_ UBYTE *file_name,
    _in_ ULONG write_size);

static STATUS CreateMediaFileName(_in_ const UBYTE* file_url, _in_ ULONG xtv_prog_id,
    _out_ UBYTE *file_name);

static STATUS SetMediaInfo(_in_ UBYTE *file_url, _in_ ULONG xtv_prog_id,
        _in_ UBYTE *file_data, _in_ ULONG file_size);

#endif
/*FEATURE_RICH_METADATA_STORAGE_IN_DISK */

static XSTATUS
    DestroyXTVEventList(_in_out_ EVENT_LIST *evt_list);

static XBOOL
    IsValidXTVEventList(_in_ EVENT_LIST *evt_list);

static XBOOL
    IsEqualXTVEventListFilter(_in_ XTV_EVENT_FILTER *xtv_filter_1,
        _in_ XTV_EVENT_FILTER *xtv_filter_2);

static XSTATUS
    getSchedulerServiceInfo(_in_ LOCATOR *evt_loc, _out_ DVB_SERVICE_INFO *serv_info);

static XSTATUS
    getSchedulerServicePseudoChNumber(_in_ LOCATOR *evt_loc, _out_ SERVICE_CHANNEL_NUM *serv_info);

#ifdef FEATURE_EXT_EVENT_INFO
static STATUS
    getSchedulerExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *extended_descr,USHORT *length);
#endif/*FEATURE_EXT_EVENT_INFO*/

static STATUS IsRecordingReminderScheduled(_in_ ULONG duration,
    _in_ XTV_EVENT_XFILTER_TYPE filter_type, _out_ BOOLEAN *is_scheduled);

static XBOOL IsValidHistoryInfoList(_in_ HISTORY_INFO_LIST *info_list);

static XBOOL IsEqualHistoryInfoListFilter(_in_ HISTORY_INFO_FILTER *info_filter_1,
    _in_ HISTORY_INFO_FILTER *info_filter_2);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* TODO: As this funcion is called from LPS, static scope is removed
   But depedency has to be removed & then this API needs to be moved to LPS.*/
BOOLEAN IsProfileServicePresent(_in_ LOCATOR *xtv_loc);
#endif

#ifdef FEATURE_AMS
static void LogAMSForStrategyChange(_in_ LOCATOR *xtv_locator, _in_ XTV_BOOKING_TYPE booking_type);
static void LogAmsVodBookingEvent(_in_ ULONG xtv_prog_id, _in_ ULONG classification_id,_in_ ULONG offer_id);
#endif

static XSTATUS getSchedulerServiceInfoFromCache(_in_ LOCATOR *evt_loc, _out_ DVB_SERVICE_INFO *serv_info);

static XSTATUS
    CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ XULONG duration,
        _in_ XTV_BOOKING_TYPE booking_type, _out_ XBOOL *expired_time);

static XSTATUS IsAnyTunerFreeInTimeSlot(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask,
    _out_ TUNER_WINDOW *window_list, _out_ UBYTE window_list_size, _out_ BOOLEAN *is_tuner_free);

static void GetEventTimeIncludingGuardTime( _in_ GUARD_TIME_MASK guard_time_mask,
    _in_ SCHEDULE_EVENT *evt_info, _out_ ULONG *evt_start_time, _out_ ULONG *evt_end_time);

static XSTATUS getSchedulerEventInfoFromCache(_in_ LOCATOR *evt_loc, _out_ SCHEDULE_EVENT *evt_info);

#ifdef FEATURE_SYNC_AND_GO
static void ResetTranscodeLocatorInfo(void);
#endif /* FEATURE_SYNC_AND_GO */

static BOOLEAN IsListRetrievalAllowed(XULONG xtv_evt_filter_type);

static XSTATUS CreateXpushGroupListfromXTVEventList(_in_ XTV_EVENT_LIST *xtv_evt_list, _out_ XULONG *num_of_groups);

static void DestroyXpushGroupList();

static STATUS APPEngineMultiEventDeleteHandler(_in_ ULONG event, _in_ void* payload);
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static void HttpAsyncNotificationCBForXTVEventServiceInfo( HTTP_API_Handle_t *session_handle,
                                                                    HTTP_API_ASYNC_Event_t event,
                                                                    SYSTEM_STATUS status,
                                                                    void *userData );
static size_t HttpWriteCBForXTVEventServiceInfo(char *buffer, size_t size, size_t nmemb, void *userData);
static size_t HttpHeaderCBForXTVEventServiceInfo(void *ptr, size_t size, size_t nmemb, void *prv_data);
static XSTATUS ParseJsonAndExtractXTVEventServiceInfo(void *json_buffer, void *userData);
#endif

/****************Functions Internal To AppEngine ******************************/
void
    XTVEIM_RegisterForXDebug()
    {
        EPGE_ENTRY_DBG(("XTVEIM_RegisterForXDebug"));
        APPDebugRegisterCompXDebug("XEIM:EPGE",&g_xtveim_comp_id);
        EPGE_EXIT_DBG(("XTVEIM_RegisterForXDebug"));
    }

/*********************External Functions exposed*****************************/
XSTATUS
    ENGAPIXtvEimGetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
        _out_ XTV_EVENT_LIST *xtv_evt_list)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR     ;

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetEventList"));

        if(TRUE == IsListRetrievalAllowed(xtv_evt_filter->xtv_evt_filter_xfilter_type))
        {
            xstatus = XTVEIM_GetEventListCache(xtv_evt_filter, xtv_evt_list);
        }

        EPGE_EXIT_DBG((" ENGAPIXtvEimGetEventList"));
        return xstatus;
    }

/* Creates Group list cache in the global variable f_group_list_info */
XSTATUS ENGAPIXtvEimGetSeriesGroupListCache(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
											_out_ XULONG *num_of_groups)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_LIST xtv_evt_list = {0};
    XTV_EVENT_FILTER xtv_evt_filter = {0};

    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetSeriesGroupListCache"));
    if ( (NULL != num_of_groups) && (xtv_collection_event_filter != NULL))
    {
        xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_XPUSH;
        xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_TIME_REVERSE;
        xtv_evt_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
        xtv_evt_filter.dvb_service_filter = xtv_collection_event_filter->dvb_service_filter;

        xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);

        if (XSTATUS_OK == xstatus)
        {
            xstatus = CreateXpushGroupListfromXTVEventList(&xtv_evt_list, num_of_groups);
        }

        xstatus |= ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
    }

    EPGE_EXIT_DBG((" ENGAPIXtvEimGetSeriesGroupListCache"));
    return xstatus;
}

/* Get the Series group name from the cache. This has to be called after 'ENGAPIXtvEimGetSeriesGroupListCache()' */
XSTATUS ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache(_in_ USHORT group_id_index,
														 _out_ XUCHAR *group_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache"));

    if ((group_id_index < MAX_NUMBER_OF_SERIES_GROUP) && (group_name != NULL))
    {
        if (f_group_list_info.group_name_list[group_id_index] != NULL)
        {
            APIStrCpy(group_name ,f_group_list_info.group_name_list[group_id_index]);
            xstatus = XSTATUS_OK;
        }
    }

    EPGE_EXIT_DBG((" ENGAPIXtvEimGetSeriesGroupNameFromGroupListCache"));

    return xstatus;
}

/* Destroys series Group list cache. This has to be called to destroy the cache once the group names are retrieved */
void ENGAPIXtvEimDestroySeriesGrouplistCache()
{
    EPGE_ENTRY_DBG((" ENGAPIXtvEimDestroySeriesGrouplistCache"));
    DestroyXpushGroupList();
    EPGE_EXIT_DBG((" ENGAPIXtvEimDestroySeriesGrouplistCache"));
}

/* Generate event list to assigned memory instead of cached one */
XSTATUS
    ENGAPIXtvEimGetEventListEx(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
        _out_ XTV_EVENT_LIST *xtv_evt_list)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR     ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetEventListEx"));
        xstatus = LPS_API_GetEventList(xtv_evt_filter, xtv_evt_list);
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetEventListEx"));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS ENGAPIXtvEimGetActualEventListSize(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XULONG *event_list_size)
{
    XSTATUS                     xstatus                 = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetActualEventListSize"));
    xstatus = LPS_API_GetActualEventListSize(xtv_evt_filter, event_list_size);
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetActualEventListSize"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

/* */
XSTATUS
    ENGAPIXtvEimDestoryEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR ;
        XBOOL               is_valid            = XFALSE        ;
        XBOOL               is_equal            = XFALSE        ;

        EPGE_ENTRY_DBG((" ENGAPIXtvEimDestoryEventList"));
        if(xtv_evt_filter != NULL)
        {
            is_valid = IsValidXTVEventList(&f_xtv_evt_list);
            if(is_valid == XTRUE)
            {
                is_equal = IsEqualXTVEventListFilter(&(f_xtv_evt_list.xtv_evt_list_filter),
                                                     xtv_evt_filter);
            }

            if(is_equal == XTRUE)
            {
                xstatus = DestroyXTVEventList(&f_xtv_evt_list);
            }
        }
        EPGE_EXIT_DBG((" ENGAPIXtvEimDestoryEventList"));
        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimTotalBookedXTVEventInfo(XULONG *total_booked_event)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimTotalBookedXTVEventInfo"));

        xstatus = LPS_API_TotalBookedXTVEventInfo(total_booked_event);
        EPGE_EXIT_DBG((" ENGAPIXtvEimTotalBookedXTVEventInfo"));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

/* Book an scheduled event */
XSTATUS ENGAPIXtvEimBookEvent(_in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _out_ XTV_BOOKING_STATUS *booking_state,
                              _out_ XTV_BOOKING_TYPE *old_booking_type)
{
    XSTATUS          xstatus        = XSTATUS_ERROR;
#ifdef FEATURE_AMS
    USHORT           event_id       = 0;
    USHORT           channel_number = 0;
    XSTATUS          ams_xstatus    = 0;
    XTV_BOOKING_TYPE booking_type   = XTV_BOOKING_TYPE_UNKNOWN;
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG(("ENGAPIXtvEimBookEvent "));
    if((bookable_event == NULL) ||
       (booking_option == NULL) ||
       (booked_xtv_event_loc == NULL) ||
       (booking_state == NULL))
    {
        return xstatus;
    }

    EPGE_DBG(("ENGAPIXtvEimBookEvent called "));

    xstatus = ENGAPIXtvEimGetXTVBookableEvent(bookable_event, booking_option);

    if(xstatus == XSTATUS_OK)
    {
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_BookEvent(bookable_event, booking_option, booked_xtv_event_loc,
                    booking_state, old_booking_type);
        BOOKING_MODULE_UNLOCK;
    }

    EPGE_DBG(("ENGAPIXtvEimBookEvent return Status = %d",  xstatus));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_BOOK_EVENT_NOTIFICATION;
        ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_EVENT_BOOK;
        ems_msg.info.event_data.is_success = (xstatus == XSTATUS_OK ? XTRUE : XFALSE);
        ems_msg.info.event_data.prog_id = booked_xtv_event_loc->loc.xtv_prog_id;
        ems_msg.info.event_data.booking_type = (EMS_XTV_BOOKING_TYPE)booking_option->event_booking_type;
        ems_msg.info.event_data.booking_status = *booking_state;
        (void)ENGAPIXtvEimGetXTVEventServicePseudoChNumber(booked_xtv_event_loc, &(ems_msg.info.event_data.channel_number));
        (void)LPS_API_GetEventIdFromProgId(booked_xtv_event_loc->loc.xtv_prog_id, &(ems_msg.info.event_data.event_id));
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef FEATURE_AMS
    if (xstatus == XSTATUS_OK)
    {
        booking_type = (XTV_BOOKING_TYPE)booking_option->event_booking_type;
        if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
                (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
                (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD))
        {
            ams_xstatus = ENGAPIXtvEimGetXTVEventServicePseudoChNumber(
                                        booked_xtv_event_loc, &channel_number);
            BOOKING_MODULE_LOCK;
            ams_xstatus |= LPS_API_GetEventIdFromProgId(
                             booked_xtv_event_loc->loc.xtv_prog_id, &event_id);
            BOOKING_MODULE_UNLOCK;

            if (ams_xstatus == XSTATUS_OK)
            {
                XTVEIM_LogBookingEvent(event_id, booking_type,
                                          AMS_ACTION_ID_ADDED, channel_number);
            }
        }
    }
#endif /* FEATURE_AMS */

    EPGE_EXIT_DBG((" ENGAPIXtvEimBookEvent "));
    return xstatus;
}

XSTATUS ENGAPIXtvEimCommitBookedEvent( _in_ XTV_BOOKING_TYPE xtv_booking_type,
                                       _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                                       _in_ LOCATOR *booked_xtv_event_loc,
                                       _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
                                       _in_ XTV_BOOKING_TYPE original_booking_type)

{
    XSTATUS    xstatus        = XSTATUS_ERROR;
    XBOOL      is_commit_done = XFALSE;
    XSIGNUP_ID xsignup_id     = ILLEGAL_XSIGNUP_ID;
#ifdef  FEATURE_RICH_METADATA_STORAGE_IN_DISK
    LOCATOR         ip_event_loc                = {0};
    XSTATUS         rmdstatus                   = XSTATUS_ERROR;
    XULONG          are_rmd_props_updated       =  0;
    STATUS          status                      = ERROR;
    LPS_DR_REQUEST_PARAMS metadata_req_params = {0};
#endif
#ifdef FEATURE_AMS
    XSTATUS         ams_status                  = XSTATUS_ERROR;
    USHORT          event_id                    = 0;
    USHORT          channel_number              = 0;
#endif

    EPGE_ENTRY_DBG((" ENGAPIXtvEimCommitBookedEvent "));
    if(booked_xtv_event_loc == NULL)
    {
        return xstatus;
    }

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_CommitBookedEvent(xtv_booking_type, xtv_booking_strategy,
                booked_xtv_event_loc, booking_commit_option, &is_commit_done,original_booking_type);
    BOOKING_MODULE_UNLOCK;

    if(xtv_booking_type == XTV_BOOKING_TYPE_SERIES && is_commit_done)
    {
        xstatus = ENGAPIXtvSeriesBookSeries(booked_xtv_event_loc, &xsignup_id);
    }
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    /* Initiate metadata request for the download booking type and when
       the booking is made persistent in XCatalog. */
    if ((is_commit_done == XTRUE) &&
        (xtv_booking_type == XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) ||
        (xtv_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
    {
        BOOKING_MODULE_LOCK;
        rmdstatus = LPS_API_GetIPEventLocator(booked_xtv_event_loc, &ip_event_loc);
        status = APPBASE_GetContentIdentifierFromLocator(&ip_event_loc, ip_event_loc.content_identifier);
        EPGE_DBG(("ENGAPIXtvEimCommitBookedEvent: APPBASE_GetContentIdentifierFromLocator: status: [%d] ip_event_loc.content_identifier [%s]",
                            status, ip_event_loc.content_identifier));
        rmdstatus |= LPS_API_GetXTVEventRMDPropsUpdatedValue(booked_xtv_event_loc, &are_rmd_props_updated);
        BOOKING_MODULE_UNLOCK;
        if ((rmdstatus == XSTATUS_OK) && ((are_rmd_props_updated & XTV_RMD_PROPS_ALL) == XTV_RMD_PROPS_NONE)
            && (status == OK))
        {
            metadata_req_params.catalog_id = ip_event_loc.loc.ip_evt_loc.catalogue_id;
            metadata_req_params.request_parent_info = FALSE;
            rmdstatus = XTVEIM_RequestMetadata(&ip_event_loc, booked_xtv_event_loc, &metadata_req_params);
            EPGE_DBG(("ENGAPIXtvEimCommitBookedEvent Status = %d ",  rmdstatus));
        }
    }
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_AMS
    ams_status = LPS_API_GetXTVEventServiceChannelNumber(booked_xtv_event_loc, &channel_number);
    ams_status |= LPS_API_GetEventIdFromProgId(booked_xtv_event_loc->loc.xtv_prog_id, &event_id);

    if ((xstatus == XSTATUS_OK) && (is_commit_done == XTRUE) &&
        (xtv_booking_strategy == XTV_BOOKING_STATUS_CHANGE_STRATEGY))
    {
        LogAMSForStrategyChange(booked_xtv_event_loc, xtv_booking_type);
    }
    else if ((is_commit_done == XFALSE) && (ams_status == XSTATUS_OK))
    {
        XTVEIM_LogBookingEvent(event_id, xtv_booking_type, AMS_ACTION_ID_DELETED, channel_number);
    }

#endif /* FEATURE_AMS */

    EPGE_DBG(("ENGAPIXtvEimCommitBookedEvent return Status = %d",  xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimCommitBookedEvent "));
    return xstatus;
}

XSTATUS ENGAPIXtvEimCancelXTVEvent(_in_ LOCATOR *event_locator,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS             xstatus             = XSTATUS_ERROR             ;

#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    XTV_COLLECTION_INFO xtv_collection_info = {0};
    XSIGNUP_ID          signup_id           = XSIGNUP_ILLEGAL_ID;
    XSTATUS             log_xstatus         = XSTATUS_ERROR;
#ifdef FEATURE_AMS
    ULONG               group_id            = 0;
    XTV_BOOKING_TYPE    booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    USHORT              channel_number      = 0;
    USHORT              event_id            = 0;
#endif
    BOOLEAN             is_series_booked    = FALSE;
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG((" ENGAPIXtvEimCancelXTVEvent "));
    if(event_locator == NULL)
    {
        return xstatus;
    }
    BOOKING_MODULE_LOCK;

#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
#ifdef FEATURE_AMS
    log_xstatus = LPS_API_GetXTVEventServiceChannelNumber(event_locator, &channel_number);
    log_xstatus |= LPS_API_GetXTVEventBookingType(event_locator,&booking_type);
    log_xstatus |= LPS_API_GetEventIdFromProgId(event_locator->loc.xtv_prog_id, &event_id);
#endif
    switch(cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE:
        case XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE:
            is_series_booked = LPS_API_XSignupIsEventPartOfCollection(event_locator, &xtv_collection_info);
#ifdef FEATURE_UPNP_MEDIASERVER
            /* CQ2331296 - Query for Signup ID only if the event is part of a series */
            if (is_series_booked == TRUE)
            {
                log_xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(event_locator, &signup_id);
            }
#endif /* FEATURE_UPNP_MEDIASERVER */
            break;

        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
            log_xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(event_locator, &signup_id);
#ifdef FEATURE_AMS
            log_xstatus |= LPS_API_XSignupGetGroupIdFromSignupId(signup_id,
                        XTV_COLLECTION_TYPE_SERIES, &group_id);
#endif
            break;

        default:
            break;
    }
#endif

    /* CSCux37991: In order to handle the Multi XTV Event deletion, this logic is added. */
    if (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE)
    {
        if (f_event_deletion_count_in_one_context == 0)
        {
            /* Register for event with appmgr to clear the counter */
#ifdef ENABLE_LP64_SUPPORT
            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_MULTI_DELETION, event_locator, sizeof(*event_locator));
#else
            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_MULTI_DELETION, event_locator, sizeof(event_locator));
#endif
        }
        f_event_deletion_count_in_one_context++;
    }

    xstatus = LPS_API_CancelXTVEvent(event_locator,cancel_option);
    BOOKING_MODULE_UNLOCK;

#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    if((xstatus == XSTATUS_OK) && (log_xstatus == XSTATUS_OK))
    {
        switch(cancel_option)
        {
            case XTV_EVENT_CANCEL_OPTION_DELETE:
            case XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE:
#ifdef FEATURE_UPNP_MEDIASERVER
                if (is_series_booked == TRUE)
                {
                    REMOTESRSACTION_NotifySignupActions(signup_id, SRS_NOTIFY_SIGNUPS_MODIFIED,
                        XTV_COLLECTION_TYPE_SERIES);
                }
#endif
                break;

            case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
            case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
#ifdef FEATURE_AMS
                    XTVSERIES_AMSLoggingForDeleteSignup(group_id);
#endif
#ifdef FEATURE_UPNP_MEDIASERVER
                    REMOTESRSACTION_NotifySignupActions(signup_id, SRS_NOTIFY_SIGNUPS_REMOVED,
                        XTV_COLLECTION_TYPE_SERIES);
#endif
                break;

            default:
                break;
        }
    }
#endif

#ifdef FEATURE_AMS
    if ((xstatus == XSTATUS_OK) && (log_xstatus == XSTATUS_OK) &&
        ((cancel_option == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER) ||
        (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE) ||
        (cancel_option == XTV_EVENT_CANCEL_OPTION_CONFLICT_DELETE) ||
        (cancel_option == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_CONFLICT)) &&
       ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
        (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
        (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD))&&
       (is_series_booked == FALSE))
    {
        XTVEIM_LogBookingEvent(event_id,
            booking_type, AMS_ACTION_ID_DELETED, channel_number);
    }
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_BOOK_EVENT_NOTIFICATION;
        ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_EVENT_CANCEL;
        ems_msg.info.event_data.is_success = (xstatus == XSTATUS_OK ? XTRUE : XFALSE);
        ems_msg.info.event_data.prog_id = event_locator->loc.xtv_prog_id;
        ems_msg.info.event_data.cancel_option = cancel_option;
        (void)LPS_API_GetXTVEventServiceChannelNumber(event_locator, &(ems_msg.info.event_data.channel_number));
        (void)LPS_API_GetXTVEventBookingType(event_locator,&(ems_msg.info.event_data.booking_type));
        (void)LPS_API_GetEventIdFromProgId(event_locator->loc.xtv_prog_id, &(ems_msg.info.event_data.event_id));
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_EXIT_DBG((" ENGAPIXtvEimCancelXTVEvent  "));
    return xstatus;
}

XSTATUS ENGAPIXtvEimCancelGroupEvent(_in_ LOCATOR *group_locator,
    _in_  XTV_CANCEL_OPTION_INFO *cancel_option_info)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    XSIGNUP_ID          signup_id           = XSIGNUP_ILLEGAL_ID;
    XSTATUS             log_xstatus         = XSTATUS_ERROR;
    ULONG               group_id            = 0;
#endif
    EPGE_ENTRY_DBG((" ENGAPIXtvEimCancelGroupEvent "));
    if ( (group_locator == NULL) || (cancel_option_info == NULL) )
    {
        return xstatus;
    }
    BOOKING_MODULE_LOCK;

#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)

    switch(cancel_option_info->cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
        {
            log_xstatus = LPS_API_UTIL_GetSignupIdFromCU(group_locator->content_identifier, &signup_id, sizeof(signup_id));
            log_xstatus |= LPS_API_UTIL_GetSeriesIdFromCU(group_locator->content_identifier, &group_id, sizeof(group_id));
        }
        break;

        default:
            break;
    }
#endif

    xstatus = LPS_API_CancelGroupEvent(group_locator, cancel_option_info);
    BOOKING_MODULE_UNLOCK;

#if defined (FEATURE_AMS) || defined (FEATURE_UPNP_MEDIASERVER)
    if((xstatus == XSTATUS_OK) && (log_xstatus == XSTATUS_OK))
    {
        switch(cancel_option_info->cancel_option)
        {
            case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
            case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
#ifdef FEATURE_AMS
                    XTVSERIES_AMSLoggingForDeleteSignup(group_id);
#endif
#ifdef FEATURE_UPNP_MEDIASERVER
                    REMOTESRSACTION_NotifySignupActions(signup_id, SRS_NOTIFY_SIGNUPS_REMOVED,
                        XTV_COLLECTION_TYPE_SERIES);
#endif
                break;

            default:
                break;
        }
    }
#endif
    EPGE_EXIT_DBG((" ENGAPIXtvEimCancelGroupEvent  "));
    return xstatus;
}

XSTATUS ENGAPIXtvEimSetDiskStoreType(_in_ LOCATOR *locator, _in_ XULONG pref_type,
    _in_ DISK_STORE_OPTION *disk_store_option)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimSetDiskStoreType "));

    xstatus = LPS_API_XSignupSetDiskStoreType(locator, pref_type, disk_store_option);

    EPGE_DBG(("ENGAPIXtvEimSetDiskStoreType,"
        "disk_store_type[%d],xstatus[%d]",
        disk_store_option->disk_store_type, xstatus));

    EPGE_EXIT_DBG((" ENGAPIXtvEimSetDiskStoreType "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* */
XSTATUS ENGAPIXtvEimGetXTVEventName(_in_ LOCATOR *event_locator,
                                    _in_ XBOOL is_parsing_required,
                                    _out_ UBYTE *name,
                                    _in_out_ USHORT *length)
    {
        XSTATUS         xstatus                 = XSTATUS_ERROR    ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventName  "));

        xstatus = LPS_API_GetXTVEventName(event_locator,is_parsing_required,name,length);
        EPGE_DBG((" ENGAPIXtvEimGetXTVEventName xstatus %d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventName  "));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS ENGAPIXtvEimGetParsedXTVEventName(_in_ UBYTE *event_name, _out_ UBYTE *parsed_event_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetParsedXTVEventName "));
    if ((NULL != event_name) && (NULL != parsed_event_name))
    {
        xstatus = LPS_API_GetParsedXTVEventName(event_name,parsed_event_name);
    }
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetParsedXTVEventName "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* Gets the Episode name from event name. For recurrence events the event name is transmitted in this
format <Language prefix>0x8C<series name>0x8D<chapter number>0x8E<episode name> */
XSTATUS ENGAPIXtvEimGetXTVEventChapterNumber(_in_ LOCATOR *xtv_evt_locator,
                                             _out_ UBYTE *chapter_number,
                                             _in_out_ USHORT *length)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventChapterNumber  "));

    xstatus = LPS_API_GetXTVEventChapterNumber(xtv_evt_locator, chapter_number, length);
    EPGE_DBG((" ENGAPIXtvEimGetXTVEventChapterNumber xstatus %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventChapterNumber  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE *description,
        _in_out_ USHORT *length)
    {
        XSTATUS              xstatus        = XSTATUS_ERROR    ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventDescription  "));

        xstatus = LPS_API_GetXTVEventDescription(event_locator, description,length);
        BOOKING_MODULE_UNLOCK;
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventDescription  "));
        return xstatus;
    }

#ifdef FEATURE_EXT_EVENT_INFO
/*API to get the long description(1024 bytes) of the event from catalog*/
XSTATUS ENGAPIXtvEimGetXTVExtendedEventDescription(_in_ LOCATOR *event_locator, _out_ UBYTE **ext_event_desc,
        _in_out_ USHORT *length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIXtvEimGetXTVExtendedEventDescription"));

    if ((ext_event_desc != NULL) && (event_locator != NULL) && (length != NULL))
    {
        *ext_event_desc = g_dvbeim_ext_evt_desc;
        xstatus = getSchedulerExtendedEventDescription(event_locator, *ext_event_desc,length);
        if(xstatus != XSTATUS_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimGetXTVExtendedEventDescription: Failed to get extended synopsis from the XTV!"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIXtvEimGetXTVExtendedEventDescription:Invalid parameters passed!"));
    }
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVExtendedEventDescription"));
    return xstatus;
}
#endif /*FEATURE_EXT_EVENT_INFO*/

XSTATUS ENGAPIXtvEimGetXTVEventSchedulerEventInfo(_in_ LOCATOR *event_locator,
    _out_ SCHEDULE_EVENT *evt_info)
{
    XSTATUS     xstatus     = XSTATUS_ERROR     ;

    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventSchedulerEventInfo  "));

    if ((event_locator != NULL) && (evt_info != NULL) )
    {
        /* For MRDVR content query the event info from local cache
           since XTV catalog wont have the remote content info */
        if (event_locator->origin_type == ORIGIN_TYPE_LOCAL)
        {
            BOOKING_MODULE_LOCK;
            /* evt_info directly typecasted to LPS_BOOKABLE_EVENT_INFO as it is
             * duplication of SCHEDULE_EVENT if any changes in SCHEDULE_EVENT then
             * LPS_BOOKABLE_EVENT_INFO also needs to be updated/ mapping function has
             * to be written
             */
            xstatus = LPS_API_GetXTVEventSchedulerEventInfo(event_locator,
                                            (LPS_BOOKABLE_EVENT_INFO *)evt_info);
            BOOKING_MODULE_UNLOCK;
        }
        else if (event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            xstatus = getSchedulerEventInfoFromCache(event_locator, evt_info);
        }

        EPGE_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventInfo: xstatus[%d]", xstatus));
    }
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventSchedulerEventInfo  "));
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimGetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,
    _out_ LOCATOR *scheduler_locator)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;
        NW_EVENT_CACHE event_info = {0};

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventSchedulerEventLocator  "));

        if ((event_locator != NULL) && (scheduler_locator != NULL))
        {
            EPGE_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventLocator: origin_type[%d]", event_locator->origin_type));

            /* For MRDVR content query the event info from local cache
               since XTV catalog wont have the remote content info */
            if (event_locator->origin_type == ORIGIN_TYPE_LOCAL)
            {
                BOOKING_MODULE_LOCK;
                xstatus = LPS_API_GetXTVEventSchedulerEventLocator(event_locator,scheduler_locator);
                BOOKING_MODULE_UNLOCK;
            }
            else if (event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
            {
                /* Remote playback is happening hence retrieve shecduler locator using
                   cached service ref */
                xstatus = ENGAPIStreamStateGetCachedNWEventInfo(event_locator, &event_info);
                if (xstatus == XSTATUS_OK)
                {
                    xstatus = (XSTATUS)APPBASE_GetLocatorFromServiceReference(
                                         &(event_info.service_ref), scheduler_locator);
                }
            }
            else if (event_locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)
            {

#ifdef FEATURE_PPVR_SUPPORT
                xstatus = GetRemoteEventSchedulerEventLocator(event_locator, scheduler_locator);
#endif
            }
        }
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventLocator: xstatus[%d]", xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventSchedulerEventLocator  "));
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimIsXTVEvtIdEqual(_in_  XPROGRAM_ID xtv_evt_id_1,
                                _in_  XPROGRAM_ID xtv_evt_id_2,
                                _out_ BOOLEAN     *is_equal )
    {
        LPS_API_IsXTVEvtIdEqual(xtv_evt_id_1,xtv_evt_id_2,is_equal);
        return XSTATUS_OK;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventServiceInfo(_in_ LOCATOR *event_locator,
        _out_ DVB_SERVICE_INFO *service_info)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventServiceInfo  "));

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        if(event_locator->loc.xtv_prog_id == f_xtv_evt_service_info.xprog_id)
        {
            service_info->serv_ref.original_network_id = f_xtv_evt_service_info.service_info.serv_ref.original_network_id;
            service_info->serv_ref.transport_stream_id = f_xtv_evt_service_info.service_info.serv_ref.transport_stream_id;
            service_info->serv_ref.service_id = f_xtv_evt_service_info.service_info.serv_ref.service_id;
            service_info->pseudo_ch = f_xtv_evt_service_info.service_info.pseudo_ch;
            xstatus = XSTATUS_OK;
        }
        else
#endif
        {
            if ((event_locator != NULL) && (service_info != NULL))
            {
                EPGE_DBG(("ENGAPIXtvEimGetXTVEventServiceInfo: origin_type[%d]", event_locator->origin_type));
                if (event_locator->origin_type == ORIGIN_TYPE_LOCAL)
                {
                    xstatus = getSchedulerServiceInfo(event_locator, service_info);
                }
                else if (event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
                {
                    xstatus = getSchedulerServiceInfoFromCache(event_locator, service_info);
                }
            }
        }
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventServiceInfo: xstatus[%d]", xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventServiceInfo  "));
        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventServicePseudoChNumber(_in_ LOCATOR *event_locator,
        _out_ SERVICE_CHANNEL_NUM *pseudo_ch)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR     ;

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventServicePseudoChNumber  "));
        if((event_locator != NULL) && (pseudo_ch != NULL))
        {
            xstatus = getSchedulerServicePseudoChNumber (event_locator, pseudo_ch);
        }
        EPGE_DBG((" ENGAPIXtvEimGetXTVEventServicePseudoChNumber() pseudo ch number:%d,  status:%d", *pseudo_ch, xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventServicePseudoChNumber  "));
        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventServiceName(_in_     LOCATOR *event_locator,
                                       _out_    UBYTE   *service_name,
                                       _in_out_ USHORT  *size)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR     ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventServiceName  "));

        xstatus = LPS_API_GetXTVEventServiceName(event_locator, service_name, size);

        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventServiceName  "));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventRecordTimeInfo(_in_  LOCATOR *event_locator,
                                          _out_ XTV_EVENT_RECORD_TIME_INFO *record_time_info)
    {
        XSTATUS        xstatus    = XSTATUS_ERROR;
        NW_EVENT_CACHE event_info = {0};

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventRecordTimeInfo  "));
        if ((event_locator != NULL) && (record_time_info != NULL))
        {
             EPGE_DBG(("ENGAPIXtvEimGetXTVEventRecordTimeInfo: origin_type[%d]", event_locator->origin_type));
             /* For MRDVR content query the event info from NW cache
                since XTV catalog wont have the remote content info */
             if (event_locator->origin_type == ORIGIN_TYPE_LOCAL)
             {
                 BOOKING_MODULE_LOCK;
                 xstatus = LPS_API_GetXTVEventRecordTimeInfo(event_locator,record_time_info);
                 BOOKING_MODULE_UNLOCK;
             }
             else if (event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
             {
                 if (ENGAPIStreamStateGetCachedNWEventInfo(event_locator, &event_info) == XSTATUS_OK)
                 {
                     /* For remote content playback */
                     record_time_info->xtv_event_record_start_time = event_info.recorded_time;
                     record_time_info->xtv_event_record_duration    = event_info.duration;
                     xstatus = XSTATUS_OK;
                 }
             }
        }
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventRecordTimeInfo: xstatus[%d]", xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventRecordTimeInfo  "));
        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventBookingInfo(_in_ LOCATOR *event_locator,
        _out_ XTV_EVENT_BOOKING_OPTION *booking_option_info)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventBookingInfo  "));

        xstatus = LPS_API_GetXTVEventBookingInfo(event_locator,booking_option_info);
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventBookingInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimIsSeriesEvent(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_series_event)
    {
        XSTATUS        xstatus         = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimIsSeriesEvent  "));

        xstatus = LPS_API_IsSeriesEvent(event_locator, is_series_event);
        EPGE_EXIT_DBG((" ENGAPIXtvEimIsSeriesEvent "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

/* */
XSTATUS
    ENGAPIXtvEimGetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
        _out_ XTV_EVENT_DISK_INFO *disk_info)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventDiskInfo  "));

        xstatus = LPS_API_GetXTVEventDiskInfo(event_locator, disk_info);
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventDiskInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimSetXTVEventDiskInfo(_in_ LOCATOR *event_locator,
        _in_ XTV_EVENT_DISK_INFO *disk_info,_in_ XTV_DISK_RECORD_INFO disk_record_info_code)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimSetXTVEventDiskInfo  "));

        xstatus = LPS_API_SetXTVEventDiskInfo(event_locator, disk_info,disk_record_info_code);
        EPGE_EXIT_DBG((" ENGAPIXtvEimSetXTVEventDiskInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimUpdatePrimeTimeBookingType(_in_ LOCATOR *event_locator)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimUpdatePrimeTimeBookingType "));

#ifdef FEATURE_PRIME_TIME
        xstatus = LPS_API_CSE_SetExplictBooking(event_locator);
        EPGE_DBG(("ENGAPIXtvEimUpdatePrimeTimeBookingType::LPS_API_CSE_SetExplictBooking() returned xstatus:%d", xstatus));
#endif

        EPGE_EXIT_DBG((" ENGAPIXtvEimUpdatePrimeTimeBookingType::xstatus:%d", xstatus));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

/* Sets the copy flag for an XTV event booked for record */
XSTATUS
    ENGAPIXtvEimSetXTVEventCopyInfo(_in_ LOCATOR *event_locator, _in_ XBOOL copy_property)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimSetXTVEventCopyInfo  "));
       xstatus = LPS_API_SetXTVEventCopyInfo(event_locator, copy_property);
        EPGE_EXIT_DBG((" ENGAPIXtvEimSetXTVEventCopyInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimGetXTVEventBookingType(_in_ LOCATOR *event_locator,
        _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimGetXTVEventBookingType"));
    xstatus = LPS_API_GetXTVEventBookingType(event_locator, booking_type);
    EPGE_EXIT_DBG(("ENGAPIXtvEimGetXTVEventBookingType"));
    BOOKING_MODULE_UNLOCK;


    return xstatus;
}

XSTATUS
    ENGAPIXtvEimSetXTVEventBookingType(_in_ LOCATOR *event_locator,
        _in_ XTV_BOOKING_TYPE booking_type)
    {
        XSTATUS                     xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimSetXTVEventBookingType  "));

        xstatus = LPS_API_SetXTVEventBookingType(event_locator, booking_type);
        EPGE_EXIT_DBG((" ENGAPIXtvEimSetXTVEventBookingType  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimGetPlaybackStatus (_in_ LOCATOR *event_locator,
        BOOLEAN  *playback_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetPlaybackStatus  "));

    xstatus = LPS_API_GetPlaybackStatus(event_locator, playback_status);
    EPGE_EXIT_DBG(("ENGAPIXtvEimGetPlaybackStatus"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS
    ENGAPIXtvEimSetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator,
        XULONG last_playback_position)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimSetXTVLastPlaybackPosition  "));

    EPGE_DBG(("ENGAPIXtvEimSetXTVLastPlaybackPosition: last playback position=%d",
        last_playback_position));
    xstatus = LPS_API_SetXTVLastPlaybackPosition(event_locator, last_playback_position);

    EPGE_EXIT_DBG(("ENGAPIXtvEimSetXTVLastPlaybackPosition"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* */
XSTATUS ENGAPIXtvEimGetXTVEventStatusInfo(_in_ LOCATOR *event_locator,
    _out_ XTV_EVENT_STATUS_INFO *event_status_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventStatusInfo  "));

    xstatus = LPS_API_GetXTVEventStatusInfo(event_locator, event_status_info);
    EPGE_DBG(("ENGAPIXtvEimGetXTVEventStatusInfo:xstatus = %d", xstatus));

    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventStatusInfo  "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* */
XSTATUS ENGAPIXtvEimGetXTVBookableEvent(_in_out_ XTV_BOOKABLE_EVENT *xtv_bookable_event,
    _in_ XTV_EVENT_BOOKING_OPTION *booking_option)
{
    XSTATUS                 xstatus         = XSTATUS_ERROR ;
    LOCATOR                 *loc            = NULL          ;
    LOCATOR                 srv_loc         = {0}           ;
    XBOOL                   rb_xtv_event    = XFALSE        ;
    NDS_TIME                event_start_time= {0}           ;
    ULONG                   duration        = 0             ;
    XBOOL                   expired_time    = XFALSE        ;
#if defined (ENABLE_IBSI_SUPPORT) && defined (FEATURE_PPVR_SUPPORT)
    STATUS                      status = ERROR;
    DVB_EVENT_IBSI_BOOKING_INFO ibsi_event_info = {{0}};
#endif /* ENABLE_IBSI_SUPPORT && FEATURE_PPVR_SUPPORT */

    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVBookableEvent  "));
    loc = &(xtv_bookable_event->event_loc);
    if((loc->loc_type == LOCATOR_TYPE_DVB_EVENT) || (loc->loc_type == LOCATOR_TYPE_DVB_TS_EVENT))
    {
            event_start_time = xtv_bookable_event->event_info.evt_grid.start_date_time;
            duration = xtv_bookable_event->event_info.evt_grid.event_duration;

#if defined (ENABLE_IBSI_SUPPORT) && defined (FEATURE_PPVR_SUPPORT)
            /* Convert event information from event_info structure to ibsi_event_info */
            APINdsTimeToAnsiTimeType(&event_start_time, &ibsi_event_info.start_date_time);
            ibsi_event_info.duration = duration;
            ibsi_event_info.event_id = xtv_bookable_event->event_info.evt_grid.event_id;
            ibsi_event_info.event_rating = xtv_bookable_event->event_info.evt_grid.event_rating;

            /* Fetch event_name if not present */
            if (OK == APIStrLen((const UBYTE *) xtv_bookable_event->event_info.evt_grid.event_title,
                    &ibsi_event_info.event_name_length) && (ibsi_event_info.event_name_length <= 1))
            {
                ibsi_event_info.event_name_length = EPGE_NV_MAX_EVENT_NAME_SIZE - 1;
                status = ENGAPIDvbEimGetEventName(loc,
				            ibsi_event_info.event_name, &ibsi_event_info.event_name_length);
                EPGE_DBG(("ENGAPIXtvEimGetXTVBookableEvent: ENGAPIDvbEimGetEventName: "
                    "status[%d] event_name_length[%d] str_len[%d]", status,
                    ibsi_event_info.event_name_length, ibsi_event_info.event_name));
            }
            else
            {
                APIStrnCpy(ibsi_event_info.event_name,
                    xtv_bookable_event->event_info.evt_grid.event_title,
                    ibsi_event_info.event_name_length);
            }

            APIStrLen((const UBYTE *) xtv_bookable_event->event_info.evt_grid.synopsis,
                        &ibsi_event_info.event_description_length);
            APIStrnCpy(ibsi_event_info.event_description,
                        xtv_bookable_event->event_info.evt_grid.synopsis,
                        ibsi_event_info.event_description_length);

            /* Copy event info */
            xtv_bookable_event->event_info.ibsi_event_info = ibsi_event_info;

            EPGE_DBG(("ENGAPIXtvEimGetXTVBookableEvent: start_date_time[%lu] duration[%d] "
                "event_id[%d] event_rating[%d] event_name_length[%d] event_description_length[%d]",
                xtv_bookable_event->event_info.ibsi_event_info.start_date_time,
                xtv_bookable_event->event_info.ibsi_event_info.duration,
                xtv_bookable_event->event_info.ibsi_event_info.event_id,
                xtv_bookable_event->event_info.ibsi_event_info.event_rating,
                xtv_bookable_event->event_info.ibsi_event_info.event_name_length,
                xtv_bookable_event->event_info.ibsi_event_info.event_description_length));

            EPGE_DBG(("ENGAPIXtvEimGetXTVBookableEvent: event_name[%s] event_description[%s]",
                xtv_bookable_event->event_info.ibsi_event_info.event_name,
                xtv_bookable_event->event_info.ibsi_event_info.event_description));
#endif /* ENABLE_IBSI_SUPPORT && FEATURE_PPVR_SUPPORT */

            xstatus= CheckForEventExpired(&event_start_time, duration,
                                          (XTV_BOOKING_TYPE)booking_option->event_booking_type,
                                          &expired_time);
            EPGE_DBG(("ENGAPIXtvEimGetXTVBookableEvent: CheckForEventExpired: "
                "xstatus[%d] expired_time[%d]", xstatus, expired_time));
            if((xstatus == XSTATUS_OK) && (expired_time == XTRUE))
            {
                xstatus = XSTATUS_ERROR;
            }
            if(xstatus == OK)
            {
                APPBASE_GetServiceLocatorFromEventLocator(loc, &srv_loc);

                switch(srv_loc.extra_info.cache_info.cache_type)
                {
                    case LOCATOR_CACHE_TYPE_DVB_SI:
                        xstatus = ENGAPIDvbSimGetServiceInfo(&srv_loc, &(xtv_bookable_event->service_info));
                    if(xstatus == OK)
                    {
                        xstatus = ENGAPIDvbSimGetExtendedServiceInfo(&srv_loc, &(xtv_bookable_event->ext_service_info));
                    }
                    break;

                    case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                    xstatus = ENGAPIOnSimGetServiceInfo(&srv_loc,&(xtv_bookable_event->service_info));
                    if(xstatus == OK)
                    {
                        xstatus = ENGAPIOnSimGetExtendedServiceInfo(&srv_loc, &(xtv_bookable_event->ext_service_info));
                    }
                    break;

                    default:
                        EPGE_ERROR_DBG(("Unknown cache type"));
                    break;
               }
        }
    }
    else if(loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventReviewBufferRecordInfo(loc, &rb_xtv_event);
        if((xstatus == XSTATUS_OK) && (rb_xtv_event == XTRUE))
        {
            xstatus = OK;
        }
        BOOKING_MODULE_UNLOCK;
    }
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVBookableEvent  "));
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimGetXTVEventPpvInfo(_in_out_ PURCHASE_INFO *ppv_info)
    {
        XSTATUS                         xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventPpvInfo  "));

        /* At present, LPS_BOOKING_PURCHASE_INFO & PURCHASE_INFO structures have same variables.
           If this change, Mapping has to be taken care */
        xstatus = LPS_API_GetXTVEventPpvInfo((LPS_BOOKING_PURCHASE_INFO *)ppv_info);

        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventPpvInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimSetXTVEventPpvInfo(_in_ PURCHASE_INFO *ppv_info)
    {
        XSTATUS                         xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimSetXTVEventPpvInfo  "));

        /* At present, LPS_BOOKING_PURCHASE_INFO & PURCHASE_INFO structures have same variables.
           If this change, Mapping has to be taken care */
        xstatus = LPS_API_SetXTVEventPpvInfo((LPS_BOOKING_PURCHASE_INFO *)ppv_info);

        EPGE_EXIT_DBG((" ENGAPIXtvEimSetXTVEventPpvInfo  "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    XTVEIM_SetXTVEventPpvAuxInfo(_in_ PURCHASE_INFO *ppv_info)
    {
#ifndef FEATURE_HEP_BILL_ON_VIEW
        XSTATUS xstatus = XSTATUS_OK;
#else
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventPpvAuxInfo"));

        /* At present, LPS_BOOKING_PURCHASE_INFO & PURCHASE_INFO structures have same variables.
           If this change, Mapping has to be taken care */
        xstatus = LPS_API_SetXTVEventPpvAuxInfo((LPS_BOOKING_PURCHASE_INFO *)ppv_info);

        EPGE_EXIT_DBG((" XTVEIM_SetXTVEventPpvAuxInfo"));
        BOOKING_MODULE_UNLOCK;

#endif /* FEATURE_HEP_BILL_ON_VIEW */

        return xstatus;
    }

XSTATUS
    XTVEIM_GetXTVEventPpvAuxInfo(_in_ PURCHASE_INFO *ppv_info)
    {
#ifndef FEATURE_HEP_BILL_ON_VIEW
        XSTATUS xstatus = XSTATUS_OK;
#else
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventPpvAuxInfo"));

        /* At present, LPS_BOOKING_PURCHASE_INFO & PURCHASE_INFO structures have same variables.
           If this change, Mapping has to be taken care */
        xstatus = LPS_API_GetXTVEventPpvAuxInfo((LPS_BOOKING_PURCHASE_INFO *)ppv_info);

        EPGE_EXIT_DBG((" XTVEIM_GetXTVEventPpvAuxInfo"));
        BOOKING_MODULE_UNLOCK;

#endif /* FEATURE_HEP_BILL_ON_VIEW */

        return xstatus;
    }

#ifdef FEATURE_HEP_BILL_ON_VIEW
XSTATUS
    XTVEIM_GetXTVEventRating(_in_ LOCATOR *event_locator, _out_ XUCHAR *rating)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventRating"));

        xstatus = LPS_API_GetXTVEventRating(event_locator, rating);

        EPGE_EXIT_DBG((" XTVEIM_GetXTVEventRating"));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }


XSTATUS
    XTVEIM_SetXTVEventRentalExpiryDate(_in_ LOCATOR *event_locator,_in_ XULONG offer_id,_in_ XULONG rental_expiry_date)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG(("XTVEIM_SetXTVEventRentalExpiryDate"));

        xstatus = LPS_API_SetXTVEventRentalExpiryDate(event_locator,offer_id, rental_expiry_date);

        EPGE_EXIT_DBG(("XTVEIM_SetXTVEventRentalExpiryDate"));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }


XSTATUS
    XTVEIM_GetXTVEventIsHep(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_hep)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventIsHep"));

        xstatus = LPS_API_GetXTVEventIsHep(event_locator, is_hep);

        EPGE_EXIT_DBG((" XTVEIM_GetXTVEventIsHep"));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    XTVEIM_GetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventReportedViewedProperty"));

        xstatus = LPS_API_GetXTVEventReportedViewedProperty(event_locator, reported_viewed);

        EPGE_EXIT_DBG((" XTVEIM_GetXTVEventReportedViewedProperty"));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    XTVEIM_SetXTVEventReportedViewedProperty(_in_ LOCATOR *event_locator,
                     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventReportedViewedProperty"));

        xstatus = LPS_API_SetXTVEventReportedViewedProperty(event_locator, reported_viewed);

        EPGE_EXIT_DBG((" XTVEIM_SetXTVEventReportedViewedProperty"));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }
#endif /* FEATURE_HEP_BILL_ON_VIEW */

/* */
XSTATUS
    ENGAPIXTVEIMBookReviewBufferEvent(_in_ LOCATOR *rb_event_loc,
        _out_ LOCATOR *booked_xtv_event_loc,_out_ XTV_BOOKING_STATUS  *booking_state)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        LOCATOR current_live_locator = {0};
        DVB_SERVICE_INFO service_info = {0};

        EPGE_ENTRY_DBG((" ENGAPIXTVEIMBookReviewBufferEvent"));

        if( (rb_event_loc != NULL) && (booked_xtv_event_loc != NULL) && (booking_state != NULL) )
        {
            xstatus = STREAMSTATE_GetCurrentDecoderServiceLocator(&current_live_locator);
            EPGE_DBG(("ENGAPIXTVEIMBookReviewBufferEvent: STREAMSTATE_GetCurrentDecoderServiceLocator "
                "return status[%d]", xstatus));

            if ((XSTATUS_OK == xstatus) && (OK == ENGAPIDvbSimGetServiceInfo(&current_live_locator, &service_info)))
            {
                BOOKING_MODULE_LOCK;
                xstatus = LPS_API_BookReviewBufferEvent(rb_event_loc, &service_info, booked_xtv_event_loc, booking_state);
                BOOKING_MODULE_UNLOCK;
            }
        }

        EPGE_EXIT_DBG((" ENGAPIXTVEIMBookReviewBufferEvent "));
        return xstatus;
    }

XSTATUS
    ENGAPIXTVEIMIsEventBooked(_in_ LOCATOR *dvb_event_locator, _in_ ULONG eventStartTime,
        _out_ XTV_BOOKING_TYPE *booking_type)
    {
        XSTATUS     xstatus           =   XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXTVEIMIsEventBooked"));
        xstatus = LPS_API_IsEventBooked(dvb_event_locator, eventStartTime, booking_type);

        EPGE_EXIT_DBG((" ENGAPIXTVEIMIsEventBooked "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

/* Stub for XTV6.0 */
XSTATUS
    ENGAPIXtvEimBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc )
    {
        XSTATUS              xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimBookedEventAccepted"));
        xstatus = LPS_API_BookedEventAccepted(booked_xtv_event_loc);

        EPGE_DBG((" xstatus[%d]", xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimBookedEventAccepted "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimIsBookedEventAccepted( _in_ LOCATOR *booked_xtv_event_loc, _out_ ULONG *isaccepted )
    {
        XSTATUS             xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimIsBookedEventAccepted"));

        xstatus = LPS_API_IsBookedEventAccepted( booked_xtv_event_loc, isaccepted);
        EPGE_DBG(("ENGAPIXtvEimIsBookedEventAccepted() isAccepted[%d]", isaccepted));
        EPGE_EXIT_DBG((" ENGAPIXtvEimIsBookedEventAccepted "));
        BOOKING_MODULE_UNLOCK;

        return (xstatus);
    }

XSTATUS
    ENGAPIXtvEimIsTunerAvailable(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask, _out_ BOOLEAN *is_tuner_available)
    {
        TUNER_WINDOW window[EPGE_MAX_NUM_USER_TUNERS] = {{0}};
        XSTATUS             xstatus                     = XSTATUS_ERROR ;
        ULONG               hdd_status                  = 0             ;

        EPGE_ENTRY_DBG(("ENGAPIXtvEimIsTunerAvailable "));
        EPGE_DBG(("ENGAPIXtvEimIsTunerAvailable():seconds=[%d]",seconds));
        if(NULL != is_tuner_available)
        {
            *is_tuner_available = TRUE;
            xstatus = XTVSIM_GetHDDState(&hdd_status);
            if(XSTATUS_OK == xstatus)
            {
                EPGE_DBG(("ENGAPIXtvEimIsTunerAvailable:hdd_status[%d]",hdd_status));
                if(hdd_status == DEVICEINFO_DISK_STATE_FAILED)
                {
                  /**
                    In case of Hdd-DegradedMode,it returns XSTATUS_OK and tuner_available status as true.
                    Because in this mode the tuner is only used for live,so tuner should be always free.
                  **/
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    if(xstatus == XSTATUS_OK)
                    {
                        EPGE_DBG(("ENGAPIXtvEimIsTunerAvailable():seconds=[%d]",seconds));
                        /*Call IsAnyTunerFreeInTimeSlot() with current time as input*/
                        xstatus = IsAnyTunerFreeInTimeSlot(seconds,
                            guard_time_mask, window, EPGE_MAX_NUM_USER_TUNERS, is_tuner_available);
                    }
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIXtvEimIsTunerAvailable:xstatus[%d]",xstatus));
            }
            EPGE_DBG((" ENGAPIXtvEimIsTunerAvailable():tuner_available status[%d]",*is_tuner_available));
        }
        EPGE_EXIT_DBG((" ENGAPIXtvEimIsTunerAvailable"));
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimGetNextAvailableTunerSlot(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask,
        _out_ ULONG *ansi_time)
    {
        TUNER_WINDOW window[EPGE_MAX_NUM_USER_TUNERS] = {{0}};
        XSTATUS                     xstatus             = XSTATUS_ERROR ;
        BOOLEAN                     is_tuner_free       = TRUE          ;
        ULONG                       least_end_time      = 0             ;
        XLONG                       guard_time          = 0             ;
        USHORT                      tuner_index         = 0             ;

        EPGE_ENTRY_DBG(("ENGAPIXtvEimGetNextAvailableTunerSlot "));
        if(NULL != ansi_time)
        {
            if(xstatus == XSTATUS_OK)
            {
                /*Check if atleast one tuner is free in this time slot*/
                IsAnyTunerFreeInTimeSlot(seconds,
                    guard_time_mask, window, EPGE_MAX_NUM_USER_TUNERS, &is_tuner_free);

                if(is_tuner_free == FALSE)
                {
                    least_end_time = window[tuner_index].window_end_time;
                    for(tuner_index = 1; tuner_index < EPGE_MAX_NUM_USER_TUNERS ; tuner_index++)
                    {
                        if(least_end_time > window[tuner_index].window_end_time)
                        {
                            least_end_time = window[tuner_index].window_end_time;
                        }
                    }
                    if((guard_time_mask & END_GUARD_TIME_MASK ) != END_GUARD_TIME_MASK)
                    {
                    xstatus = XTVCONTROL_GetRecordGuardTime(END_EXTENSION,&guard_time);
                    least_end_time += guard_time/MILI_PER_SEC;
                }
                }
                else
                {
                    least_end_time = window[tuner_index].window_start_time;
                }
                *ansi_time = least_end_time;
                EPGE_DBG(("ENGAPIXtvEimGetNextAvailableTunerSlot() Next slot time in seconds[%d] ",
                    least_end_time));
            }
        }
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetNextAvailableTunerSlot"));
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimGetManualRecordFrequency(_in_ LOCATOR *xtv_evt_locator, _out_ XULONG *frequency)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIXtvEimGetManualRecordFrequency "));

        xstatus = LPS_API_GetManualRecordFrequency(xtv_evt_locator, frequency);
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetManualRecordFrequency"));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimQueryFecm(_in_ LOCATOR *xtv_event_locator, _out_ UBYTE* fecm ,_out_ USHORT *length)
    {
        XSTATUS      xstatus          = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_QueryFecm(xtv_event_locator, fecm,length);
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

#ifdef FEATURE_BOOKMARKS
XSTATUS
    ENGAPIXtvEimGetBookmarkList( _in_ LOCATOR *xtv_event_loc, _out_ ULONG **bookmark_list, _out_ USHORT *bookmark_list_size )
    {
        XSTATUS              xstatus            = XSTATUS_OK         ;
        BOOLEAN             is_equal            = FALSE      ;
        static  BOOLEAN     is_list_valid       = FALSE      ;
        static LOCATOR      event_locator       = {0}        ;
        static USHORT       bookmark_count      = 0          ;
        USHORT              max_bookmark_cnt        = 0;

        EPGE_ENTRY_DBG(("ENGAPIXtvEimGetBookmarkList "));
        if( xtv_event_loc != NULL && bookmark_list != NULL &&  bookmark_list_size != NULL )
        {
            if(is_list_valid == TRUE)
            {
               xstatus  = ENGAPIAppBaseEqualLocator(xtv_event_loc, &event_locator, &is_equal);
            }
            if(is_equal == FALSE)
            {
                max_bookmark_cnt = CLIENT_GetMaxAllowedBookmarks();
                if(f_bookmark_list == NULL )
                {
                    f_bookmark_list = (XLONG *)APIMalloc((size_t)(sizeof(XLONG) * max_bookmark_cnt));
                }
                BOOKING_MODULE_LOCK;
                /*create the list first when previously created list is not valid.*/
                xstatus = LPS_API_CreateBookmarkList(xtv_event_loc,(ULONG*)f_bookmark_list, bookmark_list_size);
                if(xstatus == XSTATUS_OK && *bookmark_list_size != 0)
                {
                   is_list_valid   = TRUE;
                   event_locator    = *xtv_event_loc;
                   bookmark_count = *bookmark_list_size;
                }
                BOOKING_MODULE_UNLOCK;
            }
            else
            {
               *bookmark_list_size = bookmark_count;
               bookmark_count = 0;
               is_list_valid   = FALSE;
               memset(&event_locator, 0, (size_t)sizeof(LOCATOR));
            }
            *bookmark_list = (ULONG *)f_bookmark_list;
            EPGE_DBG(("ENGAPIXtvEimGetBookmarkList bookmarkcount[%d] ",*bookmark_list_size));
        }
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetBookmarkList"));
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimAddBookmark( _in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position, _out_ XTV_BOOKING_STATUS *booking_state)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimAddBookmark "));
    xstatus  = LPS_API_AddBookmark( xtv_event_loc, bookmark_position, booking_state);

    EPGE_DBG(("ENGAPIXtvEimAddBookmark xstatus[%d] ",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimAddBookmark"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimDeleteBookmark( _in_ LOCATOR *xtv_event_loc, _in_ XDURATION bookmark_position)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimDeleteBookmark "));
    xstatus  = LPS_API_DeleteBookmark(xtv_event_loc, bookmark_position);

    EPGE_DBG(("ENGAPIXtvEimDeleteBookmark xstatus[%d] ",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimDeleteBookmark"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimMoveToPreviousBookmark( _in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_duration)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimMoveToPreviousBookmark "));
    xstatus  = LPS_API_MoveToPreviousBookmark(xtv_event_loc, bookmark_duration);

    EPGE_EXIT_DBG((" ENGAPIXtvEimMoveToPreviousBookmark"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimMoveToNextBookmark( _in_ LOCATOR *xtv_event_loc, _out_ XDURATION *bookmark_duration)
{
    XSTATUS              xstatus                = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimMoveToNextBookmark "));
    if(xtv_event_loc != NULL && bookmark_duration != NULL )
    {
        xstatus  = LPS_API_MoveToNextBookmark(xtv_event_loc, bookmark_duration);
        EPGE_DBG(("ENGAPIXtvEimMoveToNextBookmark status [%d], bookmark-position [%d] ",xstatus, *bookmark_duration));
    }
    EPGE_EXIT_DBG((" ENGAPIXtvEimMoveToNextBookmark"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}
#endif /* FEATURE_BOOKMARKS */

/*Finalizer native call implementation for XTV event object*/
void
    ENGAPIXtvEimXTVEventFinalizer(ULONG booked_prg_handle)
{
    EPGE_ENTRY_DBG(("ENGAPIXtvEimXTVEventFinalizer"));
    /*Yet to enhance for MOR project code*/
    EPGE_EXIT_DBG(("ENGAPIXtvEimXTVEventFinalizer status"));
}

/*Finalizer native call implementation for XTV event object count*/
void
    ENGAPIXtvEimUpdateXTVEventHandleCount(ULONG booked_prg_handle)
{
    EPGE_ENTRY_DBG(("ENGAPIXtvEimUpdateXTVEventHandleCount"));
    /*Yet to enhance for MOR project code*/
    EPGE_EXIT_DBG(("ENGAPIXtvEimUpdateXTVEventHandleCount"));
}

/* so far, we were using the catalog private buffer only for BISS config. now we have a requirement to store the
 * EPG info bit along with existing data.*/
XSTATUS
    ENGAPIXtvEimGetXTVEventPrivateData(_in_  LOCATOR *event_locator,
                                       _in_  UBYTE    item_id,
                                       _out_ UBYTE   *catalog_data,
                                       _out_ USHORT  *length )
{
    XSTATUS         xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimGetXTVEventPrivateData"));
    xstatus = LPS_API_GetXTVEventPrivateData (event_locator,item_id,catalog_data,length);

    EPGE_DBG(("ENGAPIXtvEimGetXTVEventPrivateData @ return status[%d]",xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimGetXTVEventPrivateData"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

/* Currently this method should be called to set the data for type XTV_EPG_PURCHASE_FAIL_INFO */
XSTATUS ENGAPIXtvEimSetXTVEventPrivateData(_in_ LOCATOR *xtv_event_locator,
                                           _in_ UBYTE    item_id,
                                           _in_ UBYTE   *catalog_data,
                                           _in_ USHORT   length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimSetXTVEventPrivateData"));
    xstatus = LPS_API_SetXTVEventPrivateData (xtv_event_locator,item_id,catalog_data,length);

    EPGE_DBG(("ENGAPIXtvEimSetXTVEventPrivateData @ return status[%d]",xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimSetXTVEventPrivateData"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS
    ENGAPIXtvEimGetOPPVEventIdentifier(_in_ LOCATOR *locator,
                            _in_ USHORT length, _out_ UBYTE *oppv_id )
    {
        XSTATUS             xstatus         = XSTATUS_ERROR ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIXtvEimGetOPPVEventIdentifier"));

        xstatus = LPS_API_GetOPPVEventIdentifier(locator, length, oppv_id);
        EPGE_DBG(("ENGAPIXtvEimGetOPPVEventIdentifier: return Status=%u",xstatus));
        EPGE_EXIT_DBG(("ENGAPIXtvEimGetOPPVEventIdentifier"));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

#ifdef FEATURE_IP_PDL
XSTATUS
    ENGAPIXtvEimGetIPEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *ip_event_locator)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetIPEventLocator "));
        EPGE_DBG((" ENGAPIXtvEimGetIPEventLocator : Input : event_locator[0x%x] ip_event_locator[0x%x] ",   \
                                                event_locator, ip_event_locator));

        xstatus = LPS_API_GetIPEventLocator(event_locator, ip_event_locator);
        EPGE_DBG((" ENGAPIXtvEimGetIPEventLocator status [%d] ",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetIPEventLocator "));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }
#endif /*FEATURE_IP_PDL */

#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS
    ENGAPIXtvEimIsCACompatible(_in_ LOCATOR *event_locator, _out_ BOOLEAN *is_ca_compatible)
    {
        XSTATUS         xstatus         = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimIsCACompatible  "));

        xstatus = LPS_API_IsCACompatible(event_locator, is_ca_compatible);
        EPGE_EXIT_DBG((" ENGAPIXtvEimIsCACompatible  "));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }
#endif/* FEATURE_XTV_TWO_STEP_INIT */

XSTATUS ENGAPIXtvEimGetClientBits(_in_ LOCATOR *xtv_event_loc,
    _out_ CLIENT_BIT_MASK *client_bit_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetClientBits "));

    xstatus = LPS_API_GetClientBits(xtv_event_loc, client_bit_mask);

    EPGE_DBG(("ENGAPIXtvEimGetClientBits: return Status=%u",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimIsCACompatible  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS ENGAPIXtvEimUpdateClientBits(_in_ LOCATOR *xtv_event_loc,
    _in_ CLIENT_BIT_MASK client_bit_mask, _in_ BOOLEAN set)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimUpdateClientBits "));

    xstatus = LPS_API_UpdateClientBits(xtv_event_loc, client_bit_mask, set);

    EPGE_DBG(("ENGAPIXtvEimUpdateClientBits: return Status=%u",xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimUpdateClientBits"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS ENGAPIXtvEimIsTempEvent(_in_ LOCATOR *xtv_event_loc,
    _out_ BOOLEAN *temp_booking)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimIsTempEvent "));

    xstatus = LPS_API_XCtlgGetXTVEventTempProperty(xtv_event_loc, (XBOOL*) temp_booking);

    EPGE_DBG(("ENGAPIXtvEimIsTempEvent: return Status=%u",xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimIsTempEvent"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvEimGetESTEventFlag(_in_ LOCATOR *xtv_locator, _out_ XBOOL *is_ESTEvent)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetESTEventFlag  "));

    xstatus = LPS_API_GetESTEventFlag(xtv_locator, is_ESTEvent);

    EPGE_DBG(("LPS_API_GetIsESTEvent return :, is_EST_event[%d], status [%d]", *is_ESTEvent, xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetESTEventFlag "));
    BOOKING_MODULE_UNLOCK;
    #endif /* FEATURE_ENABLE_HEP_SUPPORT */
    return xstatus;
}

XSTATUS ENGAPIXtvEimSetESTEventFlag(_in_ LOCATOR *xtv_locator, _in_ XBOOL is_ESTEvent)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimSetESTEventFlag Entry"));

    xstatus = LPS_API_SetESTEventFlag(xtv_locator, is_ESTEvent);

    EPGE_DBG(("LPS_API_SetESTEventFlag return :, is_EST_event[%d], status [%d]", is_ESTEvent, xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimSetESTEventFlag Exit"));
    BOOKING_MODULE_UNLOCK;
    #endif /* FEATURE_ENABLE_HEP_SUPPORT */
    return xstatus;
}

XSTATUS ENGAPIXtvEimGetOfferID(_in_ LOCATOR *xtv_locator, _out_ ULONG *offer_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetOfferID  "));

    xstatus = LPS_API_GetOfferID(xtv_locator, offer_id);
    EPGE_DBG(("LPS_API_GetOfferID return :, offer_id[%d], status [%d]", *offer_id, xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetOfferID "));
    BOOKING_MODULE_UNLOCK;
    #endif /* FEATURE_ENABLE_HEP_SUPPORT */
    return xstatus;
}

XSTATUS ENGAPIXtvEimSetOfferID(_in_ LOCATOR *xtv_locator, _in_ ULONG offer_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimSetOfferID Entry"));

    xstatus = LPS_API_SetOfferID(xtv_locator, offer_id);

    EPGE_DBG(("LPS_API_SetOfferID return :, offer_id[%d], status [%d]", offer_id, xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimSetOfferID Exit"));
    BOOKING_MODULE_UNLOCK;
    #endif /* FEATURE_ENABLE_HEP_SUPPORT */
    return xstatus;
}

XSTATUS ENGAPIXtvEimSetfecm(_in_ LOCATOR *xtv_locator, _in_ UBYTE * fecm, _in_ USHORT fecm_len)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    #ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimSetfecm Entry"));

    xstatus = LPS_API_SetFecm(xtv_locator, fecm, fecm_len);

    EPGE_DBG(("LPS_API_SetFecm return : status [%d]", xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvEimSetfecm Exit"));
    BOOKING_MODULE_UNLOCK;
    #endif /* FEATURE_ENABLE_HEP_SUPPORT */
    return xstatus;
}


/****************Functions Internal To AppEngine ******************************/
/* Function to initialize unitialized global variables */
void XTVEIM_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" XTVEIM_InitGlobals "));

    memset(f_xtv_evt_id_list, XPROGRAM_ID_ILLEGAL, XCATALOG_MAX_SIZE * sizeof(XPROGRAM_ID));

    EPGE_EXIT_DBG((" XTVEIM_InitGlobals "));
}

void XTVEIM_Init(void)
{
    EPGE_ENTRY_DBG((" XTVEIM_Init "));

    APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_MULTI_DELETION, APPEngineMultiEventDeleteHandler);

    EPGE_EXIT_DBG((" XTVEIM_Init "));
}

ULONG XTVEIM_GetMultiEventDeletionCount(void)
{
    return f_event_deletion_count_in_one_context;
}

/* If PPM support is not avaiable, we need to update second handle in LPS from
   appenine & notify reminders. If PPM support is available, this will happen
   from PPM context. */
#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
XSTATUS XTVEIM_SecondHandler( void )
{
    BOOKING_MODULE_LOCK;
    LPS_API_SecondHandler();
    BOOKING_MODULE_UNLOCK;
    return XSTATUS_OK;
}
#endif

/* Destory the cached Event List */
XSTATUS XTVEIM_DestoryEventListCache(void)
{
    XSTATUS xstatus = XSTATUS_ERROR ;

    EPGE_ENTRY_DBG((" ENGAPIXtvEimDestoryEventList"));
    xstatus = DestroyXTVEventList(&f_xtv_evt_list);
    EPGE_EXIT_DBG((" ENGAPIXtvEimDestoryEventList"));
    return xstatus;
}

BOOLEAN XTVEIM_IsPPVEvent(LOCATOR *event_locator)
{
    BOOLEAN ppv_flag = FALSE;

    BOOKING_MODULE_LOCK;
    LPS_API_IsPPVContent(event_locator, (XBOOL *)&ppv_flag);
    BOOKING_MODULE_UNLOCK;

    return ppv_flag;
}

/* Return the Event cache list */
XSTATUS XTVEIM_GetEventListCache(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
    _out_ XTV_EVENT_LIST *xtv_evt_list)
{
    XSTATUS             xstatus             = XSTATUS_ERROR ;
    XBOOL               is_valid            = XFALSE        ;
    XBOOL               is_equal            = XFALSE        ;
    USHORT              length              = 0             ;

    if((xtv_evt_filter != NULL) && (xtv_evt_list != NULL))
    {
        is_valid = IsValidXTVEventList(&f_xtv_evt_list);
        if(is_valid == XTRUE)
        {
            is_equal = IsEqualXTVEventListFilter(&(f_xtv_evt_list.xtv_evt_list_filter),
                                                 xtv_evt_filter);
        }

        if(is_equal == XFALSE)
        {
            f_xtv_evt_list.xtv_evt_list_filter = *xtv_evt_filter;
            if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_SERIES_EVENT_MASK) == XTV_EVENT_FILTER_SERIES_EVENT_MASK)
            {
                APIStrLen(xtv_evt_filter->xtv_evt_filter_collection_name, &length);
                f_xtv_evt_list.xtv_evt_list_filter.xtv_evt_filter_collection_name = (UBYTE *)APIMalloc(length);

                if (f_xtv_evt_list.xtv_evt_list_filter.xtv_evt_filter_collection_name != NULL)
                {
                    memset(f_xtv_evt_list.xtv_evt_list_filter.xtv_evt_filter_collection_name, 0, length);
                    memcpy(f_xtv_evt_list.xtv_evt_list_filter.xtv_evt_filter_collection_name,
						xtv_evt_filter->xtv_evt_filter_collection_name, length);
                }
            }
            f_xtv_evt_list.xtv_evt_list.xtv_event_id_list = f_xtv_evt_id_list;
            f_xtv_evt_list.xtv_evt_list.xtv_event_id_list_size = XCATALOG_MAX_SIZE;
            f_xtv_evt_list.valid_xtv_evt_list = XFALSE;

            /* f_xtv_evt_list cannot be serialized as the reference of
             * f_xtv_evt_list is shared to application, so the function 'XTVEIM_GetEventListCache'
             * need not be thread safe.
             * The new funtion has to be exposed from appengine to support listing
             * in thread safe
             */
            xstatus = LPS_API_GetEventList(xtv_evt_filter, &f_xtv_evt_list.xtv_evt_list);

            if (XSTATUS_OK == xstatus)
            {
                f_xtv_evt_list.valid_xtv_evt_list = XTRUE;
            }

            EPGE_DBG((" XTVEIM_GetEventListCache Filter = %d Num events = %d status = %d",
                xtv_evt_filter->xtv_evt_filter_xfilter_type,
                f_xtv_evt_list.xtv_evt_list.xtv_event_id_list_size,xstatus));
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }
    if(xstatus == XSTATUS_OK)
    {
        *xtv_evt_list = f_xtv_evt_list.xtv_evt_list;
    }

    return xstatus;
}

/* */
XSTATUS
    XTVEIM_GetXTVEventReviewBufferBookingInfo(_in_ LOCATOR *event_locator,
        _out_ XULONG *rb_bevent_booking_info)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventReviewBufferBookingInfo(event_locator, rb_bevent_booking_info);
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

/* Special function for CA 4 ITV to directly set the History item */
XSTATUS
    XTVEIM_SetHistoryInfo(USHORT slot_number,
                          UBYTE *title,
                          UBYTE *price)
    {
        XSTATUS         status          = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG(("XTVEIM_SetHistoryInfo()"));

        status = LPS_API_SetHistoryInfo(slot_number,title,price);
        EPGE_DBG(("XTVEIM_SetHistoryInfo(): status = %d", status));
        EPGE_EXIT_DBG(("XTVEIM_SetHistoryInfo()"));
        BOOKING_MODULE_UNLOCK;
        return status;
    }

STATUS XTVEIM_RecoverNvramBookedProgram()
{
    STATUS status = XSTATUS_ERROR;

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    BOOKING_MODULE_LOCK;
    status = LPS_API_RecoverNvramBookedProgram();
    BOOKING_MODULE_UNLOCK;
#endif
    return status;
}

STATUS XTVEIM_RecoverNvramBookedProgramHistory()
{
    STATUS status = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    status = LPS_API_RecoverNvramBookedProgramHistory();
    BOOKING_MODULE_UNLOCK;

    return status;
}

STATUS XTVEIM_RecoverNvramCardSlotPPVData()
{

    STATUS status = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    status = LPS_API_RecoverNvramCardSlotPPVData();
    BOOKING_MODULE_UNLOCK;

    return status;
}

void XTVEIM_ResetAllBookedProgram(void)
{
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    BOOKING_MODULE_LOCK;
    LPS_API_ResetAllBookedProgram();
    BOOKING_MODULE_UNLOCK;
#endif
    return;
}

/* Resetting the locator to avoid junk cache during language change */
void XTVEIM_ResetEventLocatorInfo(void)
{
    memset(&f_service_pseudo_ch_no_locator, 0, sizeof(LOCATOR));
    return;
}

void XTVEIM_ResetAllBookedProgramHistory(void)
{
    BOOKING_MODULE_LOCK;
    LPS_API_ResetAllBookedProgramHistory();
    BOOKING_MODULE_UNLOCK;

    return;
}

/* Below wrapper functions are added after review comments - not to use LPS APIs
   & mutex is other appengine files apart for xtv-appengine module */
XSTATUS XTVEIM_IsPPVContent(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_ppv)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    LOCATOR         xtv_locator     = {0};

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_IsPPVContent  "));
    EPGE_DBG((" XTVEIM_IsPPVContent : Input : prog_id [%d]", prog_id));

    xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_locator.loc.xtv_prog_id = prog_id;

    xstatus = LPS_API_IsPPVContent(&xtv_locator,is_ppv);
    EPGE_DBG((" XTVEIM_IsPPVContent return :, *is_ppv[%d], status [%d]", *is_ppv, xstatus));
    EPGE_EXIT_DBG((" XTVEIM_IsPPVContent  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator, _out_ LOCATOR *xtv_locator)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVLocatorFromIPLocator  "));

    xstatus = LPS_API_XCtlgGetXTVLocatorFromIPLocator(ip_locator,xtv_locator);
    EPGE_DBG((" XTVEIM_GetXTVLocatorFromIPLocator return :, status [%d]", xstatus));
    EPGE_EXIT_DBG((" XTVEIM_GetXTVLocatorFromIPLocator  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetFileNameFromXTVEvent(_in_ LOCATOR *xtv_loc, _out_ XUCHAR *file_name, _in_out_ XUSHORT *length)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetFileNameFromXTVEvent  "));

    xstatus = LPS_API_XCtlgGetXTVEventFileName(xtv_loc,file_name, length);
    EPGE_EXIT_DBG((" XTVEIM_GetFileNameFromXTVEvent  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVLocatorFromFileName(_in_ UBYTE *file_name,_in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVLocatorFromFileName  "));

    xstatus = LPS_API_XCtlgGetXTVLocatorFromFileName(file_name, folder_name_length, xtv_loc);
    EPGE_EXIT_DBG((" XTVEIM_GetXTVLocatorFromFileName  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_UnlinkBookingFromSeries(_in_ LOCATOR *xtv_locator)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_UnlinkBookingFromSeries  "));
    xstatus = LPS_API_UnlinkBookingFromSeries(xtv_locator);

    EPGE_DBG((" XTVEIM_UnlinkBookingFromSeries return :, status [%d]", xstatus ));
    EPGE_EXIT_DBG((" XTVEIM_UnlinkBookingFromSeries  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVEventDuration(_in_ LOCATOR *event_locator, _out_ XULONG *duration)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventDuration  "));

    xstatus = LPS_API_GetXTVEventDuration(event_locator, duration);

    EPGE_DBG((" XTVEIM_GetXTVEventDuration return :, status [%d], duration[%ld]", xstatus, *duration ));
    EPGE_EXIT_DBG((" XTVEIM_GetXTVEventDuration "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS XTVEIM_SetFECMPushExpiryDate(_in_ LOCATOR *prog_handle_loc, _in_ ULONG  expiration_date)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_SetFECMPushExpiryDate  "));

    xstatus = LPS_API_XCtlgSetXTVEventExpiryDate(prog_handle_loc, expiration_date);
    EPGE_DBG((" LPS_API_XCtlgSetXTVEventExpiryDate return : status [%d]", xstatus ));
    EPGE_EXIT_DBG((" XTVEIM_SetFECMPushExpiryDate "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvEimGetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _out_ UBYTE *price, _in_out_ USHORT *length)
{
    XSTATUS    xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;

    EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventPrice  "));
    xstatus = LPS_API_GetXTVEventPrice(xtv_event_loc, price, length);
    EPGE_DBG((" ENGAPIXtvEimGetXTVEventPrice xstatus %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventPrice  "));

    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_SetXTVEventPrice(_in_ LOCATOR *xtv_event_loc, _in_ XUCHAR *  price)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;

    EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventPrice  "));
    xstatus = LPS_API_SetXTVEventPrice(xtv_event_loc, price);
    EPGE_DBG((" XTVEIM_SetXTVEventPrice return : status [%d]", xstatus ));

    EPGE_EXIT_DBG((" XTVEIM_SetXTVEventPrice "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS XTVEIM_IsPPVOPPVContent(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_ppv)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_IsPPVOPPVContent  "));
    xstatus = LPS_API_XCtlgIsPPVOPPVContent(prog_id, is_ppv);

    EPGE_DBG((" XTVEIM_IsPPVOPPVContent return :, status [%d], prog_id[%d], is_ppv[%d]", xstatus, prog_id, *is_ppv ));
    EPGE_EXIT_DBG((" XTVEIM_IsPPVOPPVContent "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_SetXTVEventPPVType(_in_ LOCATOR *xtv_locator, _in_ PPV_TYPE ppv_type)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventPPVType  "));
    xstatus = LPS_API_XCtlgSetXTVEventPPVType(xtv_locator, ppv_type);

    EPGE_DBG((" XTVEIM_SetXTVEventPPVType return :, status [%d], ppv_type[%d]", xstatus, ppv_type ));
    EPGE_EXIT_DBG((" XTVEIM_SetXTVEventPPVType "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVEventRecordStatus(_in_ LOCATOR *xtv_locator, _out_ XTV_EVENT_RECORD_STATUS *record_status)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventRecordStatus  "));
    xstatus = LPS_API_XCtlgGetXTVEventRecordStatus(xtv_locator, record_status);

    EPGE_DBG((" XTVEIM_GetXTVEventRecordStatus return :, status [%d], record_status[%d]", xstatus, *record_status ));
    EPGE_EXIT_DBG((" XTVEIM_GetXTVEventRecordStatus "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_SetXTVEventFinalExpirationDate(_in_ LOCATOR *xtv_locator, _in_ ULONG final_expiration_date)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventFinalExpirationDate  "));
    xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDate(xtv_locator, final_expiration_date);

    EPGE_EXIT_DBG((" XTVEIM_SetXTVEventFinalExpirationDate "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVEventRecordStartTimeOffset(_in_ LOCATOR *event_locator, _out_ XLONG *record_offset)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventRecordStartTimeOffset  "));

    xstatus = LPS_API_GetXTVEventRecordStartTimeOffset(event_locator, record_offset);
    EPGE_EXIT_DBG((" XTVEIM_GetXTVEventRecordStartTimeOffset "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVEventRecordEndTimeOffset(_in_ LOCATOR *event_locator, _out_ XLONG *record_offset)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;

    xstatus = LPS_API_GetXTVEventRecordEndTimeOffset(event_locator, record_offset);
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_GetXTVEventStartTime(_in_ LOCATOR *xtv_locator, _out_ XULONG *evt_start_time)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetXTVEventStartTime  "));
    xstatus = LPS_API_XCtlgGetXTVEventStartTime(xtv_locator, evt_start_time);

    EPGE_DBG((" XTVEIM_GetXTVEventStartTime return :, status [%d], record start time[%ld]", xstatus, *evt_start_time ));
    EPGE_EXIT_DBG((" XTVEIM_GetXTVEventStartTime "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_SetXTVEventViewedStatus(_in_ LOCATOR *xtv_event_loc,_in_ XBOOL is_viewed)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventViewedStatus  "));

    xstatus = LPS_API_SetXTVEventViewedStatus(xtv_event_loc, is_viewed);
    EPGE_EXIT_DBG((" XTVEIM_SetXTVEventViewedStatus "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(_in_ XPROGRAM_ID prog_id, _in_ BOOLEAN fully_viewed_status)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID  "));

    xstatus = LPS_API_XCtlgUpdateXtvEventFullyViewedStatus(prog_id, fully_viewed_status);

    EPGE_DBG((" XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID return :, status [%d], prog_id[%d], fully_viewed_status[%d]", xstatus, prog_id, fully_viewed_status ));
    EPGE_EXIT_DBG((" XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS XTVEIM_SetXTVEventFullyViewedStatus(_in_ LOCATOR *xtv_event_loc, _in_ XBOOL is_fully_viewed)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_SetXTVEventFullyViewedStatus  "));

    xstatus = LPS_API_SetXTVEventFullyViewedStatus(xtv_event_loc, is_fully_viewed);
    EPGE_EXIT_DBG((" XTVEIM_SetXTVEventFullyViewedStatus "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

#ifdef FEATURE_MR_DVR_SERVER
/* update session count can be +ve/ -ve, Depending upon this it will
   increment or decrement the session count */
XSTATUS XTVEIM_UpdateRemoteSessionCount(_in_ XUCHAR *file_name, _in_ XLONG update_count)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_UpdateRemoteSessionCount  "));

    xstatus = LPS_API_UpdateRemoteSessionCount(file_name,update_count);
    EPGE_EXIT_DBG((" XTVEIM_UpdateRemoteSessionCount  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}
#endif /* FEATURE_MR_DVR_SERVER */

#ifdef FEATURE_MULTI_OFFER
XSTATUS XTVEIM_GetMultiOfferMetaData(_in_ LOCATOR *event_locator, _out_ XDATA *property_data)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVEIM_GetMultiOfferMetaData  "));

    xstatus = LPS_API_GetMultiOfferMetaData(event_locator,property_data);
    EPGE_DBG((" XTVEIM_GetMultiOfferMetaData return :, status [%d] ", xstatus));
    EPGE_EXIT_DBG((" XTVEIM_GetMultiOfferMetaData  "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}
#endif /* FEATURE_MULTI_OFFER */

/*Below Function will add the PPV History Info in the NVRAM or update the already existing slot.*/
STATUS ENGAPIXTVEIMSetPurchaseHistoryInfo(_in_out_ PURCHASE_INFO *purchase_info,
                                          _in_ UBYTE* event_name ,
                                          _in_ UBYTE content_type ,
                                          _in_ LOCATOR *loc,
                                          _in_ USHORT catalog_id)
{
    XSTATUS status                  = ERROR ;

    EPGE_ENTRY_DBG(("ENGAPIXTVEIMSetPurchaseHistoryInfo()"));
    if(purchase_info == NULL)
    {
        return status;
    }
    BOOKING_MODULE_LOCK;
    status = LPS_API_SetPurchaseHistoryInfo((LPS_BOOKING_PURCHASE_INFO *)purchase_info,
                event_name, content_type, loc, catalog_id);

    EPGE_DBG(("ENGAPIXTVEIMSetPurchaseHistoryInfo - status[%d] ", status));
    BOOKING_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIXTVEIMSetPurchaseHistoryInfo()"));
    return status;
}

/* Set the extende purchase data in NVRAM_BOOKED_PROGRAM_HISTORY  */
STATUS
    ENGAPIXTVEIMSetExPurchaseData (_in_ USHORT slot_number,
                                   _in_ USHORT ex_ppv_data_len,
                                   _in_ UBYTE *ex_ppv_data)
{
    XSTATUS status                                  =  XSTATUS_ERROR ;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXTVEIMSetExPurchaseData()"));

    status = LPS_API_SetExPurchaseData(slot_number,ex_ppv_data_len,ex_ppv_data);

    EPGE_DBG(("ENGAPIXTVEIMSetExPurchaseData Xstatus[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIXTVEIMSetExPurchaseData "));
    BOOKING_MODULE_UNLOCK;
    return status;
}

/* Get the PPV History Information from NVRAM*/
XSTATUS ENGAPIXTVEIMGetHistoryInfoList(_in_ HISTORY_INFO_FILTER *history_info_filter,
    _out_ PPV_HISTORY_INFO_LIST *ppv_history_info_list)
{
    XSTATUS     xstatus     = XSTATUS_ERROR ;
    XBOOL       is_valid    = XFALSE        ;
    XBOOL       is_equal    = XFALSE        ;

    if((history_info_filter != NULL) && (ppv_history_info_list != NULL))
    {
        is_valid = IsValidHistoryInfoList(&f_history_info_list);
        if(is_valid == XTRUE)
        {
            is_equal = IsEqualHistoryInfoListFilter(&(f_history_info_list.history_info_list_filter),
                                                      history_info_filter);
        }
        if(is_equal == XFALSE)
        {
            f_history_info_list.history_info_list_filter = *history_info_filter;
            f_history_info_list.valid_history_info_list = XFALSE;
            f_history_info_list.ppv_history_info_list.ppv_history_info_list_size =
                EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS;
            f_history_info_list.ppv_history_info_list.history_info_list = f_history_info;
            BOOKING_MODULE_LOCK;
            xstatus = LPS_API_createHistoryInfoList( &(f_history_info_list.history_info_list_filter), &(f_history_info_list.ppv_history_info_list));
            BOOKING_MODULE_UNLOCK;

            f_history_info_list.valid_history_info_list = XTRUE;
        }
        else
        {
            xstatus = XSTATUS_OK;
        }
    }
    if(xstatus == XSTATUS_OK)
    {
        *ppv_history_info_list = f_history_info_list.ppv_history_info_list;
    }
    return xstatus;
}

/*Distory the PPV History Info List*/
XSTATUS
    ENGAPIXTVEIMDestoryHistoryInfoList(_in_ HISTORY_INFO_FILTER *history_info_filter)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR ;
        XBOOL               is_valid            = XFALSE        ;
        XBOOL               is_equal            = XFALSE        ;

        if(history_info_filter != NULL)
        {
            is_valid = IsValidHistoryInfoList(&f_history_info_list);
            if(is_valid == XTRUE)
            {
                is_equal = IsEqualHistoryInfoListFilter(&(f_history_info_list.history_info_list_filter),
                                                          history_info_filter);
            }
            if(is_equal == XTRUE)
            {
                f_history_info_list.valid_history_info_list = XFALSE;
            }
        }
        return xstatus;
    }

/*Check for the validity of program id from NVRAM PPV History structure to xtv*/
XSTATUS
    ENGAPIXTVEIMIsValidXTVProgramID(_in_ ULONG xtv_program_id)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR       ;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_IsValidXTVProgramID(xtv_program_id);
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS
    ENGAPIXTVGetEventServiceType(_in_ LOCATOR *event_locator, _out_ XUSHORT *evt_service_type)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_GetEventServiceType(event_locator, evt_service_type);
    EPGE_DBG(("ENGAPIXTVGetEventServiceType @ return[%d]", xstatus));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

/* Get the Season and Episode number from xcatalog */
XSTATUS
    ENGAPIXTVEIMGetSeasonAndEpisodeNumber(_in_ LOCATOR *event_locator,
        _out_ ULONG *season_number, _out_ ULONG *episode_number)
{
    XSTATUS        xstatus         = XSTATUS_ERROR;

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXTVEIMGetSeasonAndEpisodeNumber "));
    xstatus = LPS_API_GetSeasonAndEpisodeNumber(event_locator, season_number, episode_number);
    EPGE_EXIT_DBG((" ENGAPIXTVEIMGetSeasonAndEpisodeNumber "));
    BOOKING_MODULE_UNLOCK;
#endif

    return xstatus;
}

XSTATUS ENGAPIXTVGetEventDVBServiceType(_in_ LOCATOR *event_locator,
            _out_ SERVICE_TYPE *dvb_service_type)
{
    XSTATUS         xstatus         =  XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_GetEventDVBServiceType(event_locator,dvb_service_type);
    EPGE_DBG(("ENGAPIXTVGetEventDVBServiceType @ return[%d]",
            xstatus));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

BOOLEAN
    ENGAPIXTVEimIsCatchUpAvailable(_in_ LOCATOR *evt_loc)
{
    BOOLEAN         is_catch_up_available = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXTVEimIsCatchUpAvailable "));
    is_catch_up_available = LPS_API_IsCatchUpAvailable(evt_loc);
    EPGE_EXIT_DBG(("ENGAPIXTVEimIsCatchUpAvailable "));
    BOOKING_MODULE_UNLOCK;
    return is_catch_up_available;
}

BOOLEAN
    ENGAPIXTVEimIsRestartable(_in_ LOCATOR *evt_loc)
{
    BOOLEAN    is_restartable = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXTVEimIsRestartable "));
    if (evt_loc != NULL)
    {
        is_restartable = LPS_API_IsRestartable(evt_loc);
    }
    EPGE_EXIT_DBG(("ENGAPIXTVEimIsRestartable "));
    BOOKING_MODULE_UNLOCK;
    return is_restartable;
}

USHORT ENGAPIXTVEIMGetDefaultVODAssetEncodingType(void)
{
    /* Mutex not required as it is clinet configuration read */
    return CLIENT_GetDefaultVODAssetEncodingType();
}

BOOLEAN ENGAPIXTVEIMIsPlayingRemotely(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_playing = FALSE;

#ifdef FEATURE_MR_DVR_SERVER
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXTVEIMIsPlayingRemotely "));

    is_playing = LPS_API_IsPlayingRemotely(xtv_loc);
    EPGE_EXIT_DBG(("ENGAPIXTVEIMIsPlayingRemotely "));
    BOOKING_MODULE_UNLOCK;
#endif /* FEATURE_MR_DVR_SERVER */
    return is_playing;
}

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
XSTATUS ENGAPIXtvEimGetXTVEventStorageLocation(_in_ LOCATOR event_locator,
    _out_ XTV_EVENT_STORAGE_LOCATION *location)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_GetXTVEventStorageLocation(event_locator, location);
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

BOOLEAN ENGAPIXtvEimIsContentAvailable(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN is_content_available = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimIsContentAvailable "));

    is_content_available = LPS_API_IsContentAvailable(xtv_loc);

    EPGE_DBG(("ENGAPIXtvEimIsContentAvailable is_content_available[%d]", is_content_available));
    EPGE_EXIT_DBG(("ENGAPIXtvEimIsContentAvailable "));
    BOOKING_MODULE_UNLOCK;
    return is_content_available;
}
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

STATUS XTVEIM_GetCurrentXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
    _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start,
    _out_ ULONG *event_duration)
{
    XTV_EVENT_LIST      xtv_event_list      = {0};
    LOCATOR             xtv_event_loc       = {0};
    STATUS              status              = ERROR;
    XSTATUS             xstatus             = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("XTVEIM_GetCurrentXTVEventInfo"));
    if((xtv_filter!=NULL)&&(event_scheduled!=NULL)&&(duration_to_start!=NULL)&&(event_duration!=NULL))
    {
        *event_scheduled = FALSE;
        xstatus = ENGAPIXtvEimGetEventList(xtv_filter, &xtv_event_list);
        if((xstatus == XSTATUS_OK) && (xtv_event_list.xtv_event_id_list_size != 0))
        {
            *event_scheduled = TRUE;
            xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_loc.loc.xtv_prog_id = xtv_event_list.xtv_event_id_list[0];

            BOOKING_MODULE_LOCK;
            status = LPS_API_GetCurrentXTVEventInfo(&xtv_event_loc, event_scheduled,
                        duration_to_start, event_duration);
            BOOKING_MODULE_UNLOCK;
            EPGE_DBG(("XTVEIM_GetCurrentXTVEventInfo:*event_scheduled[%d] no.of bookings[%d]"
                "duration_to_start[%u] duration[%u] return[%d]", *event_scheduled,
                xtv_event_list.xtv_event_id_list_size, *duration_to_start, *event_duration, status));
        }
    }

    xstatus= ENGAPIXtvEimDestoryEventList(xtv_filter);
    if (xstatus != XSTATUS_OK)
    {
        EPGE_DBG(("WARN!!! XTVEIM_GetCurrentXTVEventInfo:ENGAPIXtvEimDestoryEventList Falied"));
    }

    EPGE_EXIT_DBG(("XTVEIM_GetCurrentXTVEventInfo"));
    return status;
}

STATUS XTVEIM_GetNextXTVEventInfo(_in_ XTV_EVENT_FILTER *xtv_filter,
    _out_ BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start)
{
    STATUS status = ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVEIM_GetNextXTVEventInfo"));

    status = LPS_API_GetNextXTVEventInfo(xtv_filter,event_scheduled,duration_to_start);
    EPGE_EXIT_DBG(("XTVEIM_GetNextXTVEventInfo"));
    BOOKING_MODULE_UNLOCK;
    return status;
}

UBYTE XTVEIM_GetCurrentXTVEventContentType(LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE content_type = CONTENT_TYPE_NONE;
    NW_EVENT_CACHE event_info = {0};

    /* For MRDVR content query the event info from NW cache
       since XTV catalog wont have the remote content info */
    if (xtv_locator->origin_type == ORIGIN_TYPE_LOCAL)
    {
       BOOKING_MODULE_LOCK;
       xstatus = LPS_API_GetXTVEventContentType(xtv_locator, &content_type);
       BOOKING_MODULE_UNLOCK;
    }
    else if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        xstatus = ENGAPIStreamStateGetCachedNWEventInfo(xtv_locator, &event_info);
        if (xstatus == XSTATUS_OK)
        {
            content_type = event_info.content_type;
        }
    }
    EPGE_DBG(("XTVEIM_GetCurrentXTVEventContentType: content_type = %d", content_type));
    return content_type;
}

#ifdef FEATURE_AMS
void XTVEIM_LogBookingEvent(_in_ USHORT event_id, _in_ USHORT booking_type ,
                                        _in_ UBYTE action_id, USHORT channel_number)
{
    STATUS              status              = ERROR;
    AMS_DATA_BUCKET     data                = {{0}};

    EPGE_ENTRY_DBG(("XTVEIM_LogBookingEvent "));

    data.ams_log_info.action_id = action_id;
    if (booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_RECORD_SETTING;
    }
    else if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
             (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND))
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_REMINDER_SETTING;
    }
    data.data_set.booking.channel_no = channel_number;
    data.data_set.booking.prog_id = event_id;


    status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("XTVEIM_LogBookingEvent: AMSDATA_MakePayloadAndLog status[%d]",
               status));

    EPGE_EXIT_DBG(("XTVEIM_LogBookingEvent "));
}
#endif /* FEATURE_AMS */

XSTATUS XTVEIM_GetXtvLocatorFromDvbLocator(_in_ LOCATOR *dvb_evt_locator,
    _in_ ULONG xtv_filter_type, _out_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVEIM_GetXtvLocatorFromDvbLocator "));

    xstatus = LPS_API_GetXtvLocatorFromDvbLocator(dvb_evt_locator, xtv_filter_type,
                xtv_event_locator);

    EPGE_EXIT_DBG(("XTVEIM_GetXtvLocatorFromDvbLocator "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XBOOL XTVEIM_IsEventLocked(_in_ LOCATOR *xtv_event_locator)
{
    XBOOL is_locked = XFALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVEIM_IsEventLocked "));

    is_locked = LPS_API_IsEventLocked(xtv_event_locator);
    EPGE_DBG((" XTVEIM_IsEventLocked: is_locked %d", is_locked));
    EPGE_EXIT_DBG(("XTVEIM_IsEventLocked "));
    BOOKING_MODULE_UNLOCK;
    return is_locked;
}

XSTATUS ENGAPIXTVEIMSetContentOffsetInfo(_in_ LOCATOR *xtv_event_loc, _in_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;

    EPGE_ENTRY_DBG((" ENGAPIXTVEIMSetContentOffsetInfo "));
    xstatus = LPS_API_SetContentOffsetInfo(xtv_event_loc, offset_info_list);
    EPGE_DBG((" ENGAPIXTVEIMSetContentOffsetInfo return : status [%d]", xstatus ));

    EPGE_EXIT_DBG((" ENGAPIXTVEIMSetContentOffsetInfo "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXTVEIMGetContentOffsetInfo(_in_ LOCATOR *xtv_event_loc, _out_ CONTENT_OFFSET_INFO_LIST *offset_info_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;

    EPGE_ENTRY_DBG((" ENGAPIXTVEIMGetContentOffsetInfo "));
    xstatus = LPS_API_GetContentOffsetInfo(xtv_event_loc, offset_info_list);
    EPGE_DBG((" ENGAPIXTVEIMGetContentOffsetInfo return : status [%d]", xstatus ));

    EPGE_EXIT_DBG((" ENGAPIXTVEIMGetContentOffsetInfo "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXTVEIMGetNumOfOffsets(_in_ LOCATOR *xtv_event_loc, _out_ USHORT *num_of_offsets)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXTVEIMGetNumOfOffsets "));
    xstatus = LPS_API_GetNumOfContentOffsets(xtv_event_loc, num_of_offsets);
    EPGE_DBG((" ENGAPIXTVEIMGetNumOfOffsets return : status [%d]", xstatus ));

    EPGE_EXIT_DBG((" ENGAPIXTVEIMGetNumOfOffsets "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/****************************Static Functions *************************************/
/* Checks for the validity */
static XBOOL
    IsValidXTVEventList(_in_ EVENT_LIST *evt_list)
    {
        XBOOL             ret                 = XFALSE         ;

        if(evt_list->valid_xtv_evt_list == XTRUE)
        {
            ret = XTRUE;
        }

        return ret;
    }

/* Checks the equality of the filter */
static XBOOL
    IsEqualXTVEventListFilter(_in_ XTV_EVENT_FILTER *xtv_filter_1,
        _in_ XTV_EVENT_FILTER *xtv_filter_2)
    {
        XBOOL               ret                 = XTRUE          ;
        /* Write the equality algorithm */
        return ret;
    }

/* Destroy the XTV Event list */
static XSTATUS
    DestroyXTVEventList(_in_out_ EVENT_LIST *evt_list)
    {
        evt_list->valid_xtv_evt_list = XFALSE;
        if (evt_list->xtv_evt_list_filter.xtv_evt_filter_collection_name != NULL)
        {
            APIFree(evt_list->xtv_evt_list_filter.xtv_evt_filter_collection_name);
            evt_list->xtv_evt_list_filter.xtv_evt_filter_collection_name = NULL;
        }
        return XSTATUS_OK;
    }

#ifdef FEATURE_EXT_EVENT_INFO
static STATUS getSchedulerExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *extended_descr,USHORT *length)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    *length = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
    memset(extended_descr, 0, MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL);

    xstatus = LPS_API_GetXTVExtendedEventDescription(evt_loc, extended_descr,length);
    if (xstatus == XSTATUS_OK)
    {
        if ((GET_DVB_PREFIX(extended_descr[0]) == DVB_UNICODE_PRE) ||
            (GET_DVB_PREFIX(extended_descr[0]) == DVB_GB2312_PRE))
        {
            *length = *length + 2;
        }
        else
        {
            *length = *length + 1;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("getSchedulerExtendedEventDescription: Failed to get extended synopsis from evt_loc."));
    }
    BOOKING_MODULE_UNLOCK;

    return xstatus;
  }
#endif /*FEATURE_EXT_EVENT_INFO*/

/* This function is usefull in the frequent data acessing of the service */
static XSTATUS
    getSchedulerServiceInfo(_in_ LOCATOR *evt_loc, _out_ DVB_SERVICE_INFO *serv_info)
    {
        XSTATUS         xstatus                 = XSTATUS_ERROR;
        LOCATOR         event_locator           = {0}                   ;

        xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(evt_loc, &event_locator);
        if(xstatus == XSTATUS_OK)
        {
            serv_info->serv_ref.service_id          =
                ((event_locator.loc).evt_ref).service_id;
            serv_info->serv_ref.transport_stream_id =
                ((event_locator.loc).evt_ref).transport_stream_id;
            serv_info->serv_ref.original_network_id =
                ((event_locator.loc).evt_ref).original_network_id;
        }
        if(xstatus == XSTATUS_OK)
        {
            BOOKING_MODULE_LOCK;
            xstatus = LPS_API_GetXTVEventServiceChannelNumber(evt_loc,&(serv_info->pseudo_ch));
            xstatus = LPS_API_GetXTVEventServiceGenreInfo(evt_loc, &(serv_info->service_genre));
            BOOKING_MODULE_UNLOCK;
        }
        return xstatus;
    }

static XSTATUS
    getSchedulerServiceInfoFromCache(_in_ LOCATOR *evt_loc, _out_ DVB_SERVICE_INFO *serv_info)
{
    XSTATUS xstatus             = XSTATUS_ERROR;
    STATUS status = ERROR;
    LOCATOR service_locator = {0};
    NW_EVENT_CACHE event_info = {0};

    if (evt_loc->origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        xstatus = ENGAPIStreamStateGetCachedNWEventInfo(evt_loc, &event_info);

        if (xstatus == XSTATUS_OK)
        {
            EPGE_DBG(("getSchedulerServiceInfoFromCache: valid cached event info available"));
            serv_info->serv_ref = event_info.service_ref;

            status = APPBASE_GetLocatorFromServiceReference(&(serv_info->serv_ref), &service_locator);

            if (status == OK)
            {
                xstatus = DVBSIM_GetPseudoChannelNumber(&service_locator, &(serv_info->pseudo_ch));
                if (XSTATUS_OK != xstatus)
                {
                    /* Fetch the channel number from cache if SI not available */
                    xstatus = XSTATUS_OK;
                    serv_info->pseudo_ch = event_info.channel_number;
                }
                EPGE_DBG(("getSchedulerServiceInfoFromCache: pseudo_ch[%d]", serv_info->pseudo_ch));
            }
        }
    }
    return xstatus;
}

static XSTATUS getSchedulerServicePseudoChNumber(_in_ LOCATOR *evt_loc,
                    _out_ SERVICE_CHANNEL_NUM *pseudo_ch)
{
    static SERVICE_CHANNEL_NUM pseudo_ch_cache = 0;

    XSTATUS         xstatus         = XSTATUS_ERROR;
    BOOLEAN         is_equal        = FALSE;
    STATUS          status          = ERROR;
    LOCATOR         srvloc          = {0};
    LOCATOR         evtloc          = {0};
    DVB_SERVICE_INFO srv_info       = {0};

    xstatus = ENGAPIAppBaseEqualLocator(evt_loc, &f_service_pseudo_ch_no_locator, &is_equal);
    if ((xstatus == XSTATUS_OK) && (is_equal == FALSE))
    {
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventServiceChannelNumber(evt_loc,pseudo_ch);
        if (xstatus == XSTATUS_OK)
        {
            /* If LCN is zero it means this is 3rd party service.
             * Get LCN from onsim.c module
             */
            if (!*pseudo_ch)
            {
                LPS_API_GetXTVEventSchedulerEventLocator(evt_loc, &evtloc);

                srvloc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                srvloc.loc.srv_ref.service_id = evtloc.loc.evt_ref.service_id;
                srvloc.loc.srv_ref.transport_stream_id = evtloc.loc.evt_ref.transport_stream_id;
                srvloc.loc.srv_ref.original_network_id = evtloc.loc.evt_ref.original_network_id;
                srvloc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                srvloc.extra_info.cache_info.cache_index = 0;

                status = ENGAPIOnSimGetServiceInfo(&srvloc, &srv_info);
                if (status == OK)
                    *pseudo_ch = srv_info.pseudo_ch;
            }
            f_service_pseudo_ch_no_locator = *evt_loc;
            pseudo_ch_cache = *pseudo_ch;
        }
        else
        {
            memset(&f_service_pseudo_ch_no_locator, 0, sizeof(LOCATOR));
        }
        BOOKING_MODULE_UNLOCK;
    }
    if (xstatus == XSTATUS_OK)
    {
        *pseudo_ch = pseudo_ch_cache;
    }

    return xstatus;
}

/*  PDL Download Status Info */
XSTATUS
    ENGAPIXtvEimGetPDLEventInfo(_in_   LOCATOR*     event_locator,
                                            _out_ PDL_EVENT_INFO*  pdl_info)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetPDLEventInfo(event_locator, pdl_info);
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS
    ENGAPIXTVEimBookIPEvent(_in_ IP_EVENT*                  ip_event,
                            _in_ XTV_EVENT_BOOKING_OPTION*  booking_option,
                            _out_ LOCATOR*                  booked_xtv_event_loc,
                            _out_ XTV_BOOKING_STATUS*       booking_state)
    {
        XSTATUS xstatus = XSTATUS_PARAM_ERROR;
#ifdef  FEATURE_GROUP_PROP_IN_HDD
        XSTATUS         rmdstatus                   = XSTATUS_ERROR;
#endif

#ifdef FEATURE_GROUP_PROP_IN_HDD
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        XULONG          are_rmd_props_updated       =  0;
#endif
        LPS_DR_REQUEST_PARAMS metadata_req_params = {0};
#endif
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIXTVEimBookIPEvent"));

        xstatus = LPS_API_BookIPEvent(ip_event, booking_option, booked_xtv_event_loc, booking_state);
        BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_GROUP_PROP_IN_HDD
        if (ip_event->parent_loc.loc_type == LOCATOR_TYPE_GROUP_CONTENT)
        {
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
            BOOKING_MODULE_LOCK;
            rmdstatus = LPS_API_GetXTVEventRMDPropsUpdatedValue(booked_xtv_event_loc, &are_rmd_props_updated);
            BOOKING_MODULE_UNLOCK;
            if ((rmdstatus == XSTATUS_OK) && ((are_rmd_props_updated & XTV_GRP_PROPS_ALL) == XTV_GRP_PROPS_NONE))
#endif
            {
                /*get the catalog id from the ip event locator and
                            copy to request params. It is the same*/
                metadata_req_params.catalog_id =
                            ip_event->evt_loc.loc.ip_evt_loc.catalogue_id;
                rmdstatus = XTVEIM_RequestMetadata(&(ip_event->parent_loc), booked_xtv_event_loc, &metadata_req_params);
                EPGE_DBG(("ENGAPIXTVEimBookIPEvent Status = %d ",  rmdstatus));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIXTVEimBookIPEvent() locator type is not group"));
        }
#endif  /* FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_AMS
        /*
         * Need to take the classification_id from booking_option and pass
         */
        LogAmsVodBookingEvent(booked_xtv_event_loc->loc.xtv_prog_id,
                ip_event->event_classification_id,
                booking_option->event_ppv_data.ppv_aux_data.offer_id);
#endif /* FEATURE_AMS */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if(EMS_RunLevelState_IsRunning())
        {
            ems_msg.msg_class = E_EMS_SRV_CLASS_VOD_STATUS;
            ems_msg.type = E_EMS_SRV_MSG_CLASS_TYPE_VOD_BOOK;
            ems_msg.info.vod_book_data.xtv_program_id = booked_xtv_event_loc->loc.xtv_prog_id;
            ems_msg.info.vod_book_data.classification_id = ip_event->event_classification_id;
            ems_msg.info.vod_book_data.offer_id = booking_option->event_ppv_data.ppv_aux_data.offer_id;
            EMS_MONITOR_SendMessage(&ems_msg);
        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        EPGE_EXIT_DBG(("ENGAPIXTVEimBookIPEvent"));

        return xstatus;
    }

#ifdef FEATURE_SYNC_AND_GO
XSTATUS ENGAPIXtvEimBookTranscodeEvent( _in_  LOCATOR *xtv_event_src_loc,
    _in_  XULONG transcode_profile_id, _out_ LOCATOR *xtv_transcode_event_loc)
{

    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == xtv_event_src_loc) || (NULL == xtv_transcode_event_loc) ||
        (transcode_profile_id == ILLEGAL_PROFILE_ID))
    {
        EPGE_DBG(("ENGAPIXtvEimBookTranscodeEvent() <NULL / invalid parameter>"));
        return XSTATUS_PARAM_ERROR;
    }

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimBookTranscodeEvent()"));


    xstatus = LPS_API_BookTranscodeEvent(xtv_event_src_loc, transcode_profile_id, xtv_transcode_event_loc);

    EPGE_DBG(("ENGAPIXtvEimBookTranscodeEvent xstatus[%ld]",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimBookTranscodeEvent()"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}


XSTATUS ENGAPIXtvEimDeleteTranscodeEvent(_in_ LOCATOR *event_locator,
    _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)
{
    XSTATUS xstatus     = XSTATUS_ERROR ;

    if(event_locator == NULL )
    {
        EPGE_DBG(("ENGAPIXtvEimCancelTranscodeEvent() <NULL / invalid parameter>"));
        return XSTATUS_PARAM_ERROR;
    }

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimCancelTranscodeEvent "));

    xstatus = LPS_API_DeleteTranscodeEvent(event_locator, cancel_option, INVALID_TRANS_ID);

    EPGE_DBG(("LPS_API_CancelTranscodeEvent xstatus[%ld]",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvEimCancelTranscodeEvent  "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS
    ENGAPIXtvEimGetXTVEventSideloadState(_in_ LOCATOR *event_locator,
    _in_ UBYTE type, _out_ USHORT *sideload_state)
    {
        XSTATUS                         xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;

        EPGE_ENTRY_DBG((" ENGAPIXtvEimGetXTVEventSideloadState  "));

        if ((event_locator != NULL) && (sideload_state != NULL))
        {
            xstatus = LPS_API_GetSideloadState(event_locator, type, sideload_state);
            EPGE_DBG(("LPS_API_GetSideloadState:xstatus = %ld,sideload_state[%d]",
                xstatus, *sideload_state));

        }

        EPGE_DBG(("ENGAPIXtvEimGetXTVEventSideloadState xstatus[%ld]",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvEimGetXTVEventSideloadState  "));

        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS ENGAPIGetXTVEventTranscodedLocators(_in_ LOCATOR *source_event_locator,
    _out_ USHORT *no_of_locators, _out_ LOCATOR *transcoded_event_locator)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    USHORT          loop_index      = 0;

    BOOKING_MODULE_LOCK;

    if ( (source_event_locator == NULL) ||
        (no_of_locators == NULL) ||
        (transcoded_event_locator == NULL) )
    {
        return xstatus;
    }

    /* If the transcoding program list for the specified program is already got from
    XTV then return the cached list*/
    if (source_event_locator->loc.xtv_prog_id == f_transcode_event_list.source_prog_id)
    {
        EPGE_DBG(("ENGAPIGetXTVEventTranscodedLocators: returning the cached list"));
        *no_of_locators = f_transcode_event_list.transcode_locator_list_size;
        for (loop_index = 0; loop_index < *no_of_locators; loop_index++)
        {
            memcpy(&transcoded_event_locator[loop_index],
                &f_transcode_event_list.transcode_locator_list[loop_index], sizeof(LOCATOR));
        }
        ResetTranscodeLocatorInfo();
        xstatus = XSTATUS_OK;
    }
    else
    {
        EPGE_DBG(("ENGAPIGetXTVEventTranscodedLocators: creating the list"));
        xstatus = LPS_API_GetTranscodedLocators(source_event_locator, no_of_locators, transcoded_event_locator);
        if ( (xstatus == XSTATUS_OK) && (no_of_locators > 0) )
        {
            for (loop_index = 0; loop_index < *no_of_locators; loop_index++)
            {
                memcpy(&f_transcode_event_list.transcode_locator_list[loop_index],
                    &transcoded_event_locator[loop_index], sizeof(LOCATOR));
            }
            f_transcode_event_list.source_prog_id = source_event_locator->loc.xtv_prog_id;
            f_transcode_event_list.transcode_locator_list_size = *no_of_locators;
        }
    }
    EPGE_DBG(("ENGAPIGetXTVEventTranscodedLocators returns %d, no_of_locators = %d",
        xstatus, *no_of_locators));

    BOOKING_MODULE_UNLOCK;

    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

XSTATUS
    ENGAPIXtvEimGetXTVEventResolutionType(_in_ LOCATOR*     xtv_event_loc ,_out_ ULONG* event_content_type)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventResolutionType(xtv_event_loc,event_content_type);
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS
    ENGAPIXtvEimGetXTVEventContentStatus(_in_ LOCATOR*          xtv_event_loc,
                                                    _out_ XCONTENT_STATUS*  content_status)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventContentStatus(xtv_event_loc, content_status);
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS ENGAPIXtvEimGetPDLEventDownloadStatus(_in_ LOCATOR *xtv_event_loc,
                       _out_ XDOWNLOAD_BOOKING_STATUS*  download_status)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_GetPDLEventDownloadStatus(xtv_event_loc, download_status);
    BOOKING_MODULE_UNLOCK;
    EPGE_DBG(("GetPDLEventDownloadStatus: download_status[%d]", *download_status));
    return xstatus;
}

XSTATUS ENGAPIXtvEimGetPDLEventBytesTransferred(_in_ LOCATOR *xtv_event_loc,
                           _out_ ULONG *bytes_transferred)
{
    XSTATUS xstatus = XSTATUS_ERROR;

#if defined (FEATURE_PPVR_SUPPORT) && defined (FEATURE_IP_PDL)
    if ((NULL == xtv_event_loc) || (NULL == bytes_transferred))
    {
        EPGE_DBG(("ENGAPIXtvEimGetPDLEventBytesTransferred: wrong parameters"));
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {
        xstatus = GetIntegerProperty(xtv_event_loc->loc.xtv_prog_id,
                                        EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFERRED,
                                        (ULONG *)bytes_transferred);
        EPGE_DBG(("GetPDLEventBytesTransferred: bytes_transferred[%d]", *bytes_transferred));
    }
#endif /* FEATURE_PPVR_SUPPORT */

    return xstatus;
}

XSTATUS ENGAPIXtvEimGetPDLEventTransferRate(_in_ LOCATOR *xtv_event_loc,
                           _out_ ULONG *transfer_rate)
{
    XSTATUS xstatus = XSTATUS_ERROR;

#if defined (FEATURE_PPVR_SUPPORT) && defined (FEATURE_IP_PDL)
    if ((NULL == xtv_event_loc) || (NULL == transfer_rate))
    {
        EPGE_DBG(("ENGAPIXtvEimGetPDLEventTransferRate: wrong parameters"));
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {
        xstatus = GetIntegerProperty(xtv_event_loc->loc.xtv_prog_id,
                                        EMD_PLANNER_PROP_DYNAMIC_BYTE_TRANSFER_RATE,
                                        (ULONG *)transfer_rate);
        EPGE_DBG(("GetPDLEventTransferRate: transfer_rate[%d]", *transfer_rate));
    }
#endif /* FEATURE_PPVR_SUPPORT */

    return xstatus;
}

XSTATUS
    ENGAPIXtvEimIsDownloadEvent(_in_  LOCATOR* xtv_event_loc,
                                            _out_ BOOLEAN* is_download)
    {
        XSTATUS             xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_IsDownloadEvent(xtv_event_loc, is_download);
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

STATUS
    ENGAPIXtvEimIsUserReminderScheduled( _in_ ULONG duration,
                                            _out_ BOOLEAN *is_scheduled)
    {
        STATUS status = ERROR;

        if (NULL == is_scheduled)
        {
            return status;
        }
        EPGE_ENTRY_DBG((" Entering  ENGAPIXtvEimIsUserReminderScheduled "));
        status = IsRecordingReminderScheduled(duration,
            XTV_EVENT_XFILTER_TYPE_REMIND,is_scheduled);

        EPGE_EXIT_DBG((" ENGAPIXtvEimIsUserReminderScheduled is_scheduled=%d ",
            *is_scheduled));
        return status;
    }

STATUS
    ENGAPIXtvEimIsXPushRecordingScheduled( _in_ ULONG duration,
                                            _out_ BOOLEAN *is_scheduled)
    {
        STATUS status = ERROR;

        if (NULL == is_scheduled)
        {
            return status;
        }
        EPGE_ENTRY_DBG((" Entering  ENGAPIXtvEimIsXPUSHRecordingScheduled "));

        status = IsRecordingReminderScheduled(duration,
            XTV_EVENT_XFILTER_TYPE_XPUSH,is_scheduled);
        EPGE_DBG((" ENGAPIXtvEimIsXPUSHRecordingScheduled is_scheduled=%d ",
            *is_scheduled));

        EPGE_EXIT_DBG((" Exiting ENGAPIXtvEimIsXPUSHRecordingScheduled"));
        return status;
    }

XSTATUS
    ENGAPIXtvEimIsUserRecordingScheduled( _in_ ULONG duration,
                                            _out_ BOOLEAN *is_scheduled)
    {
        XSTATUS status = XSTATUS_ERROR;

        if (NULL == is_scheduled)
        {
            return status;
        }
        EPGE_ENTRY_DBG((" Entering  ENGAPIXtvEimIsUserRecordingScheduled "));
        status = IsRecordingReminderScheduled(duration,
            XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD,is_scheduled);

        EPGE_DBG((" ENGAPIXtvEimIsUserRecordingScheduled is_scheduled=%d ",
            *is_scheduled));
        EPGE_EXIT_DBG((" Exiting ENGAPIXtvEimIsUserRecordingScheduled"));
        return status;
    }

/*Function to modify the event name*/
XSTATUS
    ENGAPIXtvEimSetEventName(_in_ LOCATOR *xtv_event_loc, _in_ XSTRING event_name)
    {
        XSTATUS                 xstatus                 = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvEimSetEventName "));

        xstatus  = LPS_API_SetEventName(xtv_event_loc, event_name);
        EPGE_EXIT_DBG((" ENGAPIXtvEimSetEventName :: xstatus : %d", xstatus));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS ENGAPIXtvEimConvertEvent(_in_ LOCATOR *from_loc, _in_ LOCATOR *to_loc, XULONG booking_type,
    _out_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIXtvEimConvertEvent()"));

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_ConvertEvent(from_loc,to_loc,booking_type,xtv_locator);
    EPGE_DBG(("ENGAPIXtvEimConvertEvent() <return xstatus = %d>", xstatus));
    BOOKING_MODULE_UNLOCK;

    EPGE_EXIT_DBG(("ENGAPIXtvEimConvertEvent()"));
    return xstatus;
}

/************************************************************************************************************/
/*Function to update the Nvram card ppv slot data on callback of EV_CA_EVENT_ACCOUNT_SLOT_UPDATE                        */
/*                                                                                                          */
/*1 .if  EV_CA_EVENT_ACCOUNT_SLOT_UPDATE has valid smart card  slot number then iterate through all nvram card slot data    */
/*   to find out the nvram slot which has the smart card reference matches with event slot TAG.                             */
/*  Read the smart card at this slot and update the nvram card slot PPV data.                                               */
/*2 .if  EV_CA_EVENT_ACCOUNT_SLOT_UPDATE has 0xFFFF instead of valid smart card  slot number.                           */
/*  This means there is more then 1 update on smart card.                                                           */
/* we have to iterate through all the smart card slot to find the updates. For this  iterate through all nvram history information and  */
/*   find out the corresponding nvram card slot data .                                                              */
/*   If the slot has reported back filed FALSE then read the card slot using the slot reference and update.                     */
/*   Read the smart card at this slot and update the nvram card slot PPV data.                                          */
/*                                                                                                          */
/*                                                                                                          */
/*In the same function we have to take care if card slot data is empty for a valid event program id or reference.               */
/*Read the smart card slot at same reference and update the NVRAM. This scenario will happen only when we are running       */
/*new image on the top of 1-1 card map OLD image. In order to keep old purchase information safe in new image               */
/*we need to handle this extra read only if valid event has empty card ppv data.                                            */
/************************************************************************************************************/
XSTATUS ENGAPIXtvEimUpdateNvramPPVCardSlotData( _in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload)
{
    XSTATUS xstatus             = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimUpdateNvramPPVCardSlotData on smart card update"));

    xstatus = LPS_API_UpdateNvramPPVCardSlotData(payload);
    EPGE_EXIT_DBG((" ENGAPIXtvEimUpdateNvramPPVCardSlotData"));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS ENGAPIXtvEimSetEventContentType(_in_ LOCATOR *event_locator,
                                        _in_ UBYTE  content_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvEimSetEventContentType  "));

    xstatus = LPS_API_UpdateEventContentType(event_locator, content_type);
    EPGE_EXIT_DBG((" ENGAPIXtvEimSetXTVEventBookingType  "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvEimSetEventOfferType(_in_ LOCATOR *event_locator,
                                        _in_ UBYTE  offer_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

#ifdef FEATURE_ENABLE_HEP_SUPPORT
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvEimSetEventOfferType Entry"));

    xstatus = LPS_API_UpdateEventOfferType(event_locator, offer_type);
    EPGE_EXIT_DBG(("ENGAPIXtvEimSetEventOfferType Exit"));
    BOOKING_MODULE_UNLOCK;
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

    return xstatus;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* TODO: As this funcion is called from LPS, static scope is removed
   But depedency has to be removed & then this API needs to be moved to LPS.*/
BOOLEAN IsProfileServicePresent(_in_ LOCATOR *xtv_loc)
{
    BOOLEAN service_found = FALSE;
    LOCATOR service_locator = {0};

    if(PROFILE_IsProfileModeActive() == TRUE)
    {
        BOOKING_MODULE_LOCK;
        service_found = LPS_API_XCtlgGetServiceLocatorFromXtvLocator(xtv_loc, &service_locator);
        BOOKING_MODULE_UNLOCK;

        if(service_found == TRUE)
        {
            service_found = PROFILE_FindServiceInActiveProfile(&service_locator);
        }
    }
    else
    {
        service_found = TRUE;
    }
    EPGE_DBG(("IsProfileServicePresent  service_found =[%d]", service_found));
    return service_found;
}
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_AMS
static void LogAMSForStrategyChange(_in_ LOCATOR *xtv_locator, _in_ XTV_BOOKING_TYPE new_booking_type)
{
    STATUS              status          = ERROR;
    XSTATUS             xstatus         = XSTATUS_ERROR;
    AMS_DATA_BUCKET     data            = {{0}};
    SERVICE_CHANNEL_NUM channel_number  = 0;
    USHORT              event_id        = 0;

    if (xtv_locator !=NULL)
    {
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_GetXTVEventServiceChannelNumber(xtv_locator,&channel_number);

        if (xstatus == XSTATUS_OK)
        {
            xstatus = LPS_API_GetEventIdFromProgId(xtv_locator->loc.xtv_prog_id, &event_id);
            if(xstatus == XSTATUS_OK)
            {
                data.data_set.booking.prog_id = event_id;
            }
        }
        EPGE_DBG(("LogAMSForStrategyChange:status[%d] booking_type[%d] prog_id[%ld] ch_no[%d]",
                   xstatus, new_booking_type, xtv_locator->loc.xtv_prog_id, channel_number));
        BOOKING_MODULE_UNLOCK;

        data.data_set.booking.channel_no = channel_number;
        if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
            (new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND))
        {
            /* Log for Deleting the record */
            data.ams_log_info.data_type = AMS_DATA_TYPE_RECORD_SETTING;
            data.ams_log_info.action_id = AMS_ACTION_ID_DELETED;
            data.data_set.booking.booking_type = AMS_EVENT_BOOKING_TYPE_RECORD;
            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogAMSForStrategyChange:Delete Record status[%d]", status));

            /* Log for Reminder added */
            data.ams_log_info.data_type = AMS_DATA_TYPE_REMINDER_SETTING;
            data.ams_log_info.action_id = AMS_ACTION_ID_ADDED;
            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogAMSForStrategyChange:Add reminder status[%d]", status));
        }
        else if ((new_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                (new_booking_type == XTV_BOOKING_TYPE_SERIES))
        {
            /* Log for Reminder deleted */
            data.ams_log_info.data_type = AMS_DATA_TYPE_REMINDER_SETTING;
            data.ams_log_info.action_id = AMS_ACTION_ID_DELETED;
            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogAMSForStrategyChange:Delete Reminder status[%d]", status));

            /* Log for Recorded added */
            data.ams_log_info.data_type = AMS_DATA_TYPE_RECORD_SETTING;
            data.ams_log_info.action_id = AMS_ACTION_ID_ADDED;
            data.data_set.booking.booking_type = AMS_EVENT_BOOKING_TYPE_RECORD;
            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogAMSForStrategyChange:Add Record status[%d]", status));
        }
    }
}
#endif /* FEATURE_AMS */

/* */
static XSTATUS
 CheckForEventExpired(_in_ NDS_TIME *event_start_time, _in_ XULONG duration,
     _in_ XTV_BOOKING_TYPE booking_type, _out_ XBOOL *expired_time)
 {
     XSTATUS                 xstatus                 = XSTATUS_OK    ;

     if((booking_type != XTV_BOOKING_TYPE_CONTENT_DOWNLOAD) &&
        (booking_type != XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD))
     {
         *expired_time = APPBASE_IsEventExpired(event_start_time, duration);
     }
     else
     {
         *expired_time = FALSE;
     }
     return xstatus;
 }

static XSTATUS IsAnyTunerFreeInTimeSlot(_in_ LONG seconds, _in_ GUARD_TIME_MASK guard_time_mask,
    _out_ TUNER_WINDOW *window_list, _out_ UBYTE window_list_size, _out_ BOOLEAN *is_tuner_free)
 {
     XTV_EVENT_LIST      xtv_event_list = {0};
     XTV_EVENT_FILTER    xtv_event_filter            = {0}           ;
     ULONG               window_start_time   = 0             ;
     ULONG               window_end_time     = 0             ;

     XULONG              event_index                     = 0             ;
     LOCATOR             xtv_event_locator               = {0}           ;
     SCHEDULE_EVENT      evt_info                        = {{0}}         ;
     XSTATUS             xstatus                         = XSTATUS_ERROR ;
     ULONG               evt_start_time                  = 0             ;
     ULONG               evt_end_time                    = 0             ;
     UBYTE               num_tuners                      = 0             ;
     UBYTE               tuner_index                     = 0             ;

     xtv_event_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
     xtv_event_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD;
     xtv_event_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
     xstatus = ENGAPIXtvEimGetEventList(&xtv_event_filter, &xtv_event_list);

     ENGAPIAppBaseGetCurrentUTCTimeAsLong(&window_start_time);
     EPGE_DBG(("ENGAPIXtvEimGetNextAvailableTunerSlot() window_start_time[%d] ",window_start_time));
     window_end_time = window_start_time + seconds;

     EPGE_DBG(("IsAnyTunerFreeInTimeSlot() XTV Event list size[%d] ",xtv_event_list.xtv_event_id_list_size));
     for(event_index = 0; event_index < xtv_event_list.xtv_event_id_list_size; event_index++)
     {
         xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
         xtv_event_locator.loc.xtv_prog_id = xtv_event_list.xtv_event_id_list[event_index];
         xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&xtv_event_locator, &evt_info);
         if(xstatus == OK)
         {
             GetEventTimeIncludingGuardTime(guard_time_mask, &evt_info, &evt_start_time, &evt_end_time);

             /*If end time of slot is less than event start time,there is no need to check further*/
             if(window_end_time < evt_start_time)
             {
                 *is_tuner_free = TRUE;
                 break;
             }
             if((window_start_time > evt_start_time && window_start_time < evt_end_time) ||
                (window_end_time >evt_start_time && window_end_time < evt_end_time) ||
                (window_start_time <= evt_start_time && window_end_time >= evt_end_time)
               )
             {
                 for(tuner_index = 0; tuner_index < EPGE_MAX_NUM_USER_TUNERS ; tuner_index++)
                 {
                     if(window_list[tuner_index].is_tuner_busy == FALSE)
                     {
                         window_list[num_tuners].is_tuner_busy = TRUE;
                         window_list[num_tuners].window_start_time = evt_start_time;
                         window_list[num_tuners].window_end_time = evt_end_time;
                         num_tuners++;
                         break;
                     }
                     else if(evt_start_time < window_list[tuner_index].window_end_time)
                     {
                         continue;
                     }
                     else
                     {
                         window_list[tuner_index].window_end_time = evt_end_time;
                         break;
                     }
                 }
             }
             if(num_tuners == EPGE_MAX_NUM_USER_TUNERS)
             {
                 *is_tuner_free = FALSE;
                 break;
             }
         }
         else
         {
             EPGE_ERROR_DBG(("Invalid event information retrieved from the xtv core"));
         }
     }
     /*If we have browsed thru the full event list,tuner is free*/
     if(event_index == xtv_event_list.xtv_event_id_list_size)
     {
         *is_tuner_free = TRUE;
     }
     /* Destroy the XTV Event List*/
     xstatus |= ENGAPIXtvEimDestoryEventList(&xtv_event_filter);

     EPGE_DBG(("IsAnyTunerFreeInTimeSlot() number of tuners busy in this time slot[%d] ", num_tuners));
     EPGE_DBG(("IsAnyTunerFreeInTimeSlot() is_tuner_free[%d] ", *is_tuner_free));
     return xstatus;
 }

 static void GetEventTimeIncludingGuardTime( _in_ GUARD_TIME_MASK guard_time_mask,
     _in_ SCHEDULE_EVENT *evt_info, _out_ ULONG *evt_start_time, _out_ ULONG *evt_end_time)
 {
     XSTATUS xstatus = XSTATUS_ERROR ;
     NDS_TIME ndsformat_event_start_time = {0};
     XLONG record_start_guard_time = 0;
     XLONG record_end_guard_time = 0;

     EPGE_DBG(("GetEventTimeIncludingGuardTime: guard_time_mask = %u",guard_time_mask));
     ndsformat_event_start_time.mjd = evt_info->evt_grid_item.event_start_day;
     ndsformat_event_start_time.mutc = evt_info->evt_grid_item.event_start_time;

     APINdsTimeToAnsiTimeType(&ndsformat_event_start_time, evt_start_time);
     APIAddSecondsToNdsTime(&ndsformat_event_start_time, (LONG)(evt_info->evt_grid_item.event_duration/MILI_PER_SEC));
     APINdsTimeToAnsiTimeType(&ndsformat_event_start_time, evt_end_time);

     if ((guard_time_mask & START_GUARD_TIME_MASK) == START_GUARD_TIME_MASK)
     {
         xstatus = XTVCONTROL_GetRecordGuardTime(START_EXTENSION,&record_start_guard_time);
         EPGE_DBG(("START_EXTENSION: XTVCONTROL_GetRecordGuardTime xtstaus = %u",xstatus));

         if(xstatus == XSTATUS_OK)
         {
             record_start_guard_time = record_start_guard_time/MILI_PER_SEC;
             *evt_start_time = (*evt_start_time-record_start_guard_time);
             EPGE_DBG(("GetEventTimeIncludingGuardTime: *evt_start_time = %lu",*evt_start_time));
         }
     }
     if ((guard_time_mask & END_GUARD_TIME_MASK) == END_GUARD_TIME_MASK)
     {
         xstatus = XTVCONTROL_GetRecordGuardTime(END_EXTENSION,&record_end_guard_time);
         EPGE_DBG(("END_EXTENSION: XTVCONTROL_GetRecordGuardTime xtstaus = %u",xstatus));

         if(xstatus == XSTATUS_OK)
         {
             record_end_guard_time = record_end_guard_time/MILI_PER_SEC;
             *evt_end_time = (*evt_end_time+record_end_guard_time);
             EPGE_DBG(("GetEventTimeIncludingGuardTime: *evt_end_time = %lu",*evt_end_time));
         }
     }
     EPGE_DBG(("GetEventTimeIncludingGuardTime: *evt_start_time =%lu, *evt_end_time = %lu",*evt_start_time, *evt_end_time));
 }

 /* ------Static Functions used to set the PPV History Info In NVRAM--------*/
static STATUS IsRecordingReminderScheduled(_in_ ULONG duration,
    _in_ XTV_EVENT_XFILTER_TYPE filter_type, _out_ BOOLEAN *is_scheduled)
{
    XTV_EVENT_FILTER xtv_event_filter = {0};
    XTV_EVENT_LIST xtv_event_list = {0};
    STATUS status = ERROR;
    LOCATOR xtv_event_locator = {0};
    SCHEDULE_EVENT evt_info = {{0}};
    NDS_TIME current_time = {0};
    NDS_TIME ndsformat_event_start_time = {0};
    LONG time_diff = 0;
    XULONG diskSize = 0;

    *is_scheduled = FALSE;
    if (XUTIL_DiskSizeInKB(&diskSize) == XSTATUS_NOT_AVAILABLE)
    {
     /*The call is made for Zapper*/
     status = OK;
    }
    else
    {
        xtv_event_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
        xtv_event_filter.xtv_evt_filter_xfilter_type = filter_type;
        xtv_event_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
        status = ENGAPIXtvEimGetEventList(&xtv_event_filter, &xtv_event_list);
        if(status == OK && xtv_event_list.xtv_event_id_list_size != 0)
        {
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator.loc.xtv_prog_id = xtv_event_list.xtv_event_id_list[0];
            status = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&xtv_event_locator, &evt_info);
            if(status == OK)
            {
                APIGetUtcNdsCurrentTime(&current_time);
                ndsformat_event_start_time.mjd = evt_info.evt_grid_item.event_start_day;
                ndsformat_event_start_time.mutc = evt_info.evt_grid_item.event_start_time;
                EPGE_DBG(("IsRecordingReminderScheduled start time of the \
                    event current_time.mjd = %d current_time.mutc = %d",
                current_time.mjd, current_time.mutc));
                time_diff = FindTimeDifference(ndsformat_event_start_time, current_time);
                if ( time_diff < 0 || time_diff < duration)
                {
                    *is_scheduled = TRUE;
                }
            }
        }
        /* ULIVE00271213 - Destroy the XTV Event List*/
        status |= ENGAPIXtvEimDestoryEventList(&xtv_event_filter);
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : IsValidHistoryInfoList
 *  Description   : Checks for the validity of History Info List
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static XBOOL
    IsValidHistoryInfoList(_in_ HISTORY_INFO_LIST *info_list)
    {
        XBOOL   ret = XFALSE;

        if(info_list->valid_history_info_list == XTRUE)
        {
            ret = XTRUE;
        }
        return ret;
    }

/******************************************************************************
 *
 *  Function Name : IsEqualHistoryInfoListFilter
 *  Description   : Checks the Equality of the History info filter
 *  Changes       :
 *  Returns       : XBOOL
 *
 *****************************************************************************/
static XBOOL
    IsEqualHistoryInfoListFilter(_in_ HISTORY_INFO_FILTER *info_filter_1,
                                 _in_ HISTORY_INFO_FILTER *info_filter_2)
    {
        XBOOL is_equal = FALSE;
        if ((info_filter_1->filter_content_type_mask ==
             info_filter_2->filter_content_type_mask) &&
            (info_filter_1->filter_view_type == info_filter_2->filter_view_type)&&
            (info_filter_1->filter_sort_type == info_filter_2->filter_sort_type) &&
            (info_filter_1->filter_entitlement_type == info_filter_2->filter_entitlement_type))
        {
            is_equal = TRUE;
        }
        return is_equal;
    }

 static XSTATUS
     getSchedulerEventInfoFromCache(_in_ LOCATOR *evt_loc, _out_ SCHEDULE_EVENT *evt_info)
 {
     XSTATUS  xstatus = XSTATUS_ERROR;
     STATUS  status = ERROR;
     NDS_TIME nds_time_type = {0};
     NW_EVENT_CACHE event_info = {0};

     if (evt_loc->origin_type == ORIGIN_TYPE_HOME_NETWORK)
     {
         xstatus = ENGAPIStreamStateGetCachedNWEventInfo(evt_loc, &event_info);
         if (xstatus == XSTATUS_OK)
         {
             EPGE_DBG(("getSchedulerEventInfoFromCache: valid cached event info available"));

             evt_info->evt_grid_item.event_content = event_info.content_bits;
             evt_info->evt_grid_item.event_duration = event_info.duration;
             evt_info->evt_grid_item.event_rating = event_info.parental_rating;
             evt_info->evt_grid_item.event_genre = (((event_info.main_genre) & 0x0F) << 4) | (event_info.sub_genre);
             status = APIAnsiTimeTypeToNdsTime(&(event_info.recorded_time), &nds_time_type);
             if (status == OK)
             {
                 evt_info->evt_grid_item.event_start_day = nds_time_type.mjd;
                 evt_info->evt_grid_item.event_start_time = nds_time_type.mutc;
             }
             evt_info->evt_grid_item.event_id = 0;
             xstatus = XSTATUS_OK;
         }
     }
     return xstatus;
 }

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_GROUP_PROP_IN_HDD)
STATUS XTVEIM_RequestMetadata(_in_ LOCATOR *locator,
    _in_ LOCATOR *booked_xtv_event_loc, _in_ LPS_DR_REQUEST_PARAMS *req_params)
{
    STATUS status = ERROR;
    DR_REQUEST request = {0};
    DR_FILTER dr_filter[XTVEIM_MAX_DR_FILTERS] = {0};
    DR_REQUEST_ID req_id = INVALID_DR_REQUEST_ID;
    REQ_INFO_LIST_ENTRY req_info = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG bouquet_id = INVALID_BOUQUET_ID;
    XSTATUS rmdstatus = XSTATUS_ERROR;
    XULONG are_rmd_props_updated =  0;
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};

    EPGE_ENTRY_DBG((" XTVEIM_RequestMetadata "));
    VIDEOGUARD_GetBouquetID(&bouquet_id);
    EPGE_DBG(("BouquetId: %d", bouquet_id));

    dr_filter[request.num_filters].filter_type = DR_FILTER_TYPE_LOCATOR;
    dr_filter[request.num_filters].filter_data = (void *)locator;
    request.num_filters++;

    dr_filter[request.num_filters].filter_type = DR_FILTER_TYPE_REGION_ID;
    dr_filter[request.num_filters].filter_data = (void *)&bouquet_id;
    request.num_filters++;

    EPGE_DBG(("CatalogId: %d", req_params->catalog_id));
    dr_filter[request.num_filters].filter_type = DR_FILTER_TYPE_CATALOG_ID;
    dr_filter[request.num_filters].filter_data = (void *)&req_params->catalog_id;
    request.num_filters++;

    if (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT)
    {
        dr_filter[request.num_filters].filter_type = DR_FILTER_TYPE_LANGUAGE;
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            dr_filter[request.num_filters].filter_data = (void *)nvramData.box_language.lang;
        }
        else
        {
            /*If Nvram read fails we are setting the default language*/
            dr_filter[request.num_filters].filter_data = (void *)"eng";
        }
        request.num_filters++;


        request.request_type = DR_REQ_TYPE_GROUP_INFO_DATA;
        request.filter_array = dr_filter;
        request.sub_req_type = DR_SUB_REQ_TYPE_NONE;
    }
    else
    {
        request.request_type = DR_REQ_TYPE_TERTIARY_METADATA;
        request.filter_array = dr_filter;
        request.sub_req_type = DR_SUB_REQ_TYPE_NONE;
    }
    /* create DR Request for PDL EventProperties */
    status = DATARETRIEVER_RequestData(&request,
        booked_xtv_event_loc->loc.xtv_prog_id, MetadataResponseHandler, &req_id);
    EPGE_DBG(("XTVEIM_RequestMetadata: DR RequestId [%d] status [%d] ",req_id,status));

    if (status == OK)
    {
        /* Fill the request id and associated tag value into request info */
        req_info.request_id = req_id;
        req_info.xprog_id = booked_xtv_event_loc->loc.xtv_prog_id;
        req_info.loc_type= locator->loc_type;
        req_info.file_name = NULL;
        req_info.req_params = *req_params;

        status = AddToActiveRequestList(&req_info);
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        rmdstatus = LPS_API_GetXTVEventRMDPropsUpdatedValue(booked_xtv_event_loc, &are_rmd_props_updated);
        if (rmdstatus == XSTATUS_OK)
        {
            if (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT)
            {
                xstatus = UpdatePropReqStatus(booked_xtv_event_loc,
                    ((are_rmd_props_updated & (~XTV_GRP_PROPS_ALL)) |XTV_GRP_PROPS_REQUESTED));
            }
            else
            {
                xstatus = UpdatePropReqStatus(booked_xtv_event_loc,
                    ((are_rmd_props_updated & (~XTV_RMD_PROPS_ALL)) |XTV_RMD_PROPS_REQUESTED));
            }
            EPGE_DBG(("XTVEIM_RequestMetadata: UpdatePropReqStatus: status [%d]",xstatus));
        }
#endif..//FEATURE_RICH_METADATA_STORAGE_IN_DISK ends here.
    }
    EPGE_DBG(("XTVEIM_RequestMetadata: Return: status [%d]",status));
    EPGE_EXIT_DBG((" XTVEIM_RequestMetadata "));
    return status;
}

static STATUS AddToActiveRequestList(_in_ REQ_INFO_LIST_ENTRY *req_info)
{
    STATUS status = ERROR;
    REQ_INFO_LIST_ENTRY *list_entry = NULL;

    if (req_info != NULL)
    {
        list_entry = (REQ_INFO_LIST_ENTRY *)APIMalloc(sizeof(REQ_INFO_LIST_ENTRY));
        if (list_entry != NULL)
        {
            memset(list_entry, 0, (sizeof(REQ_INFO_LIST_ENTRY)));
            /* fill the tag & request id into node */
            list_entry->xprog_id = req_info->xprog_id;
            list_entry->request_id = req_info->request_id;
            list_entry->loc_type= req_info->loc_type;
            list_entry->file_name = req_info->file_name;
            list_entry->req_params = req_info->req_params;

            list_entry->next = f_active_req_list;
            f_active_req_list = list_entry;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("AddToActiveRequestList:Memory allocation Failed"));
        }
    }
    EPGE_DBG(("AddToActiveRequestList: return status [%d]",status));
    return status;
}

static REQ_INFO_LIST_ENTRY* GetRequestEntryFromActiveReqList(
    _in_ ULONG request_id)
{
    REQ_INFO_LIST_ENTRY *request_node = f_active_req_list;

    while (request_node != NULL)
    {
        if (request_node->request_id == request_id)
        {
            return request_node;
        }
        request_node = request_node->next;
    }
    return NULL;
}

static void RemoveRequestEntryFromActiveReqList(_in_ ULONG request_id)
{
    STATUS status = OK;
    REQ_INFO_LIST_ENTRY *request_node = f_active_req_list;
    REQ_INFO_LIST_ENTRY *prev_request_node = NULL;

    while (request_node != NULL)
    {
        if (request_node->request_id == request_id)
        {
            if (request_node == f_active_req_list)
            {
                /* reset the head of the linked-list */
                f_active_req_list = request_node->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                prev_request_node->next = request_node->next;
            }
            APIFree(request_node);
            break;
        }
        prev_request_node = request_node;
        request_node = request_node->next;
    }
    return;
}


static void MetadataResponseHandler(_in_ DR_RESPONSE *response)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR loc = {0};
    REQ_INFO_LIST_ENTRY * node = NULL;
    DR_DATA dr_data = {0};
    XSTATUS rmdstatus = XSTATUS_ERROR;
    XULONG are_rmd_props_updated =  0;
    LOCATOR grand_parent_locator = {0,};
    LPS_DR_REQUEST_PARAMS metadata_req_params = {0};

    EPGE_DBG(("MetadataResponseHandler: DR RequestId [%d] DR request type[%d] response status [%d] ",
        response->request_id, response->request_type,response->response_status));

    node = GetRequestEntryFromActiveReqList(response->request_id);
    if (node != NULL)
    {
        if (response->response_status == DR_RESPONSE_STATUS_SUCCESS)
        {
            if (GetRequestEntryFromActiveReqList(response->request_id) != NULL)
            {
                /* FETCH DATA */
                status = DATARETRIEVER_FetchData(response->request_id, &dr_data);
                EPGE_DBG(("MetadataResponseHandler: DATARETRIEVER_FetchData: DR RequestId [%d] status [%d] ",
                    node->request_id,status));
                if (status == OK)
                {
                        loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
                        loc.loc.xtv_prog_id = response->client_tag;
                        EPGE_DBG(("MetadataResponseHandler: loc_type [0x%x] xtv_prog_id [0x%x]\n",
                        loc.loc_type, loc.loc.xtv_prog_id));

                    if (node->loc_type == LOCATOR_TYPE_GROUP_CONTENT)
                    {
#ifdef FEATURE_GROUP_PROP_IN_HDD
                        if (node->req_params.request_parent_info == FALSE)
                        {
                            BOOKING_MODULE_LOCK;
                            status = LPS_API_SetGroupInfodata(&loc, (LPS_DR_GROUP_INFO *)&(dr_data.group_info));
                            BOOKING_MODULE_UNLOCK;

                            EPGE_DBG(("======================================================="));
                            EPGE_DBG(("Parent Information::: ----->"));
                            EPGE_DBG(("Group Title: [%s]", dr_data.group_info.group_title));
                            EPGE_DBG(("Group Content ID: [%s]", dr_data.group_info.group_id));
                            EPGE_DBG(("Group Type: [%d]", dr_data.group_info.group_type));
                            EPGE_DBG(("Series ID: [%d]", dr_data.group_info.series_id));
                            EPGE_DBG(("Parent Group Content ID: [%s]", dr_data.group_info.parent_group_id));
                            EPGE_DBG(("======================================================="));
                            if (APPBASE_GetLocatorFromCU(dr_data.group_info.parent_group_id, &grand_parent_locator) == OK)
                            {
                                metadata_req_params.catalog_id = node->req_params.catalog_id;
                                metadata_req_params.request_parent_info = TRUE;
                                status = XTVEIM_RequestMetadata(&grand_parent_locator, &loc, &metadata_req_params);
                                EPGE_DBG(("MetadataResponseHandler: XTVEIM_RequestMetadata: status [%d]",status));
                            }
                        }
                        else
                        {
                            EPGE_DBG(("======================================================="));
                            EPGE_DBG(("Grand Parent Information::: ----->"));
                            EPGE_DBG(("Group Title: [%s]", dr_data.group_info.group_title));
                            EPGE_DBG(("Group Content ID: [%s]", dr_data.group_info.group_id));
                            EPGE_DBG(("Group Type: [%d]", dr_data.group_info.group_type));
                            EPGE_DBG(("Series ID: [%d]", dr_data.group_info.series_id));
                            EPGE_DBG(("Parent Group Content ID: [%s]", dr_data.group_info.parent_group_id));
                            EPGE_DBG(("======================================================="));
                            BOOKING_MODULE_LOCK;
                            status = LPS_API_SetParentGroupInfodata(&loc, (LPS_DR_GROUP_INFO *)&(dr_data.group_info));
                            BOOKING_MODULE_UNLOCK;
                        }
#endif
                    }
                    else
                    {
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
                        BOOKING_MODULE_LOCK;
                        status = LPS_API_SetTertiaryMetadata(&loc, (LPS_DR_TERTIARY_METADATA *)&(dr_data.tertiary_data));
                        BOOKING_MODULE_UNLOCK;
#endif
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("MetadataResponseHandler: DATARETRIEVER_FetchData Failed!: DR RequestId [%d] status [%d] ",
                    node->request_id,status));
                }
                if (status == OK)
                {
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
                    rmdstatus = LPS_API_GetXTVEventRMDPropsUpdatedValue(&loc, &are_rmd_props_updated);
                    if (rmdstatus == XSTATUS_OK)
                    {
                        if (node->loc_type == LOCATOR_TYPE_GROUP_CONTENT)
                        {
                            xstatus = UpdatePropReqStatus(&loc,
                                ((are_rmd_props_updated & (~XTV_GRP_PROPS_ALL)) |XTV_GRP_PROPS_UPDATED));
                        }
                        else
                        {
                            xstatus = UpdatePropReqStatus(&loc,
                                ((are_rmd_props_updated & (~XTV_RMD_PROPS_ALL)) |XTV_RMD_PROPS_UPDATED));
                            /* Create a request for image data to OFS module */
                            status = RequestImageData(&dr_data, &loc);

                        }
                        EPGE_DBG(("MetadataResponseHandler: UpdatePropReqStatus: status [%d]",xstatus));
                    }
#endif//...FEATURE_RICH_METADATA_STORAGE_IN_DISK ends
                }
                /* Once data is stored in XCatalog, remove the request node from
                the active request list as it is no more required. */
                RemoveRequestEntryFromActiveReqList(response->request_id);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("MetadataResponseHandler: Failed Response received \n"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MetadataResponseHandler: node is NULL! \n"));
    }

    /*Destroy DR request in case of failed response/sucess response*/
    DATARETRIEVER_DestroyRequest(response->request_id);
#ifdef ENABLE_EMD_SUPPORT
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    DATARETRIEVER_DestroyTertiaryResource(&(dr_data.tertiary_data));
#endif
#endif
    return;
}
#endif    /* FEATURE_RICH_METADATA_STORAGE_IN_DISK || FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static XSTATUS UpdatePropReqStatus(_in_ LOCATOR *event_loc,_in_ ULONG prop_req_status)
{
        XSTATUS xstatus = XSTATUS_ERROR;
        /* Update the prop req status. */
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_SetXTVEventRMDPropsUpdatedValue(event_loc, prop_req_status);
        BOOKING_MODULE_UNLOCK;
        return xstatus;
}

STATUS XTVEIM_OFSHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    USHORT idx = 0;
    REQ_INFO_LIST_ENTRY *req_info = NULL;
    PL_OFS_OBJECT_ACQUIRED *pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    PL_OFS_OBJECT_NOT_ACQUIRED *pl_error = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;

    EPGE_ENTRY_DBG((" XTVEIM_OFSHandler "));
    EPGE_DBG(("XTVEIM_OFSHandler:: event = %d  object_tag = %d ", event,pl->object_tag));

    if (pl->object_tag != 0)
    {
        req_info = GetRequestEntryFromActiveReqList(pl->object_tag);
    }
    if ((pl->object_tag != 0) && (req_info != NULL))
    {
        switch (event)
        {
        case EV_OFS_OBJECT_ACQUIRED:
            EPGE_DBG(("XTVEIM_OFSHandler  EV_OFS_OBJECT_ACQUIRED"));
            if (pl->object_size > 0)
            {
                /* Store the image data in XCatalog. */
                SetMediaInfo(req_info->file_name,
                    req_info->xprog_id, (UBYTE *)pl->obj_ptr, pl->object_size);
            }
            break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
            EPGE_DBG(("XTVEIM_OFSHandler  EV_OFS_OBJECT_NOT_ACQUIRED error: [%x]",
                pl_error->status));
            break;
        }

        status = APIOfsObjectClose(pl->object_tag);
        /* Remove the requst entry from active list. */
        RemoveRequestEntryFromActiveReqList(pl->object_tag);
    }
    EPGE_EXIT_DBG((" XTVEIM_OFSHandler "));
    return status;
}

#ifdef ENABLE_EMD_SUPPORT
static XSTATUS AddImageFileToXDB(_in_ LOCATOR *xtv_event_loc,
                                 _in_ DP_RMD_MEDIA *media_data)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;

    if (media_data != NULL)
    {
        BOOKING_MODULE_LOCK;
        xstatus = LPS_API_SetEventImageData(xtv_event_loc,
                                            media_data);
        BOOKING_MODULE_UNLOCK;
    }
    EPGE_DBG((" AddImageFileToXDB: status: [%d]",xstatus));
    return xstatus;
}
#else
static XSTATUS AddImageFileToXDB(_in_ LOCATOR *xtv_event_loc,
                                 _in_ PCDB_RMD_MEDIA_DATA *media_data)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;
    XUCHAR          *data_desc         = NULL;
    XULONG          data_desc_length   = 0;

    /* xdata type data */
    if (media_data != NULL)
    {
        data_desc = media_data;
        data_desc_length = sizeof(PCDB_RMD_MEDIA_DATA);
        BOOKING_MODULE_LOCK;

        xstatus = LPS_API_SetEventImageData(xtv_event_loc,
                                            data_desc,
                                            data_desc_length);
        BOOKING_MODULE_UNLOCK;
    }
    EPGE_DBG((" AddImageFileToXDB: "
            "media_data_length: [%d] media_data: [%x] status: [%d]",
            data_desc_length, data_desc, xstatus));
    return xstatus;
}
#endif

static STATUS RetreiveFileExtnFromURL(_in_ UBYTE *poster_url,  _out_ UBYTE *extn)
{
    STATUS status = ERROR;
    USHORT  url_len = 0;

    status = APIStrLen((const UBYTE *)poster_url, &url_len);
    if ((status == OK) && (url_len > 0))
    {
        for(url_len--; url_len > 0; url_len--)
        {
            if (poster_url[url_len] == '.')
            {
                APIStrCpy(extn, (const UBYTE *)&poster_url[url_len+1]);
                status = OK;
                break;
            }
        }
    }
    EPGE_DBG(("RetreiveFileExtnFromURL :: %s", extn));
    return status;
}

static STATUS WriteMediaFileDataToHDD(_in_ UBYTE *file_data, _in_ UBYTE *file_name,
    _in_ ULONG write_size)
{
    STATUS ret = ERROR;
    OBJ_TAG file_id = 0;
    ULONG bytes_written = 0;
    /*Currently only one media poster url can be stored in DB.This should be miodified later to store more than one media data */
    if (file_data != NULL && file_name != NULL && write_size > 0)
    {
        EPGE_DBG(("WriteMediaFileDataToHDD: file_name = %s  write_size = %d ", file_name, write_size));
        ret = APIOfsObjectOpen(file_name, (UBYTE *)"w+", write_size, &file_id);
        EPGE_DBG(("WriteMediaFileDataToHDD : APIOfsObjectOpen: file_id [%ul] status [%d]",file_id,ret));

        if (ret == OK)
        {
            ret = APIOfsObjectWriteData(file_id, file_data, write_size, TRUE, &bytes_written);
            EPGE_DBG(("WriteMediaFileDataToHDD : APIOfsObjectWriteData: status [%d]",ret));
            if ((ret != OK) || (bytes_written != write_size))
            {
                EPGE_ERROR_DBG(("WriteMediaFileDataToHDD: Failed to write. ret[%d] size[%lu]",
                    ret, write_size));
            }
            EPGE_DBG(("WriteMediaFileDataToHDD: bytes_written: [%lu]", bytes_written));
            APIOfsObjectClose(file_id);
        }
    }
    EPGE_DBG(("WriteMediaFileDataToHDD: return[%d]", ret));
    return ret;
}

static STATUS CreateMediaFileName(_in_ const UBYTE* file_url, _in_ ULONG xtv_prog_id,
    _out_ UBYTE *file_name)
{
    UBYTE str_extn[MAX_FILE_EXTN_LEN]= {0};
    STATUS  status = ERROR;

    status = RetreiveFileExtnFromURL(file_url, str_extn);
    if (OK == status)
    {
        EPGE_DBG(("CreateFileName ::xtv_prog_id: [%d] extn[%s]", xtv_prog_id, str_extn));
        sprintf(file_name, "%s%d.%s", HDD_SCHEMA_PREFIX, xtv_prog_id, str_extn);
        EPGE_DBG(("CreateFileName :: %s status[%d]", file_name, status));
    }
    else
    {
         EPGE_DBG(("CreateMediaFileName failed:: status[%d] extn[%s]", status,
            str_extn));
    }
    return status;
}

static STATUS SetMediaInfo(_in_ UBYTE *file_url, _in_ ULONG xtv_prog_id,
        _in_ UBYTE *file_data, _in_ ULONG file_size)
{
    LOCATOR loc = {0};
    STATUS status = ERROR;
#ifdef ENABLE_EMD_SUPPORT
    UBYTE  file_name[DP_RMD_MEDIA_POSTER_URI_MAX_LEN] = {0};
    DP_RMD_MEDIA  media_data = {0};
#else
    UBYTE  file_name[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN] = {0};
    PCDB_RMD_MEDIA_DATA media_data = {0};
#endif
    STORAGE_METADATA_CONFIGURATION configuration = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    XSTATUS rmdstatus = XSTATUS_ERROR;
    XULONG are_rmd_props_updated =  0;

    EPGE_DBG(("SetMediaInfo: start."));
    /*Currently only one media poster url is getting stored in DB.This should be miodified later to store more than one media data */
    status = CreateMediaFileName(file_url, xtv_prog_id, file_name);
    status |= WriteMediaFileDataToHDD(file_data, file_name, file_size);

    if (status == OK)
    {
        loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        loc.loc.xtv_prog_id = xtv_prog_id;

        /* At present only 1 media object is being stored in XTV. */
        CLIENT_GetMetadataStorageConfiguration((void *)&configuration);
        media_data.media_type = configuration.media_type;
#ifdef ENABLE_EMD_SUPPORT
        media_data.uri = APIMalloc(DP_RMD_MEDIA_POSTER_URI_MAX_LEN);
        if(NULL != media_data.uri)
        {
            memcpy(media_data.uri, file_name, DP_RMD_MEDIA_POSTER_URI_MAX_LEN);
        }
#else
        memcpy(media_data.media_uri, file_name, PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN);
#endif
        /* Update XCatalog to add this created file entry in XDB. */
        EPGE_DBG(("Setting file_name :[%s] to XDB",file_name));
        EPGE_DBG(("Setting media_type:[%d] to XDB",media_data.media_type));
        status = AddImageFileToXDB(&loc, &media_data);
        if (status == XSTATUS_OK)
        {
            rmdstatus = LPS_API_GetXTVEventRMDPropsUpdatedValue(&loc, &are_rmd_props_updated);
            if (rmdstatus == XSTATUS_OK)
            {
                xstatus = UpdatePropReqStatus(&loc,
                    ((are_rmd_props_updated & (~XTV_RMD_PROPS_ALL)) |XTV_RMD_PROPS_UPDATED));
                EPGE_DBG(("SetMediaInfo: UpdatePropReqStatus: status [%d]",xstatus));
            }
        }
#ifdef ENABLE_EMD_SUPPORT
        APIFree(media_data.uri);
#endif
    }
    EPGE_DBG(("SetMediaInfo: return[%d]", status));
    return status;
}

static STATUS RequestImageData(_in_ DR_DATA *dr_data, _in_ LOCATOR *locator)
{
      STATUS status = ERROR;
      UBYTE indx = 0;
      UBYTE *file_path = NULL;
      OBJ_TAG object_tag = 0;
      OFS_OBJ_PROPERTY   objproperty = { 0, {{0}} };
      REQ_INFO_LIST_ENTRY req_info = {0};
      STORAGE_METADATA_CONFIGURATION configuration = {0};
      UBYTE num_medias = 0;
      ULONG media_type = 0;

#ifdef ENABLE_EMD_SUPPORT
      num_medias = dr_data->tertiary_data.dp_media_list.num_of_media;
#else
      num_medias = dr_data->tertiary_data.media_list.num_medias;
#endif
      EPGE_DBG(("RequestImageData:  dr_data[0x%x] locator [0x%x] ,num_medias [%d]", dr_data, locator,num_medias ));
      for (indx = 0; indx < num_medias; indx++)
      {
#ifdef ENABLE_EMD_SUPPORT
            media_type = dr_data->tertiary_data.dp_media_list.media_list[indx].media_type;
            file_path = dr_data->tertiary_data.dp_media_list.media_list[indx].uri;
#else
            media_type = dr_data->tertiary_data.media_list.media_info[indx].media_type;
            file_path = dr_data->tertiary_data.media_list.media_info[indx].media_uri;
#endif
          /* This value should be project configurable. */
          CLIENT_GetMetadataStorageConfiguration((void *)&configuration);
          if ((NULL != file_path) && (media_type == configuration.media_type))
          {
                status = APIOfsCreateObjectTag(&object_tag, OFSFunction_Callback);
                EPGE_DBG(("RequestImageData:  APIOfsCreateObjectTag: tag[%x]", object_tag));
                if (status == OK)
                {
                    EPGE_DBG(("RequestImageData: APIOfsCreateObjectTag status [%d]",status));
                    objproperty.type = OFS_OBJECT_CACHING_PRIORITY;
                    objproperty.property.caching_priority.caching_priority = 0x0F;

                    status |= APIOfsSetObjectProperty(object_tag, &objproperty);

                    objproperty.type = OFS_HTTP_AUTO_REDIRECTION_SUPPORT;
                    objproperty.property.ofs_http_redirection_prop.num_redirects = 5;

                    status |= APIOfsSetObjectProperty(object_tag, &objproperty);
                    EPGE_DBG(("RequestImageData: APIOfsSetObjectProperty status [%d]",status));
                }
                if (status == OK)
                {
                    status |= APIOfsObjectOpenEx((const UBYTE *)file_path, (UBYTE *)"r", 0,
                    object_tag, OFSFunction_Callback);
                    EPGE_DBG(("RequestImageData:  APIOfsObjectOpenEx: tag[%x] status: [%x]",
                    object_tag, status));
                }
                if (status == OK)
                {
                    /* Add a new entry in the active request list. */
                    req_info.request_id = object_tag;
                    req_info.xprog_id = locator->loc.xtv_prog_id;
                    req_info.loc_type= locator->loc_type;
                    req_info.file_name = (UBYTE *)APIMalloc(strlen(file_path) + 1);

                    memcpy(req_info.file_name, file_path, strlen(file_path));
                    req_info.file_name[strlen(file_path)] = '\0';

                    status |= AddToActiveRequestList(&req_info);
                    EPGE_DBG(("RequestImageData: AddToActiveRequestList status [%d]",status));
                }
            }
        }
        EPGE_DBG(("RequestImageData:  filename[%s]", file_path));
        EPGE_DBG(("RequestImageData:  status[0x%x] ", status ));
        return status;
}
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_SYNC_AND_GO
static void ResetTranscodeLocatorInfo(void)
{
    USHORT loop_index = 0;

    f_transcode_event_list.source_prog_id = XPROGRAM_ID_ILLEGAL;
    for (loop_index = 0; loop_index < XCATALOG_MAX_TRANS_PROFILE_IDS; loop_index++)
    {
        memset(&f_transcode_event_list.transcode_locator_list[loop_index], 0, sizeof(LOCATOR));
    }
    f_transcode_event_list.transcode_locator_list_size = 0;
    return;
}
#endif /* FEATURE_SYNC_AND_GO */

static BOOLEAN IsListRetrievalAllowed(XULONG xtv_evt_filter_type)
{
	BOOLEAN ret_value = TRUE;

    EPGE_ENTRY_DBG(("IsListRetrievalAllowed()"));

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
	STREAM_TYPE stream_type = STREAM_TYPE_NONE;
	XSTATUS 	xstatus 	= XSTATUS_ERROR;

    /*  Ulive01924519
    *  If the eventlist query comes for RB, will check the transition state is in started state.
    *  If yes, then only query the list else give exception from Java layer to EPG
    */

    /* ULive01933872:
    *  Buffered PF events was not displaying on review buffer playback. It was showing present event itself.
    *  So, Added stream type condition check to get proper events on Review buffer playback.
    */

	if (XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER == xtv_evt_filter_type)
	{
		xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(NULL, &stream_type);

		if ( (RB_STATE_STARTED != XTVREVIEWBUFFER_GetRBSTATE()) &&
			 (STREAM_TYPE_REVIEWBUFFER_PLAYBACK != stream_type) )
		{
			ret_value = FALSE;
		}
	}

#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    EPGE_DBG((" IsListRetrievalAllowed: ret_value:[%d]", ret_value));
    EPGE_EXIT_DBG(("IsListRetrievalAllowed()"));

	return ret_value;
}

static XSTATUS CreateXpushGroupListfromXTVEventList(_in_ XTV_EVENT_LIST *xtv_evt_list,
                                                    _out_ XULONG *num_of_groups)
{
    USHORT loop_var = 0;
    USHORT length = 0;
    BOOLEAN is_equal = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE   full_event_name[MAX_SERIES_EVENT_NAME] = {0};
    USHORT  event_name_size = MAX_SERIES_EVENT_NAME;
    UBYTE   group_name[MAX_SERIES_EVENT_NAME] = {0};
    XUSHORT xtv_event_id_list_iterator = 0;
    LOCATOR locator = {0};
    STATUS status = OK;

    EPGE_DBG(("CreateXpushGroupListfromXTVEventList"));
    while ((xtv_event_id_list_iterator < xtv_evt_list->xtv_event_id_list_size) &&
        (f_group_list_info.group_name_list_size <= MAX_NUMBER_OF_SERIES_GROUP))
    {
        status = OK;
        locator.loc.xtv_prog_id = xtv_evt_list->xtv_event_id_list[xtv_event_id_list_iterator];
        memset(full_event_name, 0x0, MAX_SERIES_EVENT_NAME);
        memset(group_name, 0x0, MAX_SERIES_EVENT_NAME);
        event_name_size = MAX_SERIES_EVENT_NAME;
        is_equal = FALSE;

        xstatus = LPS_API_GetXTVEventName(&locator, FALSE, full_event_name, &event_name_size);
        xstatus |= LPS_API_XSignupGetGroupNamefromEventName(full_event_name, XFALSE, group_name);
        xstatus |= APIStrLen(group_name, &length);
        if ((group_name[0] == DVB_UNICODE_PRE) && (length == (UNICODE_NULL_STRING_WITH_PREFIX_LENGTH)))
        {
            status = ERROR;
        }
        if ((status == OK) && (xstatus == XSTATUS_OK) && (length > 1))
        {
            for (loop_var = 0; (loop_var < f_group_list_info.group_name_list_size) && (loop_var < MAX_NUMBER_OF_SERIES_GROUP); loop_var++)
            {
                status = APIStrCmp(f_group_list_info.group_name_list[loop_var], group_name, &is_equal);
                if ((OK == status) && (is_equal == TRUE))
                {
                    break;
                }
            }

            if ((is_equal == FALSE) && (loop_var < (MAX_NUMBER_OF_SERIES_GROUP -1)))
            {
                f_group_list_info.group_name_list[loop_var] = NULL;
                f_group_list_info.group_name_list[loop_var] = (UBYTE *)APIMalloc(length);

                if (f_group_list_info.group_name_list[loop_var] != NULL)
                {
                    APIStrCpy( f_group_list_info.group_name_list[loop_var], group_name);
                    (f_group_list_info.group_name_list_size)++ ;
                }
            }
        }
        xtv_event_id_list_iterator++;
    }

    *num_of_groups = f_group_list_info.group_name_list_size;

    EPGE_DBG(("CreateXpushGroupListfromXTVEventList: xstatus[%d] num_of_groups[%d]", xstatus, *num_of_groups));
    return xstatus;
}

static void DestroyXpushGroupList()
{
    USHORT loop_var = 0;

    for (loop_var = 0; (loop_var < f_group_list_info.group_name_list_size) && (loop_var < MAX_NUMBER_OF_SERIES_GROUP); loop_var++)
    {
        APIFree(f_group_list_info.group_name_list[loop_var]);
        f_group_list_info.group_name_list[loop_var] = NULL;
    }
    f_group_list_info.group_name_list_size= 0;
}

#ifdef FEATURE_PPVR_SUPPORT

STATUS ENGAPIXtvEimGetXTVEventInfo( _in_ LOCATOR* loc, _out_ DP_XTV_EVENT_IMPL* xtv_event_obj)
{
    return GetXTVEventInfo(loc, xtv_event_obj);
}

/* Added fr XTV Event Object*/
static XSTATUS GetXTVEventInfo(_in_ LOCATOR* loc, _out_ DP_XTV_EVENT_IMPL* xtv_event_obj)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EMD_PLANNER_PROP pvr_prop_id[MAX_XTV_EVT_INFO_PROP] = XTV_EVENT_INFO_FILTER_COLUMNS;
    DBP_CONTENT_PROPERTY ppvr_res_content[MAX_XTV_EVT_INFO_PROP] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DVB_EVENT_REF event_ref = {0};
    UBYTE get_content_count = 1;
    UBYTE count = 0;

    EPGE_DBG(("GetXTVEventInfo"));

    if ((DBP_INVALID_PROGRAM_ID == loc->loc.xtv_prog_id) ||
        (XSTATUS_OK != ENGAPIXTVEIMIsValidXTVProgramID(loc->loc.xtv_prog_id)))
    {
        EPGE_ERROR_DBG(("Invalid/Not exist Program ID [0x%x]", loc->loc.xtv_prog_id));
        return xstatus;
    }

    result.num_of_properties = MAX_XTV_EVT_INFO_PROP;
    result.content_property =  &ppvr_res_content[0];

    /* NA - Strings prop YTC */
    DBP_UPDATE_PRIV_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_EVENT_REF,
        &event_ref, sizeof(DVB_EVENT_REF), count);
    DBP_UPDATE_CHAR_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_TITLE,
        &xtv_event_obj->evtName, sizeof(xtv_event_obj->evtName), count);
    DBP_UPDATE_CHAR_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_SYNOPSIS,
        &xtv_event_obj->evtDescription, sizeof(xtv_event_obj->evtDescription), count);
    DBP_UPDATE_CHAR_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_EXTENDED_INFO,
        &xtv_event_obj->evtExtendedInfo, sizeof(xtv_event_obj->evtExtendedInfo), count);
    DBP_UPDATE_CHAR_CONTENT_PROP(ppvr_res_content, EMD_PLANNER_PROP_CHANNEL_NAME,
        &xtv_event_obj->evtChannelName, sizeof(xtv_event_obj->evtChannelName), count);

    for(;count < MAX_XTV_EVT_INFO_PROP; count++)
        ppvr_res_content[count].pvr_property_id = pvr_prop_id[count];

    do
    {
        if (DP_API_STATUS_OK == DBP_GetContentProperties(loc->loc.xtv_prog_id, &result))
        {
            xstatus = XSTATUS_OK;

            /* Updated event info and query again */
            if ((TRUE == ppvr_res_content[MAX_XTV_EVT_INFO_PROP-1].property_value.integer_value) || (0 == get_content_count))
                break;

            LPS_API_DPSetXTVEventEPGProps(loc->loc.xtv_prog_id);
            xstatus = XSTATUS_ERROR;
        }
    }while (get_content_count--);

    if (XSTATUS_OK == xstatus)
    {
        /* Initialize the result properties */
        GetXTVEventInfoPropValues(xtv_event_obj, &result);

        strcpy((char *)xtv_event_obj->evtNameDvbStr.dvb_string, (char *)xtv_event_obj->evtName);
        xtv_event_obj->evtNameDvbStr.dvb_charset = determineUnicodePageEx(xtv_event_obj->evtNameDvbStr.dvb_string);

        strcpy((char *)xtv_event_obj->evtDescriptionDvbStr.dvb_string, (char *)xtv_event_obj->evtDescription);
        xtv_event_obj->evtDescriptionDvbStr.dvb_charset = determineUnicodePageEx(xtv_event_obj->evtDescriptionDvbStr.dvb_string);

        xtv_event_obj->serviceLocator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        xtv_event_obj->serviceLocator.loc.srv_ref.service_id = event_ref.service_id;
        xtv_event_obj->serviceLocator.loc.srv_ref.transport_stream_id = event_ref.transport_stream_id;
        xtv_event_obj->serviceLocator.loc.srv_ref.original_network_id = event_ref.original_network_id;

        xtv_event_obj->evtBookingType = LPS_API_UTIL_GetXTVEventBookingTypeFromParams(
            xtv_event_obj->evtBookingType, xtv_event_obj->is_remind, xtv_event_obj->is_record,
            xtv_event_obj->is_manual, xtv_event_obj->is_download, xtv_event_obj->is_auto_tune);

        PrintXTVEventInfo(loc,xtv_event_obj);
    }
    return xstatus;
}
/****************************************************************************
*
*  Function Name : PrintXTVEventInfo
*
******************************************************************************/
/*!
*  \ Print XTV Event object details. Added for DEBUG purpose.
*
*  \param[in] loc - Locator
*  \param[in]xtv_event_obj - XTV event object.
*  \return - none
*
******************************************************************************/
static void PrintXTVEventInfo(_in_ LOCATOR* loc, _in_ DP_XTV_EVENT_IMPL* xtv_event_obj)
{
    if( NULL != loc && NULL != xtv_event_obj )
    {
        EPGE_DBG(("PrintXTVEventInfo Result START -------->"));
        EPGE_DBG(("Prog id 0x%x", loc->loc.xtv_prog_id));
        EPGE_DBG(("genre 0x%x", xtv_event_obj->genre));
        EPGE_DBG(("evtStratTime 0x%x", xtv_event_obj->evtStratTime));
        EPGE_DBG(("evtRating 0x%x", xtv_event_obj->evtRating));
        EPGE_DBG(("evtDuration 0x%x", xtv_event_obj->evtDuration));
        EPGE_DBG(("recordStartTime 0x%x", xtv_event_obj->recordStartTime));
        EPGE_DBG(("evtContent 0x%x", xtv_event_obj->evtContent));
        EPGE_DBG(("evtSvcChannelNumber 0x%x", xtv_event_obj->evtSvcChannelNumber));
        EPGE_DBG(("evtBookingPriority 0x%x", xtv_event_obj->evtBookingPriority));
        EPGE_DBG(("finalExpirationDate 0x%x", xtv_event_obj->finalExpirationDate));
        EPGE_DBG(("expirationDate 0x%x", xtv_event_obj->expirationDate));
        EPGE_DBG(("evtBookingTime 0x%x", xtv_event_obj->evtBookingTime));
        EPGE_DBG(("evtBookingType 0x%x", xtv_event_obj->evtBookingType));
        EPGE_DBG(("isSeriesEvent 0x%x", xtv_event_obj->isSeriesEvent));
        EPGE_DBG(("eventResolutionType 0x%x", xtv_event_obj->eventResolutionType));
        EPGE_DBG(("dvbServiceType 0x%x", xtv_event_obj->dvbServiceType));
        EPGE_DBG(("isCACompatible 0x%x", xtv_event_obj->isCACompatible));
        EPGE_DBG(("isCatchupAvailable 0x%x", xtv_event_obj->isCatchupAvailable));
        EPGE_DBG(("evtName %s", xtv_event_obj->evtName));
        EPGE_DBG(("diskEstimatedSize 0x%x", xtv_event_obj->diskEstimatedSize));
        EPGE_DBG(("diskStoreType 0x%x", xtv_event_obj->diskStoreType));
        EPGE_DBG(("evtSeriesLinked 0x%x", xtv_event_obj->evtSeriesLinked));
        EPGE_DBG(("evtDescription %s", xtv_event_obj->evtDescription));
        EPGE_DBG(("evtExtendedInfo %s", xtv_event_obj->evtExtendedInfo));
        EPGE_DBG(("evtCopyToDevice 0x%x", xtv_event_obj->evtCopyToDevice));
        EPGE_DBG(("evtCopyStatus 0x%x", xtv_event_obj->evtCopyStatus));
        EPGE_DBG(("diskPartitionType 0x%x", xtv_event_obj->diskPartitionType));
        EPGE_DBG(("evtStorageLocation 0x%x", xtv_event_obj->evtStorageLocation));
        EPGE_DBG(("contentAvailabilityFlag 0x%x", xtv_event_obj->contentAvailabilityFlag));
        EPGE_DBG(("evtClientBits 0x%x", xtv_event_obj->evtClientBits));
        EPGE_DBG(("evtLastPlayedPosition 0x%x", xtv_event_obj->evtLastPlayedPosition));
        EPGE_DBG(("evtFullyViewedFlag 0x%x", xtv_event_obj->evtFullyViewedFlag));
        EPGE_DBG(("evtRecordReasonCode 0x%x", xtv_event_obj->evtRecordReasonCode));
        EPGE_DBG(("diskActualSize 0x%x", xtv_event_obj->diskActualSize));
        EPGE_DBG(("tempBookedFlag 0x%x", xtv_event_obj->tempBookedFlag));
        EPGE_DBG(("evtBookingAcceptedFlag 0x%x", xtv_event_obj->evtBookingAcceptedFlag));
        EPGE_DBG(("isViewed 0x%x", xtv_event_obj->isViewed));
        EPGE_DBG(("PrintXTVEventInfo Result END -------->"));
    }
}

static void GetXTVEventInfoPropValues(DP_XTV_EVENT_IMPL* xtv_event_obj, DBP_CONTENT_ELEMENT *result)
{
    ULONG offset = MAX_XTV_EVT_INFO_STR_PROP;
    DBP_CONTENT_PROPERTY *ppvr_res_content = result->content_property;

    EPGE_DBG(("GetXTVEventInfoPropValues"));

    xtv_event_obj->genre = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtStratTime = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtRating = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtDuration = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->recordStartTime = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtContent = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtSvcChannelNumber = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtBookingPriority = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->finalExpirationDate = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->expirationDate = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtBookingTime = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtBookingType = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->isSeriesEvent = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->eventResolutionType = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->dvbServiceType = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->isCatchupAvailable = ppvr_res_content[offset++].property_value.integer_value;
    /* EMD property EMD_PLANNER_PROP_PROGRAM_EXPECTED_SIZE_KB will be in KB needs to be converted to
       bytes.*/
    xtv_event_obj->diskEstimatedSize = (ppvr_res_content[offset++].property_value.integer_value*1024);
    xtv_event_obj->diskStoreType = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtSeriesLinked = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtCopyToDevice = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtCopyStatus = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->diskPartitionType = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->contentAvailabilityFlag = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtClientBits = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtLastPlayedPosition = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtFullyViewedFlag = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtRecordReasonCode = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->diskActualSize = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->tempBookedFlag = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->evtBookingAcceptedFlag = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->isViewed = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->is_remind = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->is_record = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->is_manual = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->is_download = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->is_auto_tune = ppvr_res_content[offset++].property_value.integer_value;
    xtv_event_obj->offerType = ppvr_res_content[offset++].property_value.integer_value;
}

static XSTATUS GetIntegerProperty(_in_ ULONG prog_id,
                                    _in_ EMD_PLANNER_PROP prop,
                                    _out_ ULONG *val)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id[1]  = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_PROPERTY        ppvr_property[1]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    /* Initialize the request properties */
    pvr_prop_id[0] = prop;
    content_request.content_req_prop.num_props = 1;
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the filter properties */
    ppvr_property[0].pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property[0].property_value.integer_value = prog_id;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = (ULONG *)val;
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Find the Program ID by providing Locator and Start time */
    status = DBP_GetContent(&content_request, &content_result);
    EPGE_DBG(("GetIntegerProperty: prop[%d] val[0x%x] status[0x%x]", prop, *val, status));

    return SYSTEM_STATUS_TO_XSTATUS(status);
}

static XSTATUS
    GetRemoteEventSchedulerEventLocator
        (_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator)
{
    CHAR_VALUE                  char_value = {0};
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    EMD_PLANNER_PROP            pvr_prop_list[] = {EMD_PLANNER_PROP_EVENT_REF};
    DBP_CONTENT_PROPERTY        dvr_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  result_prop[sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP)] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    UBYTE                       uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    DBP_CONTENT_RESULT          content_result = INITIALIZE_DBP_CONTENT_RESULT;
    XSTATUS                     xstatus = XSTATUS_ERROR;

    if (OK ==
        CU_GetContentReference(event_locator->content_identifier,
                               CU_GET_REF_TYPE_PVR_ITEM_URI, uri,
                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        /* Initialize the request properties */
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_list[0];

        /* Initialize the filter properties */
        char_value.char_value = uri;
        char_value.length = strlen((char *)uri);
        dvr_property.pvr_property_id = EMD_PLANNER_PROP_CONTENT_URI;
        dvr_property.property_value.char_value = char_value;

        content_request.num_of_req_results = 1;
        content_request.filter_content.num_of_properties = 1;
        content_request.filter_content.content_property = &dvr_property;

        DBP_UPDATE_PRIV_CONTENT_RES_PROP(result_prop, &(scheduler_locator->loc.evt_ref), \
            sizeof (DVB_EVENT_REF),content_request.content_req_prop.num_props);

        content_result.content_res_props = &result_prop[0];

        if ((DP_API_STATUS_OK == DBP_GetContent(&content_request, &content_result)) &&
            (content_result.num_of_results_filled > 0))
        {
            /* Locator type is not filled in the above API */
            scheduler_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
            xstatus = XSTATUS_OK;
        }
    }
    return xstatus;
}
#endif /* FEATURE_PPVR_SUPPORT */

/* callback function registered for event APPMGR_EV_APPLICATION_MULTI_DELETION.
Clear the multi event deletion counter as the event context has changed */
static STATUS APPEngineMultiEventDeleteHandler(_in_ ULONG event, _in_ void* payload)
{
    f_event_deletion_count_in_one_context = 0;
    return OK;
}

#ifdef FEATURE_AMS
static void LogAmsVodBookingEvent(_in_ ULONG xtv_prog_id, _in_ ULONG classification_id,_in_ ULONG offer_id)
{
    STATUS          status = ERROR;
    AMS_DATA_BUCKET ams_data = {{0}};

    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_VOD_BOOKING;
    ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
    ams_data.data_set.vod_booking_data.xtv_program_id = xtv_prog_id;
    ams_data.data_set.vod_booking_data.classification_id = classification_id;
    ams_data.data_set.vod_booking_data.offer_id = offer_id;

    status = ENGAPIAMSDataMakePayloadAndLog(&ams_data);
    EPGE_DBG(("LogAmsVodBookingEvent: ENGAPIAMSDataMakePayloadAndLog status[%d] "
        "xtv_program_id[%d] classification_id[%d]", status,
        ams_data.data_set.vod_booking_data.xtv_program_id,
        ams_data.data_set.vod_booking_data.classification_id));
}
#endif /* FEATURE_AMS */

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT

XSTATUS ENGAPIXtvEimGetXTVEventServiceInfoFromMgw( _in_ LOCATOR *event_locator, _in_ ULONG userdata)
{
    XSTATUS                 xstatus = XSTATUS_ASYNCHRONOUS;
    UBYTE                   mgw_ip_address[MAX_IP_ADDR_LEN] = {0};
    MEDIASERVER_SETTINGS    media_server_settings = {0};
    USHORT                  mgw_port_no = 0;
    char                    url[XTV_EVT_SERVICE_INFO_URL_MAX_LEN]={0};
    VWSC_SERVER_t           *server = NULL;

    if(OK == ENGAPIMGWClientGetCurrentMgwInfo(&media_server_settings,mgw_ip_address,MAX_IP_ADDR_LEN,&mgw_port_no))
    {
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventServiceInfoFromMgw : mgw_ip_address %s", mgw_ip_address));

        server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);

        sprintf((char*)url,"%s://%s:%u%s%lu",server->scheme
                                            ,mgw_ip_address
                                            ,server->portnum
                                            ,XTV_EVT_SERVICE_INFO_URL_STR
                                            ,event_locator->loc.xtv_prog_id);

        EPGE_DBG (("ENGAPIXtvEimGetXTVEventServiceInfoFromMgw : HTTPCLIENT_SendAsyncRequest URL <%s>", url));

        if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                            HttpAsyncNotificationCBForXTVEventServiceInfo,
                                            HttpWriteCBForXTVEventServiceInfo,
                                            HttpHeaderCBForXTVEventServiceInfo,
                                            APPENG_HTTP_REQUEST_METHOD_GET,
                                            userdata, NULL, 0U, NULL))
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimGetXTVEventServiceInfoFromMgw : Sending http request failed"));
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            f_xtv_evt_service_info.xprog_id = event_locator->loc.xtv_prog_id;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIXtvEimGetXTVEventServiceInfoFromMgw : failed to get Media Gateway info"));
        xstatus = XSTATUS_ERROR;
    }
    return xstatus;
}

static void HttpAsyncNotificationCBForXTVEventServiceInfo( HTTP_API_Handle_t *session_handle,
                                                                    HTTP_API_ASYNC_Event_t event,
                                                                    SYSTEM_STATUS status,
                                                                    void *userData )
{
    EPGE_DBG(("HttpAsyncNotificationCBForXTVEventServiceInfo is called event [%d] status[%x]", event, status));

    if(userData)
    {
        APIFree(userData); /* Free the memory incase it's not freed */
    }

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
    }
    return;
}

static size_t HttpWriteCBForXTVEventServiceInfo(char *buffer, size_t size, size_t nmemb, void *userData)
{
    uint32_t            length = size * nmemb;
    uint32_t            alloc_size;
    uint32_t            buffer_len = 0;
    char                *buffer_local = NULL;

    EPGE_DBG(("HttpWriteCBForXTVEventServiceInfo Length=%d", length));

    alloc_size = length + 1u;
    buffer_local = (char*)APIMalloc((uint32_t)alloc_size );
    if(buffer_local)
    {
        memcpy( &(buffer_local[buffer_len]), buffer, length );
        buffer_len += ((int)length);
        buffer_local[buffer_len] = 0;
        ParseJsonAndExtractXTVEventServiceInfo(buffer_local, userData);
    }
    else
    {
        EPGE_ERROR_DBG(("HttpWriteCBForXTVEventServiceInfo : Memory allocation failed Alloc Size=%d", alloc_size));
        buffer_len = 0;
        length = 0u;
    }

    if(userData)
    {
        APIFree(userData);
    }

    if (buffer_local)
    {
        APIFree(buffer_local);
    }

    return length;
}

static size_t HttpHeaderCBForXTVEventServiceInfo(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static XSTATUS ParseJsonAndExtractXTVEventServiceInfo(void *json_buffer, void *userData)
{
    XSTATUS                     xstatus = XSTATUS_OK;
    SYSTEMUTIL_JSON_Item        json_item = NULL;
    SYSTEMUTIL_JSON_Item        json_root = NULL;
    SYSTEMUTIL_CTX_Context      ctx;
    char                        temp_str[XTV_EVT_SERVICE_INFO_ITEM_MAX_LEN] = {0};
    ULONG                       payload = (ULONG)userData;

    do
    {
        if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)json_buffer)))
        {
            EPGE_ERROR_DBG(("ParseJsonAndExtractXTVEventServiceInfo : VWSS_UTIL_InitSystemUtilJson failed"));
            xstatus = XSTATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(json_root,XTV_EVT_JSON_FIELD_CHANNEL, (void *)&json_item)))
        {
            EPGE_ERROR_DBG(("ParseJsonAndExtractXTVEventServiceInfo : get channel failed"));
            xstatus = XSTATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(json_item,XTV_EVT_JSON_FIELD_LOGICALCHANNELNUMBER,
                                                                (void *)temp_str)))
        {
            EPGE_ERROR_DBG(("ParseJsonAndExtractXTVEventServiceInfo : get logicalChannelNumber failed "));
            xstatus = XSTATUS_ERROR;
            break;
        }

        sscanf(temp_str,"%hu", (unsigned int *)&f_xtv_evt_service_info.service_info.pseudo_ch);

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(json_item,XTV_EVT_JSON_FIELD_ID, (void *)temp_str)))
        {
            EPGE_ERROR_DBG(("ParseJsonAndExtractXTVEventServiceInfo : get channel id failed "));
            xstatus = XSTATUS_ERROR;
            break;
        }
        sscanf(temp_str,"dvb://%hx.%hx.%hx",&f_xtv_evt_service_info.service_info.serv_ref.original_network_id,
                                         &f_xtv_evt_service_info.service_info.serv_ref.transport_stream_id,
                                         &f_xtv_evt_service_info.service_info.serv_ref.service_id);
    }while(0);

    EPGE_DBG(("ParseJsonAndExtractXTVEventServiceInfo service id %d pseudo ch %d",
                                            f_xtv_evt_service_info.service_info.serv_ref.service_id,
                                            f_xtv_evt_service_info.service_info.pseudo_ch));

    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    APISendSelfEvent(AP_EV_MISC_IPC_XTV_EVENT_METADATA_EVENT,(void *)&payload,sizeof(payload));

    return xstatus;
}
#endif

XSTATUS ENGAPIGetEventIDFromXTVProgID(_in_ LOCATOR *xtv_locator, _out_ USHORT *event_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIGetEventIDFromXTVProgID "));

    xstatus = LPS_API_GetEventIdFromProgId((xtv_locator->loc).xtv_prog_id, event_id);
    EPGE_DBG(("ENGAPIGetEventIDFromXTVProgID return :, event_id[%d], status [%d]", *event_id, xstatus));
    EPGE_EXIT_DBG((" ENGAPIGetEventIDFromXTVProgID "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}
