/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems.                  *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_search.c
 *  \brief CMDC Plugin which handles GRID request's response.
 *
 *  Responsible for parsing GRID request's response received from CMDC-C,
 *  and inserting the data to grid table.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_cmdc_grid_list.h, dbo_cmdc_db.h
 *
 */
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "apirtc.h"
#include "rtc.h"
#include "sysutils.h"

#include "dp_api.h"
#include "dp_db_search.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_db.h"
#include "dbo_cmdc_task.h"
#include "db_client_api.h"
#include "dbo_cmdc_grid_list.h"
#include "event_db.h"
#include "dbo_cmdc_search.h"
#include "dp_internal.h"
#include "event_cfg.h"
#include "dbo_cmdc_memdbg.h"


/**
 * defines
 */
#define DBO_CMDC_MAX_UPID_LEN                               (16)

#define DBO_CMDC_EVENT_BIT_FLAGS_FREE_CA_MODE_MASK          (1)     /* 0x00000001 */
#define DBO_CMDC_EVENT_BIT_FLAGS_CMDC_ADULT_MASK            (2)     /* 0x00000002 */
#define DBO_CMDC_EVENT_BIT_FLAGS_IS_RECORDABLE_MASK         (12)    /* 0x0000000C */
#define DBO_CMDC_EVENT_BIT_FLAGS_RESTART_AVAILABLE_MASK     (16)    /* 0x00000010 */
#define DBO_CMDC_EVENT_BIT_FLAGS_CATCHUP_AVAILABLE_MASK     (32)    /* 0x00000020 */

#define DBO_CMDC_GRID_SERVICE_INDEX_SHIFT                   (21)
#define DBO_CMDC_GRID_DAY_OFFSET_SHIFT                      (18)
#define DBO_CMDC_GRID_STORAGE_BIT_SHIFT                     (17)
#define DBO_CMDC_GRID_END_TIME_SHIFT                        (0)

#define DBO_CMDC_GRID_SERV_INDEX_MASK                       (0x7FE00000)
#define DBO_CMDC_GRID_DAY_OFFSET_MASK                       (0x001C0000)
#define DBO_CMDC_GRID_STORAGE_BIT_MASK                      (0x00020000)
#define DBO_CMDC_GRID_TIME_MASK                             (0x0001FFFF)
#define DBO_CMDC_END_OF_DAY                                 (86400)
#define DBO_CMDC_GRID_EVENT_DB_ID                           (0)

#define DBO_CMDC_UNICODE_PREFIX                             (0x11)
#define DBO_CMDC_UTF8_PREFIX                                (0x15)

/**
 * typedefs
 */
typedef enum DBO_CMDC_GROUP_TYPE_
{
    DBO_CMDC_GROUP_TYPE_UPID   = 0x01,
    DBO_CMDC_GROUP_TYPE_SERIES = 0x02,
    DBO_CMDC_GROUP_TYPE_PUSH   = 0x04
} DBO_CMDC_GROUP_TYPE;

typedef struct push_info
{
    ULONG   push_id;
    ULONG   push_exp_date;
}PUSH_INFO;

typedef struct _dbo_cmdc_grid_event_info_
{
    USHORT      event_start_day;
    ULONG       event_start_time;
    ULONG       event_duration;
    USHORT      event_id;
    UBYTE       event_genre;
    UBYTE       event_content;
    UBYTE       event_rating;
    UBYTE       event_name[DBO_CMDC_MAX_TITLE_LEN]; /*Max 35 but should add one for null terminator */
    UBYTE       synopsis[DBO_CMDC_MAX_SYNOPSIS_LEN];
    UBYTE       content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    ULONG       event_title_length;
    ULONG       synopsis_length;
    UBYTE       user_nibble;
    CRID_INFO   crid_info;
    PUSH_INFO   push_info;
    ULONG       group_type;
    ULONG       flags;
}DBO_CMDC_GRID_EVENT_INFO;

typedef SYSTEM_STATUS (*DBO_CMDC_UPDATE_GRID_RESPONSE_PROP_HDLR)(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );


/**
 * static function prototypes
 */
static SYSTEM_STATUS GetServiceRefFromSysLoc(
                                            SYSTEMLOCATOR_Handle    sysloc_hndl,
                                            SERVICE_REF             *service_ref
                                            );

static SYSTEM_STATUS GetGridResponseServiceRef(
                                        CMDC_API_Object_Handle  service_obj_hndl,
                                        SERVICE_REF             *service_ref
                                        );

static SYSTEM_STATUS UpdateGridResponseChain(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static ULONG ExtractGridWindowDetailedContent(
                                    CMDC_API_Object_Handle      service_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    SERVICE_REF                 *service_ref
                                    );

static SYSTEM_STATUS UpdateGridListResultsToDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    );

static SYSTEM_STATUS UpdateGridResponseStartDayTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseDuration(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseEventId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseGenre(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseParentalRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseSynopsis(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

#ifdef SERIES_LINK

static SYSTEM_STATUS UpdateGridResponseUpid(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseUpidExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseSeriesID(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseSeriesIDExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponsePushID(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponsePushIDExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseGroupType(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );
#endif  /* SERIES_LINK */

static SYSTEM_STATUS UpdateGridResponseUserNibble(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );

static SYSTEM_STATUS UpdateGridResponseFlags(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );


static SYSTEM_STATUS UpdateGridResponseContentIdentifier(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
static SYSTEM_STATUS UpdateGridResponseCMDCProgramId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    );
#endif

/**
 * static variable declarations
 */
static DBO_CMDC_UPDATE_GRID_RESPONSE_PROP_HDLR f_dbo_cmdc_grid_response[] = {
                                                UpdateGridResponseStartDayTime,
                                                UpdateGridResponseDuration,
                                                UpdateGridResponseEventId,
                                                UpdateGridResponseGenre,
                                                UpdateGridResponseParentalRating,
                                                UpdateGridResponseTitle,
                                                UpdateGridResponseSynopsis,
#ifdef SERIES_LINK
                                                UpdateGridResponseUpid,
                                                UpdateGridResponseUpidExpiry,
                                                UpdateGridResponseSeriesID,
                                                UpdateGridResponseSeriesIDExpiry,
                                                UpdateGridResponsePushID,
                                                UpdateGridResponsePushIDExpiry,
                                                UpdateGridResponseGroupType,
#endif  /* SERIES_LINK */
                                                UpdateGridResponseUserNibble,
                                                UpdateGridResponseFlags,
                                                UpdateGridResponseContentIdentifier,
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
                                                UpdateGridResponseCMDCProgramId,
#endif
                                                NULL
                                                };
extern void CreateContentIdentifier(CMDC_API_Object_Handle  content_obj_hndl,
                                      ULONG              content_type,
                                      uint8_t           *content_identifier
                                     );
/*******************************************************************************
 *
 *  Function Name : GetGridResponseServiceRef
 *  Description   : This function extracts service-reference(DVB Triplet) from
 *                  system-locator handle.
 *  Parameters    : [in]sysloc_hndl - system locator handle.
 *                  [out]service_ref - extracted service reference info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to retrieve service reference.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetServiceRefFromSysLoc(
                                            SYSTEMLOCATOR_Handle    sysloc_hndl,
                                            SERVICE_REF             *service_ref
                                            )
{
    uint32_t        property_value = 0U;
    SYSTEM_STATUS   ret_status = SYSTEMLOCATOR_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* Get the Service Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(sysloc_hndl,
                                                  SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                  &property_value);
    service_ref->service_id = (USHORT)property_value;

    /* Get the TS Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(sysloc_hndl,
                                                  SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                  &property_value);
    service_ref->transport_stream_id = (USHORT)property_value;

    /* Get the Original NW Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(sysloc_hndl,
                                                  SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                  &property_value);
    service_ref->original_network_id = (USHORT)property_value;

    if(SYSTEMLOCATOR_STATUS_OK != ret_status)
    {
        memset(service_ref, 0x00, sizeof(SERVICE_REF));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetGridResponseServiceRef
 *  Description   : This function retrieves service-reference(DVB Triplet) this
 *                  content belongs to from CMDC-C.Service reference retrieved
 *                  from CMDC-C is in systemlocator format, and needs extraction.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [out]service_ref - extracted service reference info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to retrieve service reference.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS GetGridResponseServiceRef(
                                        CMDC_API_Object_Handle  service_obj_hndl,
                                        SERVICE_REF             *service_ref
                                        )
{
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle    service_ref_loc_hndl = SYSTEMLOCATOR_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Create_PropertyLocator(service_obj_hndl,
                                          CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
                                          0,
                                          &num_result_elems,
                                          &service_ref_loc_hndl);

    if((SYSTEMLOCATOR_NULL_HANDLE != service_ref_loc_hndl) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != service_ref_loc_hndl)
      )
    {
        /* Get the Service Reference */
        (void)GetServiceRefFromSysLoc(service_ref_loc_hndl,
                                      service_ref);

        SYSTEMLOCATOR_Delete(service_ref_loc_hndl);
        ret_status = DP_API_STATUS_OK;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseChain
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various GRID content
 *                  properties. Failure to retrieve one property will break the
 *                  chain, but currently all functions are returing SUCCESS
 *                  status even though they failed to retrieve a property.
 *                  It is the responsibility of the application in deciding the
 *                  behaviour if they encounter any missing propertie(s).
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseChain(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CMDC_UPDATE_GRID_RESPONSE_PROP_HDLR *grid_resp_chain = f_dbo_cmdc_grid_response;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    while(NULL != *grid_resp_chain)
    {
        ret_status = (*grid_resp_chain++)(content_obj_hndl,
                                          plugin_int_info,
                                          grid_event_info);
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ExtractGridWindowDetailedContent
 *  Description   : This function extracts all the contents returned in a single
 *                  service. At first number of events returned for a service
 *                  is retrieved from CMDC-C. Then for each content/event
 *                  an object handle is retrieved from CMDC-C, and using this
 *                  handle all the properties of the content are retrieved and
 *                  inserted into the database.
 *  Parameters    : [in]service_obj_hndl - object handle of 'service' resouce.
 *                  [in]plugin_int_info - pointer to plugin internal data struct.
 *                  [in]db_serv_indx - index number of the service in service DB.
 *  Changes       :
 *  Returns       : ULONG -
number of events inserted into database.
 *
 ******************************************************************************/
static ULONG ExtractGridWindowDetailedContent(
                                    CMDC_API_Object_Handle      service_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    SERVICE_REF                 *service_ref
                                    )
{
    int                         sqlite_status = SQLITE_ERROR;
    uint32_t                    event_indx = 0U;
    uint32_t                    num_events_available = 0U;
    ULONG                       num_events_copied = 0U;
    sqlite_int64                row_id_key = 0U;
    uint32_t                    num_result_elems = 1U;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    CMDC_API_Object_Handle      content_obj_hndl = CMDC_API_INVALID_HANDLE;
    DBO_CMDC_GRID_EVENT_INFO    grid_event_info = {0};
    sqlite_int64                service_triplet = 0;
    DBO_SEARCH_REQ_SESSION      *req_session_info;
    ULONG                       request_window_start_time = 0;
    NDS_TIME                    nds_time;
    USHORT                      day_offset = 0;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyCount(service_obj_hndl,
                                     CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                     &num_events_available);

    DBO_CMDC_LOG_INFO1(("num_events_available = %d", num_events_available));

    /* ULive02311378: Earlier Row ID was calculated using service triplet and event start time. And while retrieving the list, sorting was done on
       value of Row ID. But this was going for a toss in case of day cross over events, i.e, the events which would start at 11.30pm the previous day
       would end up having a greater Row ID than the events starting from 0:00 am, the next day . To resolve this issue, below steps are undertaken
       keeping both +ve and -ve grid usecase.
     1) Retrieve the start time of the grid request window and hence the MJD of the same.
     2) Day offset is the difference between the MJD of request window size & number of days supported in reverse EPG(config value) .
     If config value is less than 5(5 is chosen just as a precautionary that event will not last for 5 days practically), then we take the difference of MJD
     and Reference value so that 'day offset' is always less than 'Event Start day' for further calculation as below.
     3) Row ID is calculated as earlier with the only difference that, we consider the day offset also. */

    req_session_info = (DBO_SEARCH_REQ_SESSION*)(plugin_int_info->session_info);
    request_window_start_time = req_session_info->filter.gs_filter.start_time;

    ConvertTimeStampToNdsTime(request_window_start_time,&nds_time);

    day_offset = (g_dbe_configurations.max_no_days_supported_in_repg < MAX_REFERENCE_DAY_VALUE)?
       (nds_time.mjd - MAX_REFERENCE_DAY_VALUE):(nds_time.mjd - g_dbe_configurations.max_no_days_supported_in_repg);

    for(event_indx = 0U; event_indx < num_events_available; event_indx++)
    {
        memset(&grid_event_info,
               0x00,
               sizeof(DBO_CMDC_GRID_EVENT_INFO));

        (void)DP_SQLITE3_RESET((sqlite3_stmt *)plugin_int_info->insert_prep_stmt_handle);
        (void)DP_SQLITE3_CLEAR_BINDINGS((sqlite3_stmt *)plugin_int_info->insert_prep_stmt_handle);

        num_result_elems = 1U;
        content_obj_hndl = CMDC_API_INVALID_HANDLE;
        (void)CMDC_API_Get_PropertyObject(service_obj_hndl,
                                          CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                          event_indx,
                                          &num_result_elems,
                                          &content_obj_hndl);

        if(CMDC_API_INVALID_HANDLE != content_obj_hndl)
        {
            int_status = UpdateGridResponseChain(content_obj_hndl,
                                                 plugin_int_info,
                                                 &grid_event_info);

            if(DP_API_STATUS_OK == int_status)
            {
                service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                                            service_ref->original_network_id,
                                                            service_ref->transport_stream_id,
                                                            service_ref->service_id);

                row_id_key = ((service_triplet << 16) | (((grid_event_info.event_start_day - day_offset)*1440) +
                                (grid_event_info.event_start_time / 60)));

                /* bind row id */
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        plugin_int_info->insert_prep_stmt_handle,
                                        DP_DB_GRID_INSERT_BIND_ROW_ID,
                                        row_id_key)))
                {
                    int_status = DP_API_STATUS_NOT_OK;
                    DBO_CMDC_LOG_ERROR(("sqlite3_bind_int64(row_id_key: %llu) failed with 0x%08X[%s]",
                                        row_id_key, sqlite_status,
                                        sqlite3_errmsg(plugin_int_info->db_context)));
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                        plugin_int_info->insert_prep_stmt_handle,
                                        DP_DB_GRID_INSERT_BIND_GS_SESSION_HANDLE,
                                        (int)(((DBO_SEARCH_REQ_SESSION *)plugin_int_info->session_info)->caller_data))))
                {
                    int_status = DP_API_STATUS_NOT_OK;
                    DBO_CMDC_LOG_ERROR(("sqlite3_bind_int(session_handle: %d) failed with 0x%08X [%s]",
                        ((DBO_SEARCH_REQ_SESSION *)plugin_int_info->session_info)->caller_data,
                        sqlite_status, sqlite3_errmsg(plugin_int_info->db_context)));
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        plugin_int_info->insert_prep_stmt_handle,
                                        DP_DB_GRID_INSERT_BIND_SERV_TRIPLET,
                                        service_triplet)))
                {
                    int_status = DP_API_STATUS_NOT_OK;
                    DBO_CMDC_LOG_ERROR(("sqlite3_bind_int64(service_triplet: %llu) failed with 0x%08X[%s]",
                                        service_triplet, sqlite_status,
                                        sqlite3_errmsg(plugin_int_info->db_context)));
                }
                else if (SQLITE_DONE != (sqlite_status = sqlite3_step(
                                            plugin_int_info->insert_prep_stmt_handle)))
                {
                    int_status = DP_API_STATUS_NOT_OK;
                    DBO_CMDC_LOG_ERROR(("sqlite3_step failed, sqlite_status = %d",
                                        sqlite_status));
                }
                else
                {
                    num_events_copied++;
                    int_status = DP_API_STATUS_OK;

                    DBO_CMDC_LOG_INFO1(("[%llu][%s]ONID:%u TSID:%u SID:%u Start.Day:%u ",
                                            row_id_key,
                                            grid_event_info.event_name,
                                            service_ref->original_network_id,
                                            service_ref->transport_stream_id,
                                            service_ref->service_id,
                                            grid_event_info.event_start_day));
                }
            }
        }
    }
    DBO_CMDC_LOG_FN_EXIT(num_events_copied);
    return num_events_copied;
}



/*******************************************************************************
 *
 *  Function Name : UpdateGridListResultsToDB
 *  Description   : This function extracts all the contents returned for all
 *                  services. At first number of services returned for a GRID
 *                  query is retrieved from CMDC-C. Then for each service an
 *                  object handle is retrieved from CMDC-C, and using this
 *                  handle all the content information is pulled.
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridListResultsToDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    )
{
    ULONG                   serv_indx = 0U;
    uint32_t                num_services = 0U;
    uint32_t                num_result_elems = 1U;
    SERVICE_REF             service_ref = {0};
    CMDC_API_Object_Handle  service_obj_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyCount(cmdc_resp_info->response.response_handle,
                                     CMDC_API_PROPERTY_SERVICE_OBJECT,
                                     &num_services);

    for(serv_indx = 0U; serv_indx < num_services; serv_indx++)
    {
        num_result_elems = 1U;
        service_obj_hndl = CMDC_API_INVALID_HANDLE;
        (void)CMDC_API_Get_PropertyObject(cmdc_resp_info->response.response_handle,
                                          CMDC_API_PROPERTY_SERVICE_OBJECT,
                                          serv_indx,
                                          &num_result_elems,
                                          &service_obj_hndl);

        if(CMDC_API_INVALID_HANDLE != service_obj_hndl)
        {
            memset(&service_ref, 0x00, sizeof(SERVICE_REF));

            /* ExtractServiceRef, LimitServiceCount, ExtractEventInfo */
            (void)GetGridResponseServiceRef(service_obj_hndl,
                                            &service_ref);

            (void)ExtractGridWindowDetailedContent(service_obj_hndl,
                                                   &(plugin_info->dbo_plugin_internal),
                                                   &service_ref);
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


static SYSTEM_STATUS UpdateGridResponseContentIdentifier(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int           sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    CreateContentIdentifier(content_obj_hndl, CMDC_API_PB_CONTENT_SOURCE_LTV,
                            &grid_event_info->content_identifier[0]);

    DBO_CMDC_LOG_INFO1(("Source - LTV, content_identifier = %s", grid_event_info->content_identifier));

    sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                      DP_DB_GRID_INSERT_BIND_CONTENT_IDENTIFIER,
                                      (char *)grid_event_info->content_identifier,
                                      (int)strlen((const char *)grid_event_info->content_identifier),
                                      SQLITE_TRANSIENT);
    if(SQLITE_OK != sqlite_status)
    {
        ret_status = DP_API_STATUS_NOT_OK;
        DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseStartDayTime
 *  Description   : This function retrieves broadcastDateTime of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseStartDayTime(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    NDS_TIME            nds_time = {0};
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE broadcast_datetime = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                               0U,
                                               &num_result_elems,
                                               &broadcast_datetime);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ConvertTimeStampToNdsTime(broadcast_datetime,
                                  &nds_time);

        grid_event_info->event_start_day = nds_time.mjd;
        grid_event_info->event_start_time = nds_time.mutc;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_START_DAY,
                                         (int)grid_event_info->event_start_day);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseDuration
 *  Description   : This function retrieves duration(in milli-seconds) of the
 *                  content from CMDC-C, and binds the retrieved value to prepare
 *                  statement of DP_DB_GRID_SQL_GS_STMT_INSERT query. Duration of the
 *                  content is rounded-off to next nearest second.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseDuration(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        int_prop_data = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                           0U,
                                           &num_result_elems,
                                           &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        grid_event_info->event_duration = (int_prop_data / 1000);
        if(500 <= (int_prop_data % 1000))
        {
            grid_event_info->event_duration += 1;
        }

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_DURATION,
                                         (int)grid_event_info->event_duration);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseEventId
 *  Description   : This function retrieves eventId of the content from CMDC-C
 *                  and binds the retrieved value to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseEventId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        num_result_elems = 1U;
    uint32_t        int_prop_data = 0U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                           0U,
                                           &num_result_elems,
                                           &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        grid_event_info->event_id = (USHORT)int_prop_data;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_EVENT_ID,
                                         (int)int_prop_data);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseGenre
 *  Description   : This function retrieves genre of the content from CMDC-C in
 *                  system-string format, and genre-subgenre are extracted from
 *                  this system-string. Finally genre-subgenre are binded to
 *                  prepare statement of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 *  TODO          : Currently this function supports extraction of one genre.
 *                  But there can be multiple genres associated to a content.
 *                  Extraction of multiple genres to be supported if required
 *                  in future.
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseGenre(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    SYSTEMSTRING_Handle genre_str_hndl = SYSTEMSTRING_NULL_HANDLE;
    UBYTE               main_genre  = 0U;
    UBYTE               sub_genre  = 0U;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Create_PropertyString(content_obj_hndl,
                                         CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                         0U,
                                         &num_result_elems,
                                         &genre_str_hndl);
    if(SYSTEMSTRING_NULL_HANDLE != genre_str_hndl)
    {
        int_status = DBO_CMDC_SystemStringGetContentGenre(
                        genre_str_hndl, &main_genre, &sub_genre);
        if (DP_API_STATUS_OK == int_status)
        {
            grid_event_info->event_genre = COMPUTE_GENRE(main_genre, sub_genre);

            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_GRID_INSERT_BIND_GENRE,
                                             (int)main_genre);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                    sqlite_status));
            }

            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_GRID_INSERT_BIND_SUB_GENRE,
                                             (int)sub_genre);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                    sqlite_status));
            }
        }
        SYSTEMSTRING_Destroy(genre_str_hndl);
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseParentalRating
 *  Description   : This function retrieves parental-rating of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseParentalRating(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        parental_rating = 0U;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    int_status = DBO_CMDC_GetParentalRating(content_obj_hndl,
                                            &parental_rating);
    if(DP_API_STATUS_OK == int_status)
    {
        grid_event_info->event_rating = parental_rating;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_PARENTAL_RATING,
                                         (int)parental_rating);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseTitle
 *  Description   : This function retrieves title of the content from CMDC-C in
 *                  system-string format, and plain-string is extracted from the
 *                  system-string. UTF8 or UTF16 encoding is choosen based on
 *                  least number of bytes that string occupies. This plain-string
 *                  is compressed using Huffman algorithm and then binded to
 *                  prepare statement of the DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseTitle(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    UBYTE               event_title[DBO_CMDC_MAX_TITLE_LEN] = {0};
    ULONG               event_title_length = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle title_str_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    grid_event_info->event_title_length = 0U;
    grid_event_info->event_name[0] = '\0';

    CMDC_API_Create_PropertyString(content_obj_hndl,
                                   CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                   0U,
                                   &num_result_elems,
                                   &title_str_hndl);
    if(SYSTEMSTRING_NULL_HANDLE != title_str_hndl)
    {
        int_status = DPUTIL_SystemStringGetBytes(title_str_hndl,
                                                 event_title,
                                                 DBO_CMDC_MAX_TITLE_LEN,
                                                 &event_title_length);

        if((DP_API_STATUS_OK == int_status) &&
           (event_title_length > 0U)
          )
        {
            grid_event_info->event_title_length = event_title_length;
            memcpy(grid_event_info->event_name,
                   event_title,
                   event_title_length);

            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_GRID_INSERT_BIND_EVENT_NAME,
                                              (char *)event_title,
                                              (int)event_title_length,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                    sqlite_status));
            }
        }

        SYSTEMSTRING_Destroy(title_str_hndl);
        title_str_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseSynopsis
 *  Description   : This function retrieves synopsis of the content from CMDC-C
 *                  in system-string format, and plain-string is extracted from
 *                  the system-string. UTF8 or UTF16 encoding is choosen based on
 *                  least number of bytes that string occupies. This plain-string
 *                  is compressed using Huffman algorithm and then binded to
 *                  prepare statement of the DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseSynopsis(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    ULONG               synopsis_len = 0U;
    UBYTE               event_synopsis[DBO_CMDC_MAX_SYNOPSIS_LEN] = {0};
    uint32_t            num_result_elems = 1U;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle synopsis_str_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    grid_event_info->synopsis_length = 0U;
    grid_event_info->synopsis[0] = '\0';

    (void)CMDC_API_Create_PropertyString(content_obj_hndl,
                                         CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                         0U,
                                         &num_result_elems,
                                         &synopsis_str_hndl);
    if(SYSTEMSTRING_NULL_HANDLE != synopsis_str_hndl)
    {
        int_status = DPUTIL_SystemStringGetBytes(synopsis_str_hndl,
                                                 event_synopsis,
                                                 DBO_CMDC_MAX_SYNOPSIS_LEN,
                                                 &synopsis_len);

        if((DP_API_STATUS_OK == int_status) &&
           (synopsis_len > 0U)
          )
        {
            grid_event_info->synopsis_length = synopsis_len;
            memcpy(grid_event_info->synopsis,
                   event_synopsis,
                   synopsis_len);

            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_GRID_INSERT_BIND_SYNOPSIS,
                                              (char *)event_synopsis,
                                              (int)synopsis_len,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                    sqlite_status));
            }
        }

        SYSTEMSTRING_Destroy(synopsis_str_hndl);
        synopsis_str_hndl = SYSTEMSTRING_NULL_HANDLE;
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


#ifdef SERIES_LINK
/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseUpid
 *  Description   : This function retrieves UPID (unique program identifer) of
 *                  the content from CMDC-C, and binds the retrieved value to
 *                  prepare statement of DP_DB_GRID_SQL_GS_STMT_INSERT query. At first
 *                  object handle for 'relatedMaterial' resource is retrieved
 *                  from CMDC-C, and using that object handle 'otherIdentifier'
 *                  property is retrieved in system-string format. String encoded
 *                  in system-string is of the form upid~upidValue which will
 *                  be interpreted to get UPID value.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseUpid(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                     sqlite_status = SQLITE_ERROR;
    UBYTE                   upid_buffer[DBO_CMDC_MAX_UPID_LEN] = {0};
    ULONG                   upid_buf_actual_len = 0U;
    ULONG                   upid = 0U;
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     other_identifier_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Object_Handle  related_material_obj_hndl = CMDC_API_INVALID_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyObject(content_obj_hndl,
                                              CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
                                              0U,
                                              &num_result_elems,
                                              &related_material_obj_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        num_result_elems = 1U;
        (void)CMDC_API_Create_PropertyString(related_material_obj_hndl,
                                             CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                                             0U,
                                             &num_result_elems,
                                             &other_identifier_hndl);

        if(SYSTEMSTRING_NULL_HANDLE != other_identifier_hndl)
        {
            (void)DBO_CMDC_SystemStringGetBytes(other_identifier_hndl,
                                                upid_buffer,
                                                DBO_CMDC_MAX_UPID_LEN,
                                                &upid_buf_actual_len);

            upid = ConvertAsciiToUnsignedint(
                        (UBYTE*)(strstr((const char *)upid_buffer, "~")) + 1U);

            grid_event_info->crid_info.upid = upid;
            grid_event_info->group_type |= DBO_CMDC_GROUP_TYPE_UPID;

            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_GRID_INSERT_BIND_UPID,
                                             (int)upid);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                    sqlite_status));
            }

            SYSTEMSTRING_Destroy(other_identifier_hndl);
            other_identifier_hndl = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseUpidExpiry
 *  Description   : This function retrieves UPID (unique program identifer)
 *                  expiry of the content from CMDC-C, and binds the retrieved
 *                  value to prepare statement of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseUpidExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    NDS_TIME            nds_time = {0};
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE upid_expiry_time = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                               0U,
                                               &num_result_elems,
                                               &upid_expiry_time);

    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ConvertTimeStampToNdsTime(upid_expiry_time,
                                  &nds_time);

        grid_event_info->crid_info.upid_exp_date = nds_time.mjd;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_UPID_EXPIRY_DATE,
                                         (int)nds_time.mjd);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseSeriesID
 *  Description   : This function retrieves seriesId of the content from CMDC-C,
 *                  and binds the retrieved value to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseSeriesID(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        series_id = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                           0U,
                                           &num_result_elems,
                                           &series_id);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        grid_event_info->crid_info.series_id = series_id;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_GROUP_ID,
                                         (int)series_id);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseSeriesIDExpiry
 *  Description   : This function retrieves seriesId expiry of the content from
 *                  CMDC-C, and binds the retrieved value to prepare statement
 *                  of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseSeriesIDExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    NDS_TIME            nds_time = {0};
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE series_id_expiry_time = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                               0,
                                               &num_result_elems,
                                               &series_id_expiry_time);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ConvertTimeStampToNdsTime(series_id_expiry_time,
                                  &nds_time);

        grid_event_info->crid_info.series_exp_date = nds_time.mjd;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_GROUP_EXPIRY_DATE,
                                         (int)nds_time.mjd);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponsePushID
 *  Description   : This function retrieves PushId of the content from CMDC-C
 *                  and binds the retrieved value to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponsePushID(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        push_id = 0U;
    uint32_t        num_result_elems = 1U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,
                                           0,
                                           &num_result_elems,
                                           &push_id);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        grid_event_info->push_info.push_id = push_id;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_GROUP_ID,
                                         (int)push_id);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponsePushIDExpiry
 *  Description   : This function retrieves PushId  expiry of the content from
 *                  CMDC-C and binds the retrieved value to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponsePushIDExpiry(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    uint32_t            num_result_elems = 1U;
    NDS_TIME            nds_time = {0};
    SYSTEM_STATUS       cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE pushid_expiry_time = SYSTEMTIME_TIMEDATE_INVALID;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Create_PropertyTime(content_obj_hndl,
                                               CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,
                                               0,
                                               &num_result_elems,
                                               &pushid_expiry_time);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        ConvertTimeStampToNdsTime(pushid_expiry_time,
                                  &nds_time);

        grid_event_info->push_info.push_exp_date = nds_time.mjd;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_GROUP_EXPIRY_DATE,
                                         (int)nds_time.mjd);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseGroupType
 *  Description   : This function retrieves groupType of the content from CMDC-C,
 *                  and maps it to corresponding GSA group video type. This GSA
 *                  mapped value is the binded to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseGroupType(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int         sqlite_status = SQLITE_ERROR;
    uint32_t    num_result_elems = 1U;
    uint32_t    cmdc_group_type = CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyInt(content_obj_hndl,
                                   CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
                                   0U,
                                   &num_result_elems,
                                   &cmdc_group_type);

    if(CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF != cmdc_group_type)
    {
        switch(cmdc_group_type)
        {
            case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
            {
                grid_event_info->group_type |= DBO_CMDC_GROUP_TYPE_SERIES;
                break;
            }

            case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
            {
                grid_event_info->group_type |= DBO_CMDC_GROUP_TYPE_PUSH;
                break;
            }

            default:
                break;
        }
    }
    else
    {
        /* groupType is only valid for content type "group"
         * Populate groupType in DBE for content type "instance" with valid seriesId
         * content type is LTV as it is grid response
         */
        if(grid_event_info->crid_info.series_id != INVALID_SERIES_ID)
        {
            grid_event_info->group_type |= DBO_CMDC_GROUP_TYPE_SERIES;
        }
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_GRID_INSERT_BIND_GROUP_TYPE,
                                     (int)grid_event_info->group_type);
    if(SQLITE_OK != sqlite_status)
    {
        DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}
#endif  /* SERIES_LINK */


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseUserNibble
 *  Description   : This function retrives userNibbles of the content from CMDC-C
 *                  in system-string format, and plain-string is extracted from
 *                  system-string.
This plain-string is then binded to prepare
 *                  statement of DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseUserNibble(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                 sqlite_status = SQLITE_ERROR;
    UBYTE               event_content = 0U;
    uint32_t            num_result_elems = 1U;
    SYSTEMSTRING_Handle user_nibble_hndl = SYSTEMSTRING_NULL_HANDLE;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    (void)CMDC_API_Create_PropertyString(content_obj_hndl,
                                         CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                         0U,
                                         &num_result_elems,
                                         &user_nibble_hndl);
    if(SYSTEMSTRING_NULL_HANDLE != user_nibble_hndl)
    {
        GetContentBits(user_nibble_hndl,
                       &event_content);

        grid_event_info->event_content = event_content;

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_USER_NIBBLES,
                                         (int)event_content);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }

        SYSTEMSTRING_Destroy(user_nibble_hndl);
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseFlags
 *  Description   : This function retrieves various attributes of the content
 *                  from CMDC-C, and binds them to prepare statement of
 *                  DP_DB_SEARCH_SQL_STMT_INSERT query. Currently this function
 *                  retrieves isSeries, isDRMFree, isRestartAvailable,
 *                  isCatchUpAvailable attributes.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve all the attributes or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseFlags(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int                     sqlite_status = SQLITE_ERROR;
    uint32_t                num_result_elems = 1U;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle  drm_obj_hndl = CMDC_API_INVALID_HANDLE;
    CMDC_API_Boolean_Type_t bool_value = CMDC_API_BOOLEAN_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    /* Free-CA-Mode */
    cmdc_status = CMDC_API_Get_PropertyObject(content_obj_hndl,
                                              CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES,
                                              0U,
                                              &num_result_elems,
                                              &drm_obj_hndl);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        num_result_elems = 1U;
        (void)CMDC_API_Get_PropertyBool(drm_obj_hndl,
                                        CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
                                        0U,
                                        &num_result_elems,
                                        &bool_value);
        if(CMDC_API_BOOLEAN_TRUE == bool_value)
        {
            grid_event_info->flags |= DBO_CMDC_EVENT_BIT_FLAGS_FREE_CA_MODE_MASK;
        }
    }

    /* Restart-Available */
    num_result_elems = 1U;
    bool_value = CMDC_API_BOOLEAN_UNDEF;
    (void)CMDC_API_Get_PropertyBool(content_obj_hndl,
                                    CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,
                                    0,
                                    &num_result_elems,
                                    &bool_value);
    if(CMDC_API_BOOLEAN_TRUE == bool_value)
    {
        grid_event_info->flags |= DBO_CMDC_EVENT_BIT_FLAGS_RESTART_AVAILABLE_MASK;
    }

    /* Catchup-Available */
    num_result_elems = 1U;
    bool_value = CMDC_API_BOOLEAN_UNDEF;
    (void)CMDC_API_Get_PropertyBool(content_obj_hndl,
                                    CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE,
                                    0,
                                    &num_result_elems,
                                    &bool_value);
    if(CMDC_API_BOOLEAN_TRUE == bool_value)
    {
        grid_event_info->flags |= DBO_CMDC_EVENT_BIT_FLAGS_CATCHUP_AVAILABLE_MASK;
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_GRID_INSERT_BIND_FLAGS,
                                     (int)grid_event_info->flags);
    if(SQLITE_OK != sqlite_status)
    {
        DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
/*******************************************************************************
 *
 *  Function Name : UpdateGridResponseCMDCProgramId
 *  Description   : This function retrieves cmdcprogramId of the content from CMDC-C
 *                  and binds the retrieved value to prepare statement of
 *                  DP_DB_GRID_SQL_GS_STMT_INSERT query.
 *  Parameters    : [in]content_obj_hndl - object handle of 'content' resource.
 *                  [in]plugin_int_info - pointer to plugin internal structure.
 *                  [in-out]grid_event_info - pointer to the grid response struct.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, irrespective whether Plugin able
 *                  to retrieve the property or not.
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateGridResponseCMDCProgramId(
                                    CMDC_API_Object_Handle      content_obj_hndl,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_CMDC_GRID_EVENT_INFO    *grid_event_info
                                    )
{
    int             sqlite_status = SQLITE_ERROR;
    uint32_t        num_result_elems = 1U;
    uint32_t        int_prop_data = 0U;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_Get_PropertyInt(content_obj_hndl,
                                           CMDC_API_PROPERTY_CONTENT_I_CMDC_PROGRAM_ID,
                                           0U,
                                           &num_result_elems,
                                           &int_prop_data);
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
         sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_GRID_INSERT_BIND_CMDC_PROGRAM_ID,
                                         (int)int_prop_data);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                sqlite_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}
#endif


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessGridListResponse
 *  Description   : This is the handler for GRID responses. Based on the state
 *                  of the GRID session, response received from CMDC-C will be
 *                  ignored or taken for further processing(retrieval of the data
 *                  and insertion data into GRID database).
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to process SEARCH response
 *                  succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_ProcessGridListResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_int_info = &(plugin_info->dbo_plugin_internal);

    DBO_CMDC_LOG_INFO1(("CMDC response status = 0x%X, total results = %d",
                        cmdc_resp_info->response.status,
                        cmdc_resp_info->response.total));

    if(CMDC_API_STATUS_OK == cmdc_resp_info->response.status)
    {
        plugin_int_info->total_available_results = cmdc_resp_info->response.total;
        plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC errorId = %d, errorSource = %d",
                            cmdc_resp_info->error_info.errorId,
                            cmdc_resp_info->error_info.errorSource));

        if(CMDC_API_ERROR_ID_DATA_UNAVAILABLE == cmdc_resp_info->error_info.errorId)
        {
            plugin_int_info->total_available_results = 0U;
            plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
        }
        else
        {
            plugin_int_info->total_available_results = 0U;
            plugin_int_info->search_status = DBO_SEARCH_STATUS_FAILED;
        }
    }

    if(0U != plugin_int_info->total_available_results)
    {
        UpdateGridListResultsToDB(cmdc_resp_info,
                                  plugin_info);
    }

    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                        plugin_info);

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

