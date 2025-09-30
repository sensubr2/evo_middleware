/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CLOUD sync
*  Task/Module Name    : linear booking sync
*  File Name           : linear_booking_sync.c
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file implements the functions required to update the
*                   changes related to local booking to cloud

******************************************************************************/

/* include files */
#include <stdint.h>
#include "diag_log.h"
#include "apippm.h"
#include "apicagen.h"

#include "threadpool_api.h"
#include "systemutil_ctx.h"
#include "safe_lib.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "systemutil_json.h"
#include "systemutil_hash_md5.h"

#include "vwsc_common.h"

#include "db_client_api.h"
#include "dp_db_planner.h"
#include "xtv1_037.h"

#include "content_util.h"

#include "cloudsync.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "cloud_sync.h"
#include "locator.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "linear_booking.h"
#include "linear_booking_lps.h"
#include "vws_ref_error.h"

#include "dpp_service_api.h"
#include "memcfg.h"
#include "apirtc.h"

#include "systemconfig.h"

#define MAX_URL_LENGTH (256)
#define MAX_PAYLOAD_LEN (15 * 1024)

#define NUM_DB_FETCH_PROPERTIES     14

#define LINEAR_BOOKING_SYNC_THREAD_NAME             ("LINEAR_BOOKING_SYNC_THREAD")
#define LPS_ASYNC_BOOKING_PREFIX                    "lps/v1/async/dthBookings/"
#define LINEAR_BOOKING_FEATURE_CONFIG               "LINEAR_BOOKING_FEATURE_CONFIG"
#define TOTAL_TIME_TO_SYNC_WITH_CURRENT_EVENTS_IN_MINS "TOTAL_TIME_TO_SYNC_WITH_CURRENT_EVENTS_IN_MINS"
#define TOTAL_TIME_TO_SYNC_FOR_PAST_EVENTS_IN_MINS      "TOTAL_TIME_TO_SYNC_FOR_PAST_EVENTS_IN_MINS"
#define TOTAL_TIME_TO_SYNC_FOR_FUTURE_EVENTS_IN_MINS   "TOTAL_TIME_TO_SYNC_FOR_FUTURE_EVENTS_IN_MINS"
#define PREFERRENCE_TO_GO_TO_CONNECTED_MODE_FROM_TLC    "PREFERRENCE_TO_GO_TO_CONNECTED_MODE_FROM_TLC"

#define LINEAR_BOOKING_MAX_ASYNC_RETRY_COUNT        (3)
/* this is the size of single booking payload by considering below items now.
 *
 * {
 *  "actions":      [{
 *          "action":       "PUT",
 *          "bookings":     [{
 *                "dthBookingId": "PED:PVR://10-2873476579",
 *                "bookingType":  "EVENT",
 *                "state":        "RECORDING",
 *                "eventStartTime":       "2020-03-16T07:15:00.000Z",
 *                "eventDuration":        "PT0H15M0S",
 *                "Channel":      "4",
 *                "lastModified": "2020-03-16T07:17:37.260Z",
 *                "failureReason":        "0",
 *                "partial":      false,
 *                "recordingStartTime":   "2020-03-16T07:15:57.000Z",
 *                "recordingDuration":    "PT0H0M0S",
 *                "groupType":    "SHOW",
 *                "signupId": "1-2873476579",
 *                "createRecurrence": true,
 *                "md5":  "d8ea44 fff9ba12c972099df19ba7057",
 *                "shadow":       true
 *        }]
 *  }]
 * }
 *
 */

/* value of MAX_PAYLOAD_BOOKING_LENGTH is mentioned as bytes */
#define MAX_PAYLOAD_BOOKING_LENGTH                  (650)

/*http request payload*/
typedef struct LINEAR_BOOKING_HTTP_PAYLOAD_
{
    const char *payload;
    uint32_t data_left;
}LINEAR_BOOKING_HTTP_PAYLOAD;

typedef struct LINEAR_BOOKING_HTTP_REQUEST_DATA_
{
    LINEAR_BOOKING_LPS_REQ_TYPE req_type;
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B];
}LINEAR_BOOKING_HTTP_REQUEST_DATA;


/*data passed to HTTP as cookie ; received back in response*/
typedef struct LINEAR_BOOKING_LPS_RESP_DATA_
{
    LINEAR_BOOKING_LPS_REQ_TYPE req_type;
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B];
    LINEAR_BOOKING_HTTP_PAYLOAD * req_ptr;
    const char* req_payload;
    uint8_t *http_response_buffer;
    uint32_t http_response_buffer_len;
}LINEAR_BOOKING_LPS_RESP_DATA;


/* HTTP async response event. */
typedef struct LINEAR_BOOKING_PERFORM_SYNC_PL_
{
    LINEAR_BOOKING_IDENTIFIER_TYPE id_type;
    ULONG id_value;
}LINEAR_BOOKING_PERFORM_SYNC_PL;

/* HTTP async response event. */
typedef struct LINEAR_BOOKING_EVENT_SYNCED_PL_
{
    ULONG prog_id;
}LINEAR_BOOKING_EVENT_SYNCED_PL;


/* Payload for Sync notification required */
typedef struct LINEAR_BOOKING_HTTP_ASYNC_RESP_
{
    void* user_data;            /*points to allocated mem of type LINEAR_BOOKING_LPS_RESP_DATA */
    HTTP_API_Handle_t *http_session_hdl;   /* Session handle of HTTP. */
    HTTP_API_ASYNC_Event_t event;               /* Async event type of HTTP response. */
}LINEAR_BOOKING_HTTP_ASYNC_RESP;

/*planner DB fetch properties values*/
typedef struct _LINEAR_BOOKING_DB_FETCH_VALUES
{
    ULONG is_show;
    ULONG sync_flags;
    ULONG series_id;
    char db_md5_digest[LINEAR_BOOKING_MD5DIGEST_LEN];
    char new_md5_digest[LINEAR_BOOKING_MD5DIGEST_LEN];
    DVB_EVENT_REF   event_ref;
    LINEAR_BOOKING_DB_PROPS_VALUES sync_payload_values;
}LINEAR_BOOKING_DB_FETCH_VALUES;

/*Signup DB fetch properties values*/
typedef struct _LINEAR_BOOKING_SIGNUPDB_FETCH_VALUES
{
    ULONG sync_flags;
    ULONG prodel;

}LINEAR_BOOKING_SIGNUPDB_FETCH_VALUES;

typedef enum _LINEAR_BOOKING_DATABASE_OPERATION
{
    LINEAR_BOOKING_DATABASE_OPERATION_SET = 0,
    LINEAR_BOOKING_DATABASE_OPERATION_UNSET = 1
}LINEAR_BOOKING_DATABASE_OPERATION;

typedef enum _SYNC_TO_MOVE_TO_CONNECTED_MODE_
{
    SYNC_TO_MOVE_TO_CONNECTED_MODE_INVALID = -1,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_DELETED_TABLE = 0,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_CURRENT_EPISODES = 1,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_FUTURE_N_HOURS_EPISODES = 2,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_PAST_N_HOURS_EPISODES = 3,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_ALL_PAST_EPISODES = 4,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_ALL_FUTURE_EPISODES = 5,
    SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED
} SYNC_TO_MOVE_TO_CONNECTED_MODE;

#define LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX 1


static LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO f_linear_bgsync_control_list[LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX];

static DP_PVR_PLANNER_DELETE_TABLE_PROPS    *f_planner_pgm_list = NULL;
static  ULONG f_valid_pgm_cnt_in_list = 0U;

static DP_PVR_SIGNUP_DELETE_TABLE_PROPS     *f_signup_list = NULL;
static  ULONG f_valid_signup_cnt_in_list = 0U;
static SYNC_TO_MOVE_TO_CONNECTED_MODE f_conn_mode_pending_state = SYNC_TO_MOVE_TO_CONNECTED_MODE_INVALID;

/*following properties are being monitored to be updated to LPS in case of any change*/
static EMD_PLANNER_PROP f_property_to_monitor[] = {
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                EMD_PLANNER_PROP_EVENT_START_TIME,
                                EMD_PLANNER_PROP_DURATION,
                                EMD_PLANNER_PROP_KEEP_FLAG,
                                EMD_PLANNER_PROP_RECORDING_START_TIME,
                                EMD_PLANNER_PROP_RECORD_DURATION,
                                EMD_PLANNER_PROP_RECORD_REASON,
                                EMD_PLANNER_PROP_SAVE_FROM_RB,
                                EMD_PLANNER_PROP_CONTENT_STATUS
                                };

static DBC_CLIENT_HANDLE f_dbc_client_handle = 0;
static SYSTEMITC_API_QUEUE f_linear_booking_sync_queue_handle = {0};
static ULONG f_sync_timer_id = API_TIMER_ID_INVALID;
static HTTP_API_Handle_t *f_bulk_async_http_hdl = NULL;

#define LINEAR_BOOKING_CLOUD_SYNC_COMP_NAME "LBOOK_CLSYNC"
#define SECONDS_TO_MILLISECONDS(sec)    ( sec * 1000)

static uint8_t f_max_async_retry_count = 0;

#define SET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE(new_state)     (f_conn_mode_pending_state = new_state)
#define GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE                (f_conn_mode_pending_state)
#define MOVE_TO_NEXT_SYNC_TO_CONNECTED_MODE_STATE               (++f_conn_mode_pending_state)

typedef BOOLEAN (*EventUpdateFilterFunc)(void* pl);

typedef struct _LINEAR_BOOKING_UPDATES_FILTER
{
    char* description;                  /*Description of filter function */
    EventUpdateFilterFunc filter_func;   /* funciton that filters unwanted update*/
}LINEAR_BOOKING_UPDATES_FILTER;

typedef SYSTEM_STATUS (*MoveToConnectedModeFilterFunc)(void);

typedef struct _LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_FILTER
{
    char* func_desc;                  /* Description of filter function */
    MoveToConnectedModeFilterFunc filter_func;   /* funciton that is used to sync bookings with LPS */
    BOOLEAN     go_to_connected_mode;
} LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_FILTER;

typedef struct _LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_CONFIG_PARAMS
{
    ULONG   total_time_to_sync_with_curr_evt;
    ULONG   total_time_to_sync_for_future_evt;
    ULONG   total_time_to_sync_for_past_evt;
    SHORT   pref_to_go_to_conn_mode;
} LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_CONFIG_PARAMS;

static LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_CONFIG_PARAMS f_move_to_conn_mode_cfg = {0};

/************************static functions**********************************/
static size_t HttpHeaderCBForLinearBooking(void *ptr, size_t size, size_t nmemb, void *prv_data);
static size_t HttpWriteCBForLinearBooking(char *buffer, size_t size, size_t nmemb, void *user_data);
static SYSTEM_STATUS HttpAsyncResponseHandler( void *resp);
static void HttpAsyncNotificationCBForLinearBooking( HTTP_API_Handle_t *http_session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data );
static size_t HttpDataReadCallbackForLinearBooking(char *buffer, size_t size, size_t n_items, void *in_stream);
static SYSTEM_STATUS SendHttpRequest(uint8_t* content_identifer,
                                     char* path,
                                     LINEAR_BOOKING_LPS_REQ_TYPE req_type,
                                     SYSTEMUTIL_JSON_Item payload);
static BOOLEAN IsUpdateRequired(ULONG prog_id, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals);

static SYSTEM_STATUS LinearBookingPropertyUpdateHandler(LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data);

static void PerformLPSSync(ULONG prog_id, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals);
static void *LinearBookingTask(void *args);
static BOOLEAN RBEventsFilterExec(void* pl);

static BOOLEAN EventBackgroundDisallowedFilterExec(void* pl);
static BOOLEAN EventBackgroundSyncInProgressFilterExec(void* pl);
static BOOLEAN SignupEventSignupNotUpdatedFilterExec(void* pl);
static BOOLEAN EventPartOfSeriesBackgroundDisallowedFilterExec(void* pl);

static BOOLEAN SignupEventBackgroundDisallowedFilterExec(void* pl);

static BOOLEAN MD5DigestFilterExec(void* pl);
static BOOLEAN CheckConnectedModeFilterExec(void* pl);

static SYSTEM_STATUS LinearBookingPerformBackgroundSync(LINEAR_BOOKING_PERFORM_SYNC_PL* payload);
static SYSTEM_STATUS RetrieveServiceKey(ULONG   identifier,
                                LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_values);
static void LinearBookingEventBackgroundSynced(LINEAR_BOOKING_EVENT_SYNCED_PL* payload);
static void LinearBookingBackgroundSyncSuccess(LINEAR_BOOKING_LPS_RESP_DATA* async_resp_data);
static void LinearBookingBackgroundSyncComplete(LINEAR_BOOKING_LPS_RESP_DATA* async_resp_data, ULONG http_code);
static void CheckForUpdates(ULONG prog_id, LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data, BOOLEAN process_updates);
static SYSTEM_STATUS ProcessUpdates(ULONG prog_id, LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals);
static void LinearBookingEventDeletedHandler(LINEAR_BOOKING_DB_DELETED_PAYLOAD *data);
static BOOLEAN IsEventPartOfSeriesDeletion(ULONG series_id);
static BOOLEAN isEventPartOfSuppressionList(LINEAR_BOOKING_IDENTIFIER_TYPE identifer_type, LINEAR_BOOKING_DB_DELETED_PAYLOAD *delete_pl);
static void LinearBookingEventSyncAllEvents(void);
static SYSTEM_STATUS SyncDeleteTableContents(void);
static SYSTEM_STATUS SyncFutureNHoursEpisode(void);
static SYSTEM_STATUS SyncPastNHoursEpisode(void);
static SYSTEM_STATUS SyncAllPastEpisode(void);
static SYSTEM_STATUS SyncAllFutureEpisode(void);
static void SyncTimerExpiryCallback(ULONG timer_id, TAG param);
static void LinearBookingStartAuditing(void);
static void LinearBookingSyncCallback(CLOUD_SYNC_EVENT_CHANGE_NOTIF *sync_notify_event);
static SYSTEM_STATUS SyncCurrentWindowEventsWithLPS(void);
static void LinearBookingReadConfigFile(void);
static SYSTEM_STATUS SyncBookingsWithLPS(DP_PVR_PLANNER_QUERY_PARAMS *planner_params);

/*Following filters are supported*/
/*Ignore pure RB events*/
/*check the NVM status. if it is TLC, mark sync flag as sync pending with LPS*/
/*If individual event booking and backgroundallowed flag is not set in planner sync flags ignore*/
/*If series booking and signup handle is 0 ; Ignore*/
/*If series booking and background allowed flag is not set in signup sync flags ; ignore*/
/*Calculate MD5; if MD5 matches the MD5 present in DB, ignore*/
static LINEAR_BOOKING_UPDATES_FILTER update_filters[] =
{
    {"Filter Pure RB events", RBEventsFilterExec},
    {"Filter checks mode is connected or tlc", CheckConnectedModeFilterExec},
    {"Filter event booking background sync not allowed", EventBackgroundDisallowedFilterExec},
    {"Filter event part of series background sync not allowed", EventPartOfSeriesBackgroundDisallowedFilterExec},
    {"Filter event background sync in progress", EventBackgroundSyncInProgressFilterExec},
    {"Filter Series event booking Signup not updated", SignupEventSignupNotUpdatedFilterExec},
    {"Filter Series event booking signup background sync not allowed", SignupEventBackgroundDisallowedFilterExec},
    {"Filter Already synced with LPS; same MD5", MD5DigestFilterExec}
};

static LINEAR_BOOKING_SYNC_TO_MOVE_TO_CONNECTED_MODE_FILTER connected_mode_filters [ ] =
{
    {"Delete table sync", SyncDeleteTableContents,   false},
    {"Current Window event sync",SyncCurrentWindowEventsWithLPS,   false},
    {"Future event 'N' hours sync", SyncFutureNHoursEpisode,   false},
    {"Past event 'N' hours sync", SyncPastNHoursEpisode,     false},
    {"All past event sync", SyncAllPastEpisode,   false},
    {"All Future event sync", SyncAllFutureEpisode,      false}
};

/******************************************************************************
 *  Function Name : LINEAR_BOOKING_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to initialize linear booking
 *                 plugin related paramters.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     SYSTEM_STATUS_OK - if successful
 *                  SYSTEM_STATUS_NOT_OK - otherwise
 *  \return         None.
 *
 *****************************************************************************/
SYSTEM_STATUS LINEAR_BOOKING_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_THR_Thread_t linear_booking_sync_thread = SYSTEMUTIL_THR_INITIALIZER;
    CLOUD_SYNC_CONN_STATUS_CB linear_booking_sync_cb = {0};

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_Init");

    linear_booking_sync_cb.notif_cb = LinearBookingSyncCallback;
    linear_booking_sync_cb.notif_type = CLOUD_SYNC_NOTIF_TYPE_SYNC_EVENT;

    if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&linear_booking_sync_thread,
                                                                  CLOUD_SYNC_CONFIG_FILE,
                                                                  LINEAR_BOOKING_SYNC_THREAD_NAME)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("initialization of Linear sync thread params from config file has failed"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_linear_booking_sync_queue_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Linear sync state update thread queue creation failure"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&linear_booking_sync_thread,
                                               LINEAR_BOOKING_SYNC_THREAD_NAME,
                                               LinearBookingTask,
                                               NULL,
                                               NULL)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Linear sync state update thread creation failed"));
    }
    else if(CLOUDSYNC_RegisterSyncNotifyCallback(CLOUD_SYNC_NOTIFY_SYNC_CLIENT_LPS, &linear_booking_sync_cb))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to register sync callback"));
    }
    else if( NULL == (f_planner_pgm_list =
                            CLOUD_SYNC_Malloc(sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS) * XCATALOG_MAX_SIZE)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("cloud sync pgm list malloc failed size:%u",
                                                            sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS) * XCATALOG_MAX_SIZE));
    }
    else if( NULL == (f_signup_list =
                            CLOUD_SYNC_Malloc(sizeof(DP_PVR_SIGNUP_DELETE_TABLE_PROPS) * EPGE_MAX_NUM_COLLECTION_SIGNUP )))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("cloud sync signup list malloc failed size:%u",
                                                            sizeof(DP_PVR_SIGNUP_DELETE_TABLE_PROPS) * EPGE_MAX_NUM_COLLECTION_SIGNUP));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        f_max_async_retry_count = LINEAR_BOOKING_MAX_ASYNC_RETRY_COUNT;
        LinearBookingReadConfigFile( );
    }

    if(status != SYSTEM_STATUS_OK)
    {
        LINEAR_BOOKING_Term();
    }

    return status;
}



/******************************************************************************
 *  Function Name : LINEAR_BOOKING_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to terminate linear booking
 *                 plugin related parameters
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *****************************************************************************/
void LINEAR_BOOKING_Term(void)
{
    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_Term");

    if(f_planner_pgm_list != NULL)
    {
        CLOUD_SYNC_Free(f_planner_pgm_list);
        f_planner_pgm_list = NULL;
    }

    if(f_signup_list != NULL)
    {
        CLOUD_SYNC_Free(f_signup_list);
        f_signup_list = NULL;
    }

    SYSTEMITC_API_DeleteEventQueue(&f_linear_booking_sync_queue_handle);
}



/******************************************************************************
 *  Function Name : LINEAR_BOOKING_DBListenerCB
 *****************************************************************************/
 /*!
 *  \brief          This function is a callback function called from data provider
 *                  in case of any monitored property change.
 *  \param[IN]      client_handle: registered client handle
 *                  event: event indicating the kind of change
 *                  payload: event payload
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *****************************************************************************/
void LINEAR_BOOKING_DBListenerCB(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload)
{
    DBP_NOTIFY_REGISTERED_PROP_UPDATE_PL* prop_update_pl = NULL;
    DBP_NOTIFY_PL   *program_deleted_pl = NULL;
    LINEAR_BOOKING_DB_UPDATE_PAYLOAD cl_pl = {0};
    LINEAR_BOOKING_DB_DELETED_PAYLOAD    delete_pl= {0};
    uint8_t prop_indx = 0;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_DBListenerCB");

    if(payload)
    {
        switch(event)
        {
            case EVENT_DBP_REGISTERED_PROPERTY_UPDATED:
                prop_update_pl = (DBP_NOTIFY_REGISTERED_PROP_UPDATE_PL*)payload;

                if(EOK == memset_s(&cl_pl, sizeof(LINEAR_BOOKING_DB_UPDATE_PAYLOAD), 0x00, sizeof(LINEAR_BOOKING_DB_UPDATE_PAYLOAD)))
                {
                    cl_pl.prog_id = prop_update_pl->identifier;
                    cl_pl.num_of_properties = prop_update_pl->num_of_properties;

                    for(prop_indx = 0; prop_indx < prop_update_pl->num_of_properties; prop_indx++)
                    {
                        cl_pl.updated_props[prop_indx] = prop_update_pl->updated_props[prop_indx].pvr_property_id;
                    }

                    /*Handle DB property update notifications*/
                    SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                                            event, /* Event Type*/
                                            &cl_pl, /* Payload */
                                            sizeof(LINEAR_BOOKING_DB_UPDATE_PAYLOAD) );
                }
                else
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                        ("LINEAR_BOOKING_DBListenerCB memset_s failure "));
                }
                break;

            case EVENT_DBP_DB_UPDATED:
                 program_deleted_pl = (DBP_NOTIFY_PL*)payload;

                /* check whether reason is for delete and also it should be before entry deleted from planner.db */
                 if( (program_deleted_pl->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED) && (program_deleted_pl->result.unsigned_val == FALSE))
                 {
                     DIAG_LOG_INFO(cloud_sync_diag_segment_id,("program deleted id:%u ...",program_deleted_pl->identifier));
                     if(EOK == memset_s(&delete_pl, sizeof(LINEAR_BOOKING_DB_DELETED_PAYLOAD), 0x00, sizeof(LINEAR_BOOKING_DB_DELETED_PAYLOAD)))
                     {
                         if( (SYSTEM_STATUS_IS_OK(DPPPVR_API_GetPlannerInfoFromProgramID(program_deleted_pl->identifier, &(delete_pl.planner_prop)))) &&
                             (IS_SYNC_FLAG_SET(delete_pl.planner_prop.sync_flags, LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE)))
                         {
                            delete_pl.prog_id = program_deleted_pl->identifier;

                             DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Planner Result is_show:%lu sync_flags:%lu event_start_time:%lu event_duration:%lu booking_status:%lu booking_type:%lu "
                                            "content_status:%lu rec_reason:%lu rec_start_time:%lu rec_duration:%lu signup_hdl:%lu is_download_event:%u "
                                            "show_id:%s md5_digest:%s delete_pl.prog_id:%u",
                                             delete_pl.planner_prop.is_show,
                                             delete_pl.planner_prop.sync_flags,
                                             delete_pl.planner_prop.event_start_time,
                                             delete_pl.planner_prop.event_duration,
                                             delete_pl.planner_prop.booking_status,
                                             delete_pl.planner_prop.booking_type,
                                             delete_pl.planner_prop.content_status,
                                             delete_pl.planner_prop.rec_reason,
                                             delete_pl.planner_prop.rec_start_time,
                                             delete_pl.planner_prop.rec_duration,
                                             delete_pl.planner_prop.signup_hdl,
                                             delete_pl.planner_prop.is_download_event,
                                             delete_pl.planner_prop.show_id,
                                             delete_pl.planner_prop.md5_digest,
                                             delete_pl.prog_id));

                             /*Handle DB property update notifications*/
                             SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                                                     LINEAR_BOOKING_EVENT_EVENT_DELETED, /* Event Type*/
                                                     &delete_pl, /* Payload */
                                                     sizeof(LINEAR_BOOKING_DB_DELETED_PAYLOAD) );
                         }
                     }
                     else
                     {
                         DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("LINEAR_BOOKING_DBListenerCB memset_s failure "));
                     }
                 }
                 break;

            default:
                break;
        }
    }
}

void LINEAR_BOOKING_ControlBackgroundUpdate(LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO* bgupdate_cntrol)
{
    uint8_t indx = 0;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_ControlBackgroundUpdate");

    if(bgupdate_cntrol)
    {
        if(bgupdate_cntrol->control == LINEAR_BOOKING_BGUPDATE_CONTROL_OFF)
        {
            for(indx = 0; indx < LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX; indx++)
            {
                if(f_linear_bgsync_control_list[indx].id_type == LINEAR_BOOKING_IDENTIFIER_TYPE_INVALID)
                {
                    f_linear_bgsync_control_list[indx].id_type = bgupdate_cntrol->id_type;
                    f_linear_bgsync_control_list[indx].id_value = bgupdate_cntrol->id_value;
                    f_linear_bgsync_control_list[indx].extra_info.state_bitmask = bgupdate_cntrol->extra_info.state_bitmask;

                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                        ("BGSYNCMLS LINEAR_BOOKING_ControlBackgroundUpdate Turned Off for id_type[%d] id_value[%d], states0x[%x]",
                        bgupdate_cntrol->id_type,
                        bgupdate_cntrol->id_value,
                        bgupdate_cntrol->extra_info.state_bitmask));

                    break;
                }
            }
            if(indx == LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                    ("BGSYNCMLS LINEAR_BOOKING_ControlBackgroundUpdate ERROR; no free slot is available"));
            }
        }
        else
        {
            for(indx = 0; indx < LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX; indx++)
            {
                if((f_linear_bgsync_control_list[indx].id_type == bgupdate_cntrol->id_type) &&
                    (f_linear_bgsync_control_list[indx].id_value == bgupdate_cntrol->id_value))
                {
                    memset_s(&f_linear_bgsync_control_list[indx], sizeof(LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO), 0x00, sizeof(LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_INFO));

                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                        ("BGSYNCMLS LINEAR_BOOKING_ControlBackgroundUpdate Turned ON for id_type[%d] id_value[%d], states0x[%x]",
                        bgupdate_cntrol->id_type,
                        bgupdate_cntrol->id_value,
                        bgupdate_cntrol->extra_info.state_bitmask));

                    break;
                }
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
            ("LINEAR_BOOKING_ControlBackgroundUpdate NULL identifier"));
    }
}


/******************************************************************************
 *  Function Name : LINEAR_BOOKING_PerformSync
 *****************************************************************************/
 /*!
 *  \brief          This is an interface function to perform sync operation
 *                  on the individual or group content identifier
 *  \param[IN]      content_identifier: either PVR or GROUP
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *****************************************************************************/
void LINEAR_BOOKING_PerformBackgroundSync(LINEAR_BOOKING_IDENTIFIER_TYPE identifier_type, ULONG identifier)
{
    LINEAR_BOOKING_PERFORM_SYNC_PL sync_pl = {0};

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_PerformBackgroundSync");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        ("BGSYNCMLS LINEAR_BOOKING_PerformBackgroundSync is called identifier [%d] ",
        identifier));

    if(EOK == memset_s(&sync_pl, sizeof(LINEAR_BOOKING_PERFORM_SYNC_PL), 0x00, sizeof(LINEAR_BOOKING_PERFORM_SYNC_PL)))
    {
        sync_pl.id_type = identifier_type;
        sync_pl.id_value = identifier;

        SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                        LINEAR_BOOKING_EVENT_PERFORM_SYNC, /* Event Type*/
                        &sync_pl, /* Payload */
                        sizeof(LINEAR_BOOKING_PERFORM_SYNC_PL) );
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
            ("LINEAR_BOOKING_PerformBackgroundSync memset_s failure "));
    }

}



/******************************************************************************
 *  Function Name : LINEAR_BOOKING_SetLocalPlannerSyncMD5
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to update the MD5 Digest
 *                  value in Planner DB for the porvided program identifier
 *  \param[IN]      prog_id: Prog ID for which MD5 to be updated
 *                  md5Digest: Digest value to update the planner with
 *                  digestLen: Length of the digest.
 *  \param[OUT]     SYSTEM_STATUS
 *
 *  \return         None.
 *
 *****************************************************************************/
SYSTEM_STATUS LINEAR_BOOKING_SetLocalPlannerSyncMD5(ULONG prog_id,
                                       unsigned char* md5_digest, uint8_t digest_len)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /*update property variables*/
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;

    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_SetLocalPlannerSyncMD5");

    /*fetch or set on this program ID */
    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = prog_id;

    /* Initialize the filter properties; fetch content on this property */
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &ppvr_property;

    /* Initialize the set properties values */
    update_prop.pvr_property_id = EMD_PLANNER_PROP_LINEAR_SYNC_MD5;
    update_prop.property_value.char_value.char_value = md5_digest;
    update_prop.property_value.char_value.length = digest_len;

    update_content_element.num_of_properties = 1;
    update_content_element.content_property = &update_prop;

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        (" setting MD5 to planner DB [%s]",md5_digest));

    if(!SYSTEM_STATUS_IS_OK(status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1)))
    {
      DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
          ("LINEAR_BOOKING_SetLocalPlannerSyncMD5 failed for prog ID[%lu]", prog_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            ("LINEAR_BOOKING_SetLocalPlannerSyncMD5 succesfully set for progid[%lu]", prog_id));
    }

    return status;
}


/******************************************************************************
 *  Function Name : LINEAR_BOOKING_SetLocalPlannerSyncFlagsBit
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to set the sync flags bit
 *                  for the provided program.
 *  \param[IN]      prog_id: program ID
 *                  sync_flags_bit: The bit to be set in sync flags
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *****************************************************************************/
LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(ULONG prog_id,
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS* flags, USHORT num_bits)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT bit_indx = 0;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG sync_flags = 0x00;

    /*property to set the bit with*/
    ULONG prop = EMD_PLANNER_PROP_LOCAL_PLANNER_SYNC_FLAGS;

    /*update property variables*/
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;


    /*get property variables*/
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};


    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit");

    /*fetch or set on this program ID */
    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = prog_id;

    /*fetch sync flags*/
    content_request.content_req_prop.num_props = 1U;
    content_request.content_req_prop.prop_id_list = (unsigned long*)&prop;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = &sync_flags;

    content_result.content_res_props = ppvr_result_prop;

    if(!SYSTEM_STATUS_IS_OK(status = DBP_GetContent(&content_request, &content_result)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed for progid[%lu]", prog_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            (" LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit: Fetching DB entries for event SUCCESS: prog_id [%lu] sync_flags0x[%x]",
                prog_id,
                sync_flags));
    }


    if(SYSTEM_STATUS_IS_OK(status))
    {
        for(bit_indx = 0; bit_indx < num_bits; bit_indx++)
        {
            if(flags[bit_indx].operation == LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET)
            {
                sync_flags = sync_flags|flags[bit_indx].bitmask;
            }
            else if (flags[bit_indx].operation == LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET)
            {
                sync_flags = sync_flags & ~flags[bit_indx].bitmask;
            }
        }

        /* Initialize the filter properties */
        filter_content_element.num_of_properties = 1;
        filter_content_element.content_property = &ppvr_property;

        /* Initialize/Link the set properties values */
        update_prop.pvr_property_id = prop;
        update_prop.property_value.integer_value = (ULONG)sync_flags;

        update_content_element.num_of_properties = 1;
        update_content_element.content_property = &update_prop;

        if(!SYSTEM_STATUS_IS_OK(status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                ("LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit failed for contentID[%lu]", prog_id));
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                (" LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit: After updattion sync_flags0x[%x]",sync_flags));
        }
    }

    return sync_flags;
}




/******************************************************************************
 *  Function Name : LINEAR_BOOKING_SetLocalPlannerSyncFlagsBit
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to set the sync flags bit
 *                  for the provided program.
 *  \param[IN]      prog_id: program ID
 *                  sync_flags_bit: The bit to be set in sync flags
 *  \param[OUT]     None
 *
 *  \return         None.
 *
 *****************************************************************************/
LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit(ULONG signup_id,
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS* flags, USHORT num_bits)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT bit_indx = 0;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;
    ULONG sync_flags = 0x00;

    /*property to set the bit with*/
    ULONG prop = EMD_SIGNUP_PROP_LOCAL_PLANNER_SYNC_FLAGS;

    /*update property variables*/
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;


    /*get property variables*/
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};


    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit");

    /*fetch or set on this program ID */
    ppvr_property.pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
    ppvr_property.property_value.integer_value = signup_id;

    /*fetch sync flags*/
    content_request.db_type = PVRDB_DB_TYPE_SIGNUP;
    content_request.content_req_prop.num_props = 1U;
    content_request.content_req_prop.prop_id_list = (unsigned long*)&prop;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = &sync_flags;

    content_result.content_res_props = ppvr_result_prop;

    if(!SYSTEM_STATUS_IS_OK(status = DBP_GetContent(&content_request, &content_result)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed for signupid[%lu]", signup_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            (" LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit: Fetching DB entries for event SUCCESS: signup_id [%lu] sync_flags0x[%x]",
                signup_id,
                sync_flags));
    }


    if(SYSTEM_STATUS_IS_OK(status))
    {
        for(bit_indx = 0; bit_indx < num_bits; bit_indx++)
        {
            if(flags[bit_indx].operation == LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET)
            {
                sync_flags = sync_flags|flags[bit_indx].bitmask;
            }
            else if (flags[bit_indx].operation == LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET)
            {
                sync_flags = sync_flags & ~flags[bit_indx].bitmask;
            }
        }
        /* Initialize the filter properties */
        filter_content_element.num_of_properties = 1;
        filter_content_element.content_property = &ppvr_property;



        /* Initialize/Link the set properties values */
        update_prop.pvr_property_id = prop;
        update_prop.property_value.integer_value = (ULONG)sync_flags;

        update_content_element.num_of_properties = 1;
        update_content_element.content_property = &update_prop;


        if(!SYSTEM_STATUS_IS_OK(status = PVRQUERY_SignupUpdateContent(
                                                PVRDB_DB_TYPE_SIGNUP, &filter_content_element, &update_content_element)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                ("LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit failed for signupid[%lu]", signup_id));
        }
    }
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        (" LINEAR_BOOKING_UpdateLocalSignupSyncFlagsBit: After updattion sync_flags0x[%x]",sync_flags));

    return sync_flags;
}


/******************************************************************************
 *  Function Name : LINEAR_BOOKING_FetchDatabaseEntry
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to fetch the database entry and
 *                  fill the properties structure for the provided content identifier.
 *  \param[IN]      content_identifier: PVR contetn identifier is expected
 *                  sync_flags_bit: The bit to be set in sync flags
 *  \param[OUT]     SYSTEM_STATUS
 *
 *  \return         None.
 *
 *****************************************************************************/
SYSTEM_STATUS LINEAR_BOOKING_FetchDatabaseEntry(ULONG program_id, LINEAR_BOOKING_DB_PROPS_VALUES* db_props)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DVB_EVENT_REF   event_ref = {0};
    ULONG pvr_property_id[10]  = INITIALIZE_EMD_PLANNER_PROP;

    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[10] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};

    DIAG_DECLARE_FUNCTION("FetchDatabaseEntry");
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("FetchDatabaseEntry: progid[%d]", program_id));

    db_props->prog_id = program_id;

    /*quey on program ID*/
    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = program_id;

    pvr_property_id[0] = EMD_PLANNER_PROP_EVENT_START_TIME;
    pvr_property_id[1] = EMD_PLANNER_PROP_DURATION;
    pvr_property_id[2] = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;
    pvr_property_id[3] = EMD_PLANNER_PROP_BOOKING_TYPE;
    pvr_property_id[4] = EMD_PLANNER_PROP_CONTENT_STATUS;
    pvr_property_id[5] = EMD_PLANNER_PROP_RECORD_REASON;
    pvr_property_id[6] = EMD_PLANNER_PROP_RECORDING_START_TIME;
    pvr_property_id[7] = EMD_PLANNER_PROP_RECORD_DURATION;
    pvr_property_id[8] = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
    pvr_property_id[9] = EMD_PLANNER_PROP_EVENT_REF;

    content_request.content_req_prop.num_props = 10U;
    content_request.content_req_prop.prop_id_list = (unsigned long*)pvr_property_id;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = (unsigned long*)&db_props->event_start_time;
    ppvr_result_prop[1].integer_value = (unsigned long*)&db_props->event_duration;
    ppvr_result_prop[2].integer_value = (unsigned long*)&db_props->booking_status;
    ppvr_result_prop[3].integer_value = (unsigned long*)&db_props->booking_type;
    ppvr_result_prop[4].integer_value = (unsigned long*)&db_props->content_status;
    ppvr_result_prop[5].integer_value = (unsigned long*)&db_props->rec_reason;
    ppvr_result_prop[6].integer_value = (unsigned long*)&db_props->rec_start_time;
    ppvr_result_prop[7].integer_value = (unsigned long*)&db_props->rec_duration;
    ppvr_result_prop[8].integer_value = (unsigned long*)&db_props->signup_hdl;

    /* initialize service triplet property */
    event_ref.original_network_id = 0;
    event_ref.transport_stream_id = 0;
    event_ref.service_id = 0;

    ppvr_result_prop[9].priv_value.priv_value = &event_ref;
    ppvr_result_prop[9].priv_value.size = sizeof(DVB_EVENT_REF);

    content_result.content_res_props = ppvr_result_prop;

    if(!SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed for prgmid[%lu]", program_id));
    }
    else if(!SYSTEM_STATUS_IS_OK(DPPService_API_GetServiceKeyByDVBRef(&event_ref, (char*)db_props->service_key) ))
    {
        /* We are assuming, this problem will not happen. if this happen, then sync event will fail with LPS
         * Still, there are below possibilities to get this issue as below
         * 1. Service DB is not collected completly (i.e Given triplet service is not inserted into service.db
         * 2. service logo db has not yet arrived & updated with service db(i.e service key is not updated for given service
         */
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DPPService_API_GetServiceKeyByDVBRef failed for prgmid[%lu], ONID:0x%X TSID:0x%X SID:0x%X",
            program_id,
            event_ref.original_network_id,
            event_ref.transport_stream_id,
            event_ref.service_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, (" Fetching DB entries SUCCESS: progid[%d] service key[%s] event start time[%lu],\
            event dur[%lu], booking type[%lu], booking status[%lu], conten status[%d], rec_start_time[%lu], rec duration[%lu], signup_handle[%lu]",
            db_props->prog_id,
            db_props->service_key,
            db_props->event_start_time,
            db_props->event_duration,
            db_props->booking_type,
            db_props->booking_status,
            db_props->content_status,
            db_props->rec_start_time,
            db_props->rec_duration,
            db_props->signup_hdl));

        status = SYSTEM_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);

    return status;
}


/******************************************************************************
 *  Function Name : LINEAR_BOOKING_CalculateMD5
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to calculate MD5 on the passed
 *                  payload.
 *  \param[IN]      db_props: the properties values on which MD5 needs to be calculated
 *                  md5Digest: Calculated MD5
 *  \param[OUT]     SYSTEM_STATUS
 *
 *  \return         None.
 *
 *****************************************************************************/
SYSTEM_STATUS LINEAR_BOOKING_CalculateMD5(LINEAR_BOOKING_DB_PROPS_VALUES* db_props,
                                       char* md5_digest)
{
    SYSTEMUTIL_HASH_MD5_Context_t md5_context;
    char md5_payloadStr[CLOUDSYNC_STRING_LENGTH_1024B];
    uint8_t md5_computedDigest[CLOUDSYNC_STRING_LENGTH_16B];
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    int indx1 = 0;
    int indx2 = 0;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_CalculateMD5");

    snprintf((char*)md5_payloadStr, CLOUDSYNC_STRING_LENGTH_1024B, "%lu%lu%lu%lu%lu%lu%lu%s%lu%lu%lu",
        db_props->prog_id, db_props->event_start_time, db_props->event_duration,
        db_props->booking_status, db_props->booking_type, db_props->content_status, db_props->rec_reason,
        db_props->service_key, db_props->rec_start_time, db_props->rec_duration, db_props->signup_hdl);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Calculating MD5 on string[%s]", md5_payloadStr));

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_CreateContext(&md5_context, CLOUD_SYNC_GetContext())))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to create MD5 hashing context"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Update(md5_context, (uint8_t *)md5_payloadStr, (uint32_t)strnlen_s(md5_payloadStr, CLOUDSYNC_STRING_LENGTH_1024B))))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to update MD5 hash"));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_MD5_Final(md5_context, md5_computedDigest)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to finalise MD5 hash"));
            }
            else
            {
                /*convert to character array*/
                for(indx1 = 0; indx1 < CLOUDSYNC_STRING_LENGTH_16B; indx1++, indx2+=2)
                {
                    sprintf(&md5_digest[indx2], "%2x", md5_computedDigest[indx1]);
                }

                md5_digest[LINEAR_BOOKING_MD5DIGEST_LEN] = '\0';

                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LINEAR_BOOKING_CalculateMD5  formed MD5 is %s", md5_digest));

                status = SYSTEM_STATUS_OK;
            }
        }
        (void)SYSTEMUTIL_HASH_MD5_DestroyContext(&md5_context, CLOUD_SYNC_GetContext());
    }
    return status;
}




/*******************************************************************************
 *
 *  Function Name : LinearBookingTask
 *  Description   : This is the function handler for Linear booking background sync Task.
 *  Parameters    : [in]args - Task arguments
 *  Changes       :
 *  Returns       : NULL - always
 *
 ******************************************************************************/
static void *LinearBookingTask(void *args)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t           event;
    size_t            payload_size = 0U;
#else
    uint32_t            event;
    uint32_t            payload_size = 0U;
#endif
    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;

    DBC_CLIENT_INFO client_info = {{0}};

    /* Handlers for Linear booking sync module to be notified for registered property updates*/
    client_info.callback = (DBC_CallbackFunction)LINEAR_BOOKING_DBListenerCB;
    client_info.db_mask = DBC_DB_PLANNER_MASK;
    strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) LINEAR_BOOKING_CLOUD_SYNC_COMP_NAME);

    if (!SYSTEM_STATUS_IS_OK(DBC_RegisterClient(&client_info, &f_dbc_client_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to register with DBC_RegisterClient"));
    }
    else if (!SYSTEM_STATUS_IS_OK(DBP_RegisterClientHandle(f_dbc_client_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to register with DBP_RegisterClientHandle"));
    }
    else if(!SYSTEM_STATUS_IS_OK(DBC_PLANNER_RegisterClientInterest(f_dbc_client_handle,
        sizeof(f_property_to_monitor)/sizeof(f_property_to_monitor[0]), (uint32_t*)f_property_to_monitor)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to register with DBC_PLANNER_RegisterClientInterest"));
    }


    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&f_linear_booking_sync_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&f_linear_booking_sync_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);
            if(SYSTEMITC_OK == itc_status)
            {
                switch(event)
                {
                    case EVENT_DBP_REGISTERED_PROPERTY_UPDATED:
                        LinearBookingPropertyUpdateHandler((LINEAR_BOOKING_DB_UPDATE_PAYLOAD*)payload);
                        break;

                    case LINEAR_BOOKING_EVENT_HTTP_RESPONSE_RECEIVED:
                        HttpAsyncResponseHandler((void *)payload);
                        break;

                    case LINEAR_BOOKING_EVENT_PERFORM_SYNC:
                        LinearBookingPerformBackgroundSync((LINEAR_BOOKING_PERFORM_SYNC_PL*)payload);
                        break;

                    case LINEAR_BOOKING_EVENT_EVENT_SYNCED:
                        LinearBookingEventBackgroundSynced((LINEAR_BOOKING_EVENT_SYNCED_PL*)payload);
                        break;

                    case LINEAR_BOOKING_EVENT_EVENT_DELETED:
                        LinearBookingEventDeletedHandler((LINEAR_BOOKING_DB_DELETED_PAYLOAD*)payload);
                        break;

                    case LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE:
                        LinearBookingEventSyncAllEvents();
                        break;

                    case LINEAR_BOOKING_EVENT_START_AUDIT:
                        LinearBookingStartAuditing();
                        break;

                    default:
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Unhandled Event"));
                        break;
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMITC_API_ReadEvent failed, itc_status = 0x%X",
                                    itc_status));
            }
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMITC_API_PendEvent failed, itc_status = 0x%X",
                                itc_status));
        }
    }

    return NULL;
}



static SYSTEM_STATUS FetchProgramsForSignupID(ULONG signup_id, ULONG* num_episodes, ULONG** episode_list)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;

    ULONG indx = 0;
    DP_CONTENT_PROPERTY content_property = {INVALID_EMD_PLANNER_PROP_MAX, {0}};
    DBP_CONTENT_ELEMENT filter_content = INITIALIZE_DBP_CONTENT_ELEMENT;


    ULONG            pvr_property_id  = EMD_PLANNER_PROP_PROGRAMID;
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    ULONG* program_id_list = NULL;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;

    content_property.pvr_property_id = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
    content_property.property_value.integer_value = signup_id;

    filter_content.num_of_properties = 1;
    filter_content.content_property = &content_property;


    if(SYSTEM_STATUS_IS_OK(DBP_GetContentCount(&filter_content, num_episodes)))
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DBP_GetContentCount for signupid[%lu]; number of episodes present[%lu]",
            signup_id, *num_episodes));

        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = &pvr_property_id;
        content_request.filter_content = filter_content;
        content_request.db_type = PVRDB_DB_TYPE_PLANNER;
        content_request.num_of_req_results = *num_episodes;

        content_result.content_res_props = CLOUD_SYNC_Malloc(*num_episodes*sizeof(DP_CONTENT_RES_PROP_VALUE));
        program_id_list = CLOUD_SYNC_Malloc(*num_episodes*sizeof(ULONG));

        if((content_result.content_res_props) && program_id_list)
        {
            for(indx = 0; indx < *num_episodes; indx++)
            {
                content_result.content_res_props[indx].integer_value = &program_id_list[indx];
            }
            if(SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DBP_GetContent success for signupid[%lu], total num results[%d], results filled[%d]",
                        signup_id, content_result.total_available_results, content_result.num_of_results_filled));


                for(indx = 0; indx < content_result.num_of_results_filled; indx++)
                {
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Proram IDs are [%d]   [%lu]", indx, program_id_list[indx]));
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed for signupid[%lu]", signup_id));
            }

            CLOUD_SYNC_Free(content_result.content_res_props);

            *episode_list = program_id_list;

            ret_status = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContentCount failed for signupid[%lu]", signup_id));
    }

    DIAG_DECLARE_FUNCTION("FetchProgramsForSignupID");

    return ret_status;
}



static SYSTEM_STATUS RetrieveSignUpEntry(ULONG   identifier,
                                                    LINEAR_BOOKING_SIGNUPDB_FETCH_VALUES* db_fetch_values)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;

    ULONG            pvr_property_id[2]  = INITIALIZE_EMD_PLANNER_PROP;

    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;

    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};


    DIAG_DECLARE_FUNCTION("RetrieveSignUpEntry");

    ppvr_property.pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
    ppvr_property.property_value.integer_value = identifier;

    pvr_property_id[0] = EMD_SIGNUP_PROP_LOCAL_PLANNER_SYNC_FLAGS;
    pvr_property_id[1] = EMD_SIGNUP_PACK_PROP_DELETED;

    content_request.db_type = PVRDB_DB_TYPE_SIGNUP;

    content_request.content_req_prop.num_props = 2U;
    content_request.content_req_prop.prop_id_list = (unsigned long*)pvr_property_id;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = &db_fetch_values->sync_flags;
    ppvr_result_prop[1].integer_value = &db_fetch_values->prodel;

    content_result.content_res_props = ppvr_result_prop;

    if(!SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed for signupid[%lu]", identifier));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            (" Fetching DB entries for event SUCCESS: signup [%lu] sync_flags0x[%x]",
                identifier,
                db_fetch_values->sync_flags));

        ret_status = SYSTEM_STATUS_OK;
    }

    return ret_status;
}


static SYSTEM_STATUS RetrievePlannerEntry(ULONG   identifier,
                                                    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_values)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;
    ULONG            pvr_property_id[NUM_DB_FETCH_PROPERTIES]  = INITIALIZE_EMD_PLANNER_PROP;
    DBP_CONTENT_REQUEST         content_request     = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result      = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property       = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[NUM_DB_FETCH_PROPERTIES] =
                                                {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,
                                                INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};


    DIAG_DECLARE_FUNCTION("RetrievePlannerEntry");

    db_fetch_values->sync_payload_values.prog_id = identifier;

    ppvr_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property.property_value.integer_value = identifier;

    pvr_property_id[0] = EMD_PLANNER_PROP_IS_SHOW;
    pvr_property_id[1] = EMD_PLANNER_PROP_LOCAL_PLANNER_SYNC_FLAGS;
    pvr_property_id[2] = EMD_PLANNER_PROP_LINEAR_SYNC_MD5;
    pvr_property_id[3] = EMD_PLANNER_PROP_EVENT_START_TIME;
    pvr_property_id[4] = EMD_PLANNER_PROP_DURATION;
    pvr_property_id[5] = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;
    pvr_property_id[6] = EMD_PLANNER_PROP_BOOKING_TYPE;
    pvr_property_id[7] = EMD_PLANNER_PROP_CONTENT_STATUS;
    pvr_property_id[8] = EMD_PLANNER_PROP_RECORD_REASON;
    pvr_property_id[9] = EMD_PLANNER_PROP_RECORDING_START_TIME;
    pvr_property_id[10] = EMD_PLANNER_PROP_RECORD_DURATION;
    pvr_property_id[11] = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
    pvr_property_id[12] = EMD_PLANNER_PROP_EVENT_REF;
    pvr_property_id[13] = EMD_PLANNER_PROP_SERIES_ID;

    content_request.content_req_prop.num_props = 14U;
    content_request.content_req_prop.prop_id_list = (unsigned long*)pvr_property_id;
    content_request.num_of_req_results = 1U;
    content_request.filter_content.num_of_properties = 1;
    content_request.filter_content.content_property = &ppvr_property;

    /* Initialize the result properties */
    ppvr_result_prop[0].integer_value = &db_fetch_values->is_show;
    ppvr_result_prop[1].integer_value = &db_fetch_values->sync_flags;

    ppvr_result_prop[2].char_value.length = LINEAR_BOOKING_MD5DIGEST_LEN;
    ppvr_result_prop[2].char_value.char_value = (unsigned char*)db_fetch_values->db_md5_digest;

    ppvr_result_prop[3].integer_value = &db_fetch_values->sync_payload_values.event_start_time;
    ppvr_result_prop[4].integer_value = &db_fetch_values->sync_payload_values.event_duration;
    ppvr_result_prop[5].integer_value = &db_fetch_values->sync_payload_values.booking_status;
    ppvr_result_prop[6].integer_value = &db_fetch_values->sync_payload_values.booking_type;
    ppvr_result_prop[7].integer_value = &db_fetch_values->sync_payload_values.content_status;
    ppvr_result_prop[8].integer_value = &db_fetch_values->sync_payload_values.rec_reason;
    ppvr_result_prop[9].integer_value = &db_fetch_values->sync_payload_values.rec_start_time;
    ppvr_result_prop[10].integer_value = &db_fetch_values->sync_payload_values.rec_duration;
    ppvr_result_prop[11].integer_value = &db_fetch_values->sync_payload_values.signup_hdl;


    ppvr_result_prop[12].priv_value.priv_value = &db_fetch_values->event_ref;
    ppvr_result_prop[12].priv_value.size = sizeof(DVB_EVENT_REF);

    ppvr_result_prop[13].integer_value = &db_fetch_values->series_id;

    content_result.content_res_props = ppvr_result_prop;

    if(!SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("RetrievePlannerEntry failed for prgmid[%lu]", identifier));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            (" Fetching DB entries for event SUCCESS: identifier [%lu] is_show[%d] sync_flags0x[%x], seriesid[%d] MD5[%s]",
                identifier,
                db_fetch_values->is_show,
                db_fetch_values->sync_flags,
                db_fetch_values->series_id,
                db_fetch_values->db_md5_digest));

        ret_status = SYSTEM_STATUS_OK;
    }
    return ret_status;
}


/*Ignore pure RB events*/
static BOOLEAN RBEventsFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;

    if(db_fetch_vals->is_show)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static LINEAR_BOOKING_STATE ConvertRecordStateToBookingStateBitmask(LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals)
{
    LINEAR_BOOKING_STATE booking_state = LINEAR_BOOKING_STATE_NONE;

    DIAG_DECLARE_FUNCTION("ConvertRecordStateToBookingStateBitmask");

    switch(db_fetch_vals->sync_payload_values.booking_status)
    {
        case DBP_BOOKING_STATUS_BOOKED:
            if(db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_NO_CONTENT)
            {
                booking_state = LINEAR_BOOKING_STATE_BOOKED;
            }
            else if((db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_ALL)
                ||(db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                booking_state = LINEAR_BOOKING_STATE_RECORDED;
            }
            break;

        case DBP_BOOKING_STATUS_STARTING:
        case DBP_BOOKING_STATUS_IN_PROGRESS :
        case DBP_BOOKING_STATUS_ENDING :
            if((db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_ALL)
                || (db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_NO_CONTENT)
                ||(db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                booking_state = LINEAR_BOOKING_STATE_RECORDING;
            }
            break;

        case DBP_BOOKING_STATUS_ENDED:
            if((db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_ALL)
                ||(db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                booking_state = LINEAR_BOOKING_STATE_RECORDED;
            }
            else if(db_fetch_vals->sync_payload_values.content_status == DBP_CONTENT_STATUS_NO_CONTENT)
            {
                booking_state = LINEAR_BOOKING_STATE_FAILED;
            }
            break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            booking_state = LINEAR_BOOKING_STATE_FAILED;
            break;
    }


    return booking_state;

}


static BOOLEAN EventPartOfSeriesBackgroundDisallowedFilterExec(void* pl)
{
    uint8_t indx = 0;
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;

    for(indx = 0; indx < LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX; indx++)
    {
        if((f_linear_bgsync_control_list[indx].id_type != LINEAR_BOOKING_IDENTIFIER_TYPE_INVALID)
            && (f_linear_bgsync_control_list[indx].control == LINEAR_BOOKING_BGUPDATE_CONTROL_OFF))
        {
            if(f_linear_bgsync_control_list[indx].id_type == LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID)
            {
                /*event belongs to showID which has been currently filtered*/
                if((db_fetch_vals->series_id != 0) && (db_fetch_vals->series_id == f_linear_bgsync_control_list[indx].id_value))
                {
                    /*filter futher based on state*/
                    if(ConvertRecordStateToBookingStateBitmask(db_fetch_vals) & f_linear_bgsync_control_list[indx].extra_info.state_bitmask)
                    {
                        return FALSE;
                    }
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                        ("Not yet handled; Controlling BGUpdate on parameter other than seriesID; Please hanlde type[%d]",
                        f_linear_bgsync_control_list[indx].id_type));
            }
        }
    }

    return TRUE;
}


static BOOLEAN EventBackgroundDisallowedFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;

    if(db_fetch_vals->sync_flags & LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static BOOLEAN EventBackgroundSyncInProgressFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    if(db_fetch_vals->sync_flags & LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS)
    {
        sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
        sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

        LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(db_fetch_vals->sync_payload_values.prog_id, &sync_flags, 1);

        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

static BOOLEAN SignupEventSignupNotUpdatedFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;

    if(db_fetch_vals->sync_payload_values.booking_type & DBP_BOOKING_TYPE_SERIES)
    {
        if(db_fetch_vals->sync_payload_values.signup_hdl)
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    else
    {
        return TRUE;
    }
}


static BOOLEAN SignupEventBackgroundDisallowedFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;
    LINEAR_BOOKING_SIGNUPDB_FETCH_VALUES signupdb_fetch_vals;

    if(db_fetch_vals->sync_payload_values.booking_type & DBP_BOOKING_TYPE_SERIES)
    {
        /*if series booking retrieve sync flags from signup*/
        RetrieveSignUpEntry(db_fetch_vals->sync_payload_values.signup_hdl, &signupdb_fetch_vals);

        /* We are checking prodel status as we have below scenario.
         *
         * problem:
         * --------
         * User booked series and current event is started recording. In progress of current event
         * recording, user is cancelling series. after some time user cancelling on going recording
         * which is not updated in LPS and still user see record icon. but locally recording is stopped
         *
         * In STB, if any event(recording/recorded) is belongs to signup then, we dont delete signup
         * entry. We will simply mark prodel = 1.
         *
         * Scenario
         * --------
         * User booked series and current event is started recording. In progress of current event
         * recording, user is cancelling series. As part of cancel series, all future booked event
         * will be cancelled and sync flag of signup entry will be reset to 0
         * but current event will be still continue recording.
         *
         * Now user is cancelling(stoping) current event which is recording state, and in FG(service provider)
         * In sync flag LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED will be unset for that program.
         *
         * local program will be stopped and cloud sync gets notification as RECORDED from RECORDING. but this will not be
         * updated in LPS as LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED is not enabled as FG is syncing with LPS
         * after LPS sync, FG set LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED flag for that program and
         * post message to cloud sync to sync this event with LPS. Now this program will go for all condition check which is
         * present in IsUpdateRequired. When it comes to this function, LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED will not set
         * in signup.db as it is already cancelled by user. So, we are checking prodel status as well.
         *
         */

        if( (signupdb_fetch_vals.sync_flags & LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED) ||
            (signupdb_fetch_vals.prodel == 1))
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    else
    {
        return TRUE;
    }
}

static BOOLEAN MD5DigestFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;
    int compare_res = 0;

    LINEAR_BOOKING_CalculateMD5(&db_fetch_vals->sync_payload_values, db_fetch_vals->new_md5_digest);

    if((EOK == strncmp_s(db_fetch_vals->new_md5_digest, LINEAR_BOOKING_MD5DIGEST_LEN-1, db_fetch_vals->db_md5_digest, LINEAR_BOOKING_MD5DIGEST_LEN-1,&compare_res))
        && compare_res)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}


/* This function checks, whether mode is connected or not.
 * if it is not connected(TLC), mark sync flag as SYNC_TO_BE_PENDING
 * if it is connected, return as TRUE and continue for other filters checks
 */
static BOOLEAN CheckConnectedModeFilterExec(void* pl)
{
    LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals = pl;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    if(VWS_NWM_CONN_STATUS_CONNECTED != CLOUD_SYNC_GetConnectivityStatus())
    {
        sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
        sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;
        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(db_fetch_vals->sync_payload_values.prog_id, &sync_flags, 1);

        return FALSE;
    }
    else
    {
        return TRUE;
    }
}


static SYSTEM_STATUS RetrieveServiceKey(ULONG   identifier,
                                LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_values)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;

    if(!SYSTEM_STATUS_IS_OK(DPPService_API_GetServiceKeyByDVBRef(&db_fetch_values->event_ref,
                                                                (char*)db_fetch_values->sync_payload_values.service_key) ))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DPPService_API_GetServiceKeyByDVBRef failed for prgmid[%lu], ONID:0x%X TSID:0x%X SID:0x%X",
            identifier,
            db_fetch_values->event_ref.original_network_id,
            db_fetch_values->event_ref.transport_stream_id,
            db_fetch_values->event_ref.service_id));
    }
    else
    {
        ret_status = SYSTEM_STATUS_OK;
    }
    return ret_status;
}

static BOOLEAN IsUpdateRequired(ULONG prog_id, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals)
{
    BOOLEAN send_update = FALSE;
    UBYTE filter_func_indx = 0;

    DIAG_DECLARE_FUNCTION("IsUpdateRequired");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            ("BackGround Update on identifier [%lu]; Start Filtering ", prog_id));

    /*start filtering unwanted updates as we have all the  data available with us */
    for(;filter_func_indx < sizeof(update_filters)/sizeof(update_filters[0]); filter_func_indx++)
    {
        /*pass on the default payload or payload from preliminary function to the filter function*/
        send_update = update_filters[filter_func_indx].filter_func(db_fetch_vals);

        if(send_update == FALSE)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                    ("[%d] %s ",  prog_id, update_filters[filter_func_indx].description));
            break;
        }
    }

    if(send_update == TRUE)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                (" BGSYNCMLS Update All Filters Passed: Honouring the LPS sync for identifier [%lu] ", prog_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            (" BGSYNCMLS2 Sync Request filtered for progID [%lu] ", prog_id));
    }

    return send_update;
}


static void PerformLPSSync(ULONG prog_id, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B] = {'\0'};
    SYSTEMUTIL_JSON_Item json_payload = NULL;
    uint8_t path[MAX_URL_LENGTH]={0};
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags[2] = {0};
    bool shadow_flag = false;

    DIAG_DECLARE_FUNCTION("PerformLPSSync");

    device_content_ref.program_id = prog_id;
    device_content_ref.device_id = (char *)"me";

    CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                        CU_CONTENT_TYPE_PVR, &device_content_ref, (UBYTE *)content_identifier,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    /*the program has been picked for update; set the sync in progress */
    sync_flags[0].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS;
    sync_flags[0].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

    /* During in progress of syncing with LPS for program 'N', we will set SYNC_PENDING flag for the same event because of update came.
     * Once response received from LPS, we will check the sync flag status of program 'N'. If SYNC PEDNING flag is set, then
     * this program 'N' is updated during in progress of SYNC and we have to SYNC with LPS again.
     * So, we will just post a message to linear booking task. once task is picked the update msg,
     * it will check whether update is required or not. if update is require, mark sync flag as IN PROGRESS.
     * In this case, we have to remove SYNC_PENDING status.So,re-setting SYNC PENDING status here.
     */
    sync_flags[1].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
    sync_flags[1].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;
    (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(prog_id, &sync_flags, 2);

    /*for remote booking type since event addition hapens via background we should send shadpw as true*/
    if(db_fetch_vals->sync_payload_values.booking_type & DBP_BOOKING_TYPE_REMBOOK)
    {
        shadow_flag = true;
    }

    if(NULL != (json_payload = LINEAR_BOOKING_LPS_FormRequest(&db_fetch_vals->sync_payload_values, CLOUD_SYNC_GetContext(), shadow_flag, false)))
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("content_identifier value:%s", content_identifier));

        status = LINEAR_BOOKING_LPS_GetSyncPath(prog_id, path, MAX_URL_LENGTH);

        if(status == SYSTEM_STATUS_OK)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                ("PerformLPSSync: Path for request [%s]",path));

            status = SendHttpRequest(content_identifier,
                                (char*)path,
                                LINEAR_BOOKING_LPS_REQ_TYPE_ADD,
                                json_payload);
        }

        SYSTEMUTIL_JSON_Item_Delete(json_payload);
    }


    if(status != SYSTEM_STATUS_OK)
    {
        sync_flags[0].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS;
        sync_flags[0].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(prog_id, &sync_flags, 1);
    }
}

static void CheckForUpdates(ULONG prog_id, LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data, BOOLEAN process_updates)
{
    LINEAR_BOOKING_DB_FETCH_VALUES db_fetch_vals = {0};
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    if(RetrievePlannerEntry(prog_id, &db_fetch_vals) != SYSTEM_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("RetrievePlannerEntry failed for prgmid[%lu]", prog_id));
    }
    else if(RetrieveServiceKey(prog_id, &db_fetch_vals) != SYSTEM_STATUS_OK)
    {
        /* service key may not be collected at this moment for this service. So, just set status as SYNC_TO_CLOUD_PENDING */
        sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
        sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(prog_id, &sync_flags, 1);

        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("RetrieveServiceKey failed for prgmid[%lu]", prog_id));
    }
    else if(process_updates && (SYSTEM_STATUS_OK != ProcessUpdates(prog_id, data, &db_fetch_vals)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("ProcessUpdates failed for prgmid[%lu]", prog_id));
    }
    else if(IsUpdateRequired(prog_id, &db_fetch_vals) == TRUE)
    {
        PerformLPSSync(prog_id, &db_fetch_vals);
    }
}

static SYSTEM_STATUS LinearBookingPropertyUpdateHandler(LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data)
{
    DIAG_DECLARE_FUNCTION("LinearBookingPropertyUpdateHandler");

    if(data)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
            ("LinearBookingPropertyUpdateHandler: prog id[%lu], num props changed [%lu]",
            data->prog_id,
            data->num_of_properties));

        CheckForUpdates(data->prog_id, data, TRUE);

    }

    return SYSTEM_STATUS_OK;
}


static SYSTEM_STATUS ProcessUpdates(ULONG prog_id, LINEAR_BOOKING_DB_UPDATE_PAYLOAD *data, LINEAR_BOOKING_DB_FETCH_VALUES* db_fetch_vals)
{
    ULONG indx = 0;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};
    ULONG updated_sync_flags = 0x00;

    for(indx = 0; indx < data->num_of_properties; indx++)
    {
        if(data->updated_props[indx] == EMD_PLANNER_PROP_BOOKING_TYPE)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                ("ProcessUpdates Booking type is changed for prog id[%d]", data->prog_id));

            /*since series episodes and remote bookign epsodes are added automatically; allow the background updates
            by default for such bookings*/
            if((db_fetch_vals->sync_payload_values.booking_type & DBP_BOOKING_TYPE_SERIES) ||
                (db_fetch_vals->sync_payload_values.booking_type & DBP_BOOKING_TYPE_REMBOOK))
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                    ("ProcessUpdates Its an event belonging to series/remote bookiing so set background sync allowed for prog id[%d]", data->prog_id));

                /*Need to set the sync flags for background allowed for any program automatically added by stack as part of
                recurrence booking*/
                sync_flags.bitmask = LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED;
                sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

                updated_sync_flags = LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(prog_id, &sync_flags, 1);

                /*sync flags have been updated; os update the db fetch values so that next step filtering could
                happen on right values*/
                db_fetch_vals->sync_flags = updated_sync_flags;
            }
        }
    }
    return SYSTEM_STATUS_OK;
}



static size_t HttpHeaderCBForLinearBooking(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}


static size_t HttpWriteCBForLinearBooking(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    size_t length = 0;
    size_t realloc_size = 0U;
    LINEAR_BOOKING_LPS_RESP_DATA* lps_resp_data = NULL;
    uint8_t* realloced_mem = NULL;

    DIAG_DECLARE_FUNCTION("HttpWriteCBForLinearBooking");

    DIAG_LOG_FN_ENTRY();

    if(userdata != NULL)
    {
        lps_resp_data = (LINEAR_BOOKING_LPS_RESP_DATA*)userdata;

        length = (size * nmemb);

        if ((length > 0) && (buffer != NULL))
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HttpWriteCBForLinearBooking:%s size:%u", buffer, length));

            if (NULL != lps_resp_data->http_response_buffer)
            {
                realloc_size = lps_resp_data->http_response_buffer_len + (uint32_t)length;

                /* Reallocating the buffer if response data comes chunk by chunk */
                realloced_mem = (uint8_t*)CLOUD_SYNC_Realloc(lps_resp_data->http_response_buffer, realloc_size);

                if(realloced_mem)
                {
                    lps_resp_data->http_response_buffer = realloced_mem;

                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((lps_resp_data->http_response_buffer + lps_resp_data->http_response_buffer_len),
                        length, buffer, length);

                    lps_resp_data->http_response_buffer_len += (uint32_t)length;
                }
                else
                {
                    length = 0;

                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                        ("HTTP Response buffer memory RE allocatoin failed,RE Alloc size:%u", realloc_size));
                }
            }
            else
            {
                /* Considers the first chunk of http response */
                lps_resp_data->http_response_buffer = (uint8_t*)CLOUD_SYNC_Malloc(length);

                if (lps_resp_data->http_response_buffer != NULL)
                {
                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((lps_resp_data->http_response_buffer + lps_resp_data->http_response_buffer_len),
                        length, buffer, length);

                    lps_resp_data->http_response_buffer_len += (uint32_t)length;
                }
                else
                {
                    length = 0;

                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP Response buffer memory allocation failed, Alloc size:%u",length));
                }
            }

        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Userdata NULL or invalid session handle"));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, length);

    return length;
}

static void LinearBookingEventBackgroundSynced(LINEAR_BOOKING_EVENT_SYNCED_PL* payload)
{
    DIAG_DECLARE_FUNCTION("LinearBookingEventBackgroundSynced");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        ("BGSYNCMLS LinearBookingEventBackgroundSynced: prog id[%lu]",
        payload->prog_id));

    CheckForUpdates(payload->prog_id, NULL, FALSE);
}


static SYSTEM_STATUS LinearBookingPerformBackgroundSync(LINEAR_BOOKING_PERFORM_SYNC_PL* payload)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    ULONG num_episodes = 0;
    ULONG* program_id_list = NULL;
    ULONG indx = 0;

    DIAG_DECLARE_FUNCTION("LinearBookingPerformBackgroundSync");

    if(payload->id_type == LINEAR_BOOKING_IDENTIFIER_TYPE_SIGNUP_ID)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LinearBookingPerformBackgroundSync for signup[%d]", payload->id_value));

        if(SYSTEM_STATUS_IS_OK(FetchProgramsForSignupID(payload->id_value, &num_episodes, &program_id_list)))
        {
            for(indx = 0; indx < num_episodes; indx++)
            {
                CheckForUpdates(program_id_list[indx], NULL, FALSE);
            }

            CLOUD_SYNC_Free(program_id_list);
            program_id_list = NULL;
        }
        status = SYSTEM_STATUS_OK;
    }
    else if(payload->id_type == LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LinearBookingPerformBackgroundSync for program[%d]", payload->id_value));

        CheckForUpdates(payload->id_value, NULL, FALSE);

        status = SYSTEM_STATUS_OK;
    }

    return status;
}


static void LinearBookingBackgroundSyncSuccess(LINEAR_BOOKING_LPS_RESP_DATA* async_resp_data)
{
    ULONG program_id = 0;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
    LINEAR_BOOKING_LPS_RESPONSE_INFO lps_resp_data = {0};
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};

    DIAG_DECLARE_FUNCTION("LinearBookingBackgroundSyncSuccess");

    if( (OK == CU_GetContentType((UBYTE *)async_resp_data->content_identifier, &content_type))&&
        (content_type == CU_CONTENT_TYPE_PVR))
    {
        CU_GetContentReference((UBYTE*)async_resp_data->content_identifier, CU_GET_REF_TYPE_PROGRAM_ID,
                                                            (void *)&program_id,
                                                            sizeof(program_id));

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LinearBookingBackgroundSyncSuccess for program[%d]", program_id));
    }

    /*if some response is returned by LPS ; for instance in case the event is part of series, showid should be retruend*/
    if((async_resp_data->http_response_buffer != NULL) && (async_resp_data->http_response_buffer_len != 0))
    {
        if(SYSTEM_STATUS_OK == LINEAR_BOOKING_ParseLPSBookingResponse(
                                            async_resp_data->http_response_buffer,CLOUD_SYNC_GetContext(), &lps_resp_data))
        {
            LINEAR_BOOKING_UpdateProperty(
                                    program_id,
                                    lps_resp_data.show_id,
                                    LINEAR_BOOKING_UPDATE_PROP_TYPE_SHOW_ID);
        }
    }

    if(program_id != DBP_INVALID_PROGRAM_ID)
    {
        /* Add Anytime Sync flag in planner entry, As booking is success with LPS */
        sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE;
        sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

        (void)LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(program_id, &sync_flags, 1);
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Any Time Sync flag is set for program[%u]", program_id));
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to update Any Time Sync flag"));
    }
}

static void LinearBookingBackgroundSyncComplete(LINEAR_BOOKING_LPS_RESP_DATA* async_resp_data, ULONG http_code)
{
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags = {0};
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS planner_sync_flags_val = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_UNDEF;
    LINEAR_BOOKING_EVENT_SYNCED_PL synced_pl = {0};
    ULONG program_id = 0;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;

    if( (OK == CU_GetContentType((UBYTE *)async_resp_data->content_identifier, &content_type))&&
        (content_type == CU_CONTENT_TYPE_PVR))
    {
        if(OK == CU_GetContentReference((UBYTE*)async_resp_data->content_identifier, CU_GET_REF_TYPE_PROGRAM_ID,
                                                            (void *)&program_id,
                                                            sizeof(program_id)))
        {
            sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_IN_PROGRESS;
            sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;
            planner_sync_flags_val = LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(program_id, &sync_flags, 1);

            /* incase of LPS sync success, just check whether any other update happend on the same episode by
             * checking SYNC_PENDING set or not in sync_flags.
             */
            if(IS_HTTP_REQUEST_SUCCESS(http_code))
            {
                /* During in progress of sync with LPS for program 'N', we will set SYNC_PENDING flag for the same event because of update came.
                 * Once response received from LPS, we will check the sync flag status of program 'N'. If SYNC PEDNING flag is set, then
                 * this program 'N' is updated and we have to SYNC with LPS. So, just post message to linear booking task.
                 * we should not reset SYNC PENDING flag here, as this case come for failure as well.we have to reset only SYNC IN PROGRESS flag
                 */
                if(planner_sync_flags_val & LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING)
                {
                    synced_pl.prog_id = program_id;

                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SYNC PENDING flag is set during IN PROGRESS for prog_id:%u", program_id));

                    SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                                    LINEAR_BOOKING_EVENT_EVENT_SYNCED, /* Event Type*/
                                    &synced_pl, /* Payload */
                                    sizeof(LINEAR_BOOKING_EVENT_SYNCED_PL) );
                }
            }
            else
            {
                /* incase of sync failed with LPS, which means, we have not completed update for that particular episode.
                 * So, set SYNC PENDING flag for that program. This will be taken care by background sync task of periodic timer
                 * which will be used to sync updates into LPS
                 */
                sync_flags.bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
                sync_flags.operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;
                planner_sync_flags_val = LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(program_id, &sync_flags, 1);
            }
        }
    }
}

static SYSTEM_STATUS HttpAsyncResponseHandler(void *resp)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    LINEAR_BOOKING_HTTP_ASYNC_RESP *async_resp = (LINEAR_BOOKING_HTTP_ASYNC_RESP *)resp;
    LINEAR_BOOKING_LPS_RESP_DATA* async_resp_data = NULL;
    LINEAR_BOOKING_LPS_ASYNC_RESPONSE_INFO lps_async_resp_data = {0};
    ULONG http_code = 0U;
    char *url = NULL;
    uint8_t* http_resp_buf = NULL;
    LINEAR_BOOKING_HTTP_PAYLOAD* http_req_buf = NULL;

    DIAG_DECLARE_FUNCTION("HttpAsyncResponseHandler");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HttpAsyncResponseHandler ENTRY"));

    if(async_resp != NULL)
    {
        async_resp_data = (LINEAR_BOOKING_LPS_RESP_DATA*)(async_resp->user_data);

        HTTP_API_GetInfo(async_resp->http_session_hdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);

        HTTP_API_GetInfo(async_resp->http_session_hdl, HTTP_API_INFO_EFFECTIVE_URL, &url);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("BGSYNCMLS URL[%s] HTTP event [%d] Response code[%lu]", url, async_resp->event, http_code));

        if(async_resp_data)
        {
            switch(async_resp_data->req_type)
            {
                case LINEAR_BOOKING_LPS_REQ_TYPE_ADD:
                {
                    if(IS_HTTP_REQUEST_SUCCESS(http_code))
                    {
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                            ("LPS sync successful for contentID [%s] HttpCode[%d]", async_resp_data->content_identifier, http_code));

                        LinearBookingBackgroundSyncSuccess(async_resp_data);

                        status = SYSTEM_STATUS_OK;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                            ("Http retured error: contentID [%s]  Event [%d] HttpCode[%d]",
                            async_resp_data->content_identifier,
                            async_resp->event, http_code));
                    }
                }
                break;

                case LINEAR_BOOKING_LPS_REQ_TYPE_DELETE:
                case LINEAR_BOOKING_LPS_REQ_TYPE_BULK_UPDATE:
                {
                    if((f_bulk_async_http_hdl != async_resp->http_session_hdl) && (f_bulk_async_http_hdl != NULL))
                    {
                        /* dropping this session here because of below scenario.
                         *
                         * We have below lot of filter to sync with LPS during CONNECTING state of NWM.
                         *
                         * DELETED_TABLE = 1,
                         * CURRENT_EPISODES = 2,
                         * FUTURE_N_HOURS_EPISODES = 3,
                         * PAST_N_HOURS_EPISODES = 4,
                         * ALL_PAST_EPISODES = 5,
                         * ALL_FUTURE_EPISODES = 6,
                         *
                         * user has configuration like, Go to connected mode after CURRENT_EPISODES sync is done.
                         * Based on this, notification sent to NWM and goes to next filter to sync FUTURE_N_HOURS_EPISODES.
                         * now, box went to connected mode and inprogress of syncing filter "FUTURE_N_HOURS_EPISODES",
                         * again box went to disconnected mode and went to connected mode. In this time,
                         * cloud_sync gets CONNECTING sync callback from NWM. Now, cloud_sync is already in-progress of
                         * syncing "FUTURE_N_HOURS_EPISODES" events.
                         *
                         * Now if cloud_sync completes all the stages of syncing filters(which are pending PAST_N_HOURS_EPISODES,
                         * ALL_PAST_EPISODES,ALL_FUTURE_EPISODES) and again start from the begining (DELETED_TABLE,CURRENT_EPISODES)
                         * and then give notification to NWM when it complets user configured filters(DELETED_TABLE,CURRENT_EPISODES),
                         * will take more time to say " GO TO CONNECTED MODE".
                         * So, To avoid send delayed connected mode notification, we have already resetted f_bulk_async_http_hdl handle
                         * at LinearBookingSyncCallback( ) function. Hence, we can simply free the memory and session handle
                         * which is already taken care in bottom of code. So, we are simply using break.
                         */
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                                        ("dropped http session hdl old:0x%x new:0x%x",
                                                                            async_resp->http_session_hdl,
                                                                            f_bulk_async_http_hdl));
                        break;
                    }
                    if(IS_HTTP_REQUEST_SUCCESS(http_code))
                    {
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS async successful req_type:%u HttpCode[%d]",
                                                                                    async_resp_data->req_type,
                                                                                    http_code));

                        f_max_async_retry_count = LINEAR_BOOKING_MAX_ASYNC_RETRY_COUNT;

                        status = LINEAR_BOOKING_ParseAsyncBookingResponse(
                                                            async_resp_data->http_response_buffer,
                                                            CLOUD_SYNC_GetContext(),
                                                            &lps_async_resp_data);

                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS estimate time to sync complete:%u sec status:0x%x",
                                                                                    lps_async_resp_data.time_to_sync_complete,
                                                                                    status));

                        status = (SYSTEM_STATUS)APISetTimerCallback(
                                                    (ULONG)SECONDS_TO_MILLISECONDS(lps_async_resp_data.time_to_sync_complete),
                                                    NULL,
                                                    SyncTimerExpiryCallback,
                                                    (ULONG *)&f_sync_timer_id);
                        if (OK == status)
                        {
                            status = SYSTEM_STATUS_OK;
                            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("timer set succesfully delay %u sec",
                                                                            lps_async_resp_data.time_to_sync_complete));
                        }
                        else
                        {
                            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                            ("Failed to do sync [TLC to ConnectedMode] req_type:%u", async_resp_data->req_type));
                            status = SYSTEM_STATUS_NOT_OK;
                        }
                    }
                    else if(IS_HTTP_RETRIABLE_ERROR(http_code) && (f_max_async_retry_count > 0))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                                ("HTTP event [%d] Retriable Response code[%d] req_type:%u",
                                                            async_resp->event, http_code, async_resp_data->req_type));
                        --f_max_async_retry_count;
                        LinearBookingEventSyncAllEvents( );
                    }
                    else
                    {
                        f_max_async_retry_count = LINEAR_BOOKING_MAX_ASYNC_RETRY_COUNT;
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Event[%d] HttpCode[%d]",
                                                                                        async_resp->event, http_code));
                        /*Even in case of failure to sync to LPS,notify to Cloud sync about completion so that NWM is
                          not waiting forever*/
                        status = CLOUDSYNC_NotifySyncComplete(CLOUD_SYNC_NOTIFY_SYNC_CLIENT_LPS);
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Notification to Cloud Sync returned status:0x%x",status));
                    }
                }
                break;

                default:
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Unknown Request [%d]", async_resp_data->req_type));
                    break;
            }
            /*HTTP request response is received; reset the flags*/
            LinearBookingBackgroundSyncComplete(async_resp_data, http_code);
        }

        /* Destroy session created in HTTPCLIENT_API_SendAsyncRequest(). */
        if (NULL != async_resp->http_session_hdl)
        {
            HTTP_API_SessionDestroy(async_resp->http_session_hdl);
        }

        if(async_resp->user_data)
        {
            /*Free HTTP requets buffer*/
            http_req_buf = ((LINEAR_BOOKING_LPS_RESP_DATA*)async_resp->user_data)->req_ptr;

            CLOUD_SYNC_GetContext()->freeFn(((LINEAR_BOOKING_LPS_RESP_DATA*)async_resp->user_data)->req_payload);

            CLOUD_SYNC_Free(http_req_buf);
            http_req_buf = NULL;

            /*Free HTTP response buffer*/
            http_resp_buf = ((LINEAR_BOOKING_LPS_RESP_DATA*)async_resp->user_data)->http_response_buffer;

            if(http_resp_buf)
            {
                CLOUD_SYNC_Free(http_resp_buf);
                http_resp_buf = NULL;
            }

            CLOUD_SYNC_Free(async_resp->user_data);
            async_resp->user_data = NULL;
        }

    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("NULL response"));
    }
    return status;
}


static void HttpAsyncNotificationCBForLinearBooking( HTTP_API_Handle_t *http_session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data )
{
    LINEAR_BOOKING_HTTP_ASYNC_RESP async_response = {0};

    DIAG_DECLARE_FUNCTION("HttpAsyncNotificationCBForLinearBooking");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        ("HttpAsyncNotificationCBForLinearBooking is called httpevent [%d] status[%x]",
        event, status));

    memset_s(&async_response, sizeof(LINEAR_BOOKING_HTTP_ASYNC_RESP), 0x00, sizeof(LINEAR_BOOKING_HTTP_ASYNC_RESP));

    async_response.http_session_hdl = http_session_handle;
    async_response.event = event;
    async_response.user_data = user_data;

    SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                            LINEAR_BOOKING_EVENT_HTTP_RESPONSE_RECEIVED, /* Event Type*/
                            &async_response, /* Payload */
                            sizeof(LINEAR_BOOKING_HTTP_ASYNC_RESP) );

    return;
}

static size_t HttpDataReadCallbackForLinearBooking(char *buffer, size_t size, size_t n_items, void *in_stream)
{
    LINEAR_BOOKING_HTTP_PAYLOAD *payload_ptr = (LINEAR_BOOKING_HTTP_PAYLOAD *)in_stream;
    size_t len = 0;
    size_t copied_len = 0;

    DIAG_DECLARE_FUNCTION("HttpDataReadCallbackForLinearBooking");

    DIAG_LOG_FN_ENTRY();

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
        ("size [%d], nitems [%d], payload_ptr->data_left [%d]",
        size, n_items, payload_ptr->data_left));

    if((payload_ptr) && (payload_ptr->data_left > len))
    {
        len = strnlen_s((const char *)payload_ptr->payload, (size*n_items));

        memcpy_s((void *)buffer, (size*n_items),(const void *)payload_ptr->payload, len);

        if(len > size*n_items)
        {
            copied_len = size*n_items;
        }
        else
        {
            copied_len = len;
        }
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Bytes copied [%d]\n", copied_len));

        payload_ptr->data_left -= (uint32_t)copied_len;
        payload_ptr->payload += (uint32_t)copied_len;
    }
    else if((payload_ptr) && (payload_ptr->data_left == 0))
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("All Data has been transferred: Terminating it now.\n"));
    }

    return (copied_len);
}


static SYSTEM_STATUS SendHttpRequest(uint8_t* content_identifer,
                                     char* path,
                                     LINEAR_BOOKING_LPS_REQ_TYPE req_type,
                                     SYSTEMUTIL_JSON_Item payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    char url[MAX_URL_LENGTH] = {0};
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_REQUEST_METHOD request = HTTP_REQUEST_METHOD_POST;
    HTTP_OPTION_VALUES headers[10U] = {{0}};
    uint8_t nb_headers = 0U;
    LINEAR_BOOKING_HTTP_PAYLOAD *payload_ptr = NULL;
    LINEAR_BOOKING_LPS_RESP_DATA* lps_resp_data = NULL;
    uint8_t content_len_str[128] = {'\0'};
    HTTP_API_Handle_t *http_session_handle = NULL;

    DIAG_DECLARE_FUNCTION("SendHttpRequest");

    DIAG_LOG_FN_ENTRY();

    switch(req_type)
    {
        case LINEAR_BOOKING_LPS_REQ_TYPE_ADD:
        case LINEAR_BOOKING_LPS_REQ_TYPE_DELETE:
        case LINEAR_BOOKING_LPS_REQ_TYPE_BULK_UPDATE:
        {
            request = (req_type == LINEAR_BOOKING_LPS_REQ_TYPE_ADD)? HTTP_REQUEST_METHOD_PUT : HTTP_REQUEST_METHOD_POST;

            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HTTP request type:%u \n",request));

            payload_ptr = (LINEAR_BOOKING_HTTP_PAYLOAD*)CLOUD_SYNC_Malloc(sizeof(LINEAR_BOOKING_HTTP_PAYLOAD));

            if((payload) && (payload_ptr != NULL))
            {
                if((payload_ptr->payload = SYSTEMUTIL_JSON_Print(payload, CLOUD_SYNC_GetContext())) != NULL)
                {
                    payload_ptr->data_left = (uint32_t)strnlen_s((const char *)payload_ptr->payload, MAX_PAYLOAD_LEN);

                    sprintf((char*)content_len_str, "Content-Length: %d" , payload_ptr->data_left);

                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("body len %d, body : \n%s ",payload_ptr->data_left,payload_ptr->payload));

                    if((header_list = HTTP_API_SlistAppend(header_list, "Content-Type:application/json")) == NULL)
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Content-Type to header failed"));
                    }
                    else if((header_list = HTTP_API_SlistAppend(header_list, "Accept:application/json")) == NULL)
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Accept: application/json to header failed"));
                    }
                    else if((header_list = HTTP_API_SlistAppend(header_list, "Expect:")) == NULL)
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Expect: header failed"));
                    }
                    else if((header_list = HTTP_API_SlistAppend(header_list, (char*)content_len_str)) == NULL)
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Content-Length: header failed"));
                    }
                    else
                    {
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER, (void*)header_list};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READDATA, (void*)payload_ptr};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_INFILESIZE, (payload_ptr->data_left)};
                        headers[nb_headers++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READFUNCTION, (void*)HttpDataReadCallbackForLinearBooking};

                        status = SYSTEM_STATUS_OK;
                    }
                }
                else
                {
                     DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Print failed"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Payload is not allocated"));
            }
        }
        break;

        default:
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Unknown request [%d]", req_type));
            break;
    }

    if(status == SYSTEM_STATUS_OK)
    {
        snprintf((char*)url, MAX_URL_LENGTH, "http://%s:%u/%s", VWSC_GET_HTTPSERVER_IPADDR(), VWSC_GET_HTTPSERVER_PORTNUM(), path);

        DIAG_LOG_INFO (cloud_sync_diag_segment_id, ("HTTPCLIENT_SendAsyncRequest URL <%s>", url));

        lps_resp_data = CLOUD_SYNC_Malloc(sizeof(LINEAR_BOOKING_LPS_RESP_DATA));

        if(lps_resp_data)
        {
            memset_s(lps_resp_data, sizeof(LINEAR_BOOKING_LPS_RESP_DATA), 0x00, sizeof(LINEAR_BOOKING_LPS_RESP_DATA));

            lps_resp_data->req_type = req_type;

            /* add content_identifier into response data if given by user */
            if(NULL != content_identifer)
            {
                strcpy_s((char*)lps_resp_data->content_identifier, CLOUDSYNC_STRING_LENGTH_128B, (char*)content_identifer);
            }

            lps_resp_data->req_ptr = payload_ptr;
            lps_resp_data->req_payload = payload_ptr->payload;

            if (OK != HTTPCLIENT_API_SendAsyncRequest((uint8_t *)url,
                                        HttpAsyncNotificationCBForLinearBooking,
                                        HttpWriteCBForLinearBooking,
                                        HttpHeaderCBForLinearBooking,
                                        request,
                                        (ULONG)lps_resp_data,
                                        headers,
                                        (const USHORT)nb_headers,
                                        &http_session_handle))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Sending http request failed req[%s]", url));
                status = SYSTEM_STATUS_NOT_OK;
            }
            else if( (req_type == LINEAR_BOOKING_LPS_REQ_TYPE_DELETE) || (req_type == LINEAR_BOOKING_LPS_REQ_TYPE_BULK_UPDATE))
            {
                /* storing bulk delete/update http session handle which will be used incase of below scenario.
                 *
                 * We have below lot of filter to sync with LPS during CONNECTING state of NWM.
                 *
                 * DELETED_TABLE = 1,
                 * CURRENT_EPISODES = 2,
                 * FUTURE_N_HOURS_EPISODES = 3,
                 * PAST_N_HOURS_EPISODES = 4,
                 * ALL_PAST_EPISODES = 5,
                 * ALL_FUTURE_EPISODES = 6,
                 *
                 * user has configuration like, Go to connected mode after CURRENT_EPISODES sync is done.
                 * Based on this, notification sent to NWM and goes to next filter to sync FUTURE_N_HOURS_EPISODES.
                 * now, box went to connected mode and inprogress of syncing filter "FUTURE_N_HOURS_EPISODES",
                 * again box went to disconnected mode and went to connected mode. In this time,
                 * cloud_sync gets CONNECTING sync callback from NWM. Now, cloud_sync is already in-progress of
                 * syncing "FUTURE_N_HOURS_EPISODES" events.
                 *
                 * Now if cloud_sync completes all the stages of syncing filters(which are pending PAST_N_HOURS_EPISODES,
                 * ALL_PAST_EPISODES,ALL_FUTURE_EPISODES) and again start from the begining (DELETED_TABLE,CURRENT_EPISODES)
                 * and then give notification to NWM when it complets user configured filters(DELETED_TABLE,CURRENT_EPISODES),
                 * will take more time to say " GO TO CONNECTED MODE".
                 * So, To avoid send delayed connected mode notification, we will reset this http session handle
                 * and whenever response comes, it will check if the same handle or not. if not,
                 * then we will simply free them and we dont handle as state already moved from start.
                 */
                f_bulk_async_http_hdl = http_session_handle;
            }
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    if(status != SYSTEM_STATUS_OK)
    {
        if(payload_ptr)
        {
            /*failure could occur when http has read the data; in this case the payload ptr will move
            and we will end up freeing the wrong location; to avoid this; alwaus check if lps resp data has
            the valid pointer value*/
            if((lps_resp_data != NULL)&& (lps_resp_data->req_payload))
            {
                CLOUD_SYNC_GetContext()->freeFn((void *)lps_resp_data->req_payload);
            }
            else if(payload_ptr->payload)
            {
                CLOUD_SYNC_GetContext()->freeFn((void *)payload_ptr->payload);
            }

            CLOUD_SYNC_Free(payload_ptr);
            payload_ptr = NULL;

            if(lps_resp_data)
            {
                CLOUD_SYNC_Free(lps_resp_data);
                lps_resp_data = NULL;
            }
        }
    }

    if(NULL != header_list)
    {
        HTTP_API_SlistFreeAll(header_list);
        header_list = NULL;
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS LINEAR_BOOKING_ParseLPSBookingResponse(
                                        uint8_t *http_response_buffer,
                                        SYSTEMUTIL_CTX_Context sysutil_ctx,
                                        LINEAR_BOOKING_LPS_RESPONSE_INFO* lps_resp_data)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item item_node = NULL;
    const char *item_value = NULL;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_ParseLPSBookingResponse");
    DIAG_LOG_FN_ENTRY();


    if(NULL == (json_root = SYSTEMUTIL_JSON_Parse((const char *)http_response_buffer, sysutil_ctx)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Parsing data failed"));
    }
    else if(NULL != (item_node=SYSTEMUTIL_JSON_Object_GetItem(json_root,"showId")))
    {
        item_value = SYSTEMUTIL_JSON_Item_GetString(item_node);

        if(NULL != item_value)
        {

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
            if(EOK == strcpy_s((char*)lps_resp_data->show_id, CLOUDSYNC_STRING_LENGTH_64B, item_value))
            {
                status = SYSTEM_STATUS_OK;
            }
#else
            strcpy(lps_resp_data->show_id, item_value);
            status = SYSTEM_STATUS_OK;
#endif
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Response parsed showId:%s", lps_resp_data->show_id));
        }
    }

    /* free all the memory alloacted as part of JSON tree here itself
       as all the required details are stored in given structure */
    SYSTEMUTIL_JSON_Item_Delete(json_root);

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id,status);
    return status;
}

SYSTEM_STATUS LINEAR_BOOKING_UpdateProperty(ULONG program_id, void *pData, LINEAR_BOOKING_UPDATE_PROP_TYPE update_type)
{
    DBP_CONTENT_ELEMENT     filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT     update_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    USHORT                  string_len = 0;
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_UpdateProperty");
    DIAG_LOG_FN_ENTRY();

    /* Initialize the filter properties */
    filter_content_element.content_property = &ppvr_property[0];

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,
        EMD_PLANNER_PROP_PROGRAMID, program_id, filter_content_element.num_of_properties);

    /* Initialize/Link the set properties values */
    update_content_element.content_property = &update_prop[0];

    status = SYSTEM_STATUS_OK;

    switch(update_type)
    {
        case LINEAR_BOOKING_UPDATE_PROP_TYPE_SHOW_ID:
        {
            string_len = (USHORT)strnlen_s((const char *)pData, CLOUDSYNC_STRING_LENGTH_64B);

            DBP_UPDATE_CHAR_CONTENT_PROP(
                        update_prop, EMD_PLANNER_PROP_EPISODE_SHOW_ID, pData, string_len, update_content_element.num_of_properties);
            DIAG_LOG_INFO (cloud_sync_diag_segment_id,("update show id value:%s len:%u",pData,string_len));
        }
        break;

        default:
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("invalid update property type[%u]", update_type));
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    if(SYSTEM_STATUS_OK == status)
    {
        /* TODO We have to use PACKER interface to access planner db property as DBP_GetContent for native app useage only.
         * Once PAKER utility implemented, we have to reply this interface with PACKER interface
         */
        status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);
        if(SYSTEM_STATUS_NOT_OK == status)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                ("LINEAR_BOOKING_UpdateLocalPlannerSyncFlags failed for program_id[%lu]", program_id));
        }
        else
        {
            DIAG_LOG_INFO (cloud_sync_diag_segment_id, ("update show id is success program_id:%u showid:%s", program_id,pData));
        }
    }
    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id,status);
    return status;
}

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_GetBookingPayloadObject(ULONG prog_id)
{
    LINEAR_BOOKING_DB_FETCH_VALUES db_fetch_vals = {0};
    SYSTEMUTIL_JSON_Item json_payload = NULL;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_GetBookingPayloadObject");
    DIAG_LOG_FN_ENTRY();

    if(RetrievePlannerEntry(prog_id, &db_fetch_vals) != SYSTEM_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("RetrievePlannerEntry failed for prgmid[%lu]", prog_id));
    }
    else if(RetrieveServiceKey(prog_id, &db_fetch_vals) != SYSTEM_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("RetrieveServiceKey failed for prgmid[%lu]", prog_id));
    }
    else if(NULL == (json_payload = LINEAR_BOOKING_LPS_FormRequest(
                                                &(db_fetch_vals.sync_payload_values), CLOUD_SYNC_GetContext(), false, false)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("LPS form request failed for prgmid[%lu]", prog_id));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Booking json object is success for prgmid[%lu]", prog_id));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, json_payload);
    return json_payload;
}

static void LinearBookingEventDeletedHandler(LINEAR_BOOKING_DB_DELETED_PAYLOAD *delete_pl)
{
    VWS_NWM_CONN_STATUS nwm_connectivity_status = VWS_NWM_CONN_STATUS_NONE;
    DP_PVR_PLANNER_DELETE_TABLE_PROPS delete_table_prop = {0};
    BOOLEAN is_delete_table_entry_done = FALSE;

    DIAG_DECLARE_FUNCTION("LinearBookingEventDeletedHandler");
    DIAG_LOG_FN_ENTRY();

    if(NULL != delete_pl)
    {
        /* check whether episode is part of suppression list or not. if it is part of suppression list,
         * it will be taken care by Foreground ( Service_provider ).
         * In Connected Mode:
         *          Suppression list will be set by service provider. So, we no need to put into DELETED Table
         * In TLC mode:
         *          Suppression list will not be set by service provider.
         *          So, need to take care of inserting into DELETED table by checking sync flag
         */
        if( (FALSE == isEventPartOfSuppressionList(LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID,delete_pl)) &&
            (FALSE == isEventPartOfSuppressionList(LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID,delete_pl)))
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("pgm:%u is going to be inserted into DELETED table", delete_pl->prog_id));

            /* insert into DELETE table */
            if(EOK == memset_s(&delete_table_prop,sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS),0x00,sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS)))
            {
                delete_table_prop.program_id = delete_pl->prog_id;
                if(SYSTEM_STATUS_IS_OK(DPPPVR_API_InsertIntoDeletedTable(DP_PVR_DB_TYPE_PLANNER, &delete_table_prop)))
                {
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DELETED table insert success..."));
                    is_delete_table_entry_done = TRUE;
                }
                else
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DELETED table insert failed!!! "));
                }
            }

            /* get the NVM connectivity status from Cloud Sync */
            nwm_connectivity_status = CLOUD_SYNC_GetConnectivityStatus( );
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("cloud sync nwm_connectivity_status:%u", nwm_connectivity_status));

            /* it is could be system delete ( disk conflict, expired event ) */
            if(is_delete_table_entry_done)
            {
                if(VWS_NWM_CONN_STATUS_CONNECTED == nwm_connectivity_status)
                {
                    /* need to post message to cloud sync task to sync with cloud with shadow off */
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("pgm %u is getting deleted by system",delete_pl->prog_id));
                }
                else
                {
                    /* wait for connected mode. Once box goes to connected mode,
                      cloud sync task will take care of syncing DELETED table entry with cloud */
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Box is DISCONNECTED mode"));
                }
            }
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("pgm:%u is part of suppression list", delete_pl->prog_id));
        }
    }
    else
    {
        DIAG_LOG_ERROR (cloud_sync_diag_segment_id, ("delete_pl value:%x0x", delete_pl));
    }
}

static void LinearBookingEventSyncAllEvents(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("LinearBookingEventSyncAllEvents");
    DIAG_LOG_FN_ENTRY();

    do
    {
        if(GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE == SYNC_TO_MOVE_TO_CONNECTED_MODE_INVALID)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                ("invalid sync to move to connected mode state:%u", GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));
            /* break it here as this is not expected */
            break;
        }
        else if(EOK != memset_s(f_planner_pgm_list, sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS) * XCATALOG_MAX_SIZE,
                                    0x00, sizeof(DP_PVR_PLANNER_DELETE_TABLE_PROPS) * XCATALOG_MAX_SIZE))
        {
            DIAG_LOG_FATAL(cloud_sync_diag_segment_id, ("memset failed for planner buffer [tlc to connected syc]"));
        }
        else if(EOK != memset_s(f_signup_list, sizeof(DP_PVR_SIGNUP_DELETE_TABLE_PROPS) * EPGE_MAX_NUM_COLLECTION_SIGNUP,
                                        0x00, sizeof(DP_PVR_SIGNUP_DELETE_TABLE_PROPS) * EPGE_MAX_NUM_COLLECTION_SIGNUP))
        {
            DIAG_LOG_FATAL(cloud_sync_diag_segment_id, ("memset failed for signup buffer[tlc to connected syc]"));
        }

        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                            ("sync to move to connected mode state:%u", GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));

        /* if current state is not complted state, then still we are having some thing to sync.
         * so move on to sync bookings */
        if(GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE != SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED)
        {
            /* if there is no items present for the particular filter, then OK will not be returned */
            status = connected_mode_filters[GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE].filter_func( );

            if(status == SYSTEM_STATUS_OK)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                    ("%s filter is inprogress", connected_mode_filters[GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE].func_desc));
                /* if status is OK, then one of the filter function is fired and it is success.
                 * so, lets wait for async response and dont send connected state.Hence, break is used here */
                break;
            }
            else
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                    ("no items pending for filter --> %s filter is completed",
                                            connected_mode_filters[GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE].func_desc));

                /* so many filters are available. based on each filters, each bookings will be synced with LPS.
                 * Based on project configuration, they can select on which point box can go to connected mode
                 * eventhough few filters are pending(yet to execute). Once, connected mode callack sent,
                 * still we will be continuing to sync rest of the fillers.
                 */
                if(connected_mode_filters[GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE].go_to_connected_mode)
                {
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                        ("user wants to go to connected mode after completion of this filter--> %s",
                                            connected_mode_filters[GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE].func_desc));

                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                    ("sending sync completion callback pref_to_go_to_conn_mode:%u ",
                                        f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode));

                    status = CLOUDSYNC_NotifySyncComplete(CLOUD_SYNC_NOTIFY_SYNC_CLIENT_LPS);
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notification to Cloud Sync returned status:0x%x", status));
                }

                /* point to next filter which means, increase the value of f_conn_mode_pending_state variable */
                MOVE_TO_NEXT_SYNC_TO_CONNECTED_MODE_STATE;

                /* execute next filter func to sync */
                status = SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                                                LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE, /* Event Type*/
                                                NULL, /* Payload */
                                                NULL);

                if(SYSTEM_STATUS_IS_OK(status))
                {
                    status = SYSTEM_STATUS_OK;
                    /* msg posting is success. so, decision will be taken in next filter */
                    break;
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    /* this is not expected. this is error case. so, dont break here and lets execute the down flow.
                     * which will post sync notification & completes the flow */
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                        ("start sync to move to conn mode evt posting failed status:0x%x", status));
                }
            }
        }
        else
        {
            /* which means, all filters sync are completed successfully */
            status = SYSTEM_STATUS_OK;
        }

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("All filters are synced with lps"));

        /* during init, LinearBookingReadConfigFile( ) function read the value of pref_to_go_to_conn_mode
         * if the value is not defined/wrongly defined, then it will be set to default which is
         * SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED. So, in that case, we have to send sync callback
         * from here only.
         *
         * If pref_to_go_to_conn_mode value is not SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED, then
         * user has defined proper value & user want to go to connected mode after
         * some filters are done. In such a case, sync callback would have sent once that
         * filter is complted. So, no need to send sync notification again.
         *
         * if anything failed also dont hold the connected mode status.
         *      example, memset failed, message posting failed
         */
        if((f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode == SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED) ||
           (status != SYSTEM_STATUS_OK))
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                            ("sending sync completion callback pref_to_go_to_conn_mode:%u status:0x%x",
                                f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode,
                                status));
            status |= CLOUDSYNC_NotifySyncComplete(CLOUD_SYNC_NOTIFY_SYNC_CLIENT_LPS);
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notification to Cloud Sync returned status:0x%x", status));
        }

        /* reset the status once all filter sync is completed */
        SET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE(SYNC_TO_MOVE_TO_CONNECTED_MODE_INVALID);

    } while(false);

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
}

static void LinearBookingStartAuditing(void)
{
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags[2] = {0};
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS updated_sync_flag = 0;
    USHORT  loop_index = 0;

    DIAG_DECLARE_FUNCTION("LinearBookingStartAuditing");
    DIAG_LOG_FN_ENTRY();

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Auditing valid pgm cnt:%u valid signup cnt:%u state:%u",
                                                                            f_valid_pgm_cnt_in_list,
                                                                            f_valid_signup_cnt_in_list,
                                                                            GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));

    /* We have to start auditing work here which means, call get bookings for the synced dth booking ids
     * and get md5 from LPS which can compare with entries present in planner db and take decision
     * whether it is really synced with LPS or not.
     * In this AC, we are not working for auditing cases. So,just delete entry which are present
     * in DELETED tables of planner.db & signup.db
     */
    if(GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE == SYNC_TO_MOVE_TO_CONNECTED_MODE_DELETED_TABLE)
    {
        (void)DPPPVR_API_DeleteFromDeletedTable(DP_PVR_DB_TYPE_PLANNER, f_planner_pgm_list, f_valid_pgm_cnt_in_list);
        (void)DPPPVR_API_DeleteFromDeletedTable(DP_PVR_DB_TYPE_SIGNUP, f_signup_list, f_valid_signup_cnt_in_list);
    }
    else if( (GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE >= SYNC_TO_MOVE_TO_CONNECTED_MODE_CURRENT_EPISODES) &&
             (GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE < SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED))
    {
        /* During async update, in progress of asyn with LPS,We will set Aync inprogress for all programs
         * and reset the SYNC_PENDING flag. So that, there could be update for the same program in background.
         * in such a case, we can get to know the modified program info for that particular program by
         * checking SYNC_PENDING flag. So, dont reset the SYND_PENDING flag here.
         */
        sync_flags[0].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_ASYNC_TO_CLOUD_IN_PROGRESS;
        sync_flags[0].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

        sync_flags[1].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_ANYTIME_DONE;
        sync_flags[1].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

        for(loop_index = 0; loop_index < f_valid_pgm_cnt_in_list; ++ loop_index)
        {
            updated_sync_flag = LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(
                                                                f_planner_pgm_list[loop_index].program_id,
                                                                &sync_flags,
                                                                2);

            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("program id:%u updated_sync_flag:%u",
                                                                            f_planner_pgm_list[loop_index].program_id,
                                                                            updated_sync_flag));
        }
    }
    else
    {
        DIAG_LOG_WARN(cloud_sync_diag_segment_id,("Invalid sync to connected mode state:%u",
                                                                                GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));
    }

    /* still send a msg to task which will take decision */
    SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                    LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE, /* Event Type*/
                    NULL, /* Payload */
                    NULL);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Auditing is happend for state:%u...", GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));
}


static BOOLEAN isEventPartOfSuppressionList(LINEAR_BOOKING_IDENTIFIER_TYPE identifer_type, LINEAR_BOOKING_DB_DELETED_PAYLOAD *delete_pl)
{
    BOOLEAN is_event_part_suppression = FALSE;

    DIAG_DECLARE_FUNCTION("isEventPartOfSuppressionList");
    DIAG_LOG_FN_ENTRY();

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("identifer_type:%u",identifer_type));

    switch(identifer_type)
    {
        case LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID:
        {
            is_event_part_suppression = IsEventPartOfSeriesDeletion(delete_pl->planner_prop.series_id);
        }
        break;

        case LINEAR_BOOKING_IDENTIFIER_TYPE_PROGRAM_ID:
        {
            if(!(delete_pl->planner_prop.sync_flags & LINEAR_BOOKING_BACKGROUNDSYNC_ALLOWED))
            {
               is_event_part_suppression = TRUE;
            }
        }
        break;

        default:
            DIAG_LOG_WARN(cloud_sync_diag_segment_id,("identifer_type:%u is not handled",identifer_type));

        break;
    }
    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id,is_event_part_suppression);
    return is_event_part_suppression;
}

static BOOLEAN IsEventPartOfSeriesDeletion(ULONG series_id)
{
    uint8_t indx = 0;
    BOOLEAN is_event_part_of_series = FALSE;

    DIAG_DECLARE_FUNCTION("IsEventPartOfSeriesDeletion");
    DIAG_LOG_FN_ENTRY();

    for(indx = 0; indx < LINEAR_BOOKING_BCKGRND_UPDATE_CONTROL_MAX; indx++)
    {
        if((f_linear_bgsync_control_list[indx].id_type != LINEAR_BOOKING_IDENTIFIER_TYPE_INVALID)
            && (f_linear_bgsync_control_list[indx].control == LINEAR_BOOKING_BGUPDATE_CONTROL_OFF))
        {
            if(f_linear_bgsync_control_list[indx].id_type == LINEAR_BOOKING_IDENTIFIER_TYPE_SERIES_ID)
            {
                /*event belongs to showID which has been currently filtered*/
                if((series_id != 0) && (series_id == f_linear_bgsync_control_list[indx].id_value))
                {
                    is_event_part_of_series = TRUE;
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("this event part of series id:%u",series_id));
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                        ("type :%d not handled for series deletion condition check!!!",f_linear_bgsync_control_list[indx].id_type));
            }
        }
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id,is_event_part_of_series);
    return is_event_part_of_series;
}

static void LinearBookingSyncCallback(CLOUD_SYNC_EVENT_CHANGE_NOTIF *sync_notify_event)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION("LinearBookingSyncCallback");

    if(NULL != sync_notify_event)
    {
        if( (sync_notify_event->notif_type == CLOUD_SYNC_NOTIF_TYPE_SYNC_EVENT) &&
            (sync_notify_event->notif_payload.sync_event == VWS_NWM_SYNC_EVENT_CONNECTING))
        {
            if(GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE != SYNC_TO_MOVE_TO_CONNECTED_MODE_INVALID)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                        ("already one way mode sync is inprogress state:%u", GET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE));
                /* resetting f_bulk_async_http_hdl here for below scenario.
                 *
                 * We have below lot of filter to sync with LPS during CONNECTING state of NWM.
                 *
                 * DELETED_TABLE = 1,
                 * CURRENT_EPISODES = 2,
                 * FUTURE_N_HOURS_EPISODES = 3,
                 * PAST_N_HOURS_EPISODES = 4,
                 * ALL_PAST_EPISODES = 5,
                 * ALL_FUTURE_EPISODES = 6,
                 *
                 * user has configuration like, Go to connected mode after CURRENT_EPISODES sync is done.
                 * Based on this, notification sent to NWM and goes to next filter to sync FUTURE_N_HOURS_EPISODES.
                 * now, box went to connected mode and inprogress of syncing filter "FUTURE_N_HOURS_EPISODES",
                 * again box went to disconnected mode and went to connected mode. In this time,
                 * cloud_sync gets CONNECTING sync callback from NWM. Now, cloud_sync is already in-progress of
                 * syncing "FUTURE_N_HOURS_EPISODES" events.
                 *
                 * Now if cloud_sync completes all the stages of syncing filters(which are pending PAST_N_HOURS_EPISODES,
                 * ALL_PAST_EPISODES,ALL_FUTURE_EPISODES) and again start from the begining (DELETED_TABLE,CURRENT_EPISODES)
                 * and then give notification to NWM when it complets user configured filters(DELETED_TABLE,CURRENT_EPISODES),
                 * will take more time to say " GO TO CONNECTED MODE".
                 * So, To avoid send delayed connected mode notification, we will reset this http session handle
                 * and whenever response comes, it will check if the same handle or not. if not,
                 * then we will simply free them and we dont handle as state already moved from start.
                 */
                f_bulk_async_http_hdl = NULL;
            }
            /* reseting sync_to_move_to_connected_mode state */
            SET_SYNC_TO_MOVE_TO_CONNECTED_MODE_STATE(SYNC_TO_MOVE_TO_CONNECTED_MODE_DELETED_TABLE);

            status = SYSTEMITC_API_PostEvent(&f_linear_booking_sync_queue_handle,
                  LINEAR_BOOKING_EVENT_START_SYNC_TO_MOVE_TO_CONNECTED_MODE, /* Event Type*/
                  NULL, /* Payload */
                  NULL);
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Event posting returned with status:0x%x",status));
        }
    }
}

static SYSTEM_STATUS SyncDeleteTableContents(void)
{
    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("SyncDeleteTableContents");
    DIAG_LOG_FN_ENTRY();

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("max planner pgm cnt:%u max signup cnt:%u",
                                                                XCATALOG_MAX_SIZE,
                                                                EPGE_MAX_NUM_COLLECTION_SIGNUP));

    (void)DPPPVR_API_GetAllDeleteTableItems(DP_PVR_DB_TYPE_PLANNER, f_planner_pgm_list, XCATALOG_MAX_SIZE, &f_valid_pgm_cnt_in_list);
    (void)DPPPVR_API_GetAllDeleteTableItems(DP_PVR_DB_TYPE_SIGNUP, f_signup_list, EPGE_MAX_NUM_COLLECTION_SIGNUP, &f_valid_signup_cnt_in_list);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("filled planner pgm cnt:%u max signup cnt:%u",
                                                                                f_valid_pgm_cnt_in_list,
                                                                                f_valid_signup_cnt_in_list));

    payload = LINEAR_BOOKING_LPS_CreateBulkDeletePayload(
                                        f_planner_pgm_list, f_valid_pgm_cnt_in_list, f_signup_list, f_valid_signup_cnt_in_list);

    if(NULL != payload)
    {
        status = SendHttpRequest(NULL,
                            (char*)LPS_ASYNC_BOOKING_PREFIX,
                            LINEAR_BOOKING_LPS_REQ_TYPE_DELETE,
                            payload);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("SendHttpRequest status to delete :0x%x", status));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static SYSTEM_STATUS SyncCurrentWindowEventsWithLPS(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DP_PVR_PLANNER_QUERY_PARAMS planner_params = {0};
    DP_PVR_RECORDING_STATUS record_status_list[4] = {0};;

    DIAG_DECLARE_FUNCTION("SyncCurrentWindowEventsWithLPS");
    DIAG_LOG_FN_ENTRY();

    planner_params.filled_items_count = 0;
    planner_params.max_planner_items = MAX_PAYLOAD_LEN / MAX_PAYLOAD_BOOKING_LENGTH;
    planner_params.planner_pgm_list = f_planner_pgm_list;
    planner_params.sync_flag_mask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;

    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_BOOKED;
    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_STARTING;
    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_IN_PROGRESS;
    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_ENDING;

    planner_params.record_status_list = &record_status_list;

    /* this is configuration variable, which will read during init */
    planner_params.query_all_events_time_from_cur_time = f_move_to_conn_mode_cfg.total_time_to_sync_with_curr_evt;

    status = SyncBookingsWithLPS(&planner_params);
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync Current window Bookings with LPS status:0x%x", status));

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static void SyncTimerExpiryCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("SyncTimerExpiryCallback");
    DIAG_LOG_FN_ENTRY();

    if( (f_sync_timer_id != API_TIMER_ID_INVALID) && (f_sync_timer_id == timer_id))
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync Timer Expired f_sync_timer_id:%u", f_sync_timer_id));

        f_sync_timer_id = API_TIMER_ID_INVALID;

        status = SYSTEMITC_API_PostEvent(
                                    &f_linear_booking_sync_queue_handle,
                                    LINEAR_BOOKING_EVENT_START_AUDIT, /* Event Type*/
                                    NULL, /* Payload */
                                    NULL);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("SYSTEMITC_API_PostEvent return value :0x%x", status));
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Sync Timer id not matched f_sync_timer_id:%u timer_id:%u",
                                                                        f_sync_timer_id,
                                                                        timer_id));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
}

void LinearBookingReadConfigFile(void)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE  config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("LinearBookingReadConfigFile");
    DIAG_LOG_FN_ENTRY();

    do
    {
        if(SYSTEMCONFIG_OpenFile( (char*)CLOUD_SYNC_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to open cloud_sync.cfg file"));
            status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        /* dont break anything if any config read failed as we can go with default as all are not mandatory params */
        if(SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    LINEAR_BOOKING_FEATURE_CONFIG,
                                    TOTAL_TIME_TO_SYNC_WITH_CURRENT_EVENTS_IN_MINS,
                                    &(f_move_to_conn_mode_cfg.total_time_to_sync_with_curr_evt)) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to read %s in cloud_sync.cfg", TOTAL_TIME_TO_SYNC_WITH_CURRENT_EVENTS_IN_MINS));
            /* if it is failed to read, then set as deafult sync time as 3 hours */
            f_move_to_conn_mode_cfg.total_time_to_sync_with_curr_evt = 180;
        }
        /* dont break anything if any config read failed as we can go with default as all are not mandatory params */
        if(SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    LINEAR_BOOKING_FEATURE_CONFIG,
                                    TOTAL_TIME_TO_SYNC_FOR_FUTURE_EVENTS_IN_MINS,
                                    &(f_move_to_conn_mode_cfg.total_time_to_sync_for_future_evt)) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                            ("Failed to read %s in cloud_sync.cfg default value set as 1 day", TOTAL_TIME_TO_SYNC_FOR_FUTURE_EVENTS_IN_MINS));
            /* if it is failed to read, then set as deafult sync time as 1 day */
            f_move_to_conn_mode_cfg.total_time_to_sync_for_future_evt = 1440;
        }

        /* dont break anything if any config read failed as we can go with default as all are not mandatory params */
        if(SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    LINEAR_BOOKING_FEATURE_CONFIG,
                                    TOTAL_TIME_TO_SYNC_FOR_PAST_EVENTS_IN_MINS,
                                    &(f_move_to_conn_mode_cfg.total_time_to_sync_for_past_evt)) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                 ("Failed to read %s in cloud_sync.cfg default value set to 1 day ", TOTAL_TIME_TO_SYNC_FOR_PAST_EVENTS_IN_MINS));
            f_move_to_conn_mode_cfg.total_time_to_sync_for_past_evt = 60;
        }

        /* set to default value */
        f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode = SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED;

        /* dont break anything if any config read failed as we can go with default as all are not mandatory params */
        if(SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    LINEAR_BOOKING_FEATURE_CONFIG,
                                    PREFERRENCE_TO_GO_TO_CONNECTED_MODE_FROM_TLC,
                                    &(f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode)) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                 ("Failed to read %s in cloud_sync.cfg", PREFERRENCE_TO_GO_TO_CONNECTED_MODE_FROM_TLC));
        }
        else if((f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode >=  SYNC_TO_MOVE_TO_CONNECTED_MODE_DELETED_TABLE) &&
                (f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode <= (SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED - 1)))
        {
            /* this is success case. then user want to break the sync steps and want inform connection mode after completion
             * of index pref_to_go_to_conn_mode. so, update global buffer go_to_connected_mode as true */
            connected_mode_filters[f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode].go_to_connected_mode = true;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                 ("user pref to go to connecte mode after:%u", f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode));
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                 ("value of %s in cloud_sync.cfg is definied wrongly expected range from:%u to %u",
                                        PREFERRENCE_TO_GO_TO_CONNECTED_MODE_FROM_TLC,
                                        SYNC_TO_MOVE_TO_CONNECTED_MODE_DELETED_TABLE,
                                        (SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED-1)));

            /* wrong value defined. so set it to default one */
            f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode = SYNC_TO_MOVE_TO_CONNECTED_MODE_COMPLETED;
        }
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                    ("TLC to conn cfg params n hour with cur event:%u mins future n hour:%u mins n hour:%u mins pref_to_go_to_conn_mode:%u",
                             f_move_to_conn_mode_cfg.total_time_to_sync_with_curr_evt,
                             f_move_to_conn_mode_cfg.total_time_to_sync_for_future_evt,
                             f_move_to_conn_mode_cfg.total_time_to_sync_for_past_evt,
                             f_move_to_conn_mode_cfg.pref_to_go_to_conn_mode));

        status = SYSTEM_STATUS_OK;

    } while(false);

    if(config_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(config_handle)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to close cloud_sync.cfg file"));
        }
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
}

static SYSTEM_STATUS SyncFutureNHoursEpisode(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DP_PVR_PLANNER_QUERY_PARAMS planner_params = {0};
    DP_PVR_RECORDING_STATUS record_status_list[1] = {0};;

    DIAG_DECLARE_FUNCTION("SyncFutureNHoursEpisode");
    DIAG_LOG_FN_ENTRY();

    planner_params.filled_items_count = 0;
    planner_params.max_planner_items = MAX_PAYLOAD_LEN / MAX_PAYLOAD_BOOKING_LENGTH;
    planner_params.planner_pgm_list = f_planner_pgm_list;
    planner_params.sync_flag_mask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;

    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_BOOKED;

    planner_params.record_status_list = &record_status_list;

    /* this is configuration variable, which will read during init */
    /* adding time of total_time_to_sync_with_curr_evt variable value as those time events would have already synced
     * as part of SyncCurrentWindowEventsWithLPS( ).
     */
    planner_params.query_all_events_time_from_cur_time = ( f_move_to_conn_mode_cfg.total_time_to_sync_for_future_evt +
                                                            f_move_to_conn_mode_cfg.total_time_to_sync_with_curr_evt);

    status = SyncBookingsWithLPS(&planner_params);
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync Future N hours Episode with LPS status:0x%x", status));

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static SYSTEM_STATUS SyncPastNHoursEpisode(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DP_PVR_PLANNER_QUERY_PARAMS planner_params = {0};
    DP_PVR_RECORDING_STATUS record_status_list[1] = {0};;

    DIAG_DECLARE_FUNCTION("SyncPastNHoursEpisode");
    DIAG_LOG_FN_ENTRY();

    planner_params.filled_items_count = 0;
    planner_params.max_planner_items = MAX_PAYLOAD_LEN / MAX_PAYLOAD_BOOKING_LENGTH;
    planner_params.planner_pgm_list = f_planner_pgm_list;
    planner_params.sync_flag_mask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;

    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_ENDED;

    planner_params.record_status_list = &record_status_list;

    /* this is configuration variable, which will read during init */
    planner_params.query_all_events_time_from_cur_time = f_move_to_conn_mode_cfg.total_time_to_sync_for_past_evt;

    status = SyncBookingsWithLPS(&planner_params);
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync Past N hours Episode with LPS status:0x%x", status));

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static SYSTEM_STATUS SyncAllFutureEpisode(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DP_PVR_PLANNER_QUERY_PARAMS planner_params = {0};
    DP_PVR_RECORDING_STATUS record_status_list[1] = {0};;

    DIAG_DECLARE_FUNCTION("SyncAllFutureEpisode");
    DIAG_LOG_FN_ENTRY();

    planner_params.filled_items_count = 0;
    planner_params.max_planner_items = MAX_PAYLOAD_LEN / MAX_PAYLOAD_BOOKING_LENGTH;
    planner_params.planner_pgm_list = f_planner_pgm_list;
    planner_params.sync_flag_mask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;

    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_BOOKED;

    planner_params.record_status_list = &record_status_list;

    /* if we pass as zero, then it will give all the events which are present till last day based on state */
    planner_params.query_all_events_time_from_cur_time = 0U;

    status = SyncBookingsWithLPS(&planner_params);
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync All Future Episode with LPS status:0x%x", status));

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static SYSTEM_STATUS SyncAllPastEpisode(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DP_PVR_PLANNER_QUERY_PARAMS planner_params = {0};
    DP_PVR_RECORDING_STATUS record_status_list[1] = {0};;

    DIAG_DECLARE_FUNCTION("SyncAllPastEpisode");
    DIAG_LOG_FN_ENTRY();

    planner_params.filled_items_count = 0;
    planner_params.max_planner_items = MAX_PAYLOAD_LEN / MAX_PAYLOAD_BOOKING_LENGTH;
    planner_params.planner_pgm_list = f_planner_pgm_list;
    planner_params.sync_flag_mask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;

    record_status_list[planner_params.no_of_record_status ++] = DP_PVR_RECORDING_STATUS_ENDED;

    planner_params.record_status_list = &record_status_list;

    /* if we pass as zero, then it will give all the Past event which are present in database */
    planner_params.query_all_events_time_from_cur_time = 0;

    status = SyncBookingsWithLPS(&planner_params);
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Sync All Past Episode with LPS status:0x%x", status));

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

static SYSTEM_STATUS SyncBookingsWithLPS(DP_PVR_PLANNER_QUERY_PARAMS *planner_params)
{
    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    LINEAR_BOOKING_UPDATE_SYNC_FLAGS sync_flags[2] = {0};
    LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAG_BITS updated_sync_flag = 0;
    USHORT  loop_index = 0;

    DIAG_DECLARE_FUNCTION("SyncBookingsWithLPS");
    DIAG_LOG_FN_ENTRY();

    status = DPPPVR_API_GetPlannerInfoByRecordingStatus(planner_params);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                            ("Async Bookings total pgm requested:%u sync_flag_mask:%u filled_items_count:%u DPPPVR_API return:0x%x",
                                    planner_params->max_planner_items,
                                    planner_params->sync_flag_mask,
                                    planner_params->filled_items_count,
                                    status));

    if(SYSTEM_STATUS_IS_OK(status))
    {
        f_valid_pgm_cnt_in_list = planner_params->filled_items_count;

        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("valid planner recorded pgm cnt:%u to sync in Async way", f_valid_pgm_cnt_in_list));

        payload = LINEAR_BOOKING_CreateBulkAsyncBookingPayload(f_planner_pgm_list, f_valid_pgm_cnt_in_list);

        if(NULL != payload)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("async bookings LPS payload :%s", payload));

            status = SendHttpRequest(NULL,
                                (char*)LPS_ASYNC_BOOKING_PREFIX,
                                LINEAR_BOOKING_LPS_REQ_TYPE_BULK_UPDATE,
                                payload);

            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("SendHttpRequest status to async bookings :0x%x", status));

            if(status == SYSTEM_STATUS_OK)
            {
                /* these program has been picked for update; set the async in progress state */
                sync_flags[0].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_ASYNC_TO_CLOUD_IN_PROGRESS;
                sync_flags[0].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_SET;

                /* During async update, in progress of asyn with LPS,We will set Aync inprogress for all programs
                 * and reset the SYNC_PENDING flag. So that, there could be update for the same program in background.
                 * in such a case, we can get to know the modified program info for that particular program by
                 * checking SYNC_PENDING flag
                 */
                /* these program has been picked for update; reset the CLOUD_SYNC_PENDING state */
                sync_flags[1].bitmask = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_TO_CLOUD_PENDING;
                sync_flags[1].operation = LINEAR_BOOKING_LOCAL_PLANNER_SYNC_FLAGS_UPDATE_OP_UNSET;

                for(loop_index = 0; loop_index < f_valid_pgm_cnt_in_list; ++ loop_index)
                {
                    updated_sync_flag = LINEAR_BOOKING_UpdateLocalPlannerSyncFlagsBit(
                                                                        f_planner_pgm_list[loop_index].program_id,
                                                                        &sync_flags,
                                                                        2);
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id,
                                        ("program id:%u after sending to LPS sync value:%u",
                                                    f_planner_pgm_list[loop_index].program_id,
                                                    updated_sync_flag));
                }
            }
        }
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("No events from planner to sync with LPS status:0x%x", status));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);
    return(status);
}

