/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Remote Action Handling                              *
*  File Name           :  remoteaction.c                                      *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with handling of remote actions  *
*                         for Panorama and Companion devices                   *
*                                                                             *
*******************************************************************************/

#include"type.h"

#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT

#include "string.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "api_upnp.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"


/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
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
#include "states.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "transportstream.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "remoteaction.h"
#include "remotediag.h"
#include "remoteavtaction.h"
#include "remotercsaction.h"
#include "remotebook.h"
#include "applog.h"
#include "parental.h"
#include "videoguard.h"
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "remotesrsaction.h"
#endif
#include "networksearch.h"
#include "simonitoring.h"
#include "epgads.h"
#include "system.h"
#include "onsim.h"
#include "dlna.h"
#include "housekeeping.h"
#include "clientdef.h"

#if (defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(FEATURE_LEGACY_VSOAPI_SUPPORT))
#include "vwss_sp_ccs_notification.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs_async_resp.h"
#ifdef ENABLE_REF_API_SUPPORT
#include "vwss_sp_ref_devices_async_resp.h"
#include "apippm.h"
/* VWSS includes */
#include "vws_json.h"
#include "vws_ref_error.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_sp.h"
#include "vwss_sp_ref_lib.h"

#endif
#endif


/* Macro Definitions*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_REMOTEACTION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define REMOTE_BOOK_SUCCESS     (1)

#define HEXA_BASE                   (16)

#define ASCII_TO_HEX(digit) \
            ((digit >= '0' && digit <= '9') ? (digit - '0') : \
                ((digit >= 'A' && digit <= 'F') ? ((digit - 'A') + 10) : \
                ((digit >= 'a' && digit <= 'f') ? ((digit - 'a') + 10) : 0)))

/* The active remote action payload */
static REMOTE_ACTION_PAYLOAD f_remote_action_payload = {0};

/* Retry Queue */
static REMOTE_ACTION_RETRY f_retry;

/* The callback handler to notify the JNI */
static RemoteActionCallback f_remote_action_handler = NULL;

static STATUS HandleExitInteractive(REMOTE_ACTION_PAYLOAD *remote_action_payload);

static void SetStatusForRetryRemoteAction(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event);

static BOOLEAN IsRetryRequired(_in_ ULONG action_status, _in_ ULONG failure_reason);

static void ReArrangeTheQueue(void);

static void StartRemoteBookRetryTimer(void);

static STATUS RemoteBookRetryTimerCallBack(_in_ TIMEUTIL_TIMER *timer);

static STATUS CheckAndFindFreeSlot(_in_ ULONG handle, _out_ BOOLEAN *is_already_added, _out_ UBYTE *free_slot);

static void DoCACallBack(_in_ ULONG handle);

static void ClearCachedPayloadAndUpdateRemoteBookCache(void);

static STATUS UpdateResponeToCompDeviceRequests(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event);

static STATUS UpdateUIDialogCommandStatus(REMOTE_ACTION_RESPONSE_EVENT *response_event);

static void GenerateActionString(UBYTE* action_str, REMOTE_ACTION_UIDIALOG_PARAMS* param, USHORT max_str_len);


/********************** Function definition ***********************************/
void
    ENGAPIRemoteActionRegisterRemoteActionHandler(RemoteActionCallback handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIRemoteActionRegisterRemoteActionHandler"));
        EPGE_DBG(("ENGAPIRemoteActionRegisterRemoteActionHandler[ handler = %u]",handler));
        f_remote_action_handler = handler;
        EPGE_EXIT_DBG(("ENGAPIRemoteActionRegisterRemoteActionHandler"));
    }

STATUS ENGAPIREMOTEACTIONGetRemoteActionData(REMOTE_ACTION_PAYLOAD *remote_action_payload)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIREMOTEACTIONGetRemoteActionData"));
    EPGE_DBG(("ENGAPIREMOTEACTIONGetRemoteActionData remote_action_payload = [%u]", remote_action_payload));

    if (remote_action_payload != NULL)
    {
       EPGE_DBG(("ENGAPIREMOTEACTIONGetRemoteActionData remote_action_payload source  = [%d],"
                 "Entries in retry que %d , action type %d",f_remote_action_payload.source,
                 f_retry.queue.no_of_entries,f_remote_action_payload.action_type));
       if((f_remote_action_payload.source != REMOTE_ACTION_SOURCE_NONE)
        &&(f_remote_action_payload.action_type != REMOTE_ACTION_NONE))
       {
          *remote_action_payload = f_remote_action_payload;

           if(f_remote_action_payload.source == REMOTE_ACTION_SOURCE_EMMG)
           {
              f_retry.waiting_for_response = TRUE;
           }
           /* If the f_remote_action_payload is carried information of PDL Remote booking with source EMMG
             then no need to trigger the Timer. Because it will get trigger once the status of processed
             EMM will be set with Engine*/
           if((f_remote_action_payload.source != REMOTE_ACTION_SOURCE_EMMG)
            &&(f_remote_action_payload.action_type != REMOTE_ACTION_PDL_EVENT_BOOKING)
            &&(f_retry.queue.no_of_entries != 0))
           {
              StartRemoteBookRetryTimer();
           }
          status = OK;
       }
       else if(f_retry.queue.no_of_entries != 0)
       {
          *remote_action_payload = f_retry.queue.retry_entry[f_retry.queue.current_index].payload;
          f_retry.waiting_for_response = TRUE;
          status = OK;
       }
    }

    EPGE_EXIT_DBG(("ENGAPIREMOTEACTIONGetRemoteActionData"));

    return status;
}

STATUS ENGAPIREMOTEACTIONSetRemoteActionStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus"));
    if (response_event != NULL)
    {
        EPGE_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus source : [%lu], action_type : [%lu],"
            "handle : [%lu], action_status : [%d] failer_reason : [%d]", response_event->request_event.source,
            response_event->request_event.action_type, response_event->request_event.handle,
            response_event->status, response_event->reason));

        switch (response_event->request_event.source)
        {
            case REMOTE_ACTION_SOURCE_PANORAMA :
#ifdef FEATURE_REMOTEDIAG_PANORAMA
                status = REMOTEDIAG_SetRemoteActionStatus(response_event);
#endif /* FEATURE_REMOTEDIAG_PANORAMA */
                break;

            case REMOTE_ACTION_SOURCE_EMMG:
                f_retry.waiting_for_response = FALSE;
                EPGE_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus: REMOTE_ACTION_SOURCE_EMMG"));
                if (response_event->request_event.handle == f_retry.queue.retry_entry[f_retry.queue.current_index].payload.handle)
                {
                    SetStatusForRetryRemoteAction(response_event);
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus : Invalid status set"));
                }
                status = OK;
                break;


            case REMOTE_ACTION_SOURCE_COMPANION_DEVICE:
            {
#if (defined (FEATURE_UPNP_MEDIARENDERER) || defined (FEATURE_UPNP_MEDIASERVER) || defined (ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined (FEATURE_LEGACY_VSOAPI_SUPPORT) || defined (ENABLE_DIAL_SERVER)) 
                status = UpdateResponeToCompDeviceRequests(response_event);
#endif /* FEATURE_UPNP_MEDIARENDERER || FEATURE_UPNP_MEDIASERVER || ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT*/
            }
            break;

            default :
                break;
        }
    }
    EPGE_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus : status : [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIREMOTEACTIONSetRemoteActionStatus "));

    return status;
}

STATUS ENGAPIREMOTEACTIONSetApplicationStatus(_in_ ULONG reason)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIREMOTEACTIONSetApplicationStatus"));
    EPGE_DBG(("ENGAPIREMOTEACTIONSetApplicationStatus reason = [%p]", reason));

    if ((reason >= APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_SERVICE_BLOCKED) &&
        (reason <= APPLICATION_STATUS_UPDATE_USER_PIN_CLEARED))
    {
        /** All AVT related pin status/application to be handled here **/
#ifdef FEATURE_UPNP_MEDIARENDERER
        status = REMOTEAVTACTION_UpdatePinStatus(reason);
        EPGE_DBG(("REMOTEAVTACTION_UpdatePinStatus reason = [%p]", reason));
#endif /* FEATURE_UPNP_MEDIARENDERER*/
#if  ((defined FEATURE_LEGACY_VSOAPI_SUPPORT) && (defined ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT))
        status = VWSS_CCS_SP_UpdatePinStatus(reason);
#endif


    }
    else
    {
        /*All SRS/CDS related Application status/Pin status to be handled
        and redirected to relavent module from here */
    }
    EPGE_DBG(("ENGAPIREMOTEACTIONSetApplicationStatus status = [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIREMOTEACTIONSetApplicationStatus"));

    return status;
}

STATUS REMOTEACTION_NotifyRemoteAction(REMOTE_ACTION_PAYLOAD *payload)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("REMOTE_ACTION_NotifyRemoteAction"));
    EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction payload = [%p]", payload));

    /* Clear the payload before filling and notifying */
    memset(&f_remote_action_payload, 0, sizeof(f_remote_action_payload));

    if (payload != NULL)
    {
        if (ENGAPIStatesGetApplicationType() != A_ITV)
        {
            if (f_remote_action_handler != NULL)
            {
                f_remote_action_payload = *payload;

#ifdef ENABLE_DIAL_SERVER
                /* Copy Dial Payload if valid */
                if (((payload->action_type == REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION) ||
                    (payload->action_type == REMOTE_ACTION_EXIT_NETFLIX_APPLICATION)) &&
                    (payload->source == REMOTE_ACTION_SOURCE_COMPANION_DEVICE) &&
                    (payload->data.dial_payload != NULL))
                {
                    f_remote_action_payload.data.dial_payload = APIMalloc(strlen(payload->data.dial_payload) + 1);
                    if (f_remote_action_payload.data.dial_payload != NULL)
                    {
                        strcpy(f_remote_action_payload.data.dial_payload, payload->data.dial_payload);
                    }
                    else
                    {
                        EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction : Fai;ed to allocate memory for %d bytes for DIAL payload", strlen(payload->data.dial_payload)));
                    }
                }
#endif /* ENABLE_DIAL_SERVER */

                EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction : Notifying EPG"));
                /* Till EPG sets the status with Engine for this notification,
                   new EMM or the pending 1 in queue should not be processed */
                if (payload->source == REMOTE_ACTION_SOURCE_EMMG)
                {
                    f_retry.waiting_for_response = TRUE;
                }
                EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction source[%d] action_type[%d]",
                    payload->source, payload->action_type));
                f_remote_action_handler(payload->source, payload->action_type);
                status = OK;
            }
        }
        else
        {
           if((payload->source == REMOTE_ACTION_SOURCE_EMMG)
              &&(payload->action_type == REMOTE_ACTION_PDL_EVENT_BOOKING))
           {
             EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction : Do not exit iTV for PDL remote booking"));
           }
           else
           {
              status = HandleExitInteractive(payload);
              EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction : SetITVExitDataAndExitInteractive : status [%d]", status));
           }
        }
    }

    EPGE_DBG(("REMOTE_ACTION_NotifyRemoteAction status = [%d]", status));
    EPGE_EXIT_DBG(("REMOTE_ACTION_NotifyRemoteAction"));

    return status;
}

void REMOTEACTION_SetPayload(_in_ REMOTE_ACTION_PAYLOAD *retry_payload, _in_ USHORT cmd_expiry_date)
{
    STATUS status = ERROR;
    BOOLEAN is_already_added = FALSE;
    UBYTE free_slot = 0;

    EPGE_DBG(("REMOTEACTION_SetPayload: handle[%d] source[%d] type[%d]",
               retry_payload->handle, retry_payload->source, retry_payload->action_type));
    status = CheckAndFindFreeSlot(retry_payload->handle, &is_already_added, &free_slot);
    EPGE_DBG(("REMOTEACTION_SetPayload: CheckAndFindFreeSlot:status[%d] already_added[%d] free_slot[%d] waiting_from_EPG[%d] retry_timer[%d]",
               status, is_already_added, free_slot, f_retry.waiting_for_response, f_retry.is_timer_on));
    if ((status == OK) && (is_already_added == FALSE))
    {
       f_retry.queue.retry_entry[free_slot].expiry_date = cmd_expiry_date;
       f_retry.queue.retry_entry[free_slot].no_of_retry_done =0;
       memcpy (&f_retry.queue.retry_entry[free_slot].payload,
                retry_payload, sizeof (REMOTE_ACTION_PAYLOAD));
       f_retry.queue.no_of_entries++;

        /* Once EPG sets the status for the notified request
           Engine can process the next pending element */
        if (f_retry.waiting_for_response == FALSE)
        {
            /* If all the item in the queue is processed and a timer is started for the next retry,
            stop the Timer and give the request for the currently added item. so that on the
            status of this request a timer will be started*/
            if (f_retry.is_timer_on == TRUE)
            {
                status = TIMEUTIL_ClearTimer(&f_retry.timer);
                f_retry.is_timer_on = FALSE;
                memset(&f_retry.timer, 0, sizeof(TIMEUTIL_TIMER));
                f_retry.queue.current_index = free_slot;
            }
            status = REMOTEACTION_NotifyRemoteAction(retry_payload);
            EPGE_DBG(("REMOTEACTION_SetRetryPayload: REMOTEACTION_NotifyRemoteAction status[%d]", status));
        }
    }
}

static STATUS HandleExitInteractive(REMOTE_ACTION_PAYLOAD *remote_action_payload)
{
    STATUS status = ERROR;

    f_remote_action_payload = *remote_action_payload;

    if (f_remote_action_payload.source == REMOTE_ACTION_SOURCE_PANORAMA)
    {
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_PANORAMA_NOTIFICATION);
    }
    else if (f_remote_action_payload.source == REMOTE_ACTION_SOURCE_EMMG)
    {
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_REMOTE_BOOK_NOTIFICATION);
    }
    else if (f_remote_action_payload.source == REMOTE_ACTION_SOURCE_COMPANION_DEVICE)
    {
        ENGAPIAppStateSetLastITVExitEvent(EV_UMR_AVT_COMMAND);
    }

    status = ApplicationExitInteractive();

    return status;
}

static void SetStatusForRetryRemoteAction(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    BOOLEAN is_retry_req = FALSE;
    BOOLEAN current_item_cleared = FALSE;
    STATUS status = OK;
    ULONG payload_index = 0;

    EPGE_DBG(("SetStatusForRetryRemoteAction : remote_action : [%lu], handle : [%lu],"
        "action_reason : [%d]", response_event->request_event.action_type,
        response_event->request_event.handle, response_event->reason));

    if (response_event->status == REMOTE_ACTION_STATUS_SUCCESS)
    {
        EPGE_DBG(("SetStatusForRetryRemoteAction: REMOTE_ACTION_STATUS_SUCCESS"));
        DoCACallBack(response_event->request_event.handle);
        EPGE_DBG(("SetStatusForRetryRemoteAction: ClearCachedPayloadAndUpdateRemoteBookCache"
            "b'coz of status is success"));
        ClearCachedPayloadAndUpdateRemoteBookCache();
        current_item_cleared = TRUE;
    }
    else
    {
        EPGE_DBG(("SetStatusForRetryRemoteAction: REMOTE_ACTION_STATUS_FAILURE"));
        is_retry_req = IsRetryRequired(response_event->status, response_event->reason);
        if (is_retry_req == FALSE)
        {
            EPGE_DBG(("SetStatusForRetryRemoteAction: ClearCachedPayloadAndUpdateRemoteBookCache b'coz of status is failure but no need of retry"));
            ClearCachedPayloadAndUpdateRemoteBookCache();
            current_item_cleared = TRUE;
        }
        else
        {
            f_retry.queue.retry_entry[f_retry.queue.current_index].no_of_retry_done++;
            EPGE_DBG(("SetStatusForRetryRemoteAction: Retry done is incremented"));
        }
    }

    if (f_retry.queue.no_of_entries != 0)
    {
        if (f_retry.queue.current_index < (f_retry.queue.no_of_entries - 1))
        {
            if (current_item_cleared != TRUE) /* Since rearrage happened, incrementing current index is not required */
                f_retry.queue.current_index++;

            if (response_event->status == REMOTE_ACTION_STATUS_SUCCESS)
            {
                /* Removed the Java Notification API as it keeps looping in same context.
                                Added SelfEvent post for retry mechanism on SUCCESS and Timer on FAILURE case */
                payload_index = f_retry.queue.current_index;
                status = APISendSelfEvent(AP_EV_MISC_REMOTE_BOOK_NOTIFICATION,&payload_index, sizeof(ULONG));
                if (status != OK)
                {
                    EPGE_DBG(("SetStatusForRetryRemoteAction: [REMOTE_ACTION_STATUS_SUCCESS] Retry for handle[%d] is stared using RetryTimer",
                     f_retry.queue.retry_entry[f_retry.queue.current_index].payload.handle));
                    StartRemoteBookRetryTimer();
                }
            }
            else
            {
                EPGE_DBG(("SetStatusForRetryRemoteAction: [REMOTE_ACTION_STATUS_FAILURE] Retry for handle[%d] is stared using RetryTimer",
                    f_retry.queue.retry_entry[f_retry.queue.current_index].payload.handle));
                StartRemoteBookRetryTimer();
            }
        }
        else
        {
            /* Handled all the item in the retry queue and Restart the timer
               for the next retry cycle*/
            f_retry.queue.current_index = 0;
            EPGE_DBG(("SetStatusForRetryRemoteAction: start Timer"));
            StartRemoteBookRetryTimer();
        }
    }
}

static void ReArrangeTheQueue(void)
{
    UBYTE cur_entry = 0;
    UBYTE nxt_entry = 0;

    EPGE_DBG(("ReArrangeTheQueue: Total number of items in queue = [%d] current_index [%d]", f_retry.queue.no_of_entries, f_retry.queue.current_index));

    for (;(nxt_entry < REMOTE_BOOK_RETRY_QUEUE_LENGTH && cur_entry < f_retry.queue.no_of_entries); nxt_entry++)
    {
        if (f_retry.queue.retry_entry[nxt_entry].payload.source != REMOTE_ACTION_SOURCE_NONE)
        {
            f_retry.queue.retry_entry[cur_entry] = f_retry.queue.retry_entry[nxt_entry];
            cur_entry++;
        }
    }
}

static BOOLEAN IsRetryRequired(_in_ ULONG action_status, _in_ ULONG failure_reason)
{
    STATUS status = ERROR;
    BOOLEAN retry_req = FALSE;
    PDL_REMOTE_BOOKING_INFO pdl_remote_booking_info = {0};

    status = CLIENT_GetPDLRemoteBookingInfo(&pdl_remote_booking_info);
    EPGE_DBG(("IsRetryRequired: no_retry[%d] delay[%d] call_back_req[%d] no_retry_done[%d]",
                pdl_remote_booking_info.max_retry, pdl_remote_booking_info.retry_delay,
                pdl_remote_booking_info.is_callback_req, f_retry.queue.retry_entry[f_retry.queue.current_index].no_of_retry_done));

    if ((status == OK) && (action_status == REMOTE_ACTION_STATUS_FAILURE) &&
         (failure_reason == OIG_CONNECTION_FAILED || failure_reason == EPG_BUSY ||
         failure_reason == SESSION_ERROR || failure_reason == CARD_NOT_AVAILABLE ||
         failure_reason == NETWORK_ERROR || failure_reason == METADATA_QUERY_FAILURE) &&
         (f_retry.queue.retry_entry[f_retry.queue.current_index].no_of_retry_done < pdl_remote_booking_info.max_retry))
    {
        retry_req = TRUE;
    }
    EPGE_DBG(("IsRetryRequired: Failure reason[%d] retry_req[%d]", failure_reason, retry_req));

    return retry_req;
}

static void StartRemoteBookRetryTimer(void)
{
    STATUS          status = ERROR;
    PDL_REMOTE_BOOKING_INFO pdl_remote_booking_info = {0};

    status = CLIENT_GetPDLRemoteBookingInfo(&pdl_remote_booking_info);

    if (status == OK)
    {
        if ((pdl_remote_booking_info.max_retry!= 0) &&
            (f_retry.queue.no_of_entries != 0))
        {
            f_retry.timer.delay = pdl_remote_booking_info.retry_delay;
            f_retry.timer.timer_proc = RemoteBookRetryTimerCallBack;
            f_retry.timer.userdata = NULL;
            TIMEUTIL_SetTimer(&f_retry.timer);
            f_retry.is_timer_on = TRUE;
        }
    }
    EPGE_DBG(("StartRemoteBookRetryTimer: Timer started"));
}

static STATUS RemoteBookRetryTimerCallBack(_in_ TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;

    EPGE_DBG(("RemoteBookRetryTimerCallBack: Notify EPG for the queued request"));
    f_retry.is_timer_on = FALSE;
    memset(&f_retry.timer, 0, sizeof(TIMEUTIL_TIMER));
    status = REMOTEACTION_NotifyRemoteAction(&(f_retry.queue.retry_entry[f_retry.queue.current_index].payload));
    return status;
}

static STATUS CheckAndFindFreeSlot(_in_ ULONG handle, _out_ BOOLEAN *is_already_added, _out_ UBYTE *free_slot)
{
    STATUS status = ERROR;
    UBYTE idx = 0;

    *is_already_added = FALSE;

    for(; idx < REMOTE_BOOK_RETRY_QUEUE_LENGTH; idx++)
    {
        if (f_retry.queue.retry_entry[idx].payload.source != REMOTE_ACTION_SOURCE_NONE)
        {
            if (handle == f_retry.queue.retry_entry[idx].payload.handle)
            {
                *is_already_added = TRUE;
                status = OK;
                break;
            }
        }
        else
        {
            *free_slot = idx;
            status = OK;
            break;
        }
    }

    return status;
}

static void DoCACallBack(_in_ ULONG handle)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    CA_CALLBACK_FOR_REMOTE_BOOK_STATUS rb_status = {0};
    LOCATOR ip_loc = {0};
    LOCATOR xtv_evt_loc = {0};
    USHORT title_length = MW_MAX_EVENT_NAME;
    USHORT casm_status = 0;
    PDL_REMOTE_BOOKING_INFO pdl_remote_booking_info = {0};

    status = CLIENT_GetPDLRemoteBookingInfo(&pdl_remote_booking_info);
    EPGE_DBG(("DoCACallBack: is callback needed[%d]", pdl_remote_booking_info.is_callback_req));

    if ((status == OK) && (pdl_remote_booking_info.is_callback_req))
    {
        rb_status.catalog_id
            = f_retry.queue.retry_entry[f_retry.queue.current_index].payload.data.remote_pdl_params.locator.loc.ip_evt_loc.catalogue_id;
        rb_status.program_id
            = f_retry.queue.retry_entry[f_retry.queue.current_index].payload.data.remote_pdl_params.locator.loc.ip_evt_loc.programme_id;
        ip_loc.loc.ip_evt_loc
            = f_retry.queue.retry_entry[f_retry.queue.current_index].payload.data.remote_pdl_params.locator.loc.ip_evt_loc;
        ip_loc.loc_type = LOCATOR_TYPE_IP_EVENT;
        EPGE_DBG(("DoCACallBack: cat_id[%d] asset_id[%d]", rb_status.catalog_id, rb_status.program_id));

        rb_status.booking_status = REMOTE_BOOK_SUCCESS; /* Success */

        xstatus = XTVEIM_GetXTVLocatorFromIPLocator(&ip_loc, &xtv_evt_loc);
        EPGE_DBG(("DoCACallBack: XTVEIM_GetXTVLocatorFromIPLocator xstatus[%d] xprog_id[%d]", xstatus, xtv_evt_loc.loc.xtv_prog_id));
        if (xstatus == XSTATUS_OK)
        {
            xstatus = ENGAPIXtvEimGetXTVEventName(&xtv_evt_loc, FALSE, rb_status.title_name, &title_length);
            EPGE_DBG(("DoCACallBack: ENGAPIXtvEimGetXTVEventName xstatus[%d] title_len[%d]"
                         "title[%s]", xstatus, title_length, rb_status.title_name));
            if (xstatus == XSTATUS_OK)
            {
                status = ENGAPIVideoguardInitiateCACallback(EPG_REPORTBACK_TYPE_REMOTE_BOOKING_STATUS,
                            (void*)&rb_status, &casm_status);
                EPGE_DBG(("DoCACallBack: ENGAPIVideoguardInitiateCACallback status[%d]", status));
            }
        }
    }
}

static void ClearCachedPayloadAndUpdateRemoteBookCache(void)
{
#ifdef FEATURE_REMOTE_BOOKING
    REMOTE_BOOKING_MESSAGE rem_book_msg = {0};
    STATUS status = ERROR;

    rem_book_msg.cmd_expiry_date = f_retry.queue.retry_entry[f_retry.queue.current_index].expiry_date;
    rem_book_msg.cmd_id = f_retry.queue.retry_entry[f_retry.queue.current_index].payload.handle;
    rem_book_msg.cmd_syntax = REMOTE_BOOK_IP_LOCATOR;
    rem_book_msg.cmd_payload.ip_locator =
        f_retry.queue.retry_entry[f_retry.queue.current_index].payload.data.remote_pdl_params.locator.loc.ip_evt_loc;
    status = LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(&rem_book_msg);
    EPGE_DBG(("ClearCachedPayloadAndUpdateRemoteBookCache: Update the Id in Remote book cache to avoid the duplicate EMM processing. status[%d]", status));
#endif /* FEATURE_REMOTE_BOOKING */

    memset(&(f_retry.queue.retry_entry[f_retry.queue.current_index]), 0, sizeof(REMOTE_ACTION_RETRY_ITEM));
    f_retry.queue.no_of_entries--;
    ReArrangeTheQueue();

    /* f_remote_action_payload is cleared here */
    EPGE_DBG(("f_remote_action_payload is cleared here.."));    
    memset(&f_remote_action_payload, 0, sizeof(f_remote_action_payload));
    
}

static STATUS UpdateResponeToCompDeviceRequests(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;

    switch (response_event->request_event.action_type)
    {
        case REMOTE_ACTION_STREAMPLAYER_PLAY_START:
        case REMOTE_ACTION_STREAMPLAYER_PLAY_STOP:
        case REMOTE_ACTION_STREAMPLAYER_SET_POSITION:
        case REMOTE_ACTION_STREAMPLAYER_SET_SPEED:
        {
#ifdef FEATURE_UPNP_MEDIARENDERER
            status = REMOTEAVTACTION_UpdateCommandStatus(
                response_event->request_event.handle, response_event->status, response_event->reason);
#endif /* FEATURE_UPNP_MEDIARENDERER */
        }
            break;

        case REMOTE_ACTION_SET_AUDIO_VOLUME:
        case REMOTE_ACTION_SET_AUDIO_STATUS:
        {
#ifdef FEATURE_UPNP_MEDIARENDERER
            /* response update of RCS requests */
            status = REMOTERCSACTION_UpdateCommandStatus(
                response_event->request_event.handle, response_event->status, response_event->reason);
#endif /* FEATURE_UPNP_MEDIARENDERER */
        }
            break;

        case REMOTE_ACTION_PDL_EVENT_BOOKING_EX:
#ifdef ENABLE_REF_API_SUPPORT
            VWSS_SP_REF_REMOTEACTIONNotifyResponse(response_event);
            /* No Break */
#endif
        case REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING:
        case REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING:
#ifdef FEATURE_UPNP_MEDIASERVER
            status = REMOTESRSACTION_UpdateCommandStatus(response_event);
#endif /* FEATURE_UPNP_MEDIASERVER */
            break;

        case REMOTE_ACTION_GET_OFFER_DETAILS:
        case REMOTE_ACTION_GET_DEVICE_INFORMATION:
#ifdef FEATURE_UPNP_MEDIASERVER
            status = REMOTECDSACTION_UpdateCommandStatus(response_event);
#endif /* FEATURE_UPNP_MEDIASERVER */
            break;

        case REMOTE_ACTION_GET_UI_DIALOG:
#if (defined(FEATURE_LEGACY_VSOAPI_SUPPORT) || defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT))
            status = UpdateUIDialogCommandStatus(response_event);
#endif /* ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT */
            break;

#ifdef ENABLE_DIAL_SERVER
        case REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION:
        case REMOTE_ACTION_EXIT_NETFLIX_APPLICATION:
            /* Free the Dial payload */
            if (f_remote_action_payload.data.dial_payload != NULL)
            {
                APIFree(f_remote_action_payload.data.dial_payload);
                f_remote_action_payload.data.dial_payload = NULL;
            }
            status = OK;
            break;
#endif /* ENABLE_DIAL_SERVER */

        default:
            EPGE_DBG(("None of clients waiting for response"));
            break;
    }

    return status;
}

#if (defined(FEATURE_LEGACY_VSOAPI_SUPPORT)||defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT))
static STATUS UpdateUIDialogCommandStatus(REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;

    UI_DIALOG_ACTION_PAYLOAD ui_dialog_payload = {0};
    USHORT temp_action_str_len = 0;
    USHORT max_action_str_len = 0;
    USHORT total_action_str_len = 0;
    USHORT num_of_actions = 0;
    USHORT count = 0;
    UBYTE* action_str = NULL;
    LONG request_id = 0;

    request_id = response_event->request_event.data.value;


    ui_dialog_payload.msg_title = (char*)response_event->response_data.uidialog_params.dialog_title;
    status = APIStrLen((const UBYTE*)ui_dialog_payload.msg_title, &ui_dialog_payload.msg_title_len);
    ui_dialog_payload.dialog_type = response_event->response_data.uidialog_params.dialog_type;
    ui_dialog_payload.is_dialog_shown = response_event->response_data.uidialog_params.is_dialog_shown;
    ui_dialog_payload.no_of_actions = response_event->response_data.uidialog_params.actions_num;
    ui_dialog_payload.action = (int*)response_event->response_data.uidialog_params.action;

    num_of_actions = response_event->response_data.uidialog_params.actions_num;

    for(count=0;count<num_of_actions;count++)
    {
        status = APIStrLen(response_event->response_data.uidialog_params.action_string[count], &temp_action_str_len);

        if(temp_action_str_len > max_action_str_len)
        {
            max_action_str_len = temp_action_str_len;
        }
    }
    total_action_str_len = max_action_str_len*num_of_actions;

    ui_dialog_payload.action_string_len = max_action_str_len;

    action_str = (UBYTE*)APIMalloc(total_action_str_len);
    if(action_str != NULL)
    {
        GenerateActionString(action_str, &response_event->response_data.uidialog_params, max_action_str_len);

        ui_dialog_payload.action_string = (char*)action_str;

    }

    ui_dialog_payload.action_string_total_len = total_action_str_len;

    status = VWSS_SP_CCS_UpdateUIDialogAction(request_id, &ui_dialog_payload);
#ifdef ENABLE_REF_API_SUPPORT
    status = VWSS_SP_Ref_Devices_UpdateUIDialogAction(request_id, &ui_dialog_payload);
#endif
    if(action_str != NULL)
        APIFree(action_str);



    return status;

}


static void GenerateActionString(UBYTE* action_str, REMOTE_ACTION_UIDIALOG_PARAMS* param, USHORT max_str_len)
{

    USHORT i = 0;
    USHORT j = 0;

    STATUS status = ERROR;
    USHORT temp_action_str_len = 0;

    for(i=0;i<param->actions_num;i++)
    {
        status = APIStrLen(param->action_string[i], &temp_action_str_len);
        for(j = temp_action_str_len; j<max_str_len; j++)
        {
            param->action_string[i][j] = '\0';
        }

        memcpy(action_str+max_str_len*i, param->action_string[i], max_str_len);
    }

}
#endif /* ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT */

#ifdef FEATURE_REMOTE_BOOKING
void REMOTEACTION_EventHandler(_in_ ULONG event, _in_ void *payload_index)
{
    EPGE_ENTRY_DBG(("REMOTEACTION_EventHandler"));

    EPGE_DBG(("event : [%lu], queue current_index : [%d]", event, f_retry.queue.current_index));

    EPGE_DBG(("REMOTEACTION_EventHandler : Notifying EPG "));
    REMOTEACTION_NotifyRemoteAction(&f_retry.queue.retry_entry[f_retry.queue.current_index].payload);

    EPGE_EXIT_DBG(("REMOTEACTION_EventHandler"));
    return;
}
#endif /* FEATURE_REMOTE_BOOKING */

STATUS REMOTEACTION_DecryptPIN(_in_ UBYTE *encrypted_pin, _out_ UBYTE *decrypted_pin)
{
    STATUS status = OK;
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;
    ULONG pin_value = 0;

    if (encrypted_pin == NULL || decrypted_pin == NULL)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("REMOTEACTION_DecryptPin: invalid input value"));
    }
    else
    {
        status = VIDEOGUARD_GetDomainId(domain_id, &domain_id_len);
        if ((OK == status) && (domain_id_len != 0))
        {
            encrypted_pin[0] = ASCII_TO_HEX(domain_id[3]) ^ ASCII_TO_HEX(encrypted_pin[0]);
            encrypted_pin[1] = ASCII_TO_HEX(domain_id[5]) ^ ASCII_TO_HEX(encrypted_pin[1]);
            encrypted_pin[2] = ASCII_TO_HEX(domain_id[7]) ^ ASCII_TO_HEX(encrypted_pin[2]);
            encrypted_pin[3] = ASCII_TO_HEX(domain_id[11]) ^ ASCII_TO_HEX(encrypted_pin[3]);

            /* converting hex array to hex string */
            pin_value = encrypted_pin[0] << 12 |
                            encrypted_pin[1] << 8 |
                            encrypted_pin[2] << 4 |
                            encrypted_pin[3];
            APPBASE_Itoa(pin_value, decrypted_pin, HEXA_BASE);
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("REMOTEACTION_DecryptPIN: Not able to get domain id"));
        }
    }
    EPGE_DBG(("REMOTEACTION_DecryptPIN: status: [%d] decrypted pin: [%c%c%c%c] ",status,decrypted_pin[0],
                             decrypted_pin[1],decrypted_pin[2],decrypted_pin[3]));

    return status;
}

#endif /* FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT */

