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
*  File Name           :  DP_DVBEIM.c                                         *
*  Author              :  Sharda B and D. G. Patel                            *
*  Originated          :  23-Nov-2013                                         *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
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

#include "apitype.h"
#include "apisvm.h"
#include "apicdb.h"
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
#include "service_common.h"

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

#include "sqlite3.h"
#include "system_common.h"
#include "dp_api.h"
#include "dpa_native.h"
#include "dp_internal.h"
#include "system_common.h"
#include "db_client_api.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "pne_log.h"
#include "pkn_query.h"
#include "crcommon.h"
#include "dvbeim_api.h"
#include "enqutils.h"
#include "systemstring.h"
#include "gsa.h"
#include "gs_common.h"
#include "globalsearch.h"
#ifdef IP_CMDC_SI_CLIENT
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "cal_common.h"
#include "cal_event.h"
#endif
#if 0
#define PNE_LOG_PARAMS(_x_) printf ("\n dp_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_ERROR(_x_) printf ("\n dp_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO1(_x_) printf ("\n dp_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO2(_x_) printf ("\n dp_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#define PNE_LOG_INFO3(_x_) printf ("\n dp_dvbeim.c Line[%d]",__LINE__), printf _x_; printf("\n");
#endif

UBYTE g_dvbeim_ext_evt_desc[MAX_DVB_EX_EVENT_INFO_LEN_INC_NULL] = {0};

DIAG_LOG_uiSegmentId_t g_pne_logging_id;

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

#define MAX_EVENT_LOCATOR_STORED               (2)

typedef enum _EVENT_GRID_TYPE_
{
    EVENT_GRID_TYPE_DVB_NORMAL  = 0,
    EVENT_GRID_TYPE_DVB_REF     = 1,
    EVENT_GRID_TYPE_DVB_TS      = 2
} EVENT_GRID_TYPE;

typedef enum _GRID_MERGE_TYPE_
{
    MERGE_TYPE_EVENT_REF_NONE       = 0,
    MERGE_TYPE_EVENT_REF_BASED      = 1,
    MERGE_TYPE_EVENT_OVERLAP_BASED  = 2,
    MERGE_TYPE_EMPTY_SCHEDULE       = 3
} GRID_MERGE_TYPE;

typedef struct _EVENT_GRID_
{
    EVENT_GRID_TYPE     evt_grid_type;
    LOCATOR             evt_grid_serv_loc;
    DVB_EVENT_FILTER    evt_grid_filter;
    SCHEDULE_EVENT *    evt_grid;
    USHORT              evt_num_in_grid_list;
} EVENT_GRID;

typedef struct _EVENT_LIST_
{
    LOCATOR             evt_svc_loc;
    DVB_EVENT_FILTER    evt_list_filter;
    DVB_EVENT_LIST      evt_list;
    BOOLEAN             valid_evt_list;
} EVENT_LIST;

typedef union _EVENT_GRID_CACHE_
{
    GRID_EVENT_INFO         evt_grid[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    GENRE_SCH_GRID_EVENT    evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    NVOD_GENRE_REF_EVENT    nvod_evt_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
    NVOD_TIME_SHIFT_EVENT   nvod_ts_grid_item[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
} EVENT_GRID_CACHE;

typedef struct _DVB_CURRENT_EVENT_
{
    DVB_EVENT_REF   event_ref;
    BOOLEAN         is_valid;
} DVB_CURRENT_EVENT;

typedef struct _GRID_CACHE_DATA_
{
    BOOLEAN             same_request;
    GRID_WINDOW_RESP    grid_window_resp;
} GRID_CACHE_DATA;

#ifdef EVENT_CACHE_SUPPORTED

typedef struct _GRID_CACHE_
{
    LOCATOR             svc_loc;
    SCHEDULE_EVENT *    event_grid_cache;
} GRID_CACHE;

typedef struct _WINDOW_EVENT_LIST_
{
    GRID_CACHE  grid_cache_list[MAX_GRID_ROW];
    USHORT      grid_cache_index;
} WINDOW_EVENT_LIST;

static WINDOW_EVENT_LIST f_window_event_list = {{{{0}}},0};

#endif /* EVENT_CACHE_SUPPORTED */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

#define MAX_GRID_QUERY_SUPPORTED     5

/* Array holds the EPG service list query info which is part GRDI SI Event data query */
static GRID_QUERY f_grid_query_array[MAX_GRID_QUERY_SUPPORTED];

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

typedef struct _EV_PROPERTY_
{
    EVENT_PROPERTY_SERVICE  service_list[MAX_META_DATA_SUPPORTED_SERVICE];
    EVENT_PROPERTY_LIST     event_list[MAX_META_DATA_SUPPORTED_EVENT];
    EVENT_PROPERTY          event_property_list[MAX_META_DATA_SUPPORTED_EVENT * MAX_META_DATA_SUPPORTED_EVENT_PROPRETY];
    EVENT_STRING_PROPERTY   event_str_property[MAX_META_DATA_SUPPORTED_EVENT];
    UBYTE                   event_synopsis[ENG_MAX_SYNOPSIS_LEN];
} EV_PROPERTY;

typedef struct _SI_METADATA_EVENT_RESPONSE_PL_
{
    EVENT_PROPERTY_RESPONSE     response;
    ULONG                       request_handle;
} SI_METADATA_EVENT_RESPONSE_PL;

#define ILLEGAL_SERIES_ID       (0)
#define PRESENT_FOLLOWING       (2)

/*******local variables*******/

/* It holds the current service list table entry */
static DVB_EVENT_REF    f_evt_ref_list[SYSTEM_MAX_NUM_DVB_EVENT_CACHE / MAX_GRID_ROW];
static EVENT_GRID_CACHE f_evt_grid_cache;
static EVENT_LIST       f_evt_list;
static EVENT_GRID       f_evt_grid = {EVENT_GRID_TYPE_DVB_NORMAL,{0}};

#if (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
/*OD Grid list, When inband eventDB fails */
static GRID_EVENT_INFO  f_od_event_list[SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW];
static UBYTE            f_od_event_title[EPGE_MAX_TITLE_LENGTH];
static UBYTE            f_od_event_synposis[EPGE_MAX_SYNOPSIS_LENGTH];
static CRID_INFO        f_od_event_crid_info[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
#endif

/****************** Windowing API ******************/

static GRID_SERVICE_INFO    f_ext_evt_grid[EPGE_MAX_GRID_SERVICES];
static GRID_CACHE_DATA      f_grid_cache_data = {FALSE, {0}};
static UBYTE                f_event_title[EPGE_MAX_TITLE_LENGTH];
static UBYTE                f_event_synposis[EPGE_MAX_SYNOPSIS_LENGTH];
static CRID_INFO            f_event_crid_info[SYSTEM_MAX_NUM_DVB_EVENT_CACHE];
static EVENT_PROPERTY       f_event_property[SYSTEM_MAX_NUM_DVB_EVENT_CACHE * EPGE_MAX_EVENT_PROPERTY] =
                                {{(EVENT_PROPERTY_TYPE)0,{0}}};

/*************************************************/

static DVB_CURRENT_EVENT f_current_event_ref;

/***************static variable for Event property response*****/
static EV_PROPERTY                          f_ev_property;
static SI_METADATA_EVENT_RESPONSE_PL        f_si_md_evt_response;
static MetadataEventPropertyClbkHandler     f_notify_si_md_response;

#ifdef FEATURE_EVENT_REPEAT_INFO
static DVB_EVENT_REPEAT_INFO_LIST f_event_repeat_info_list;
#endif /* FEATURE_EVENT_REPEAT_INFO */

/* These static variables are moved to file level from the function level, as
 * these values should be reset while changing the box language. By resetting the
 * locator, This will avoid the junk value cache after the box language change.
 */
static LOCATOR  f_pf_name_event_locator         = {0};
static LOCATOR  f_pf_desc_event_locator         = {0};
static LOCATOR  f_ext_evt_info_event_locator    = {0};
static LOCATOR  f_evt_info_event_locator        = {0};

static STATUS getCurrentEventReference(
                        _in_    SERVICE_REF *   serv_ref,
                        _out_   DVB_EVENT_REF * event_ref);

static STATUS initializeEventInfoForGrid(void);

static STATUS createEventList(_in_out_ EVENT_LIST *evt_list);

#if (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
static STATUS createEventListOOB(_in_out_ EVENT_LIST *evt_list);
#endif

static BOOLEAN isValidEventList(_in_ EVENT_LIST *event_list);

static BOOLEAN isEqualEventListFilter(
                    _in_ DVB_EVENT_FILTER * filter_1,
                    _in_ DVB_EVENT_FILTER * filter_2);

static void initializeEventList(
                    _in_out_    EVENT_LIST *        event_list,
                    _in_        LOCATOR *           serv_loc,
                    _in_        DVB_EVENT_FILTER *  evt_filter,
                    _in_        DVB_EVENT_REF       evt_ref_list[]);

static STATUS initGridWindowForCore(
                    _in_out_    GRID_SERVICE_INFO *             event_grid,
                    _in_        GRID_SI_QUERY_REQUEST_FILTER *  request_filter,
                    _out_       GRID_WINDOW_RESP **             grid_window_resp);

static void destroyEventList(_in_out_ EVENT_LIST *evt_list);
#if 0
static STATUS getEitPfEventFromCore(
                    _in_out_    EVENT_GRID *    evt_grid,
                    _in_out_    USHORT *        num_element,
                    _in_        ULONG           start_time);
#endif

static STATUS filterEventGridList(
                    _in_out_    EVENT_LIST *    evt_list,
                    _in_out_    EVENT_GRID *    evt_grid,
                    _in_        USHORT          grid_start_index,
                    _in_out_    USHORT *        num_element);
static STATUS populateGridSIDataListCache(
                    _in_        ULONG               tag,
                    _in_        GRID_WINDOW_RESP *  grid_resp,
                    _out_       DVB_EVENT_LIST *    dvb_event_list,
                    _in_out_    USHORT *            retrive_services);
static void populateDVBEventRefFromServiceRef(
                    _in_    SERVICE_REF *   srv_ref,
                    _out_   DVB_EVENT_REF * evt_ref);

#ifdef FEATURE_EXT_EVENT_INFO
static STATUS getExtendedEventDescription(
                    _in_        LOCATOR *   evt_loc,
                    _in_        UBYTE *     event_ext_descr,
                    _in_out_    USHORT *    size,
                    _in_        ULONG       evt_start_time);
#endif /* FEATURE_EXT_EVENT_INFO */

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS createEventRepeatInfoListCache(LOCATOR *evtLoc);
#endif /* FEATURE_EVENT_REPEAT_INFO */

#ifdef EVENT_CACHE_SUPPORTED
static void initializeEventCache(
                    SCHEDULE_EVENT **   p_evt_grid_cache,
                    USHORT              grid_index);

static STATUS getEventNameFromCache(
                    _in_        LOCATOR *               evt_loc,
                    _in_out_    EXTENDED_EVENT_INFO *   evt_ext_info);

static void clearCacheForSameRequest(_in_ LOCATOR *svc_loc);

static STATUS searchEventInfoInCache(
                    _in_    LOCATOR *               event_loc,
                    _out_   GENRE_SCH_GRID_EVENT ** genre_sch_grid_event);

static STATUS searchEventListInCache(
                    _in_    LOCATOR *           svc_loc,
                    _out_   SCHEDULE_EVENT **   event_grid_cache);
#endif /* EVENT_CACHE_SUPPORTED */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS setGridQueryData(
                    _in_    ULONG                           grid_resp,
                    _in_    GRID_SI_QUERY_REQUEST_FILTER *  request_filter);

static STATUS resetGridQueryData(
                    _in_    ULONG   grid_resp,
                    _in_    UBYTE   reset_mask);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static void initEventMetaDataResponse(
                    _in_    SERVICE_REF *           serv_ref ,
                    _in_    EVENT_PROPERTY_TYPE *   prop_list);

static STATUS processEventMetaDataPayload(_in_ void* payload);

static void metaDataEventPropertyClbk(
                    STATUS  request_status,
                    ULONG   request_handle);

static void setEventMetaDataRequestParams(
                    _in_    EVENT_METADATA_REQUEST_INFO *   event_md_req_info,
                    _out_   EVENT_PROPERTY_REQUEST *        evt_property);

static STATUS getEPGServiceInfoFromEventLocator(
                   _in_     LOCATOR *           event_loc,
                   _out_    EPG_SERVICE_INFO *  epg_serv_info);

static STATUS handleIPService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    ULONG *                         req_handle,
                    _in_    SERVICE_REF *                   serv_ref);

static STATUS handleSatelliteService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    SERVICE_REF *                   serv_ref,
                    _in_    ULONG *                         req_handle);

static STATUS handleHybridService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    LOCATOR *                       serv_loc,
                    _in_    EPG_SERVICE_INFO                epg_serv_info,
                    _out_   ULONG *                         req_handle);

#ifdef FEATURE_PPVR_SUPPORT
#ifdef PPVR_SERIES_SUPPORTED
static void FillCridResult(
            _in_ sqlite3_stmt *stmt,
            _in_ sqlite3_int64 serv_triplet,
            _out_ CR_EVENT_DATA *cr_event_data);

static void FillPushResult(
            _in_ sqlite3_stmt *stmt,
            _in_ sqlite3_int64 serv_triplet,
            _out_ CR_PUSH_EVENT_DATA *cr_push_event_data);

static void FillCridPushFilter(
            _in_ INPUT_GROUP_INFO_BY_CRID *info_by_crid,
            _out_ PKN_STATEMENT_TYPE *stmt_type,
            _out_ PKN_CRID_EVENTS_FILTER *pkn_crid_events_filter);

static STATUS GetGroupInformation(
    _in_   INPUT_GROUP_INFO_BY_CRID_TYPE type,
    _in_   PKN_STATEMENT_TYPE stmt_type,
    _out_  PKN_CRID_EVENTS_FILTER *pkn_crid_events_filter,
    _out_  CR_EVENT_DATA_OUTPUT *output);

static void StepIntoCridEventResults(_in_ sqlite3_stmt *stmt,
    _in_ INPUT_GROUP_INFO_BY_CRID_TYPE type,
    _out_  CR_EVENT_DATA_OUTPUT *output);
#endif
#endif /* FEATURE_PPVR_SUPPORT */

STATUS GetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size,
            _in_        PKN_EVENT_COL_INDEX col_index);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Method tells whether currently IP front end is supported or not.*/
#if 0
static BOOLEAN isIPFrontEndSupported(void);
#endif
#endif /* FEATURE_HYBRID_SERVICE_LIST */

void getDBDayForGrid(ULONG start_time_in_utc, ULONG end_time_in_utc, int *start_db_day, int * end_db_day);

/**********************External Functions Exposed**************************/

/* Return the Event cache list */
/* Note : API will Create the event cache list if required */
STATUS ENGAPIDvbEimGetEventListCache(
            _in_    LOCATOR *           serv_loc,
            _in_    DVB_EVENT_FILTER *  evt_filter,
            _out_   DVB_EVENT_LIST *    evt_list)
{
    STATUS              status              = OK;
    BOOLEAN             is_valid            = FALSE;
    BOOLEAN             is_equal            = FALSE;
    BOOLEAN             is_eit_access_allowed = TRUE;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventListCache");
    PNE_LOG_FN_ENTRY();

    is_valid = isValidEventList(&f_evt_list);
    if(is_valid == TRUE)
    {
        ENGAPIAppBaseEqualLocator(&(f_evt_list.evt_svc_loc), serv_loc, &is_equal);
        if(is_equal == TRUE)
        {
            is_equal = isEqualEventListFilter(&(f_evt_list.evt_list_filter), evt_filter);
        }
    }
    if (is_equal == FALSE)
    {
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
        PNE_LOG_INFO1(("ENGAPIDvbEimGetEventListCache  EITSCHSCANSTORE_IsEITAccessAllowed retun is_eit_access_allowed = %d",is_eit_access_allowed));
#endif
        /*ULive01121269 - The flag "is_eit_access_allowed" is checked only if
          the event list is not created.Retuns error if creation failed*/
        if (is_eit_access_allowed == TRUE)
        {

            initializeEventList(&f_evt_list, serv_loc, evt_filter, f_evt_ref_list);
            status = createEventList(&f_evt_list);
#if (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
            if((serv_loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI) && (status != OK))
            {
                status = createEventListOOB(&f_evt_list);
            }
#endif
            PNE_LOG_INFO1(("ENGAPIDvbEimGetEventListCache:createEventList returns [%d]",status));
        }
        else
        {
            PNE_LOG_ERROR(("ENGAPIDvbEimGetEventListCache:is_eit_access_allowed is FALSE and list can not be created"));
            status = ERROR;
        }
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

    destroyEventList(&f_evt_list);

    PNE_LOG_FN_EXIT(OK);

    return OK;
}

STATUS ENGAPIDvbEimGetEventName(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_name,
            _in_out_    USHORT *    size)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              title = NULL;
    uint32_t            title_len = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventName");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == evt_name) || (NULL == size))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, evt_name: 0x%08X, size: 0x%08X",
            evt_loc, evt_name, size));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        title = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if(title != NULL)
        {
            title_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
            memset((char*)evt_name, '\0', *size);
            memcpy((char *)evt_name, title, ((title_len >= (*size)) ? (*size - 1): title_len));

            PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d event_name: [%s]",
                evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
                evt_name));

            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetContentID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     contentID,
            _in_out_    USHORT *    size)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              content_ID = NULL;
    USHORT              content_ID_len = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetContentID");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == contentID) || (NULL == size))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, contentID: 0x%08X, size: 0x%08X",
            evt_loc, contentID, size));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        content_ID = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_CONTENT_ID);
        if(content_ID != NULL)
        {
            APIStrLen((const UBYTE *)content_ID,&content_ID_len);
            if(content_ID_len <= *size)
            {
                /* Update content ID size, if the length is lesser than the passed value*/
                *size = content_ID_len;
                strncpy((char *)contentID, content_ID, *size);
                PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d contentID: [%s]",
                    evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                    evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
                    contentID));

                status = OK;
            }
            else
            {
                PNE_LOG_ERROR(("Length of the content ID from event db[%d] is greater than max size[%d]",
                    content_ID_len, *size));
                status = ERROR;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetInstanceID(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     instanceID,
            _in_out_    USHORT *    size)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              instance_ID = NULL;
    USHORT              instance_ID_len = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetInstanceID");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == instanceID) || (NULL == size))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, instanceID: 0x%08X, size: 0x%08X",
            evt_loc, instanceID, size));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        instance_ID = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_INSTANCE_ID);
        if(instance_ID != NULL)
        {
            APIStrLen((const UBYTE *)instance_ID,&instance_ID_len);
            if(instance_ID_len <= *size)
            {
                /* Update content ID size, if the length is lesser than the passed value*/
                *size = instance_ID_len;
                strncpy((char *)instanceID, instance_ID, *size);
                instanceID[(*size) - 1]= '\0';

                PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d instanceID: [%s]",
                    evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                    evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
                    instanceID));
                status = OK;
            }
            else
            {
                PNE_LOG_ERROR(("Length of the content ID from event db[%d] is greater than max size[%d]",
                    instance_ID_len, *size));
                status = ERROR;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS GetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size,
            _in_        PKN_EVENT_COL_INDEX col_index)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              description     = NULL;
    uint32_t            description_len = 0;

    PNE_DECLARE_FUNCTION("GetEventDescription");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == evt_desc) || (NULL == size))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, evt_desc: 0x%08X, size: 0x%08X",
            evt_loc, evt_desc, size));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        description = (char *)sqlite3_column_text(stmt, col_index);
        if (NULL != description)
        {
            description_len = sqlite3_column_bytes(stmt, col_index);
            memset((char *)evt_desc, '\0', *size);
            memcpy((char *)evt_desc, description,
                   ((description_len >= (*size)) ? (*size - 1): description_len));

            PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d evt_desc: [%s]",
                evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
                evt_desc));

            status = OK;
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS DvbEimGetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size)
{
    return GetEventDescription(
            evt_loc,
            evt_desc,
            size,
            PKN_EVENT_COL_INDEX_SYNOPSIS);
}

STATUS DvbEimGetExtEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size)
{
#ifdef DVB_EXTENDED_INFO_SUPPORT
    return GetEventDescription(
            evt_loc,
            evt_desc,
            size,
            PKN_EVENT_COL_INDEX_EXT_SYNOPSIS);
#else
    return ILLEGAL_FEATURE;
#endif
}

STATUS ENGAPIDvbEimGetEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE *     evt_desc,
            _in_out_    USHORT *    size)
{
    return DvbEimGetEventDescription(
                evt_loc,
                evt_desc,
                size);
}

STATUS ENGAPIDvbEimGetEventInfo(
            _in_    LOCATOR *           evt_loc,
            _out_   SCHEDULE_EVENT *    sch_event_info)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == sch_event_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, sch_event_info: 0x%08X",
            evt_loc, sch_event_info));

       return status;
    }
    status = DVBEIM_GetSchGridEventInfo(evt_loc, &(sch_event_info->evt_grid_item));
#if (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
    if(status != OK)
    {
        /* Prevent CMDC query if the event is invalid(event_id=0) or dummy event(event_id=0xFFFF) */
        if((sch_event_info->evt_grid.event_id!=0)  && (sch_event_info->evt_grid.event_id!=0xFFFF))
        {
            status = Cal_GetSchGridEventInfoOOB(&(evt_loc->loc.evt_ref), &(sch_event_info->evt_grid_item));
        }
    }
#endif
    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimIsSeriesEvent(
                _in_    LOCATOR *   evt_loc,
                _out_   BOOLEAN *   is_series)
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
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventContent");
    PNE_LOG_FN_ENTRY();

    if ((si_data != NULL) && (content != NULL))
    {
        *content = *si_data & CONTENT_SI_CONTENT_DATA;
        status = OK;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

    /* Retrieve the Event information from core */
STATUS ENGAPIDvbEimGetEventSIFlags(
            _in_    UBYTE * si_data,
            _out_   UBYTE * si_flag_mask)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventSIFlags");
    PNE_LOG_FN_ENTRY();

    if((si_data != NULL) && (si_flag_mask != NULL))
    {
        *si_flag_mask = *si_data & CONTENT_SI_FLAG_DATA;
        *si_flag_mask = (*si_flag_mask >> 4);
        status = OK;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetEPGInfoBits(
                _in_    LOCATOR *   event_locator,
                _in_    UBYTE       num_bytes,
                _out_   UBYTE *     epg_info)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;

    /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetEPGInfoBits),
     * so please ensure changes in this function and corresponding static function calls
     * required in LPS or not
     */
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEPGInfoBits");
    PNE_LOG_FN_ENTRY();


    if ((NULL == event_locator) || (NULL == epg_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL event_locator: 0x%08X, epg_info: 0x%08X",
            event_locator, epg_info));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)event_locator,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        *epg_info = sqlite3_column_int(stmt,PKN_EVENT_COL_INDEX_EPG_INFO_BITS);

        status = OK;

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d *epg_info: [%d]",
            event_locator->loc.evt_ref.event_id, event_locator->loc.evt_ref.service_id,
            event_locator->loc.evt_ref.transport_stream_id, event_locator->loc.evt_ref.original_network_id,
            *epg_info));

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);

    return status;

}

/* Retrieve the Record Replay info bytes from CORE for the given Event. */
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(
                _in_    LOCATOR *   evt_loc,
                _out_   UBYTE *     rec_rep_info,
                _in_ UBYTE num_bytes)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    ULONG flags;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventRecordReplayInfo");
    PNE_LOG_FN_ENTRY();

    /* added to support 2byte parsing of xtv_record_replay_desc. EVODB suppport 1 byte parsing only*/
    num_bytes = num_bytes;
    if ((NULL == evt_loc) || (NULL == rec_rep_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, rec_rep_info: 0x%08X",
            evt_loc, rec_rep_info));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        flags = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_FLAGS);

        if (flags & (ULONG)BIT_EVENT_FLAGS_RECORD_REPLAY_DESC_AVAILABLE_MASK)
        {
            *rec_rep_info |= ( (flags >> BIT_EVENT_FLAGS_IS_RECORDABLE_SHIFT) & RECORD_CONTROL_MASK );

            if(flags &  BIT_EVENT_FLAGS_NPVR_AVAILABLE_MASK)
            {
                *rec_rep_info |= NPVR_CONTROL_MASK;
            }

            if(flags &  BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK)
            {
                *rec_rep_info |= RESTART_CONTROL_MASK;
            }

            PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d *rec_rep_info: [0x%x]",
                evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
                *rec_rep_info));
            status = OK;
        }
        else
        {
            PNE_LOG_INFO3(("Record replay descriptor not signalled for event_ref [%d.%d.%d.%d]",
                evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
                evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id ));
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* Get Current Live Event */
STATUS ENGAPIDvbEimGetCurrentEventInfo(_in_out_ LOCATOR* locator)
{
    STATUS              status          = ERROR;
    LOCATOR             srv_loc         = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetCurrentEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((f_current_event_ref.event_ref.original_network_id == locator->loc.srv_ref.original_network_id) &&
        (f_current_event_ref.event_ref.service_id == locator->loc.srv_ref.service_id) &&
        (f_current_event_ref.event_ref.transport_stream_id == locator->loc.srv_ref.transport_stream_id)  &&
        (f_current_event_ref.is_valid   == TRUE) )
    {
        /* Get the event info from the cache (f_current_event_ref) */
        locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
        locator->loc.evt_ref = f_current_event_ref.event_ref;
        status = OK;
        PNE_LOG_INFO1(("ENGAPIDvbEimGetCurrentEventInfo: Current event id = %d, current service id= %d",
            f_current_event_ref.event_ref.event_id,f_current_event_ref.event_ref.service_id));
    }
    else
    {
        PNE_LOG(("ENGAPIDvbEimGetCurrentEventInfo: cache data is not valid"));
        srv_loc.loc.srv_ref.service_id             = locator->loc.srv_ref.service_id;
        srv_loc.loc.srv_ref.transport_stream_id    = locator->loc.srv_ref.transport_stream_id;
        srv_loc.loc.srv_ref.original_network_id    = locator->loc.srv_ref.original_network_id;

        /* Cache data is not valid so query for it */
        status = DVBEIM_GetCurrentEventLocator(&srv_loc,locator);

        PNE_LOG_INFO1(("ENGAPIDvbEimGetCurrentEventInfo: status = %d, Current event id = %d, current service id= %d",
            status, locator->loc.evt_ref.event_id,locator->loc.evt_ref.service_id));
    }

    PNE_LOG_FN_EXIT(status);

    return status;
}


STATUS ENGAPIDvbEimGetDVBEitPFInfo(
                _in_        LOCATOR *           evt_loc,
                _in_out_    SCHEDULE_EVENT *    evt_info)
{
    STATUS              status                  = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetDVBEitPFInfo");
    PNE_LOG_FN_ENTRY();

    status = ENGAPIDvbEimGetEventInfo(evt_loc, evt_info);

    PNE_LOG_FN_EXIT(status);

    return status;
}


STATUS ENGAPIDvbEimSendGridSIQueryRequest(
                        _in_    GRID_SI_QUERY_REQUEST_FILTER    *request_filter,
                        _out_   SI_QUERY_RESPONSE               *query_resp
                        )
{
    ULONG               request_hndl = 0U;
    STATUS              ret_status = ERROR;
    GS_STATUS           gs_status = GS_STATUS_NOT_OK;
    GRID_WINDOW_RESP    *grid_resp = NULL;
    USHORT              resp_status = OK;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimSendGridSIQueryRequest");
    PNE_LOG_FN_ENTRY();

    if((NULL != request_filter) &&
       (NULL != query_resp)
      )
    {
        memset(f_ext_evt_grid,
               0x00,
               (sizeof(GRID_SERVICE_INFO) * EPGE_MAX_GRID_SERVICES)
              );

        ret_status = initGridWindowForCore(f_ext_evt_grid,
                                           request_filter,
                                           &grid_resp
                                          );
        if(OK == ret_status)
        {
            gs_status = ENGAPIGlobalSearchSendGridWindowRequest(request_filter,
                                                  query_resp,
                                                  &request_hndl,
                                                  &resp_status);
            if(GS_STATUS_OK == gs_status)
            {
                query_resp->resp_status = resp_status;
                query_resp->resp_tag = request_hndl;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                setGridQueryData(request_hndl, request_filter);
#endif
            }
            else
            {
                ret_status = ERROR;
                PNE_LOG_ERROR(("ENGAPIGlobalSearchSendGridWindowRequest failed"));
            }
        }
    }
    else
    {
        PNE_LOG_ERROR(("Invalid params passed, request_filter = 0x%X, query_resp = 0x%X",
                       request_filter, query_resp));
    }

    PNE_LOG_FN_EXIT(ret_status);
    return ret_status;
}


STATUS ENGAPIDvbEimCreateGridSiDataListCache(
                                _in_        ULONG            tag,
                                _out_       DVB_EVENT_LIST  *dvb_event_list,
                                _in_out_    USHORT          *retrive_services
                               )
{
    STATUS              ret_status = ERROR;
    GS_STATUS           gs_status = GS_STATUS_NOT_OK;
    GRID_WINDOW_RESP    *grid_resp = NULL;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimCreateGridSiDataListCache");
    PNE_LOG_FN_ENTRY();

    if((NULL != dvb_event_list) &&
       (NULL != retrive_services)
      )
    {
        ret_status = OK;
        grid_resp = &(f_grid_cache_data.grid_window_resp);

        if((0 != tag) &&
           (FALSE == f_grid_cache_data.same_request)
          )
        {
            initializeEventInfoForGrid();
            gs_status = ENGAPIGlobalSearchGetGridWindowEvents(tag,
                                                              grid_resp
                                                             );
            if(GS_STATUS_NOT_OK == gs_status)
            {
                ret_status = ERROR;
                PNE_LOG_ERROR(("ENGAPIGlobalSearchGetGridWindowEvents failed"));
            }
        }

        if(OK == ret_status)
        {
            ret_status = populateGridSIDataListCache(tag,
                                                 grid_resp,
                                                 dvb_event_list,
                                                 retrive_services
                                                );
            f_grid_cache_data.same_request = TRUE;
        }
    }

    PNE_LOG_FN_EXIT(ret_status);
    return ret_status;
}


STATUS ENGAPIDvbEimDestroyGridSiDataListCache(_in_ ULONG tag)
{
    STATUS      ret_status = ERROR;
    GS_STATUS   gs_status = GS_STATUS_NOT_OK;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimDestroyGridSiDataListCache");
    PNE_LOG_FN_ENTRY();

    f_grid_cache_data.same_request = FALSE;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    /* As destroying specific Grid si data list cache, so reset should be done specifically. */
    resetGridQueryData( tag, CANCEL_SPECIFIED_REQ );
#endif

    gs_status = ENGAPIGlobalSearchDestroyGridWindowRequest(tag);
    if(GS_STATUS_OK == gs_status)
    {
        ret_status = OK;
    }

    PNE_LOG_FN_EXIT(ret_status);
    return ret_status;
}


STATUS ENGAPIDvbEimCancelGridSiQuery(
            _in_    SI_QUERY_TYPE   siquery_type,
            _in_    ULONG           req_tag)
{
    STATUS      ret_status = ERROR;
    UBYTE       flag = CANCEL_ALL_REQ;
    BOOLEAN     is_eit_access_allowed = TRUE;
    GS_STATUS   gs_status = GS_STATUS_NOT_OK;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimCancelGridSiQuery");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimCancelGridSiQuery: Request Tag: %u", req_tag));

    /* When tag = 0, it is interpreted as a CANCEL_ALL_REQ request otherwise CANCEL_SPECIFIED_REQ request. */
    flag = (req_tag != 0) ? CANCEL_SPECIFIED_REQ : CANCEL_ALL_REQ;
    PNE_LOG_PARAMS(("ENGAPIDvbEimCancelGridSiQuery: flag: %d", flag));

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = EITSCHSCANSTORE_IsEITAccessAllowed();
#endif
    if (is_eit_access_allowed == TRUE)
    {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        resetGridQueryData( req_tag, flag );
#endif

        gs_status = ENGAPIGlobalSearchDestroyGridWindowRequest(req_tag);
        if(GS_STATUS_OK == gs_status)
        {
            ret_status = OK;
        }
    }

    PNE_LOG_FN_EXIT(ret_status);
    return ret_status;
}


STATUS ENAPIDvbEimSendMetaDataRequest(
                _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                _out_   ULONG *                         req_handle)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    PNE_DECLARE_FUNCTION("ENAPIDvbEimSendMetaDataRequest");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENAPIDvbEimSendMetaDataRequest req_handle =%u",f_si_md_evt_response.request_handle));

    if ((metadata_event_request != NULL) && (req_handle != NULL))
    {
        if (f_si_md_evt_response.request_handle == INVALID_REQUEST_HANDLE)
        {
            status = getEPGServiceInfoFromEventLocator(&(metadata_event_request->locator),
                 &epg_serv_info);
            if (status == OK)
            {
                switch (epg_serv_info.hybrid_serv_info.delivery_type_mask)
                {
                    case HYBRID_SERVICE:
                        status = handleHybridService(metadata_event_request,
                                        &(epg_serv_info.serv_locator), epg_serv_info, req_handle);
                        break;
                    case SERVICE_DELIVERY_TYPE_SAT:
                        status = handleSatelliteService(metadata_event_request,
                         &(epg_serv_info.serv_locator.loc.srv_ref),req_handle);
                        if (status != OK)
                        {
                            f_si_md_evt_response.request_handle = *req_handle = ENGINE_REQUEST_HANDLE;
                            metaDataEventPropertyClbk(status, *req_handle);
                            status = OK;
                        }
                        break;
                    case SERVICE_DELIVERY_TYPE_IP:
                    case SERVICE_DELIVERY_TYPE_IP_EX:
                        status = handleIPService(metadata_event_request,req_handle,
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
            PNE_LOG_WARN((" ENAPIDvbEimSendMetaDataRequest: MAX no of requests reached!!!"));
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimCancelMetaDataRequest( _in_ ULONG request_handle)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimCancelMetaDataRequest");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("ENGAPIDvbEimCancelMetaDataRequest: request_handle: %u",request_handle));

    if ((f_si_md_evt_response.request_handle != INVALID_REQUEST_HANDLE) &&
        (f_si_md_evt_response.request_handle == request_handle) &&
        (f_si_md_evt_response.request_handle != ENGINE_REQUEST_HANDLE))
    {
        status = APICancelEventPropertyRequest(request_handle);
    }
    f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;

    PNE_LOG_FN_EXIT(status);

    return status;
}

void ENGAPIDvbEimRegisterMetaDataResponseListener(
        _in_ MetadataEventPropertyClbkHandler request_handler)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimRegisterMetaDataResponseListener");
    PNE_LOG_FN_ENTRY();
    PNE_LOG_PARAMS(("ENGAPIDvbEimRegisterMetaDataResponseListener: registered"
        " handler [%x]", request_handler));
    f_notify_si_md_response = request_handler;

}

STATUS ENGAPIDvbEimGetEventProperties(
            _in_        LOCATOR *           loc,
            _in_out_    EVENT_PROPERTY *    event_property,
            _in_out_    UBYTE *             num_properties)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    ULONG flags;
    UBYTE i = 0;
    UBYTE num_properties_found =0 ;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetEventProperties");
    PNE_LOG_FN_ENTRY();

    if ((NULL == loc) || (NULL == event_property) || (NULL == num_properties)|| (0 == *num_properties))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL loc: 0x%08X, event_property: 0x%08X, num_properties: 0x%08X ",
            loc, event_property, num_properties));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        flags = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_FLAGS);

        for(i=0; i < *num_properties; i++)
        {
            if(event_property[i].type == CATCH_UP_AVAILABILITY)
            {
                num_properties_found++;

                if(flags & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK)
                {
                    event_property[i].property_val.bool_val = TRUE;
                }
                else
                {
                    event_property[i].property_val.bool_val = FALSE;
                }
                status = OK;
            }
            else
            {
                PNE_LOG_ERROR((" Prperty type [0x%X] is not supported ",
                            event_property[i].type));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
        *num_properties = num_properties_found;
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);

    return status;
}

STATUS ENGAPIDvbEimGetLinkedEventLocator(_in_ LOCATOR *evt_loc, _out_ LOCATOR *linked_locator)
{
    STATUS                      status      = ERROR;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    LOCATOR_CREATION_PARAM      param       = {{0}};
    CRID_INFO                   crid_info   = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetLinkedEventLocator");
    PNE_LOG_FN_ENTRY();

    if (OK == DVBEIM_GetCRIDInfoFromEvent(evt_loc, &crid_info))
    {
        param.loc_type = LOCATOR_TYPE_LINK_EVENT;
        param.origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
        sprintf(param.other_identifier,"%s%u", CONTENT_OTHER_ID_UPID_PREFIX, crid_info.upid);
        evt_loc->loc_type = LOCATOR_TYPE_LINK_EVENT;
        evt_loc->origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
        status = ENGAPIAppBaseGetContentIdentifierFromLocatorParam(&param, linked_locator->content_identifier);
    }
    else
    {
        PNE_LOG_WARN(("Not able to find the Crid info"));
    }
    PNE_LOG_INFO3(("ret status[%d]", status));
    PNE_LOG_FN_EXIT(status);
#endif
    return status;
}

static STATUS populateGridSIDataListCache(
                    _in_        ULONG               tag,
                    _in_        GRID_WINDOW_RESP *  grid_resp,
                    _out_       DVB_EVENT_LIST *    dvb_event_list,
                    _in_out_    USHORT *            retrive_services)
{
    STATUS status  = ERROR;
    USHORT grd_idx = 0;

    PNE_DECLARE_FUNCTION("populateGridSIDataListCache");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_INFO3(("num_services: %d", grid_resp->num_services));
    for(grd_idx = 0; (grd_idx < *retrive_services) && (grd_idx < grid_resp->num_services); grd_idx++)
    {
        dvb_event_list[grd_idx].evt_ref_list_size = grid_resp->grid_resp_serv[grd_idx].no_of_events;
        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt = grid_resp->grid_resp_serv[grd_idx].p_grid_event;

        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.loc.srv_ref = grid_resp->grid_resp_serv[grd_idx].serv_ref;

/* The cache_info field is not used in for FTA if EMD enabled */
#if 0
        /* ULive01471507 - CLONE of 1469682: "Booking Failed" error on booking Reminders for any event on FTA Services */
        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&(dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc),&serv_info);
        if(status == OK)
        {
            dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.extra_info.cache_info.cache_type = serv_info.serv_locator.extra_info.cache_info.cache_type;
            dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.loc.extra_info.cache_info.cache_index = serv_info.serv_locator.extra_info.cache_info.cache_index;
        }
#endif

#if PNE_DEBUG_LEVEL >= 9
        {
            int i;
            for (i = 0; i < dvb_event_list[grd_idx].evt_ref_list_size; i++)
            {
                PNE_LOG_INFO3(("grd_idx: %d, evt_ref_list_size: %d, status: 0x%08X, event_name: [%s], event_id: %d, " \
                    "start_date_time: %d.%d, duration: %d",
                    grd_idx, dvb_event_list[grd_idx].evt_ref_list_size, status,
                    dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt[i].event_title,
                    dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt[i].event_id,
                    dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt[i].start_date_time.mjd,
                    dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt[i].start_date_time.mutc,
                    dvb_event_list[grd_idx].evt_ref_list.dvb_grid_evt.dvb_evt[i].event_duration));
            }
        }
#endif
    }

    if(grd_idx > 0)
    {
        *retrive_services = grid_resp->num_services;
        status = OK;
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

static STATUS initGridWindowForCore(
                    _in_out_    GRID_SERVICE_INFO *             event_grid,
                    _in_        GRID_SI_QUERY_REQUEST_FILTER *  request_filter,
                    _out_       GRID_WINDOW_RESP **             grid_window_resp)
{
    STATUS status = ERROR;
    USHORT grid_index = 0;
    USHORT grid_evt_cache_index = 0;
    USHORT max_num_event = 0;
    USHORT grid_service_count = 0;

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
STATUS ENGAPIDvbEimGetDVBEventRepeatInfo(
                _in_    LOCATOR *                       evt_loc,
                _out_   DVB_EVENT_REPEAT_INFO_LIST *    event_repeat_info_list)
{
    STATUS status = ERROR;
    BOOLEAN is_equal                = FALSE;
    BOOLEAN is_eit_access_allowed   = TRUE;
    static LOCATOR event_locator    = {0};
    static BOOLEAN is_list_valid    = FALSE;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetDVBEventRepeatInfo");
    PNE_LOG_FN_ENTRY();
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

    PNE_LOG_FN_EXIT(status);

    return status;
}
#endif /* FEATURE_EVENT_REPEAT_INFO */

/*Finalizer native call implementation for DVB event object*/
void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimDVBEventFinalizer");
   // PNE_LOG_FN_ENTRY();

        /*Yet to enhance for MOR project code*/
   // PNE_LOG_FN_EXIT(OK);
}

/*Finalizer native call implementation for DVB event object count*/
void ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimUpdateDVBEventHandleCount");
   // PNE_LOG_FN_ENTRY();

        /*Yet to enhance for MOR project code*/
   // PNE_LOG_FN_EXIT(OK);
}

XSTATUS ENGAPIDvbEimIsEvtIdEqual(
                _in_    EVT_ID_TYPE     dvb_evt_id_1,
                _in_    EVT_ID_TYPE     dvb_evt_id_2,
                _out_   BOOLEAN *       is_equal)
{
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimIsEvtIdEqual");
    PNE_LOG_FN_ENTRY();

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

    PNE_LOG_FN_EXIT(XSTATUS_OK);
    return XSTATUS_OK;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(
            _in_    ULONG           grid_resp,
            _out_   GRID_QUERY **   grid_query_data)
{
    STATUS status       = ERROR;
    USHORT query_index  = 0;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetGridQueryDataThroughGridResponse");
    PNE_LOG_FN_ENTRY();
    PNE_LOG_PARAMS(("ENGAPIDvbEimGetGridQueryDataThroughGridResponse: Get grid_resp[%d]",grid_resp));
    for (; query_index < MAX_GRID_QUERY_SUPPORTED;query_index++)
    {
        if ((f_grid_query_array[query_index].in_used == TRUE)&&(f_grid_query_array[query_index].grid_resp == grid_resp))
        {
            *grid_query_data = &f_grid_query_array[query_index];
            status = OK;
            break;
        }
    }

    PNE_LOG_FN_EXIT(status);
    return status;
}

#endif


STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(
            _in_    SERVICE_REF *           serv_ref,
            _in_    UBYTE                   present_following,
            _out_   PROGRAM_EVENT_INFO *    program_event_info)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    NDS_TIME            curr_time = {0};
    PKN_STATEMENT_TYPE  stmt_type;
    PKN_PF_EVENT_FILTER pf_event_filter = {{0},};
    char *              char_pointer;
    uint32_t            char_len;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetDVBEitPFProgramEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == serv_ref) || (NULL == program_event_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL serv_ref: 0x%08X, present_following: 0x%08X, program_event_info: 0x%08X",
            serv_ref, present_following, program_event_info));

        status = ERROR;
    }
    else
    {
        stmt_type = (0 == present_following) ? PKN_STATEMENT_TYPE_GET_CURRENT_EVENT : PKN_STATEMENT_TYPE_GET_NEXT_EVENT;

        (void)APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time, (ULONG*)&pf_event_filter.current_ansi_time);

        PNE_LOG_PARAMS(("current_ansi_time: 0x%08X mutc: 0x%08X mjd: 0x%08X",
                pf_event_filter.current_ansi_time,
                curr_time.mutc,
                curr_time.mjd));

        pf_event_filter.serv_ref = *serv_ref;
        pf_event_filter.number_of_events = 1;
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        stmt_type,
                                                        (void *)&pf_event_filter,
                                                        &stmt)))
        {
            PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                stmt_type, system_status));

            status = ERROR;
        }
        else
        {
            char_pointer  = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
            if (NULL != char_pointer)
            {
               char_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
               memset((char *)program_event_info->event_name, '\0', EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
               memcpy((char *)program_event_info->event_name, char_pointer,
                       ((char_len >= (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)) ? (EPGE_NV_MAX_EVENT_NAME_SIZE) : char_len));
            }

            char_pointer = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
            if (NULL != char_pointer)
            {
                char_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
                memset((char *)program_event_info->event_synopsis, '\0', SYNOPSIS_MAX_SIZE);
                memcpy((char *)program_event_info->event_synopsis, char_pointer,
                        ((char_len >= (SYNOPSIS_MAX_SIZE)) ? (SYNOPSIS_MAX_SIZE - 1): char_len));
            }

            program_event_info->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
            program_event_info->event_startTime = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
            program_event_info->event_duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
            program_event_info->user_nibbles = COMPUTE_GENRE(
                                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE),
                                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));
            program_event_info->event_content = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);

            status = OK;

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                            stmt)))
            {
                PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

                status = ERROR;
            }
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS ENGAPIDvbEimGetRecordReplayInfo(_in_ LOCATOR *evt_locator,
    _out_ UBYTE *epg_info)
{
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetRecordReplayInfo");
    PNE_LOG_FN_ENTRY();

    status = DVBEIM_GetRecordReplayInfo(evt_locator, epg_info);

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* Wrapper for VWS JSPA: Get the Current Event Locator */
STATUS
    ENGAPIDvbEimGetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
    {
        return DVBEIM_GetCurrentEventLocator(srv_loc, event_loc);
    }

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

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)PNE_COMP_NAME,
                                            (uint32_t)strlen((const char*)PNE_COMP_NAME),
                                            NULL,
                                            &g_pne_logging_id))))
    {
        PNE_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X",
            PNE_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    memset( f_evt_ref_list, 0, (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) * sizeof(DVB_EVENT_REF));
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

    memset( f_grid_query_array, 0, MAX_GRID_QUERY_SUPPORTED * sizeof(GRID_QUERY));

#endif
    f_notify_si_md_response = NULL;
    memset(&f_si_md_evt_response.response , 0, sizeof(EVENT_PROPERTY_RESPONSE));
    f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;
    memset (&f_ev_property, 0,sizeof(EV_PROPERTY));

    /* for pcLint warning */
    return_status = return_status;

    PNE_LOG_FN_EXIT(return_status);
}

STATUS DVBEIM_Handler(
                _in_    ULONG   event,
                _in_    void *  payload)
{
    STATUS status = OK;

    PNE_DECLARE_FUNCTION("DVBEIM_Handler");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS((" DVBEIM_Handler :Event[%x]",event));
    switch (event)
    {
        case AP_EV_MISC_SI_METADATA_EVENT:
            status = processEventMetaDataPayload(payload);
            break;
        default:
            break;
    }
    PNE_LOG_FN_EXIT(status);

    return status;
}


STATUS DVBEIM_GetCRIDInfoFromEvent(
            _in_    LOCATOR *   evt_loc,
            _out_   CRID_INFO * crid_info)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    USHORT              group_type;
#if (defined (SERIES_LINK) || defined (PPVR_SERIES_SUPPORTED))
    sqlite3_stmt *      stmt = NULL;
#endif


    PNE_DECLARE_FUNCTION("DVBEIM_GetCRIDInfoFromEvent");
    PNE_LOG_FN_ENTRY();

    /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetCRIDInfoFromEvent),
    * so please ensure changes in this function and corresponding static function calls
    * required in LPS or not
    */

    if ((NULL == evt_loc) || (NULL == crid_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, crid_info: 0x%08X",
            evt_loc, crid_info));

        status = ERROR;
    }
#if (defined (SERIES_LINK) || defined (PPVR_SERIES_SUPPORTED))
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

#ifdef IP_CMDC_SI_CLIENT
        if(system_status == DP_API_STATUS_NO_DATA)
        {
            status = Cal_GetCridInfoOOB(&evt_loc->loc.evt_ref, crid_info);
        }
#endif
    }
    else
    {
        group_type = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_TYPE);

        if(group_type & EMDE_GROUP_SERIES)
        {
          crid_info->series_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
          crid_info->series_exp_date = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
        }
        if(group_type & EMDE_GROUP_UPID)
        {
          crid_info->upid= sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID);
          crid_info->upid_exp_date= sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE);
        }

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d group_type: [%d]",
            evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
            evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
            group_type));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }
#else /* not of (defined (SERIES_LINK) || defined (PPVR_SERIES_SUPPORTED)) */

    status = ILLEGAL_FEATURE;

#endif /* (defined (SERIES_LINK) || defined (PPVR_SERIES_SUPPORTED)) */

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

/*Stub function. Funciton implementation is in ibsi_dvbeim.c under FEATURE_IBSI_SUPPORT */
STATUS DVBEIM_GetSeriesExtendedInfoFromDB(GROUP_INFO *group_info)
{
  return NOT_OK;
}

STATUS DVBEIM_GetOPPVContentIdentifier(
            _in_    LOCATOR *   evt_loc,
            _out_   UBYTE *     oppv_identifier)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    DVB_EVENT_REF       event_ref   =   {0};
#ifdef OPPV_IDENTIFIER
    sqlite3_stmt *      stmt = NULL;
#endif

    PNE_DECLARE_FUNCTION("DVBEIM_GetOPPVContentIdentifier");
    PNE_LOG_FN_ENTRY();

    if (NULL == evt_loc)
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X",
            evt_loc));

        status = ERROR;
    }
    else if (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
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
#endif /* FEATURE_NVOD */

    if ((OK == status) || (NULL == oppv_identifier))
    {
        PNE_LOG_ERROR(("Parameter is NULL or status failure, status: 0x%08X, oppv_identifier: 0x%08X",
            status, oppv_identifier));

        status = ERROR;
    }
#ifdef OPPV_IDENTIFIER
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        memcpy((void *)oppv_identifier, (void *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_OPPV), OPPV_CONTENT_IDENTIFIER_SIZE);

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d oppv_identifier: 0x%08X",
            evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
            evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
            oppv_identifier));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }
#else /* !OPPV_IDENTIFIER */

    status = ILLEGAL_FEATURE;

#endif /* OPPV_IDENTIFIER */

    /* for pcLint warning */
    system_status = system_status;
    event_ref     = event_ref;

    PNE_LOG_FN_EXIT(status);
    return status;
}


STATUS DVBEIM_GetExtendedEventInfo(
        _in_    LOCATOR *               evt_loc,
        _out_   EXTENDED_EVENT_INFO *   sch_event_extended_info)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              char_pointer = NULL;
    static UBYTE        name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    static UBYTE        synposis[SYNOPSIS_MAX_SIZE + 1] = {0};
    uint32_t            char_len = 0;

    PNE_DECLARE_FUNCTION("DVBEIM_GetExtendedEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == sch_event_extended_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, sch_event_extended_info: 0x%08X",
            evt_loc, sch_event_extended_info));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

#ifdef IP_CMDC_SI_CLIENT
        if(system_status == DP_API_STATUS_NO_DATA)
        {
            status = Cal_GetExtendedEventInfoOOB(&evt_loc->loc.evt_ref, sch_event_extended_info);
        }
#endif
    }
    else
    {
        sch_event_extended_info->event_title_length = 0;
        sch_event_extended_info->event_title = &(name[0]);
        char_pointer = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if (NULL != char_pointer)
        {
            char_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
            memset((char*)sch_event_extended_info->event_title, '\0', EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            memcpy((char *)sch_event_extended_info->event_title, char_pointer,
			       ((char_len >= (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)) ? (EPGE_NV_MAX_EVENT_NAME_SIZE) : char_len));
            sch_event_extended_info->event_title_length =
                   (((char_len >= (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)) ? (EPGE_NV_MAX_EVENT_NAME_SIZE) : char_len) + 1);
        }

        sch_event_extended_info->event_synopsis_length = 0;
        sch_event_extended_info->event_synopsis = &(synposis[0]);
        char_pointer = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
        if (NULL != char_pointer)
        {
            char_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
            memset((char *)sch_event_extended_info->event_synopsis, '\0', SYNOPSIS_MAX_SIZE);
            memcpy((char *)sch_event_extended_info->event_synopsis, char_pointer,
                   ((char_len >= (SYNOPSIS_MAX_SIZE)) ? (SYNOPSIS_MAX_SIZE - 1): char_len));
            sch_event_extended_info->event_synopsis_length = (((char_len >= (SYNOPSIS_MAX_SIZE)) ? (SYNOPSIS_MAX_SIZE - 1): char_len) + 1);
        }

        sch_event_extended_info->event_duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
        sch_event_extended_info->event_genre = COMPUTE_GENRE(
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE),
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));
        sch_event_extended_info->event_content = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);
        sch_event_extended_info->event_rating = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d event_title: [%s] event_synopsis: [%s] " \
            "event_duration: %d, event_genre: %d, event_content: %d, event_rating: %d",
            evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
            evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
            sch_event_extended_info->event_title, sch_event_extended_info->event_synopsis,
            sch_event_extended_info->event_duration, sch_event_extended_info->event_genre,
            sch_event_extended_info->event_content, sch_event_extended_info->event_rating));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

BOOLEAN DVBEIM_IsPrimaryComponent(
            _in_    LOCATOR *   loc,
            _in_    ULONG       stream_types)
{
    /* By default we consider the component as primary */
    BOOLEAN                     is_primary          = TRUE;
    LOCATOR                     svc_loc             = {0};
    SERVICE_TYPE                service_type        = SERV_TYPE_MASK_UNKNOWN;

    if(loc != NULL)
    {
        svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        ((svc_loc.loc).srv_ref).original_network_id = ((loc->loc).evt_ref).original_network_id;
        ((svc_loc.loc).srv_ref).service_id          = ((loc->loc).evt_ref).service_id;
        ((svc_loc.loc).srv_ref).transport_stream_id = ((loc->loc).evt_ref).transport_stream_id;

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
STATUS DVBEIM_GetSIParentalRating(
                _in_    LOCATOR *   evt_loc,
                _out_   UBYTE *     si_parental_rating)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;

    PNE_DECLARE_FUNCTION("DVBEIM_GetSIParentalRating");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == si_parental_rating))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, si_parental_rating: 0x%08X",
            evt_loc, si_parental_rating));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        *si_parental_rating = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d *si_parental_rating: %d",
            evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
            evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
            *si_parental_rating));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

void DVBEIM_UpdateCurrentEventInfo(_in_ LOCATOR *serv_loc)
{
    STATUS                  status          = ERROR;
    LOCATOR             cur_srv_locator     = {0};
    BOOLEAN             is_current_service  = TRUE;
    PL_PARENTAL_EVENT   parental_payload = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    PNE_DECLARE_FUNCTION("DVBEIM_UpdateCurrentEventInfo");
    PNE_LOG_FN_ENTRY();

    memset(&f_current_event_ref, 0x00, sizeof(DVB_CURRENT_EVENT));
    status = getCurrentEventReference(&(serv_loc->loc.srv_ref), &(f_current_event_ref.event_ref));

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
            populateDVBEventRefFromServiceRef(&(serv_loc->loc.srv_ref), &(parental_payload.evt_ref.loc.evt_ref));
            parental_payload.evt_ref.loc.evt_ref.event_id            = f_current_event_ref.event_ref.event_id;
            parental_payload.evt_ref.loc_type                        = LOCATOR_TYPE_DVB_EVENT;
            parental_payload.private_data= (TAG)(ULONG)context_id;
            PNE_LOG_PARAMS(("DVBEIM_UpdateCurrentEventInfo:Evt_Loc[%d:%d:%d:%d]",
                    parental_payload.evt_ref.loc.evt_ref.event_id,
                    parental_payload.evt_ref.loc.evt_ref.service_id,
                    parental_payload.evt_ref.loc.evt_ref.transport_stream_id,
                    parental_payload.evt_ref.loc.evt_ref.original_network_id));

            VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
        }
        else
        {
            PNE_LOG_WARN(("DVBEIM_UpdateCurrentEventInfo:EITPF notification is not for currently tuned service"));
        }

    }
    else
    {
        /*MISRA*/
    }
    PNE_LOG_FN_EXIT(status);
}

/*Resetting the locator to avoind junk cache during language change*/
void DVBEIM_ResetEventLocatorInfo (void)
{
    memset(&f_pf_name_event_locator, 0, sizeof(LOCATOR));
    memset(&f_pf_desc_event_locator, 0, sizeof(LOCATOR));
    memset(&f_ext_evt_info_event_locator, 0, sizeof(LOCATOR));
    memset(&f_evt_info_event_locator, 0, sizeof(LOCATOR));
}

STATUS DVBEIM_GetCurrentEventLocator(_in_ LOCATOR *srv_loc, _out_ LOCATOR *event_loc)
{
    STATUS status = ERROR;

    if((NULL != srv_loc) && (NULL != event_loc))
    {
        event_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        status = getCurrentEventReference(&(srv_loc->loc.srv_ref), &(event_loc->loc.evt_ref));
    }

    return status;
}

/* Gets the present event id from EIT-PF */
STATUS DVBEIM_GetPFEvent(
            _in_    SERVICE_REF *   serv_ref,
            _out_   USHORT *        event_id,
            _out_   ULONG *         event_end_time)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    NDS_TIME            curr_time = {0};
    PKN_PF_EVENT_FILTER pf_event_filter = {{0},};
    ULONG               start_time = 0U;;

    PNE_DECLARE_FUNCTION("DVBEIM_GetPFEvent");
    PNE_LOG_FN_ENTRY();

    if ((NULL == serv_ref) || (NULL == event_id) || (NULL == event_end_time))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL serv_ref: 0x%08X, event_id: 0x%08X, event_end_time: 0x%08X",
            serv_ref, event_id, event_end_time));

        status = ERROR;
    }
    else
    {
        (void)APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time,(ULONG*)&pf_event_filter.current_ansi_time);

        PNE_LOG_PARAMS(("current_ansi_time: 0x%08X mutc: 0x%08X mjd: 0x%08X",
                pf_event_filter.current_ansi_time,
                curr_time.mutc,
                curr_time.mjd));

        pf_event_filter.serv_ref = *serv_ref;
        pf_event_filter.number_of_events = 1;
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        PKN_STATEMENT_TYPE_GET_CURRENT_EVENT,
                                                        (void *)&pf_event_filter,
                                                        &stmt)))
        {
            PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_CURRENT_EVENT, system_status));

            status = ERROR;
        }
        else
        {
            *event_id       = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
            start_time      = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
            *event_end_time = start_time + sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);

            PNE_LOG_INFO3(("serv_ref: %d.%d.%d *event_id: %d, *event_end_time: %d",
                pf_event_filter.serv_ref.service_id, pf_event_filter.serv_ref.transport_stream_id,
                pf_event_filter.serv_ref.original_network_id, *event_id, *event_end_time));

            status = OK;

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            PKN_STATEMENT_TYPE_GET_CURRENT_EVENT,
                                                            stmt)))
            {
                PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    PKN_STATEMENT_TYPE_GET_CURRENT_EVENT, system_status));

                status = ERROR;
            }
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* To check whether the requested Id is present in the query array. If not present, no notification has to be sent to
 * JavaEPG.  */
BOOLEAN DVBEIM_IsValidGRIDQueryRequest(ULONG request_tag)
{
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    BOOLEAN is_valid = FALSE;
    USHORT loop_index   = 0;

    PNE_DECLARE_FUNCTION("DVBEIM_IsValidGRIDQueryRequest");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("DVBEIM_IsValidGRIDQueryRequest: RequestTag: %u", request_tag));

    for (; loop_index < MAX_GRID_QUERY_SUPPORTED;loop_index++)
    {
        if ( (f_grid_query_array[loop_index].in_used == TRUE ) && (f_grid_query_array[loop_index].grid_resp ==
               request_tag))
        {
            is_valid = TRUE;
            break;
        }
    }

    PNE_LOG_FN_EXIT(is_valid);

    return is_valid;
#else
    return TRUE;
#endif
}


STATUS DVBEIM_GetSeriesInfo(
            _in_    LOCATOR *   evt_loc,
            _out_   BOOLEAN *   is_series,
            _out_   USHORT *    series_id)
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
grid request service list and check whether PF info vailable for
tuned service. */
BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG grid_resp)
{
/* for EMD program, PF is merged into the Event db during population, so no merge required */
    return FALSE;
}
#endif

STATUS DVBEIM_GetSchGridEventInfo(
            _in_    LOCATOR *           evt_loc,
            _out_   GENRE_SCH_GRID_EVENT *    evt_grid_item)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    char *              title = NULL;
    static UBYTE        name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    ULONG               actual_start_time = 0;
    NDS_TIME            nds_start_time = {0};
    uint32_t            title_len = 0;

    PNE_DECLARE_FUNCTION("DVBEIM_GetSchGridEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_loc) || (NULL == evt_grid_item))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, sch_event_info: 0x%08X",
            evt_loc, evt_grid_item));

        status = ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        evt_grid_item->event_name = &(name[0]);
        title = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if (NULL != title)
        {
            title_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
            memset((char *)evt_grid_item->event_name, '\0', EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
            memcpy((char *)evt_grid_item->event_name, title,
                    ((title_len >= (EPGE_NV_MAX_EVENT_NAME_SIZE + 1)) ? (EPGE_NV_MAX_EVENT_NAME_SIZE): title_len));
        }

        evt_grid_item->event_duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
        evt_grid_item->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
        evt_grid_item->event_genre = COMPUTE_GENRE(
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE),
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));
        evt_grid_item->event_content = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);
        evt_grid_item->event_rating = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);

        actual_start_time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
        APIAnsiTimeTypeToNdsTime(&actual_start_time, &nds_start_time);

        evt_grid_item->event_start_day = nds_start_time.mjd;
        evt_grid_item->event_start_time = nds_start_time.mutc;

        PNE_LOG_INFO3((" event_ref: %d.%d.%d.%d event_name: [%s], event_duration: %d, event_id: %d, " \
            "event_genre: %d, event_content: %d, event_rating: %d, event_start_day: %d, " \
            "event_start_time: %d",
            evt_loc->loc.evt_ref.event_id, evt_loc->loc.evt_ref.service_id,
            evt_loc->loc.evt_ref.transport_stream_id, evt_loc->loc.evt_ref.original_network_id,
            evt_grid_item->event_name, evt_grid_item->event_duration,
            evt_grid_item->event_id, evt_grid_item->event_genre,
            evt_grid_item->event_content, evt_grid_item->event_rating,
            evt_grid_item->event_start_day, evt_grid_item->event_start_time));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

/*************************static functions***************************/
static STATUS getCurrentEventReference(
                        _in_    SERVICE_REF *   serv_ref,
                        _out_   DVB_EVENT_REF * event_ref)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    NDS_TIME            curr_time = {0};
    PKN_PF_EVENT_FILTER pf_event_filter = {{0},};

    PNE_DECLARE_FUNCTION("getCurrentEventReference");
    PNE_LOG_FN_ENTRY();

    if ((NULL == serv_ref) || (NULL == event_ref))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL serv_ref: 0x%08X, event_ref: 0x%08X",
            serv_ref, event_ref));

        status = ERROR;
    }
    else
    {
        (void)APIGetUtcNdsCurrentTime(&curr_time);
        APINdsTimeToAnsiTimeType(&curr_time,(ULONG*)&pf_event_filter.current_ansi_time);

        PNE_LOG_PARAMS(("current_ansi_time: %d mutc: %d mjd: %d",
                pf_event_filter.current_ansi_time,
                curr_time.mutc,
                curr_time.mjd));

        pf_event_filter.serv_ref = *serv_ref;
        pf_event_filter.number_of_events = 1;
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        PKN_STATEMENT_TYPE_GET_CURRENT_EVENT,
                                                        (void *)&pf_event_filter,
                                                        &stmt)))
        {
            PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_CURRENT_EVENT, system_status));

            status = ERROR;
        }
        else
        {
            event_ref->service_id           = serv_ref->service_id;
            event_ref->transport_stream_id  = serv_ref->transport_stream_id;
            event_ref->original_network_id  = serv_ref->original_network_id;
            event_ref->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);

            PNE_LOG_INFO3(("serv_ref: %d.%d.%d event_id: %d",
                pf_event_filter.serv_ref.service_id, pf_event_filter.serv_ref.transport_stream_id,
                pf_event_filter.serv_ref.original_network_id, event_ref->event_id));

            status = OK;

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            PKN_STATEMENT_TYPE_GET_CURRENT_EVENT,
                                                            stmt)))
            {
                PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    PKN_STATEMENT_TYPE_GET_CURRENT_EVENT, system_status));

                status = ERROR;
            }
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

/* Destroy the service list */
static void destroyEventList(_in_out_ EVENT_LIST *evt_list)
{
    evt_list->valid_evt_list = FALSE;
}

/* Checks for the validity */
static BOOLEAN isValidEventList(_in_ EVENT_LIST *event_list)
{
    BOOLEAN             ret                 = FALSE;

    if(event_list->valid_evt_list == TRUE)
    {
        ret = TRUE;
    }

    return ret;
}

static STATUS initializeEventInfoForGrid(void)
{
    STATUS      status = ERROR;
    USHORT      title_length = 0;
    USHORT      synopsis_length = 0;
    USHORT      evt_count = 0;
    USHORT      evt_prop_index = 0;
    USHORT      evt_prop_count = 0;
    USHORT      evt_prop_type = 0;
    UBYTE       *buf_ptr = NULL;
    CRID_INFO   *crid_info = NULL;

    if(EPGE_MAX_TITLE_LENGTH > SINGLE && EPGE_MAX_SYNOPSIS_LENGTH > SINGLE)
    {
        /* Initialize the crid_info, title,synopsis and event property buffer. */
        memset(&f_event_crid_info[0], 0x0, (sizeof(CRID_INFO) * SYSTEM_MAX_NUM_DVB_EVENT_CACHE));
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

            /* one event can have multiple property so Engine need to assign different different
            property type for each event*/

            evt_prop_type = CATCH_UP_AVAILABILITY;

            for(evt_prop_count = 0; evt_prop_count < EPGE_MAX_EVENT_PROPERTY; evt_prop_count++)
            {
                f_event_property[evt_prop_index + evt_prop_count].type = (EVENT_PROPERTY_TYPE)evt_prop_type++;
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

/* Initialise the cache list parameters */
static void initializeEventList(
                    _in_out_    EVENT_LIST *        event_list,
                    _in_        LOCATOR *           serv_loc,
                    _in_        DVB_EVENT_FILTER *  evt_filter,
                    _in_        DVB_EVENT_REF       evt_ref_list[])
{
    NDS_TIME            nds_time            = {0};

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
static BOOLEAN isEqualEventListFilter(
                    _in_ DVB_EVENT_FILTER * filter_1,
                    _in_ DVB_EVENT_FILTER * filter_2)
{
    BOOLEAN             ret                 = TRUE;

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
static STATUS setGridQueryData(
                    _in_    ULONG                           grid_resp,
                    _in_    GRID_SI_QUERY_REQUEST_FILTER *  request_filter)
{
    STATUS status       = ERROR;
    USHORT query_index  = 0;

    for(; query_index < MAX_GRID_QUERY_SUPPORTED;query_index++)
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
static STATUS resetGridQueryData(
                    _in_    ULONG   resp_tag,
                    _in_    UBYTE   reset_mask)
{
    STATUS status = ERROR;
    USHORT loop_index   = 0;

    PNE_DECLARE_FUNCTION("resetGridQueryData");
    PNE_LOG_FN_ENTRY();

    if(reset_mask == CANCEL_ALL_REQ)
    {
        for(; loop_index < MAX_GRID_QUERY_SUPPORTED;loop_index++)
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
        for(; loop_index < MAX_GRID_QUERY_SUPPORTED;loop_index++)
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
        PNE_LOG_ERROR(("resetGridQueryData: Unknown reset mask %d", reset_mask));
    }

    return status;
}
#endif

static void populateDVBEventRefFromServiceRef(
                    _in_    SERVICE_REF *   srv_ref,
                    _out_   DVB_EVENT_REF * evt_ref)
{
    evt_ref->original_network_id = srv_ref->original_network_id;
    evt_ref->transport_stream_id = srv_ref->transport_stream_id;
    evt_ref->service_id = srv_ref->service_id;
}

#if 0
static STATUS getEitPfEventFromCore(
                    _in_out_    EVENT_GRID *    evt_grid,
                    _in_out_    USHORT *        num_element,
                    _in_        ULONG           start_time)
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

    PNE_DECLARE_FUNCTION("getEitPfEventFromCore");
    PNE_LOG_FN_ENTRY();

    while(evt_index < PRESENT_FOLLOWING)
    {
        status = getDVBCommenceEitPFEnquiry(&(evt_grid->evt_grid_serv_loc.loc.srv_ref));
        if(status == OK)
        {
            status = getDVBEitPFEvent(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), (UBYTE)evt_index, &Pftime,&Pfdur,&Pfev_id);
            getDVBFinishEitPFEnquiry(&(evt_grid->evt_grid_serv_loc.loc.srv_ref));

            /*Check is made for future events so as not to provide any information*/
            APINdsTimeToAnsiTimeType(&Pftime,(ULONG*)&evt_start_time);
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
                populateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref), &dvb_event_ref);
                status = APIPfEventContent(&dvb_event_ref,&content, &user);
                PNE_LOG_PARAMS(("getEitPfEventFromCore[APIPfEventContent]: Return status %d",status));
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

    PNE_LOG_FN_EXIT(status);
    return status;
}
#endif

/* Filters the Event grid */
static STATUS
    filterEventGridList(_in_out_ EVENT_LIST *evt_list, _in_out_ EVENT_GRID *evt_grid,
    _in_ USHORT grid_start_index, _in_out_ USHORT *num_element)
    {
        STATUS              status              = ERROR;
        USHORT              evt_index               = 0;
        USHORT              read_index          = 0;
        USHORT              filter_evt_genre            = 0;
        UBYTE               core_evt_genre          = 0;

        GENRE_SCH_GRID_EVENT    *sch_grid_item_address          = NULL;
#ifdef FEATURE_NVOD
        NVOD_GENRE_REF_EVENT    *nvod_grid_item_address         = NULL;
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

                    populateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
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

                        populateDVBEventRefFromServiceRef(&(evt_grid->evt_grid_serv_loc.loc.srv_ref),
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
static STATUS createEventList(_in_out_ EVENT_LIST *evt_list)
{
    STATUS                  status                 = ERROR;
    DVB_EVENT_FILTER        *event_filter          = NULL;
    GENRE_SCH_GRID_EVENT    *sch_grid_item_address = NULL;
    PKN_GRID_EVENT_FILTER   grid_event_filter;
    PKN_PF_EVENT_FILTER     pf_event_filter = {{0},};
    SYSTEM_STATUS           system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *          stmt = NULL;
    ULONG                   actual_start_time = 0;
    NDS_TIME                nds_start_time = {0};
    PKN_STATEMENT_TYPE      statement_type;
    PKN_STATEMENT_TYPE      pst=0;
    int32_t                 start_db_day=0;
    int32_t                 end_db_day;
    int32_t                 sqlite_status;
    USHORT                  evt_index           = 0;
    USHORT                  num_items           = 0;

    PNE_DECLARE_FUNCTION("createEventList");
    PNE_LOG_FN_ENTRY();

    event_filter = &(evt_list->evt_list_filter);

    PNE_LOG_INFO3(("serv_ref: (%d.%d.%d)",
        f_evt_grid.evt_grid_serv_loc.loc.srv_ref.service_id, f_evt_grid.evt_grid_serv_loc.loc.srv_ref.transport_stream_id,
        f_evt_grid.evt_grid_serv_loc.loc.srv_ref.original_network_id));

    if(((event_filter->filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) == DVB_EVENT_FILTER_DURATION_MASK)
    {
        grid_event_filter.serv_ref = f_evt_grid.evt_grid_serv_loc.loc.srv_ref;
        grid_event_filter.start_ansi_time = evt_list->evt_list_filter.start_time;
        grid_event_filter.end_ansi_time = evt_list->evt_list_filter.start_time + evt_list->evt_list_filter.duration;
        grid_event_filter.number_of_events = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) - 1;

        getDBDayForGrid(grid_event_filter.start_ansi_time,grid_event_filter.end_ansi_time, &start_db_day,&end_db_day);

        pst = PKN_GetStatementType(start_db_day,end_db_day);

        statement_type =pst;

        system_status = PKN_CheckAndGetStatement(
                                statement_type,
                                (void *)&grid_event_filter,
                                &stmt);
    }
    else
    {
        if(f_evt_grid.evt_num_in_grid_list >= (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW))
        {
            num_items = (SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW) - 1;
        }
        else
        {
            num_items = f_evt_grid.evt_num_in_grid_list;
        }
        pf_event_filter.serv_ref = f_evt_grid.evt_grid_serv_loc.loc.srv_ref;
        pf_event_filter.number_of_events = num_items;
        pf_event_filter.current_ansi_time = evt_list->evt_list_filter.start_time;

        statement_type = PKN_STATEMENT_TYPE_GET_CURRENT_EVENT;

        system_status = PKN_CheckAndGetStatement(
                                statement_type,
                                (void *)&pf_event_filter,
                                &stmt);
     }

    if (DP_API_STATUS_NO_DATA == system_status)
    {
        PNE_LOG_WARN(("PKN_CheckAndGetStatement(stmt_type: %d) returns 0x%08X",
            statement_type, system_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));
    }
    else
    {
        status = OK;
        sqlite_status = SQLITE_ROW;

        num_items = 0;

        sch_grid_item_address = ((GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item)) + num_items;

        /*&&(grid_resp_serv->no_of_events < grid_resp->no_of_events)*/
        while ((sqlite_status == SQLITE_ROW) && (NULL != sch_grid_item_address))
        {
            sch_grid_item_address->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);

            sch_grid_item_address->event_genre = COMPUTE_GENRE(
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE),
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));

            actual_start_time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
            APIAnsiTimeTypeToNdsTime(&actual_start_time, &nds_start_time);

            sch_grid_item_address->event_start_day = nds_start_time.mjd;
            sch_grid_item_address->event_start_time = nds_start_time.mutc;

            num_items++;

            PNE_LOG_INFO3(("sqlite_status: 0x%08x, num_items: %d, event_id: %d, event_genre: [%d] event_start_day [%d] event_start_time [0x%x]",
                sqlite_status, num_items, sch_grid_item_address->event_id,
                sch_grid_item_address->event_genre,sch_grid_item_address->event_start_day,sch_grid_item_address->event_start_time));

            sch_grid_item_address = ((GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item)) + num_items;

            sqlite_status = sqlite3_step(stmt);
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        statement_type,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));
            status = ERROR;
        }
    }

    if(status == OK)
    {
        f_evt_grid.evt_num_in_grid_list = num_items;
        evt_index = 0;
        status = filterEventGridList(evt_list, &f_evt_grid, evt_index, &num_items);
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

#if (defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)
/* Create the list OD, inband fails */
static STATUS createEventListOOB(_in_out_ EVENT_LIST *evt_list)
{
    STATUS                  status = ERROR;
    UBYTE                   grid_flags = 0;
    GRID_WINDOW_REQ         grid_req;
    GRID_WINDOW_RESP        grid_resp;
    GRID_SERVICE_INFO       service_info;
    TAG                     request_handle = 0;
    GENRE_SCH_GRID_EVENT    *sch_grid_item_address = NULL;
    GRID_EVENT_INFO         *ev_ptr;
    uint32_t                num_items = 0;
    USHORT                  title_length = 0;
    USHORT                  synopsis_length = 0;
    USHORT                  evt_count = 0;
    UBYTE                   *buf_ptr = NULL;

    PNE_DECLARE_FUNCTION("createEventListOOB");
    PNE_LOG_FN_ENTRY();

    memset(&grid_req, 0 , sizeof(grid_req));
    memset(&grid_resp, 0 , sizeof(grid_resp));
    memset(&service_info,0, sizeof(service_info));
    memset(&f_od_event_list[0],0, (sizeof(GRID_EVENT_INFO)*(SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW)));

    grid_flags = (GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC);

    APIAnsiTimeTypeToNdsTime(&evt_list->evt_list_filter.start_time,&(grid_req.start_date_time));
    if(((evt_list->evt_list_filter.filter_mask) & DVB_EVENT_FILTER_DURATION_MASK) == DVB_EVENT_FILTER_DURATION_MASK)
    {
        grid_req.window_duration = evt_list->evt_list_filter.duration;
    }
    else
    {
        /*Make window just large enough to fit in no. of req events*/
        if(evt_list->evt_list_filter.num_required_events == 1)
        {
            grid_req.window_duration = 100;
        }
        else
        {
            grid_req.window_duration = 18000;
        }
    }
    grid_req.include_current_event = TRUE;

    grid_resp.num_services = 1;     //always 1 for event list query
    grid_resp.no_of_events = evt_list->evt_list_filter.num_required_events;
    grid_resp.max_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE;
    grid_resp.max_synopsis_length = SYNOPSIS_MAX_SIZE;
    grid_resp.grid_resp_serv = &service_info;

    service_info.serv_ref = f_evt_grid.evt_grid_serv_loc.loc.srv_ref;
    service_info.p_grid_event = &f_od_event_list[0];

    for(evt_count=0; evt_count<(SYSTEM_MAX_NUM_DVB_EVENT_CACHE/MAX_GRID_ROW); evt_count++)
    {
        buf_ptr =
            f_od_event_list[evt_count].event_title = &(f_od_event_title[title_length]);
        *buf_ptr = '\0';
        buf_ptr =
            f_od_event_list[evt_count].synopsis    = &(f_od_event_synposis[synopsis_length]);
        *buf_ptr = '\0';

        f_od_event_list[evt_count].event_crid_info = &(f_od_event_crid_info[evt_count]);

        title_length += (EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
        synopsis_length += (SYNOPSIS_MAX_SIZE);
    }

    status = APISchGridWindowEventsRequest(grid_flags,&grid_req,&request_handle,&grid_resp);
    if(status == OK)
    {
        for(num_items = 0;(num_items<grid_resp.grid_resp_serv->no_of_events)&&(num_items<grid_resp.no_of_events);num_items++)
        {
            ev_ptr = grid_resp.grid_resp_serv->p_grid_event + num_items;
            sch_grid_item_address = (GENRE_SCH_GRID_EVENT *)&((f_evt_grid.evt_grid)->evt_grid_item) + num_items;

            sch_grid_item_address->event_id = ev_ptr->event_id;
            sch_grid_item_address->event_start_day = ev_ptr->start_date_time.mjd;
            sch_grid_item_address->event_start_time = ev_ptr->start_date_time.mutc;
            sch_grid_item_address->event_genre = ev_ptr->user_nibble;
        }

        f_evt_grid.evt_num_in_grid_list = num_items;
        status = filterEventGridList(evt_list, &f_evt_grid, 0, &num_items);
        if(status == OK)
        {
            evt_list->valid_evt_list = TRUE;
            evt_list->evt_list_filter = f_evt_grid.evt_grid_filter;
            evt_list->evt_svc_loc = f_evt_grid.evt_grid_serv_loc;
            evt_list->evt_list.evt_ref_list_size = num_items;
        }
    }
    PNE_LOG_FN_EXIT(status);
    return status;
}
#endif /*(defined IP_CMDC_EIT_CLIENT || defined SI_PREFERRED_FROM_IP_OVER_SAT)*/

#ifdef FEATURE_EXT_EVENT_INFO
/* API to Retrieve the Event Extended Information from core. This gives long description
(EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN chars, defined in memcfg.h) about the event. */
STATUS ENGAPIDvbEimGetExtendedEventDescription(
            _in_        LOCATOR *   evt_loc,
            _out_       UBYTE **    ext_event_desc,
            _in_out_    USHORT *    size,
            _in_        ULONG       evt_start_time)
{
    STATUS  status  = ERROR;
    BOOLEAN is_eit_access_allowed = TRUE;

    /* \note: The same kind of functionality done in lps_dvbeim.c(LPSDVBEIM_GetExtendedEventDescription),
     * so please ensure changes in this function and corresponding static function calls
     * required in LPS or not
     */
    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetExtendedEventDescription");
    PNE_LOG_FN_ENTRY();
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
                PNE_LOG_ERROR(("ENGAPIDvbEimGetExtendedEventDescription: Failed to get extended synopsis, status[%d] !",status));
            }
        }
        else
        {
            PNE_LOG_ERROR(("ENGAPIDvbEimGetExtendedEventDescription:Invalid parameter passed!"));
        }
    }
    PNE_LOG_FN_EXIT(status);

    return status;
}

static STATUS getExtendedEventDescription(
                    _in_        LOCATOR *   evt_loc,
                    _in_        UBYTE *     event_ext_descr,
                    _in_out_    USHORT *    size,
                    _in_        ULONG       evt_start_time)
{
    DVB_EVENT_REF dvb_event_ref = {0};
    NDS_TIME evt_time={0};
    BOOLEAN time_search=FALSE;
    STATUS status = ERROR;

    PNE_DECLARE_FUNCTION("getExtendedEventDescription");
    PNE_LOG_FN_ENTRY();

    /* \note: The same kind of functionality done in lps_dvbeim.c(getExtendedEventDescription),
     * so please ensure changes in this function and corresponding static function calls
     * required in LPS or not
     */
    dvb_event_ref= evt_loc->loc.evt_ref;
    PNE_LOG_PARAMS(("getExtendedEventDescription: Get info for event id[%d]service id[%d]",dvb_event_ref.event_id,dvb_event_ref.service_id));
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
        PNE_LOG_ERROR(("getExtendedEventDescription: Failed to get extended info from core, status[%d]",status));
    }
    return status;
}
#endif /* FEATURE_EXT_EVENT_INFO */

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS createEventRepeatInfoListCache(LOCATOR *evtLoc)
{
    STATUS          status                                  = OK;
    static EVENT_REPEAT_INFO evt_repeat_info_list[MAX_NUM_DVB_REPEAT_EVENTS] = {{0}};

        f_event_repeat_info_list.evt_repeat_info_list_size = MAX_NUM_DVB_REPEAT_EVENTS;
    f_event_repeat_info_list.evt_repeat_info_list      = &(evt_repeat_info_list[0]);
        status = APIGetEventRepeatInfo( ((DVB_EVENT_REF *)&(evtLoc->loc)),  &(f_event_repeat_info_list.evt_repeat_info_list_size)
                                        , f_event_repeat_info_list.evt_repeat_info_list);

    return status;
}
#endif /* FEATURE_EVENT_REPEAT_INFO */


#ifdef EVENT_CACHE_SUPPORTED

static void initializeEventCache(
                    SCHEDULE_EVENT **   p_evt_grid_cache,
                    USHORT              grid_index)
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

static void clearCacheForSameRequest(_in_ LOCATOR *svc_loc)
{
    USHORT  svc_list_index  = 0;
    BOOLEAN is_equals       = FALSE;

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

static STATUS getEventNameFromCache(
                    _in_        LOCATOR *               evt_loc,
                    _in_out_    EXTENDED_EVENT_INFO *   evt_ext_info)
{
    STATUS              status              = ERROR;
    SERVICE_REF         serv_ref            = {0};
    USHORT              len                 = 0 ;

    GENRE_SCH_GRID_EVENT    *genre_sch_grid_event = NULL;

    /* prepare it for the core query */
    serv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
    serv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    serv_ref.service_id = evt_loc->loc.evt_ref.service_id;

    /* get the extended event info from the core */
    if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
#ifndef FEATURE_EITPF_OTHERS
        status = isTunedService(evt_loc);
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

static STATUS searchEventInfoInCache(
                    _in_    LOCATOR *               event_loc,
                    _out_   GENRE_SCH_GRID_EVENT ** genre_sch_grid_event)
{
    STATUS  status      = ERROR;
    USHORT  event_index = 0;
    USHORT  event_id    = 0;
    LOCATOR svc_loc     = {0};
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

static STATUS searchEventListInCache(
                    _in_    LOCATOR *           svc_loc,
                    _out_   SCHEDULE_EVENT **   event_grid_cache)
{
    STATUS  status          = ERROR;
    USHORT  svc_list_index  = 0;
    BOOLEAN is_equals       = FALSE;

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

#endif /* EVENT_CACHE_SUPPORTED */

static void metaDataEventPropertyClbk(
                    STATUS  request_status,
                    ULONG   request_handle)
{
    PL_EVENT_METADATA payload = {0};

    PNE_DECLARE_FUNCTION("metaDataEventPropertyClbk");
    PNE_LOG_FN_ENTRY();

    payload.request_status = request_status;
    payload.request_handle = request_handle;

    PNE_LOG_PARAMS(("metaDataEventPropertyClbk status[%d] handle[%u]",request_status,request_handle));
    APISendSelfEvent(AP_EV_MISC_SI_METADATA_EVENT, &payload, sizeof(payload));
}

static STATUS processEventMetaDataPayload(_in_ void* payload)
{
    UBYTE req_status = SI_METADATA_REQUEST_STATUS_FAILURE;
    PL_EVENT_METADATA *property_payload = (PL_EVENT_METADATA *)payload;

    PNE_DECLARE_FUNCTION("processEventMetaDataPayload");
    PNE_LOG_FN_ENTRY();

    if (property_payload != NULL)
    {
        PNE_LOG_PARAMS(("processEventMetaDataPayload: req_handle:[%u]"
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
            PNE_LOG(("processEventMetaDataPayload NOTIFIED DONE"));

            /* Assigning request handle to INVALID_REQUEST_HANDLE after notification*/
            if (f_si_md_evt_response.request_handle != INVALID_REQUEST_HANDLE)
            {
                f_si_md_evt_response.request_handle = INVALID_REQUEST_HANDLE;
            }
        }
        else
        {
            PNE_LOG(("processEventMetaDataPayload: Request handle in the payload doesn't"
                "match with request handle given when creating request ..!!"));
        }
    }
    return OK;
}

/* This function initialise structure f_si_md_evt_response with given event
properties and also allocates memory for all given properties. Also core will fill the data in same sturcture*/
static void initEventMetaDataResponse(
                    _in_    SERVICE_REF *           serv_ref ,
                    _in_    EVENT_PROPERTY_TYPE *   prop_list)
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

static void setEventMetaDataRequestParams(
                    _in_    EVENT_METADATA_REQUEST_INFO *   event_md_req_info,
                    _out_   EVENT_PROPERTY_REQUEST *        evt_property)
{
    evt_property->max_events_per_service = MAX_META_DATA_SUPPORTED_EVENT_PER_SERVICE;
    evt_property->num_of_properties = event_md_req_info->num_of_properties;
    evt_property->property_list = (EVENT_PROPERTY_TYPE *)event_md_req_info->property_list;
    evt_property->num_of_services = MAX_META_DATA_SUPPORTED_SERVICE;
    evt_property->start_date_time = event_md_req_info->start_date_time;
    evt_property->window_duration = event_md_req_info->window_duration/1000; /* As core expecting duration in sec hence dividing by 1000 */
    evt_property->callback = metaDataEventPropertyClbk;
}

static STATUS getEPGServiceInfoFromEventLocator(
                   _in_     LOCATOR *           event_loc,
                   _out_    EPG_SERVICE_INFO *  epg_serv_info)
{
    STATUS status = ERROR;
    LOCATOR service_loc = {0};

    PNE_DECLARE_FUNCTION("getEPGServiceInfoFromEventLocator");
    PNE_LOG_FN_ENTRY();

    APPBASE_GetServiceLocatorFromEventLocator(event_loc, &service_loc);
    status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&service_loc,
                epg_serv_info);
    PNE_LOG_PARAMS((" getEPGServiceInfoFromEventLocator: delivery_type_mask [%d],"
        " delivery_type [%d]", epg_serv_info->hybrid_serv_info.delivery_type_mask,
        epg_serv_info->hybrid_serv_info.delivery_type));

    return status;
}

static STATUS handleSatelliteService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    SERVICE_REF *                   serv_ref,
                    _in_    ULONG *                         req_handle)
{
    STATUS status = ERROR;
    ULONG ansi_time = 0;
    EVENT_STRING_PROPERTY *str_property = NULL;

    initEventMetaDataResponse(serv_ref,(EVENT_PROPERTY_TYPE*)metadata_event_request->property_list);
    APINdsTimeToAnsiTimeType(&(metadata_event_request->start_date_time),(ULONG*)&ansi_time);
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
        metaDataEventPropertyClbk(status, *req_handle);
    }

    /* for pcLint warning */
    str_property->data = str_property->data;

    return status;
}

static STATUS handleIPService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    ULONG *                         req_handle,
                    _in_    SERVICE_REF *                   serv_ref)
{
    STATUS status = ERROR;
    EVENT_PROPERTY_REQUEST evt_property_request = {{0}};

    PNE_DECLARE_FUNCTION("handleIPService");
    PNE_LOG_FN_ENTRY();

    setEventMetaDataRequestParams(metadata_event_request,&evt_property_request);
    initEventMetaDataResponse(serv_ref, evt_property_request.property_list);
    status = APIRequestEventProperty(&evt_property_request,&(f_si_md_evt_response.response),req_handle);
    PNE_LOG_PARAMS(("handleIPService APIRequestEventProperty status=%x,"
        "request handle=%u ",status,*req_handle));
    if (status == STATUS_ASYNCHRONOUS)
    {
        f_si_md_evt_response.request_handle = *req_handle;
        status = OK;
    }
    PNE_LOG_FN_EXIT(status);
    return status;
}

static STATUS handleHybridService(
                    _in_    EVENT_METADATA_REQUEST_INFO *   metadata_event_request,
                    _in_    LOCATOR *                       serv_loc,
                    _in_    EPG_SERVICE_INFO                epg_serv_info,
                    _out_   ULONG *                         req_handle)
{
    STATUS  status = ERROR;
    LOCATOR locator = {0};

    if ((serv_loc != NULL) && (metadata_event_request != NULL) && (req_handle != NULL))
    {
        switch(epg_serv_info.hybrid_serv_info.delivery_type)
        {
            case SERVICE_DELIVERY_TYPE_SAT:
                status = handleSatelliteService(metadata_event_request,&(serv_loc->loc.srv_ref),req_handle);
                if (status != OK)
                {
                    status = SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE_LCN, serv_loc);

                    status = handleIPService(metadata_event_request,req_handle,
                                                &(serv_loc->loc.srv_ref));
                }
                break;
           case SERVICE_DELIVERY_TYPE_IP:
           case SERVICE_DELIVERY_TYPE_IP_EX:
                status = SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE_LCN, serv_loc);

                status = handleSatelliteService(metadata_event_request,&(locator.loc.srv_ref), req_handle);
                if (status != OK)
                {
                    status = handleIPService(metadata_event_request,req_handle,
                                                &(serv_loc->loc.srv_ref));
                }
                break;
           default:
                break;
        }
    }
    return status;
}

#ifdef FEATURE_PPVR_SUPPORT
#ifdef PPVR_SERIES_SUPPORTED
static void FillCridResult(
            _in_ sqlite3_stmt *stmt,
            _in_ sqlite3_int64 serv_triplet,
            _out_ CR_EVENT_DATA *cr_event_data)
{
    NDS_TIME    nds_time = {0};

    PNE_DECLARE_FUNCTION("FillCridResult");
    PNE_LOG_FN_ENTRY();

    cr_event_data->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
    serv_triplet = sqlite3_column_int64(stmt, PKN_EVENT_COL_INDEX_SERV_TRIPLET);
    cr_event_data->original_network_id = (USHORT)(serv_triplet & 0x000000000000FFFFLL);
    cr_event_data->transport_stream_id = (USHORT)((serv_triplet & 0x00000000FFFF0000LL) >> 0x10);
    cr_event_data->service_id = (USHORT)((serv_triplet & 0x0000FFFF00000000LL) >> 0x20);
    cr_event_data->start_time.time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
    cr_event_data->start_time.milli = 0;
    cr_event_data->duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
    cr_event_data->ucrid = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID);
    cr_event_data->series_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
    nds_time.mjd  = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE);
    nds_time.mutc = 0;
    APINdsTimeToAnsiTimeType(&nds_time, &(cr_event_data->upid_exp_time.time));
    nds_time.mjd  = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
    nds_time.mutc = 0;
    APINdsTimeToAnsiTimeType(&nds_time, &(cr_event_data->exp_time.time));

    PNE_LOG_INFO3(("event_id : %d",cr_event_data->event_id));
    PNE_LOG_INFO3(("service_id : %d",cr_event_data->service_id));
    PNE_LOG_INFO3(("transport_stream_id : %d",cr_event_data->transport_stream_id));
    PNE_LOG_INFO3(("original_network_id : %d",cr_event_data->original_network_id));
    PNE_LOG_INFO3(("start_time : %d",cr_event_data->start_time.time));
    PNE_LOG_INFO3(("duration : %d",cr_event_data->duration));
    PNE_LOG_INFO3(("ucrid : %d",cr_event_data->ucrid));
    PNE_LOG_INFO3(("series_id : %d",cr_event_data->series_id));
    PNE_LOG_INFO3(("upid_exp_time : %d",cr_event_data->upid_exp_time.time));
    PNE_LOG_INFO3(("exp_time : %d\n",cr_event_data->exp_time.time));

    PNE_LOG_FN_EXIT(OK);
}

static void FillPushResult(
            _in_ sqlite3_stmt *stmt,
            _in_ sqlite3_int64 serv_triplet,
            _out_ CR_PUSH_EVENT_DATA *cr_push_event_data)
{
    NDS_TIME    nds_time = {0};

    PNE_DECLARE_FUNCTION("FillPushResult");
    PNE_LOG_FN_ENTRY();

    cr_push_event_data->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
    serv_triplet = sqlite3_column_int64(stmt, PKN_EVENT_COL_INDEX_SERV_TRIPLET);
    cr_push_event_data->original_network_id = (USHORT)(serv_triplet & 0x000000000000FFFFLL);
    cr_push_event_data->transport_stream_id = (USHORT)((serv_triplet & 0x00000000FFFF0000LL) >> 0x10);
    cr_push_event_data->service_id = (USHORT)((serv_triplet & 0x0000FFFF00000000LL) >> 0x20);
    cr_push_event_data->start_time.time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
    cr_push_event_data->start_time.milli = 0;
    cr_push_event_data->duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
    cr_push_event_data->ucrid = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID);
    cr_push_event_data->push_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
    nds_time.mjd  = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
    nds_time.mutc = 0;
    APINdsTimeToAnsiTimeType(&nds_time, &(cr_push_event_data->exp_time.time));

    PNE_LOG_INFO3(("event_id : %d",cr_push_event_data->event_id));
    PNE_LOG_INFO3(("service_id : %d",cr_push_event_data->service_id));
    PNE_LOG_INFO3(("transport_stream_id : %d",cr_push_event_data->transport_stream_id));
    PNE_LOG_INFO3(("original_network_id : %d",cr_push_event_data->original_network_id));
    PNE_LOG_INFO3(("start_time : %d",cr_push_event_data->start_time.time));
    PNE_LOG_INFO3(("duration : %d",cr_push_event_data->duration));
    PNE_LOG_INFO3(("ucrid : %d",cr_push_event_data->ucrid));
    PNE_LOG_INFO3(("push_id : %d",cr_push_event_data->push_id));
    PNE_LOG_INFO3(("exp_time : %d\n",cr_push_event_data->exp_time.time));

    PNE_LOG_FN_EXIT(OK);
}

static void FillCridPushFilter(
            _in_ INPUT_GROUP_INFO_BY_CRID *info_by_crid,
            _out_ PKN_STATEMENT_TYPE *stmt_type,
            _out_ PKN_CRID_EVENTS_FILTER *pkn_crid_events_filter)
{

    if( info_by_crid->type == INPUT_GROUP_INFO_BY_CRID_TYPE_CRID_INFO )
    {
        *stmt_type = PKN_STATEMENT_TYPE_GET_CRID_EVENTS;
    }
    else if( info_by_crid->type == INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO )
    {
        *stmt_type = PKN_STATEMENT_TYPE_GET_PUSH_EVENTS;
    }

    pkn_crid_events_filter->group_ids = info_by_crid->group_ids;
    pkn_crid_events_filter->no_of_group_ids = info_by_crid->num_of_group_ids;
    pkn_crid_events_filter->start_ansi_time = info_by_crid->start_time;
    pkn_crid_events_filter->end_ansi_time = info_by_crid->end_time;
    pkn_crid_events_filter->offset = info_by_crid->start_index;
    pkn_crid_events_filter->number_of_events = info_by_crid->num_of_events;
}

#endif
#endif /* FEATURE_PPVR_SUPPORT */

STATUS DVBEIM_GetEventAllInfoFromDB(DVB_EVENT_REF *event_ref, GRID_EVENT_ALL_INFO *event_info)
{
    STATUS status = OK;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    LOCATOR             evt_loc;
    char *              title = NULL;
    char *              synopsis = NULL;
    USHORT group_type;
    uint32_t            title_len = 0;

    PNE_DECLARE_FUNCTION("DVBEIM_GetEventAllInfoFromDB");
    PNE_LOG_FN_ENTRY();

    evt_loc.loc.evt_ref.event_id = event_ref->event_id;
    evt_loc.loc.evt_ref.service_id = event_ref->service_id;
    evt_loc.loc.evt_ref.transport_stream_id = event_ref->transport_stream_id;
    evt_loc.loc.evt_ref.original_network_id = event_ref->original_network_id;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)&evt_loc,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        title = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if (NULL != title)
        {
            title_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
            memset((char *)event_info->event_name, '\0', MAX_DVB_TITLE);
            memcpy((char *)event_info->event_name, title,
                    ((title_len >= (MAX_DVB_TITLE)) ? (MAX_DVB_TITLE - 1): title_len));
        }

        synopsis = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
        if (NULL != synopsis)
        {
            title_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
            memset((char *)event_info->event_synopsis, '\0', MAX_DVB_SYNOPSIS);
            memcpy((char *)event_info->event_synopsis, synopsis,
                    ((title_len >= (MAX_DVB_SYNOPSIS)) ? (MAX_DVB_SYNOPSIS - 1): title_len));
        }

        event_info->event_duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
        event_info->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
        event_info->event_genre = COMPUTE_GENRE(
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE),
                sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));
        event_info->event_content = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);
        event_info->event_rating = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);

        event_info->ansi_start_time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);

#ifdef SERIES_LINK
            /* Update Series link properties if it is available */
        group_type = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_TYPE);

        if(group_type & EMDE_GROUP_SERIES)
        {
          event_info->crid_info.series_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
          event_info->crid_info.series_exp_date = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
        }
        if(group_type & EMDE_GROUP_UPID)
        {
          event_info->crid_info.upid = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID);
          event_info->crid_info.upid_exp_date = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE);
        }
#endif

#ifdef DVB_EXTENDED_INFO_SUPPORT
        synopsis = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EXT_SYNOPSIS);
        if ((NULL != synopsis) && (0 != synopsis[0]))
        {
            title_len = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_EXT_SYNOPSIS);
            memcpy((char *)event_info->event_extended_description, synopsis,
                    (title_len = ((title_len >= (MAX_EVENT_EXTENDED_SYNOPSIS)) ? (MAX_EVENT_EXTENDED_SYNOPSIS - 1) : title_len)));
            event_info->event_extended_description[title_len] = 0;
        }
#endif

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d event_name: [%s]",
            evt_loc.loc.evt_ref.event_id, evt_loc.loc.evt_ref.service_id,
            evt_loc.loc.evt_ref.transport_stream_id, evt_loc.loc.evt_ref.original_network_id,
            event_info->event_name));

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    return status;
}

STATUS DVBEIM_GetSeriesInfoFromDB(DVB_EVENT_REF event_ref, CRID_INFO *crid_info)
{
    STATUS status = NOT_OK;
    LOCATOR evt_loc;

    PNE_DECLARE_FUNCTION("DVBEIM_GetSeriesInfoFromDB");
    PNE_LOG_FN_ENTRY();

    evt_loc.loc.evt_ref.event_id = event_ref.event_id;
    evt_loc.loc.evt_ref.service_id = event_ref.service_id;
    evt_loc.loc.evt_ref.transport_stream_id = event_ref.transport_stream_id;
    evt_loc.loc.evt_ref.original_network_id = event_ref.original_network_id;

    PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d ",
        evt_loc.loc.evt_ref.event_id, evt_loc.loc.evt_ref.service_id,
        evt_loc.loc.evt_ref.transport_stream_id, evt_loc.loc.evt_ref.original_network_id));

    status = DVBEIM_GetCRIDInfoFromEvent(&evt_loc, crid_info);

    return status;
}

STATUS DVBEIM_GetRecordReplayInfo(LOCATOR *evt_locator, UBYTE *record_replay_info)
{
    STATUS status = ERROR;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *stmt = NULL;
    ULONG e_Flag = 0;

    PNE_DECLARE_FUNCTION("DVBEIM_GetRecordReplayInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == evt_locator) || (NULL == record_replay_info))
    {
        PNE_LOG_ERROR(("One of the parameter is NULL evt_loc: 0x%08X, record_replay_info: 0x%08X",
            evt_locator, record_replay_info));
        return status;
    }

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                    (void *)evt_locator,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

        status = ERROR;
    }
    else
    {
        e_Flag = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_FLAGS);

        if (e_Flag & BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK)
        {
            *record_replay_info |= DP_BIT_MASK_RESTARTABLE;
        }

        if (e_Flag & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK)
        {
            *record_replay_info |= DP_BIT_MASK_CATCHUP;
        }

        if(e_Flag &  BIT_EVENT_FLAGS_NPVR_AVAILABLE_MASK)
        {
            *record_replay_info |= NPVR_CONTROL_MASK;
        }

        PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d evt_desc: [0x%x]",
        evt_locator->loc.evt_ref.event_id, evt_locator->loc.evt_ref.service_id,
        evt_locator->loc.evt_ref.transport_stream_id, evt_locator->loc.evt_ref.original_network_id,
        *record_replay_info));

        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

STATUS DVBEIM_GetGridEventInfoFromDB(
            DVB_EVENT_REF *event_ref,
            GENRE_SCH_GRID_EVENT *    evt_grid_item)
{
    STATUS status = NOT_OK;
    LOCATOR evt_loc;

    PNE_DECLARE_FUNCTION("DVBEIM_GetGridEventInfoFromDB");
    PNE_LOG_FN_ENTRY();

    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    evt_loc.loc.evt_ref.event_id = event_ref->event_id;
    evt_loc.loc.evt_ref.service_id = event_ref->service_id;
    evt_loc.loc.evt_ref.transport_stream_id = event_ref->transport_stream_id;
    evt_loc.loc.evt_ref.original_network_id = event_ref->original_network_id;

    PNE_LOG_INFO3(("event_ref: %d.%d.%d.%d ",
        evt_loc.loc.evt_ref.event_id, evt_loc.loc.evt_ref.service_id,
        evt_loc.loc.evt_ref.transport_stream_id, evt_loc.loc.evt_ref.original_network_id));

    status = DVBEIM_GetSchGridEventInfo(&evt_loc, evt_grid_item);

    return status;
}


STATUS ENGAPIDvbEimGetSeriesEventInfo(
            _in_    SERVICE_REF *   serv_ref,
            _in_    UBYTE           present_following,
             _in_   ULONG           curr_time,
            _out_   CR_EVENT_DATA*  cr_event_data)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt *      stmt = NULL;
    PKN_STATEMENT_TYPE  stmt_type;
    PKN_PF_EVENT_FILTER pf_event_filter = {{0},};
    NDS_TIME            nds_time = {0};

    PNE_DECLARE_FUNCTION("ENGAPIDvbEimGetSeriesEventInfo");
    PNE_LOG_FN_ENTRY();

    if ((NULL == serv_ref) || (NULL == cr_event_data))
    {
        PNE_LOG_ERROR(("ENGAPIDvbEimGetSeriesEventInfo:One of the parameter is NULL serv_ref: 0x%08X, present_following: 0x%08X, program_event_info: 0x%08X",
            serv_ref, present_following, cr_event_data));

        status = ERROR;
    }
    else
    {
        stmt_type = (0 == present_following) ? PKN_STATEMENT_TYPE_GET_CURRENT_EVENT : PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT;
        pf_event_filter.current_ansi_time = curr_time;
        PNE_LOG_PARAMS(("ENGAPIDvbEimGetSeriesEventInfo:current_ansi_time: 0x%08X time: 0x%08X",
                pf_event_filter.current_ansi_time,
                curr_time));

        pf_event_filter.serv_ref = *serv_ref;
        pf_event_filter.number_of_events = 1;
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        stmt_type,
                                                        (void *)&pf_event_filter,
                                                        &stmt)))
        {
            PNE_LOG_ERROR(("ENGAPIDvbEimGetSeriesEventInfo:PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                stmt_type, system_status));

            status = ERROR;
        }
        else
        {
            cr_event_data->event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
            cr_event_data->service_id = serv_ref->service_id;
            cr_event_data->transport_stream_id = serv_ref->transport_stream_id;
            cr_event_data->original_network_id = serv_ref->original_network_id;
            cr_event_data->start_time.time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
            cr_event_data->start_time.milli = 0;
            cr_event_data->duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);
#if (defined (SERIES_LINK) || defined (PPVR_SERIES_SUPPORTED))
            cr_event_data->ucrid = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID);
            cr_event_data->series_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
            nds_time.mjd  = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE);
            nds_time.mutc = 0;
            APINdsTimeToAnsiTimeType(&nds_time, &(cr_event_data->upid_exp_time.time));
            nds_time.mjd  = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
            nds_time.mutc = 0;
            APINdsTimeToAnsiTimeType(&nds_time, &(cr_event_data->exp_time.time));
#endif

            status = OK;
#if 0
            printf("\n event_id : %d",cr_event_data->event_id);
            printf("\n service_id : %d",cr_event_data->service_id);
            printf("\n transport_stream_id : %d",cr_event_data->transport_stream_id);
            printf("\n original_network_id : %d",cr_event_data->original_network_id);
            printf("\n start_time : %d",cr_event_data->start_time.time);
            printf("\n duration : %d",cr_event_data->duration);
            printf("\n ucrid : %d",cr_event_data->ucrid);
            printf("\n series_id : %d",cr_event_data->series_id);
            printf("\n upid_exp_time : %d",cr_event_data->upid_exp_time.time);
            printf("\n exp_time : %d\n",cr_event_data->exp_time.time);
#endif

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            stmt_type,
                                                            stmt)))
            {
                PNE_LOG_ERROR(("ENGAPIDvbEimGetSeriesEventInfo:PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

                status = ERROR;
            }
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_PPVR_SUPPORT
#ifdef PPVR_SERIES_SUPPORTED
static void StepIntoCridEventResults(_in_ sqlite3_stmt *stmt,
    _in_ INPUT_GROUP_INFO_BY_CRID_TYPE type,
    _out_  CR_EVENT_DATA_OUTPUT *output)
{
    CR_PUSH_EVENT_DATA *cr_push_event_data = NULL;
    CR_EVENT_DATA *cr_event_data = NULL;
    sqlite3_int64   serv_triplet = 0LLU;

    int32_t     sqlite_status = SQLITE_ERROR;

    PNE_DECLARE_FUNCTION("StepIntoCridEventResults");

    output->num_of_results = 0;
    sqlite_status = SQLITE_ROW;
    cr_event_data = (CR_EVENT_DATA *)output->data;
    cr_push_event_data = (CR_PUSH_EVENT_DATA *)output->data;
    while (sqlite_status == SQLITE_ROW)
    {
        switch(type)
        {
            case INPUT_GROUP_INFO_BY_CRID_TYPE_CRID_INFO:
                FillCridResult(stmt, serv_triplet, cr_event_data);
                cr_event_data++;
                break;

            case INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO:
                FillPushResult(stmt, serv_triplet, cr_push_event_data);
                cr_push_event_data++;
                break;

            default:
                /* Impossible to happen */
                break;
        }

        ++(output->num_of_results);
        sqlite_status = sqlite3_step(stmt);

        PNE_LOG(("StepIntoCridEventResults : sqlite3_step status[0x%08X]",
            sqlite_status));
    }

    return;
}

static STATUS GetGroupInformation(
    _in_   INPUT_GROUP_INFO_BY_CRID_TYPE type,
    _in_   PKN_STATEMENT_TYPE stmt_type,
    _out_  PKN_CRID_EVENTS_FILTER *pkn_crid_events_filter,
    _out_  CR_EVENT_DATA_OUTPUT *output)
{
    sqlite3_stmt *stmt = NULL;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    STATUS status = OK;

    PNE_DECLARE_FUNCTION("GetGroupInformation");
    PNE_LOG_FN_ENTRY();

    PNE_LOG_PARAMS(("GetGroupInformation:current_ansi_time: 0x%08X",
            pkn_crid_events_filter->start_ansi_time));

    /* 1. Stepping into prepared statement with binding */
    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                    stmt_type,
                                                    (void *)pkn_crid_events_filter,
                                                    &stmt)))
    {
        PNE_LOG_ERROR(("GetGroupInformation: PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            stmt_type, system_status));

        status = ERROR;
    }
    else
    {
        /* 2. Fetching and copying the results from DB to output buffer */
        StepIntoCridEventResults(stmt, type, output);

        /* 3. Freeing DB resources */
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        stmt_type,
                                                        stmt)))
        {
            PNE_LOG_ERROR(("GetGroupInformation:PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR, system_status));

            status = ERROR;
        }
    }

    /* for pcLint warning */
    system_status = system_status;

    PNE_LOG_FN_EXIT(status);
    return status;
}
#endif
#endif/* FEATURE_PPVR_SUPPORT */

STATUS DBE_API_GetGroupInformation(
            _in_    INPUT_GROUP_INFO_BY_CRID *info_by_crid,
            _out_   CR_EVENT_DATA_OUTPUT *output)
{
    STATUS status = ERROR;

#ifdef FEATURE_PPVR_SUPPORT
#ifdef PPVR_SERIES_SUPPORTED
    PKN_CRID_EVENTS_FILTER pkn_crid_events_filter = {{0},};
    USHORT loop_index = 0;
    INPUT_GROUP_INFO_BY_CRID temp_info_by_crid = {0};
    PKN_STATEMENT_TYPE stmt_type;

    PNE_DECLARE_FUNCTION("DBE_API_GetGroupInformation");
    PNE_LOG_FN_ENTRY();

    do
    {
        if ((NULL == info_by_crid) || (NULL == output))
        {
            PNE_LOG_ERROR(("DBE_API_GetGroupInformation:One of the parameter is NULL"));
            status = ERROR;
            break;
        }
        else
        {
            PNE_LOG_PARAMS(("DBE_API_GetGroupInformation crid type[%lu] ", info_by_crid->type));

            switch(info_by_crid->type)
            {
                case INPUT_GROUP_INFO_BY_CRID_TYPE_CRID_INFO:
                    if ((NULL == info_by_crid->group_ids) || (0 == info_by_crid->num_of_group_ids))
                    {
                        PNE_LOG_ERROR(("DBE_API_GetGroupInformation: no valid group ids to search"));
                        status = ERROR;
                        break;
                    }

                    temp_info_by_crid = *info_by_crid;

                    /* To get list of events matching to given CRID/PUSH IDs */
                    /* In single loop, search is done for the count of 'PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS' crids,
                     * so loop index increased by 5 */
                    for (loop_index = 0; loop_index < info_by_crid->num_of_group_ids;
                            (loop_index += PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS))
                    {
                        /* Assigning group ids to temporary search filter */
                        temp_info_by_crid.group_ids = &info_by_crid->group_ids[loop_index];
                        temp_info_by_crid.num_of_group_ids = info_by_crid->num_of_group_ids - loop_index;

                        /* Ensuring filter having the group ids of maximum 'PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS' as
                         * prepared statement 'PKN_QUERY_GET_CRID_EVENTS' supports only that much.
                         */
                        if (temp_info_by_crid.num_of_group_ids > PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS)
                        {
                            temp_info_by_crid.num_of_group_ids = PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS;
                        }

                        FillCridPushFilter(&temp_info_by_crid, &stmt_type, &pkn_crid_events_filter);
                        PNE_LOG(("DBE_API_GetGroupInformation number of group ids[%u] loop_index[%u] stmt_type[%lu]",
                            temp_info_by_crid.num_of_group_ids, loop_index, stmt_type));

                        if (OK != (status = GetGroupInformation(info_by_crid->type, stmt_type,
                                    &pkn_crid_events_filter, output)))
                        {
                            PNE_LOG_ERROR(("DBE_API_GetGroupInformation: GetGroupInformation failed"));
                            break;
                        }
                        temp_info_by_crid.num_of_events -= output->num_of_results;
                    }
                    break;

                case INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO:
                    FillCridPushFilter(info_by_crid, &stmt_type, &pkn_crid_events_filter);
                    PNE_LOG(("DBE_API_GetGroupInformation stmt_type[%lu]", stmt_type));
                    if (OK != (status = GetGroupInformation(info_by_crid->type, stmt_type,
                                &pkn_crid_events_filter, output)))
                    {
                        PNE_LOG_ERROR(("DBE_API_GetGroupInformation: GetGroupInformation failed"));
                        break;
                    }
                    break;

                default:
                    status = ERROR;
                    break;
            }
        }
    } while (FALSE);

    PNE_LOG_FN_EXIT(status);
#endif
#endif/* FEATURE_PPVR_SUPPORT */
    return status;
}


