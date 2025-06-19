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
*  Task/Module Name    :  Remote Booking module                               *
*  File Name           :  Remotebookhelper.c                                  *
*  Author              :  Chinnu R                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  to deal with XTVEIM AppEngine for booking requests  *
*                         from remote sources, currently EMM and              *
*                         Companion Device                                    *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#include <stdio.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidev.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvseries.h"
#include "stream.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "applog.h"
#include "remotebook.h"
#include "remotebookhelper.h"
#ifdef FEATURE_USB_XTVLITE
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#endif

/* LPS Header files */
#include "lpsapi_rcm.h"

#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params) EPGE_REMOTEBOOKHELPER_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/***************Static API declarations*******************/
static void ConvertGenreScheduleGridEventToGridEventInfo(
    _in_ GENRE_SCH_GRID_EVENT *evt_grid_item, _out_ GRID_EVENT_INFO *evt_grid);

static BOOLEAN IsServiceInViewerBouqet(_in_ LOCATOR *service_locator);
static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator);
static XSTATUS IsRemoteSuspendRecordingAllowed (_in_ LOCATOR *xtv_event_loc);
static BOOLEAN IsValidSeriesEvent(_in_ LOCATOR *event_locator,
    _in_ USHORT payload_series_id);

static BOOLEAN IsRemoteBookingAllowed(_in_ LOCATOR *event_locator,
    _in_ REMOTE_BOOKING_INFO *rem_book_info,
    _out_ REMOTE_BOOKING_STATUS *rem_book_status);

static void ConvertXTVBookingStatusToRemoteBookingStatus(
    _in_ XTV_BOOKING_STATUS *xtv_booking_status,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status);

/***************API definitions************************************************/

/* Processing of booking of the event */
XSTATUS REMOTEBOOKHELPER_EventBooking(_in_ REMOTE_BOOKING_INFO *rem_book_info,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status,
    _out_ LOCATOR *booked_xtv_event_loc)
{
    SCHEDULE_EVENT event_info = {{0}};
    XTV_BOOKING_STATUS xtv_booking_status = XTV_BOOKING_STATUS_NONE;
    STATUS status = OK;
    XSTATUS xstatus =XSTATUS_ERROR;
    UBYTE synopsis[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    XTV_BOOKING_TYPE old_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    ULONG conflict_type_mask = 0;
    BOOLEAN is_conflict_exist = FALSE;

    if ((NULL == rem_book_info)
         || (NULL == remote_booking_status)
         || (NULL == booked_xtv_event_loc)
         || (NULL == rem_book_info->booking_option)
        || (NULL == rem_book_info->bookable_event))
    {
        EPGE_ERROR_DBG((" REMOTEBOOKHELPER_EventBooking: Input params NULL "));
        return ERROR;
    }

    *remote_booking_status = REMOTE_BOOKING_STATUS_OK;

    status = ENGAPIDvbEimGetEventInfo(&rem_book_info->bookable_event->event_loc, &event_info);

    if (OK == status)
    {
        ConvertGenreScheduleGridEventToGridEventInfo(&event_info.evt_grid_item,
            &rem_book_info->bookable_event->event_info.evt_grid);
    }
    else
    {
        *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND;
        EPGE_ERROR_DBG((" REMOTEBOOKHELPER_EventBooking: Event is not found in "
            "EIT Schedule.... Ignoring the Booking request "));
    }

    if ((REMOTE_BOOKING_STATUS_OK == *remote_booking_status) &&
        (TRUE == IsRemoteBookingAllowed(&rem_book_info->bookable_event->event_loc,
            rem_book_info, remote_booking_status)))
    {
        rem_book_info->bookable_event->ext_service_info.title = srv_title;
        rem_book_info->bookable_event->ext_service_info.title_length = MAX_DVB_TITLE;
        rem_book_info->bookable_event->event_info.evt_grid.synopsis = synopsis;

        /* Book event */
        xstatus = ENGAPIXtvEimBookEvent(rem_book_info->bookable_event, rem_book_info->booking_option,
            booked_xtv_event_loc, &xtv_booking_status, &old_booking_type);
        EPGE_DBG((" REMOTEBOOKHELPER_EventBooking: [ENGAPIXtvEimBookEvent xstatus = %d "
            "\t XTV Booking Status = %d] ",xstatus, xtv_booking_status));

        if (XSTATUS_OK == xstatus)
        {
            /*Conflict check for reminder */
            if (rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)
            {
                xstatus = ENGAPIXtvRcmCheckConflict (booked_xtv_event_loc,
                    CONFLICT_TYPE_STARTTIME_REMIDERS_MASK, &conflict_type_mask);
                if ((XSTATUS_OK == xstatus) && (0 != conflict_type_mask))
                {
                    rem_book_info->config_params->xtv_commit_option
                        = XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING;
                    is_conflict_exist = TRUE;
                }
            }

            xstatus = ENGAPIXtvEimCommitBookedEvent(rem_book_info->booking_option->event_booking_type,
                xtv_booking_status, booked_xtv_event_loc, rem_book_info->config_params->xtv_commit_option,
                old_booking_type);
            EPGE_DBG((" REMOTEBOOKHELPER_EventBooking [ENGAPIXtvEimCommitBookedEvent"
                " return status = %d] ", xstatus));

            if (XSTATUS_OK != xstatus)
            {
                *remote_booking_status = REMOTE_BOOKING_STATUS_COMMIT_FAILED;
                EPGE_ERROR_DBG((" REMOTEBOOKHELPER_EventBooking: [Booking Commit Failed] "));
            }
            else if (TRUE == is_conflict_exist)
            {
                /*Updating booking status to send proper error code to remote device*/
                *remote_booking_status = REMOTE_BOOKING_STATUS_CONFLICT_EXIST;
            }
        }
        else
        {
            ConvertXTVBookingStatusToRemoteBookingStatus(&xtv_booking_status,
                remote_booking_status);
        }
    }

    return xstatus;
}

XSTATUS REMOTEBOOKHELPER_CancelBooking(_in_ LOCATOR *xtv_event_locator,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (cancel_option == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER)
    {
        xstatus = IsRemoteSuspendRecordingAllowed(xtv_event_locator);
    }
    else
    {
        xstatus = REMOTEBOOKHELPER_CheckRemoteDeletionAllowed (xtv_event_locator, TRUE);
    }

    if (XSTATUS_OK == xstatus)
    {
        xstatus = ENGAPIXtvEimCancelXTVEvent(xtv_event_locator, cancel_option);
    }

    return xstatus;
}

/***************static API definitions*****************************************/

static void ConvertGenreScheduleGridEventToGridEventInfo(
    _in_ GENRE_SCH_GRID_EVENT *evt_grid_item, _out_ GRID_EVENT_INFO *evt_grid)
{
    evt_grid->start_date_time.mjd = evt_grid_item->event_start_day;
    evt_grid->start_date_time.mutc = evt_grid_item->event_start_time;
    evt_grid->event_duration = evt_grid_item->event_duration;
    evt_grid->event_rating = evt_grid_item->event_rating;
    evt_grid->event_content = evt_grid_item->event_content;
    evt_grid->user_nibble = evt_grid_item->event_genre;
    evt_grid->event_id = evt_grid_item->event_id;
}

static BOOLEAN IsServiceInViewerBouqet(_in_ LOCATOR *service_locator)
{
    BOOLEAN service_found = FALSE;
    USHORT service_index = 0;

    DVBSIM_CheckIfServRefIsInTable(service_locator, &service_found, &service_index);
    EPGE_DBG(("IsServiceInViewerBouqet[ service_found = %d]", service_found ));

    return service_found;
}

static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator)
{
    BOOLEAN is_recordable_service = TRUE;
    UBYTE epg_info[RECORD_REPLAY_DESC_LEN]  = {0};
    USHORT info_buffer_length = RECORD_REPLAY_DESC_LEN;
    STATUS status = ERROR;

    status = ENGAPIDvbSimGetPrivateEPGInfoBits(service_locator,
       RECORD_REPLAY_DESC, epg_info, &info_buffer_length);

    if ((status == OK)
        && ((epg_info[0] & NON_RECORDABLE_MASK) == NON_RECORDABLE_MASK))
    {
        EPGE_DBG(("IsRecordableService:Remote Booking is not allowed as it is non recordable service"));
        is_recordable_service = FALSE;
    }

    EPGE_DBG(("IsRecordableService:[is_recordable_service =%d]", is_recordable_service));
    return is_recordable_service;
}

static BOOLEAN IsValidSeriesEvent(_in_ LOCATOR *event_locator,
    _in_ USHORT payload_series_id)
{
    BOOLEAN is_series = TRUE;
    BOOLEAN is_series_booking = FALSE;
    USHORT series_id = ILLEGAL_SERIES_ID;

    is_series_booking = (ILLEGAL_SERIES_ID != payload_series_id) ? TRUE : FALSE;

    if (is_series_booking)
    {
        DVBEIM_GetSeriesInfo(event_locator, &is_series, &series_id);
        if (payload_series_id != series_id)
        {
            is_series = FALSE;
        }
    }

    EPGE_DBG(("IsValidSeriesEvent:[is_series =%d]", is_series));
    return is_series;
}

static BOOLEAN IsRemoteBookingAllowed(_in_ LOCATOR *event_locator,
    _in_ REMOTE_BOOKING_INFO *rem_book_info,
    _out_ REMOTE_BOOKING_STATUS *rem_book_status)
{
    LOCATOR xtv_event_locator = {0};
    LOCATOR service_locator;
    REMOTE_BOOKING_STATUS reason_to_failure = REMOTE_BOOKING_STATUS_OK;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XTV_BOOKING_TYPE existing_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    UBYTE card_status = CA_CARD_REMOVED;
    BOOLEAN is_remote_booking_allowed = FALSE;

    service_locator.loc.srv_ref.service_id = event_locator->loc.evt_ref.service_id;
    service_locator.loc.srv_ref.transport_stream_id = event_locator->loc.evt_ref.transport_stream_id;
    service_locator.loc.srv_ref.original_network_id = event_locator->loc.evt_ref.original_network_id;
    service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    if ((FALSE == rem_book_info->config_params->ppv_event_allowed) &&
        (TRUE == XTVEIM_IsPPVEvent(event_locator)))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_PPV_NOT_ALLOWED;
    }

#ifdef FEATURE_USB_XTVLITE
    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure)
        && (FALSE == PLUGGABLEDEVICE_IsPVRFeatureAllowed (PLUGGABLE_DEVICE_FEATURE_REMOTE_BOOKING)))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_DEVICE_NOT_ALLOWED;
    }
#endif

    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure)
        && ((TRUE != IsServiceInViewerBouqet(&service_locator))
        || (TRUE != STREAMSTATE_IsTuningAllowedOnGivenService(&service_locator))))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_SERVICE_NOTINVIEW;
    }

    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure)
        && (TRUE != IsValidSeriesEvent(event_locator, rem_book_info->series_id)))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_INVALID_SERIESID;
    }

    /* PIN entry is required when the event is already booked and it is locked,
     * if it is not resolved before booking request then that request is rejected
     *
     */
    if (REMOTE_BOOKING_STATUS_OK == reason_to_failure)
    {
        xtv_booking_type = rem_book_info->booking_option->event_booking_type;

        /* Second param (event Start Time) is 0 bcz internally it is calculated */
        ENGAPIXTVEIMIsEventBooked(&rem_book_info->bookable_event->event_loc, 0,
            &existing_booking_type);

        /* Only the conversion of Record to reminder requires Unlock */
        if (((XTV_BOOKING_TYPE_SCHEDULE_RECORD == existing_booking_type) ||
            (XTV_BOOKING_TYPE_SERIES == existing_booking_type) ||
            (XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD == existing_booking_type))&&
            ((XTV_BOOKING_TYPE_SCHEDULE_REMIND == rem_book_info->booking_option->event_booking_type)||
            (XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND == rem_book_info->booking_option->event_booking_type)))
        {
            /* If the xtv event is not unlocked before conversion of reminder to record
             * then the request is rejected
             */
            if (XSTATUS_OK == XTVEIM_GetXtvLocatorFromDvbLocator(&rem_book_info->bookable_event->event_loc,
                    XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &xtv_event_locator))
            {
                if (XTRUE == XTVEIM_IsEventLocked(&xtv_event_locator))
                {
                    reason_to_failure = REMOTE_BOOKING_STATUS_PIN_ENTRY_REQUIRED;
                }
            }
        }
    }

    if (REMOTE_BOOKING_STATUS_OK == reason_to_failure)
    {

        /* If it is a recording request, needs to check the
         * 1. card insertion
         * 2. XTV support
         * before doing the booking in XTV Catalog
         *
         * Note: If it is remote booking through EMM, Booking can be done even if
         * card is not paired. In SDP-Inhouse(Comp. Device) case, the request
         * shall not come to engine as SRS service itself shall be disabled in
         * STB(MediaServer)
         */
        if ((XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD == xtv_booking_type)
            || (XTV_BOOKING_TYPE_SERIES == xtv_booking_type)
            || (XTV_BOOKING_TYPE_MANUAL_RECORD == xtv_booking_type)
            || (XTV_BOOKING_TYPE_SCHEDULE_RECORD == xtv_booking_type))
        {
            ENGAPIVideoguardGetCardStatus(&card_status);
            if (CA_CARD_READY == card_status)
            {
                if ((TRUE == IsRecordableService(&service_locator))
                    && (TRUE == ENGAPIVideoguardIsXtvSupported()))
                {
                    is_remote_booking_allowed = TRUE;
                }
                else
                {
                    reason_to_failure = REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED;
                }
            }
            else
            {
                reason_to_failure = REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED;
            }
        }
        else
        {
            is_remote_booking_allowed = TRUE;
        }

        EPGE_DBG(("IsRemoteBookingAllowed:[is_remote_booking_allowed =%d]",
            is_remote_booking_allowed));
    }

    *rem_book_status = reason_to_failure;
    EPGE_DBG(("IsRemoteBookingAllowed:[ErrorStatus =%d]",reason_to_failure));

    return is_remote_booking_allowed;
}

static XSTATUS IsRemoteSuspendRecordingAllowed (_in_ LOCATOR *xtv_event_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    /* Look up table for the stop recording/downloading for various type of bookings.
       as per the product behaviour */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XTRUE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE,
        XTRUE, XTRUE, XFALSE, XTRUE, XFALSE};

    xstatus = ENGAPIXtvEimGetXTVEventBookingType (xtv_event_loc, &xtv_booking_type);

    if (XSTATUS_OK == xstatus)
    {
        xstatus = (xtv_booking_type < MAX_XTV_BOOKING_TYPE) ? XSTATUS_OK : XSTATUS_ERROR;

        if (XSTATUS_OK == xstatus)
        {
            xstatus = (XTRUE == look_up_table[xtv_booking_type]) ?
                XSTATUS_OK : XSTATUS_ERROR;
        }
    }

    return xstatus;
}

XSTATUS REMOTEBOOKHELPER_CheckRemoteDeletionAllowed (_in_ LOCATOR *xtv_event_loc,
    _in_ BOOLEAN is_lock_check_required)
{
    XSTATUS xstatus = XSTATUS_OK;
    XTV_EVENT_DISK_INFO disk_info = {0x00};
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    BOOLEAN playback_status = FALSE;
    XBOOL is_ppv = XFALSE;
    PURCHASE_INFO ppv_info = {0x00};
    /* Look up table for the delete operation for various type of bookings.
       Deletion of individual TBRs are not supported as per
       the product behaviour */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XFALSE, XTRUE, XTRUE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE,
        XTRUE, XFALSE, XTRUE, XTRUE, XFALSE};

    /* Deletion not allowed if the entry is locked.  Return XSTATUS_IP_ERR_ACCESS_FORBIDDEN */
    if (is_lock_check_required == TRUE)
    {
        xstatus = ENGAPIXtvEimGetXTVEventDiskInfo (xtv_event_loc, &disk_info);
        EPGE_DBG((" ENGAPIXtvEimGetXTVEventDiskInfo:xstatus:[%d],xtv_event_disk_store_type[%d]",
            xstatus,disk_info.xtv_event_disk_store_type));

        if (XSTATUS_OK == xstatus)
        {
            xstatus = (XTV_EVENT_DISK_STORING_TYPE_PERMANENTLY == disk_info.xtv_event_disk_store_type) ?
                XSTATUS_CANT_DEL : XSTATUS_OK;
        }
    }

    /* if the recording is currently being played, dont allow deletion from
        the client side */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = ENGAPIXtvEimGetPlaybackStatus (xtv_event_loc, &playback_status);
        EPGE_DBG((" ENGAPIXtvEimGetPlaybackStatus xstatus:[%d],playback_status[%d] ",xstatus,playback_status));

        if (XSTATUS_OK == xstatus)
        {
            xstatus = (FALSE == playback_status) ? XSTATUS_OK : XSTATUS_CANT_DEL;
        }
    }

    /* To check the deletion status of different booking types */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = ENGAPIXtvEimGetXTVEventBookingType (xtv_event_loc, &xtv_booking_type);
        EPGE_DBG((" ENGAPIXtvEimGetXTVEventBookingType xstatus:[%d],xtv_booking_type[%d] ",xstatus,xtv_booking_type));

        if (XSTATUS_OK == xstatus)
        {
            xstatus = (xtv_booking_type < MAX_XTV_BOOKING_TYPE) ? XSTATUS_OK : XSTATUS_ERROR;

            if (XSTATUS_OK == xstatus)
            {
                xstatus = (XTRUE == look_up_table[xtv_booking_type]) ?
                    XSTATUS_OK : XSTATUS_CANT_DEL;
            }
        }
    }

    /* PPV Content */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XTVEIM_IsPPVContent(xtv_event_loc->loc.xtv_prog_id, &is_ppv);
        EPGE_DBG((" XTVEIM_IsPPVContent xstatus:[%d],is_ppv[%d] ",xstatus,is_ppv));

        if ((XSTATUS_OK == xstatus) && (XTRUE == is_ppv))
        {
            ppv_info.xtv_event_locator = *xtv_event_loc;

            /*ULive01747752 : In case of Silent purchase, ppv info wont be available till the purchase is done.
              Hence, status should be updated with the cancel purchase API, only if the ppv info available and 
              the event is not viewed. */
            if (XSTATUS_OK == ENGAPIXtvEimGetXTVEventPpvInfo(&ppv_info))
            {
                /* Cancel the purchase in case of IPPV content.  In case of OPPV,
                    no need to cancel the purchase*/
                xstatus = ((PPV_TYPE_IPPV == ppv_info.ppv_type) &&
                           (XFALSE == ppv_info.purchase_id_data.viewed)) ?
                           (XSTATUS) ENGAPIPurchaseCancelEventPurchase (&ppv_info) : XSTATUS_OK;
            }
        }
    }

    EPGE_DBG((" REMOTEBOOKHELPER_CheckRemoteDeletionAllowed xstatus:[%d]",xstatus));
    return xstatus;
}

static void ConvertXTVBookingStatusToRemoteBookingStatus(
    _in_ XTV_BOOKING_STATUS *xtv_booking_status,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status)
{
    EPGE_DBG((" ConvertXTVBookingStatusToRemoteBookingStatus: "
                "XTV Booking Status: %d ", *xtv_booking_status));

    switch (*xtv_booking_status)
    {
        case XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED:
            *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_ALREADY_BOOKED;
            break;

        case XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT:
            *remote_booking_status = REMOTE_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
            break;

        case XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT:
            *remote_booking_status = REMOTE_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT;
            break;

        case XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED:
            *remote_booking_status = REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED;
            break;

        case XTV_BOOKING_STATUS_CARD_NOT_INSERTED:
            *remote_booking_status = REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED;
            break;

        case XTV_BOOKING_STATUS_CARD_NOT_PAIRED:
            *remote_booking_status = REMOTE_BOOKING_STATUS_CARD_NOT_PAIRED;
            break;

        case XTV_BOOKING_STATUS_NONE:
        default:
            *remote_booking_status = REMOTE_BOOKING_STATUS_UNKNOWN_ERROR;
            EPGE_ERROR_DBG((" ConvertXTVBookingStatusToRemoteBookingStatus: Invalid "
                "XTV Booking Status: %d ", *xtv_booking_status));
    }
}

