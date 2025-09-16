/*
 * =====================================================================================
 *
 *       Filename:  ppm_mock_lps.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  02/14/2013 05:56:51 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Shrinivas Kamath M
 *   Organization:
 *
 * =====================================================================================
 */

#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_list.h"
#include "lpsapi_event.h"
#include "lpsapi_book.h"
#include "lpsapi_rcm.h"
#include "lpsapi_signup.h"
#include "lpsapi_remotecdsaction.h"
/* MSP Headers */
#include "mspif.h"

/* PPM */
#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_event.h"
#include "ppm_task.h"
#include "ppm_agents.h"
#include "ppm_local_agent.h"
#include "ppm_client.h"
#include "ppm_param.h"
#include "ppm_util.h"
#include "ppm_mem.h"

#define START_TIME_REMINDER_CONFLICT_HANDLE     (0xC0F1)

typedef struct {
    ULONG event;
    char byte_buff[sizeof(LPS_XTV_NOTIFY_PARAMS)];
} PPM_MOCK_PROCESSED_EVENTS;

uint32_t lpsCbCalled = 0;

LPS_XTVNotificationFun xtvCb = NULL;
LPS_NotifyLPSEventFun lpsCb = NULL;

/*-----------------------------------------------------------------------------------------------*/
void
LPS_API_RegisterXTVEventNotificationClBk(_in_ LPS_XTVNotificationFun clbkFunc)
{
    xtvCb = clbkFunc;
}

/*-----------------------------------------------------------------------------------------------*/
void
LPS_API_RegisterLPSEventNotificationClBk(_in_ LPS_CLIENT_ID lps_client_id, _in_ ULONG event_mask, _in_ LPS_NotifyLPSEventFun clbkFunc)
{
    lpsCb = clbkFunc;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS
LPS_API_BookEvent(_in_ XTV_BOOKABLE_EVENT * xtv_bookable_event,
                  _in_ XTV_EVENT_BOOKING_OPTION * xtv_booking_option,
                  _out_ LOCATOR * xtv_booked_event_loc,
                  _out_ XTV_BOOKING_STATUS * booking_state,
                  _out_ XTV_BOOKING_TYPE *old_booking_type)
{
    xtv_booked_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_booked_event_loc->loc.xtv_prog_id = 18;

    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS LPS_API_XRCMGetConflictHandle(_in_ LOCATOR *locator,
    _in_ XRCM_CONFLICT_TYPE conflict_type, _in_ XQUOTA_ID partition_type,
    _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *is_conflict_exists)
{
    if (((locator->loc.xtv_prog_id == 100U) && (XTV_CONFLICT_STARTTIME_REMIDERS == conflict_type))||
        ((locator->loc.xtv_prog_id == 101U) && (XTV_CONFLICT_TUNER_PREDICTED == conflict_type))||
        ((locator->loc.xtv_prog_id == 102U) && (XTV_CONFLICT_TUNER_PREDICTED == conflict_type))||
        ((locator->loc.xtv_prog_id == 103U) && (XTV_CONFLICT_DISK_PREDICTED == conflict_type)))
    {
        *conflict_handle = START_TIME_REMINDER_CONFLICT_HANDLE;
        *is_conflict_exists = TRUE;
    }
    else
    {
        *conflict_handle = 0xF00D;
        *is_conflict_exists = FALSE;
    }

    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS LPS_API_XRCMReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle)
{
    STATUS status = OK;

    return status;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS
LPS_API_CommitBookedEvent(
            _in_ XTV_BOOKING_TYPE xtv_booking_type,
            _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
            _in_ LOCATOR *booked_xtv_event_loc,
            _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
            _out_ XBOOL *is_commit_done,
            _in_ XTV_BOOKING_TYPE original_booking_type)
{
    *is_commit_done = TRUE;
    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS LPS_API_BookIPEvent(_in_ IP_EVENT * bookable_event,_in_ XTV_EVENT_BOOKING_OPTION * booking_option,_out_ LOCATOR * booked_xtv_event_loc,_out_ XTV_BOOKING_STATUS * booking_state)
{
    return OK;
}

STATUS LPS_API_CancelXTVEvent(_in_ LOCATOR * xtv_event_loc,_in_ XTV_EVENT_CANCEL_OPTION xtv_event_cancel_option)
{
    printf("ppm_mock_lps : LPS_API_CancelXTVEvent\n");
    return OK;
}

STATUS LPS_API_SetXTVEventDiskInfo(_in_ LOCATOR * event_locator,_in_ XTV_EVENT_DISK_INFO * disk_info,_in_ XTV_DISK_RECORD_INFO disk_record_info_code)
{
    printf("ppm_mock_lps : LPS_API_SetXTVEventDiskInfo\n");
    return OK;
}

STATUS LPS_API_SetXTVEventFullyViewedStatus(_in_ LOCATOR * xtv_event_loc,_in_ XBOOL is_fully_viewed)
{
    printf("ppm_mock_lps : LPS_API_SetXTVEventFullyViewedStatus\n");
    return OK;
}

STATUS LPS_API_SetXTVLastPlaybackPosition(_in_ LOCATOR * event_locator,_in_ XULONG last_playback_position)
{
    printf("ppm_mock_lps : LPS_API_SetXTVLastPlaybackPosition\n");
    return OK;
}

STATUS LPS_API_XRCMGetConflictXtvEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XULONG app_query_type,_out_ XTV_EVENT_LIST * conflict_list)
{
    if ((conflict_handle == START_TIME_REMINDER_CONFLICT_HANDLE) && (session_handle == START_TIME_REMINDER_CONFLICT_HANDLE))
    {
        conflict_list->xtv_event_id_list[0] = 255;
        conflict_list->xtv_event_id_list[1] = 254;
        conflict_list->xtv_event_id_list[2] = 253;
        conflict_list->xtv_event_id_list_size = 3;
    }
    printf("ppm_mock_lps : LPS_API_XRCMGetConflictXtvEventList\n");
    return OK;
}

STATUS LPS_API_XRCMAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ LOCATOR * xtv_event_locator)
{
    printf("ppm_mock_lps : LPS_API_XRCMAddItemToResolution\n");
    return OK;
}

STATUS LPS_API_XRCMCheckConflict(_in_ LOCATOR * locator, _in_ LONG app_conf_type_mask, _out_ ULONG * conflict_type_mask)
{
    printf("ppm_mock_lps : LPS_API_XRCMCheckConflict\n");
/*    if (locator->loc_type != LOCATOR_TYPE_XTV_EVENT)
    {
        return ERROR;
    }*/
    if ((locator->loc.xtv_prog_id == 100U) &&
       (app_conf_type_mask & CONFLICT_TYPE_STARTTIME_REMIDERS_MASK))
    {
        /* trigger start time reminder conflict */
        *conflict_type_mask = (CONFLICT_TYPE_STARTTIME_REMIDERS_MASK);
    }
    else if ((locator->loc.xtv_prog_id == 101U) &&
             (app_conf_type_mask & CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK))
    {
        /* trigger start time reminder conflict */
        *conflict_type_mask = (CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK);
    }
    else if ((locator->loc.xtv_prog_id == 102U) &&
             (app_conf_type_mask & CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK))
    {
        /* trigger start time reminder conflict */
        *conflict_type_mask = (CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK);
    }
    else if ((locator->loc.xtv_prog_id == 103U) &&
             (app_conf_type_mask & CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK))
    {
        /* trigger start time reminder conflict */
        *conflict_type_mask = (CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK);
    }
    else
    {
        *conflict_type_mask = 0x00U;
    }

    return OK;
}

STATUS LPS_API_XRCMCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    printf("ppm_mock_lps : LPS_API_XRCMCloseConflictSession\n");
    return OK;
}

STATUS LPS_API_AddClient(_in_ UBYTE * client_name, _out_ LPS_CLIENT_ID * lps_client_id)
{
    *lps_client_id = 1;
    return OK;
}

STATUS LPS_API_RemoveClient(_in_ LPS_CLIENT_ID lps_client_id)
{
    return OK;
}

STATUS LPS_API_XRCMOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XRCM_SESSION_HANDLE * session_handle)
{
    *session_handle = conflict_handle;
    return OK;
}

STATUS LPS_API_XRCMTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL * is_resolved)
{
    *is_resolved = TRUE;
    return OK;
}

STATUS LPS_API_XRCMResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    return OK;
}

STATUS LPS_API_XRCMCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL conflict_resolved, _out_ XBOOL * is_resolved)
{
    return OK;
}

XSTATUS LPS_API_XSeriesBookSeries(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
{
    *signup_id = 106;
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSeriesMergeEventToSignup (_in_ LOCATOR *xtv_evt_locator,
    _in_out_ XSIGNUP_ID *signup_id)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupGetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ ULONG * val)
{
    return XSTATUS_OK;
}

XSTATUS LPSXCTLGSER_NotifyReminders(void)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_ManrecBookOnceManualRecord(_in_ XTV_BOOKABLE_EVENT * bookable_info,_in_ XTV_EVENT_BOOKING_OPTION * xtv_booking_option,_out_ LOCATOR * xtv_event_loc,_out_ XTV_BOOKING_STATUS * booking_state)
{
    xtv_event_loc->loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_event_loc->loc.xtv_prog_id = 34;

    return XSTATUS_OK;
}

XSTATUS LPS_API_ManrecBookRecurranceManualRecord(_in_ LOCATOR * service_locator,_in_ XTV_EVENT_BOOKING_OPTION * xtv_booking_option,_out_ XTV_BOOKING_STATUS * booking_state,_out_ XTV_COLLECTION_INFO * xtv_collection_info)
{
    xtv_collection_info->signup_id = 50;

    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupSetGroupName(_in_ XSIGNUP_ID signup_id,_in_ XTV_COLLECTION_TYPE collection_tpe,_in_ XSTRING series_name)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_GetXTVEventBookingType(_in_ LOCATOR * event_locator,_out_ XTV_BOOKING_TYPE * booking_type)
{
    *booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
    return XSTATUS_OK;
}

XSTATUS LPS_API_XSignupGetSignupHandleFromXtvLocator(_in_ LOCATOR * xtv_event_locator,_in_out_ XTV_COLLECTION_TYPE * collection_type,_out_ XSIGNUP_HANDLE * signup_handle)
{
    signup_handle->id = 1;
    signup_handle->row = 1;
    return XSTATUS_OK;
}

STATUS LPS_API_XSignupGetGroupIdFromSignupId(_in_  XSIGNUP_ID signup_id,
                                             _in_  XTV_COLLECTION_TYPE collection_type,
                                             _out_ ULONG* group_id)
{
    *group_id = 10;
    return OK;
}

XSTATUS LPS_API_GetXTVLocatorFromDVBLocatorByRef(_in_ LOCATOR *dvb_event_locator,_out_ LOCATOR *xtv_locator)
{
    xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_locator->loc.xtv_prog_id = dvb_event_locator->loc.evt_ref.event_id;
    return XSTATUS_OK;
}

XSTATUS LPS_API_GetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,_out_ LOCATOR *scheduler_locator)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_SetXTVEventPpvInfo(_in_ LPS_BOOKING_PURCHASE_INFO *p_info)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_SetXTVEventPpvAuxInfo(_in_ LPS_BOOKING_PURCHASE_INFO *p_info)
{
    return XSTATUS_OK;
}

STATUS LPS_API_XPUSH_CridHandler(_in_ const void * payload)
{
    return OK;
}

STATUS LPS_API_REMOTEBOOK_ProcessRemoteBooking(_in_ UBYTE * payload)
{
    return OK;
}

STATUS LPS_API_XPUSH_ProcessEMMPushRequest(_in_ UBYTE * payload)
{
    return OK;
}

XSTATUS LPS_API_ConvertEvent(_in_ LOCATOR * from_loc,_in_ LOCATOR * to_loc,XULONG booking_type,_out_ LOCATOR * xtv_locator)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions(
    _in_ MEDIA_SESSION_TYPE session_type,_in_ MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus(
    _in_ CDS_ACTION_DESCRIPTOR_DATA * action_desc)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification(
                XPROGRAM_ID prog_id)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest(_in_ PL_REQUEST_START_CONTENT_TRANSFER * payload)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_SetXTVEventBookingType(_in_ LOCATOR * event_locator,_in_ XTV_BOOKING_TYPE booking_type)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_BookedEventAccepted(_in_ LOCATOR * booked_xtv_event_loc)
{
    return XSTATUS_OK;
}

XSTATUS LPSXSETUP_GetNumberOfAllowedBookings(_out_ USHORT * num_of_bookings)
{
    return XSTATUS_OK;
}

LPS_CARD_ERR_STATE LPSCONFIG_GetCardErrorStatus(void)
{
    return 0;
}

STATUS LPSCONFIG_GetContextIdList(CONTEXT_ID * * list_ptr,USHORT * list_size)
{
    return OK;
}

STATUS LPSCONFIG_GetCurrentDecoderServiceLocator(_in_ CONTEXT_ID context_id,_out_ LOCATOR * current_service_locator)
{
    return OK;
}

BOOLEAN LPSCONFIG_GetTOTAvailabilityStatus(void)
{
    return TRUE;
}

XSTATUS XSETUP_GetTimeBeforeReminder(_out_ XDURATION * pDuration)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_GetEventList(_in_ XTV_EVENT_FILTER * xtv_evt_filter,_out_ XTV_EVENT_LIST * xtv_evt_list)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_UnlinkBookingFromSeries(_in_ LOCATOR *xtv_locator)
{
    return XSTATUS_OK;
}

XSTATUS LPS_API_XCtlgGetApproxEstimatedDiskDuration(_out_ XLONG * disk_duration)
    {
        return XSTATUS_OK;
    }

XSTATUS XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_PART_HANDLE id,
   _out_ XDURATION* pDuration                        /* \XRPC OUT */ )
{
    return XSTATUS_OK;
}

XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_PART_HANDLE id,_out_ XDURATION * pDuration)
{
    return XSTATUS_OK;
}

#if 1
/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lps_reminder_autotune_CB(void *payload, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;

        pl.lps_event_id = LPS_EV_XCATALOG_NOTIFY_REMIND;
        pl.payload.rem_payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        pl.payload.rem_payload.xtv_locator.loc.xtv_prog_id = 155;
        pl.payload.rem_payload.xtv_locator.origin_type = ORIGIN_TYPE_LOCAL;
        pl.payload.rem_payload.reminder_type = XTV_REMINDER_NOTIFY_TYPE_TUNE;

        lpsCb(1, &pl, TRUE);
    }

    return OK;
}
#endif

/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lpsCb(void *payload, BOOLEAN is_propagate)
{
    PPM_MOCK_PROCESSED_EVENTS *pev = NULL;
    LPS_NOTIFY_RECORD_PAYLOAD rec_pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;
        //pev = (PPM_MOCK_PROCESSED_EVENTS *) payload;
        //rec_pl = (LPS_NOTIFY_RECORD_PAYLOAD *)pev->byte_buff;

        rec_pl.notification_reason = E_XCATALOG_NOTIFY_PROGRAM_RECORD_START;

#if 0
        if (NULL != rec_pl)
        {
            printf("%s() : rec_pl->xtv_notification_reason = %d", __func__,
                   rec_pl->xtv_notification_reason);
        }
        else
        {
            printf("%s() : FATAL rec_pl is NULL", __func__);
        }
#endif
        //lpsCb(pev->event, pev->byte_buff);
        lpsCb(1, &rec_pl, TRUE);
    }
    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
void notiftXtvEventsToLPS(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };
    PPM_MOCK_PROCESSED_EVENTS ev = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lpsCb;
        //xtv.payload = (void *)&ev;
        xtvCb(&xtv);
    }
}

#if 1
/*-----------------------------------------------------------------------------------------------*/
void trigger_xtv_reminder_autotune_event(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lps_reminder_autotune_CB;
        xtvCb(&xtv);
    }
}
#endif
/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lps_record_start_CB(void *payload, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;

        pl.lps_event_id = LPS_EV_XCATALOG_NOTIFY_RECORD;
        pl.payload.rec_payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        pl.payload.rec_payload.xtv_locator.loc.xtv_prog_id = 156;
        pl.payload.rec_payload.xtv_locator.origin_type = ORIGIN_TYPE_LOCAL;
        pl.payload.rec_payload.notification_reason = E_XCATALOG_NOTIFY_PROGRAM_RECORD_START;

        lpsCb(1, &pl, TRUE);
    }

    return OK;
}

void trigger_xtv_record_start_event(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lps_record_start_CB;
        xtvCb(&xtv);
    }
}

/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lps_planner_item_added_CB(void *payload, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;

        pl.lps_event_id = LPS_EV_XCATALOG_NOTIFY_PROGRAM;
        pl.payload.prog_payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        pl.payload.prog_payload.xtv_locator.loc.xtv_prog_id = 158;
        pl.payload.prog_payload.xtv_locator.origin_type = ORIGIN_TYPE_LOCAL;
        pl.payload.prog_payload.notification_reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
        pl.payload.prog_payload.extra_data.booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
        lpsCb(1, &pl, TRUE);
    }

    return OK;
}

STATUS LPS_API_REMOTESRSACTION_Handler(const void *payload)
{
    return OK;
}

STATUS LPS_API_REMOTECDSACTION_Handler(void *payload)
{
    return OK;
}

void trigger_xtv_planner_item_add_event(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lps_planner_item_added_CB;
        xtvCb(&xtv);
    }
}

/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lps_planner_item_deleted_CB(void *payload, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;

        pl.lps_event_id = LPS_EV_XCATALOG_NOTIFY_PROGRAM;
        pl.payload.prog_payload.xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        pl.payload.prog_payload.xtv_locator.loc.xtv_prog_id = 157;
        pl.payload.prog_payload.xtv_locator.origin_type = ORIGIN_TYPE_LOCAL;
        pl.payload.prog_payload.notification_reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        pl.payload.prog_payload.extra_data.booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;

        lpsCb(1, &pl, TRUE);
    }

    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
void new_xtv_planner_item_delete_event(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lps_planner_item_deleted_CB;
        xtvCb(&xtv);
    }
}

/*-----------------------------------------------------------------------------------------------*/
static STATUS do_lps_planner_conflict_resolved_CB(void *payload, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD pl = { 0 };

    if ((payload != NULL) && (lpsCb != NULL))
    {
        lpsCbCalled = 1;

        pl.lps_event_id = LPS_EV_XCONFLICT_NOTIFY;
        pl.payload.conflict_payload.conflict_handle = START_TIME_REMINDER_CONFLICT_HANDLE;
        pl.payload.conflict_payload.notify_type = E_XRCM_NOTIFY_CONFLICT_RESOLVED;
        lpsCb(1, &pl, TRUE);
    }

    return OK;
}

/*-----------------------------------------------------------------------------------------------*/
void new_xtv_conflict_resolved_event(void)
{
    LPS_XTV_NOTIFY_PARAMS xtv = { 0 };

    if (xtvCb != NULL)
    {
        xtv.handlerFunc = do_lps_planner_conflict_resolved_CB;
        xtvCb(&xtv);
    }
}

