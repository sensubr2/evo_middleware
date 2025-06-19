/*******************************************************************************
 *            Copyright (c) 2014       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file remotebookhelper.c
 *  \brief Remote Booking module.
 *
 *  To deal with LPS book module for booking requests from remote sources,
 *  currently EMM and Companion Device.
 *
 *  \see remotebookhelper.h
 *  \see lpsapi_common.h
 *
 *  $$Author: $ Chinnu R
 */


#include <stdio.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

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
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_series.h"
#include "lpsapi_rcm.h"

#include "lps_book.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_config.h"
#include "lps_util.h"
#include "lps_debug.h"

#include "remotebookhelper.h"

#define NO_BITS_IN_BYTE (0x08)
/***************Static API declarations*******************/
static void ConvertGenreScheduleGridEventToGridEventInfo(
    _in_ GENRE_SCH_GRID_EVENT *evt_grid_item, _out_ GRID_EVENT_INFO *evt_grid);

static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator);
static XSTATUS IsRemoteSuspendRecordingAllowed (_in_ LOCATOR *xtv_event_loc);
static BOOLEAN IsValidSeriesEvent(_in_ LOCATOR *event_locator,
    _in_ USHORT payload_series_id);

static BOOLEAN IsRemoteBookingAllowed(_in_ LOCATOR *event_locator,
    _in_ REMOTE_BOOKING_INFO *rem_book_info,
    _out_ REMOTE_BOOKING_STATUS *rem_book_status);

static XSTATUS CommitBooking(_in_ REMOTE_BOOKING_INFO *rem_book_info,
    _in_ XTV_BOOKING_STATUS xtv_booking_status, XTV_BOOKING_TYPE old_booking_type,
    _out_ LOCATOR *booked_xtv_event_loc);

static void ConvertXTVBookingStatusToRemoteBookingStatus(
    _in_ XTV_BOOKING_STATUS *xtv_booking_status,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status);

static BOOLEAN IsTuningAllowedOnGivenService(_in_ LOCATOR *locator);

static BOOLEAN IsCAPersonalBitSet(_in_ UBYTE region_block_index ,
    _in_ USHORT region_bit_location);

static BOOLEAN LPS_isPPVEvent(_in_ LOCATOR* evt_locator);

/***************API definitions************************************************/

/* Processing of booking of the event */
XSTATUS REMOTEBOOKHELPER_EventBooking(
    _in_ REMOTE_BOOKING_INFO *rem_book_info, _out_ REMOTE_BOOKING_STATUS *remote_booking_status,
    _out_ LOCATOR *booked_xtv_event_loc)
{
    LPS_BOOKABLE_EVENT_INFO event_info = {{0}};
    XTV_BOOKING_STATUS xtv_booking_status = XTV_BOOKING_STATUS_NONE;
    STATUS status = OK;
    XSTATUS xstatus =XSTATUS_ERROR;
    UBYTE synopsis[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    XTV_BOOKING_TYPE old_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    ULONG conflict_type_mask = 0;
    BOOLEAN is_conflict_exist = FALSE;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    ULONG conflilct_mask = 0;

    if ((NULL == rem_book_info)
         || (NULL == remote_booking_status)
         || (NULL == booked_xtv_event_loc)
         || (NULL == rem_book_info->booking_option)
        || (NULL == rem_book_info->bookable_event))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " REMOTEBOOKHELPER_EventBooking: ",
            "Input params NULL "));
        return ERROR;
    }

    *remote_booking_status = REMOTE_BOOKING_STATUS_OK;
#ifndef ENABLE_IBSI_SUPPORT
    event_info.evt_grid_item.event_name = event_title;
    status = LPSDVBEIM_GetEventInfo(&rem_book_info->bookable_event->event_loc,
        &event_info, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

    if (OK == status)
    {
        ConvertGenreScheduleGridEventToGridEventInfo(&event_info.evt_grid_item,
            &rem_book_info->bookable_event->event_info.evt_grid);
    }
#else
    status = LPSDVBEIM_GetIBSIEventInfo(&rem_book_info->bookable_event->event_loc,
                       &rem_book_info->bookable_event->event_info.ibsi_event_info);
#endif
    if (OK != status)
    {
        *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " REMOTEBOOKHELPER_EventBooking: ",
            "Event is not found in EIT Schedule.... Ignoring the Booking request "));
    }

    if ((REMOTE_BOOKING_STATUS_OK == *remote_booking_status) &&
        (TRUE == IsRemoteBookingAllowed(&rem_book_info->bookable_event->event_loc,
            rem_book_info, remote_booking_status)))
    {
        rem_book_info->bookable_event->ext_service_info.title = srv_title;
        rem_book_info->bookable_event->ext_service_info.title_length = MAX_DVB_TITLE;
        rem_book_info->bookable_event->event_info.evt_grid.synopsis = synopsis;

        xstatus = LPSBOOK_GetXTVBookableEvent(rem_book_info->bookable_event,
            rem_book_info->booking_option);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPS_API_BookEvent(rem_book_info->bookable_event, rem_book_info->booking_option,
                booked_xtv_event_loc, &xtv_booking_status, &old_booking_type);
        }
        if(xstatus == XSTATUS_OK)
        {
            /*Conflict check for reminder */
            /* RCM needs to done with URCM in future */
            if (rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)
            {
                 conflilct_mask = CONFLICT_TYPE_STARTTIME_REMIDERS_MASK;
            }
#ifdef HANDLE_REMOTE_BOOKING_CONFLICT
            /* Handling conflict only when booking done from companion device */
            else if ((rem_book_info->config_params->booking_source == REMOTE_BOOKING_SOURCE_COMPANION_DEVICE) &&
                     ((rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
                     (rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD)))
            {
                 conflilct_mask = CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK|CONFLICT_TYPE_TUNER_IMMEDIATE_MASK|CONFLICT_TYPE_DISK_IMMEDIATE_MASK|CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK;
            }
#endif
            if (conflilct_mask > 0)
            {
                xstatus = LPS_API_XRCMCheckConflict (booked_xtv_event_loc,
                conflilct_mask, &conflict_type_mask);
                if ((XSTATUS_OK == xstatus) && (0 != conflict_type_mask))
                {
                    rem_book_info->config_params->xtv_commit_option
                        = XTV_EVENT_BOOKING_COMMIT_OPTION_DISCARD_BOOKING;
                    is_conflict_exist = TRUE;
                }
            }

            xstatus = CommitBooking(rem_book_info, xtv_booking_status, old_booking_type, booked_xtv_event_loc);
            /* <TODO> Once booking done successfully, AMS logging has to be done*/

            if (XSTATUS_OK != xstatus)
            {
                *remote_booking_status = REMOTE_BOOKING_STATUS_COMMIT_FAILED;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " REMOTEBOOKHELPER_EventBooking: ",
                    "[Booking Commit Failed] "));
            }
            else if (TRUE == is_conflict_exist)
            {
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
                if ((CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK & conflict_type_mask) > 0)
                {
                    *remote_booking_status = REMOTE_BOOKING_STATUS_DISK_FULL;
                }
                else
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */
                {
                    /*Updating booking status to send proper error code to remote device*/
                    *remote_booking_status = REMOTE_BOOKING_STATUS_CONFLICT_EXIST;
                }
            }
        }
        /*Series event booking for a already booked episode*/
        else if((XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED == xtv_booking_status) && \
            (XTV_BOOKING_TYPE_SERIES == rem_book_info->booking_option->event_booking_type))
        {
            xstatus = LPS_API_SeriesBookingForBookedEpisode(rem_book_info->bookable_event);
            if(xstatus != XSTATUS_OK)
            {
                xtv_booking_status = (XTV_BOOKING_STATUS)xstatus;
                ConvertXTVBookingStatusToRemoteBookingStatus(&xtv_booking_status,remote_booking_status);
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
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ REMOTE_DELETION_FAILURE_REASON *reason_code)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (cancel_option == XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER)
    {
        xstatus = IsRemoteSuspendRecordingAllowed(xtv_event_locator);
    }
    else
    {
        xstatus = REMOTEBOOKHELPER_CheckRemoteDeletionAllowed (xtv_event_locator, TRUE, reason_code);
    }

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_CancelXTVEvent(xtv_event_locator, cancel_option);
    }

    return xstatus;
}

BOOLEAN REMOTEBOOKHELPER_IsCAPersonalBitSet(_in_ UBYTE region_block_index,
                                            _in_ USHORT region_bit_location)
{
    return IsCAPersonalBitSet(region_block_index, region_bit_location);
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

static BOOLEAN IsRecordableService(_in_ LOCATOR *service_locator)
{
    BOOLEAN is_recordable_service = TRUE;
    UBYTE epg_info[RECORD_REPLAY_DESC_LEN]  = {0};
    USHORT info_buffer_length = RECORD_REPLAY_DESC_LEN;
    STATUS status = ERROR;

    status = LPSSERVICE_GetPrivateEPGInfoBits(service_locator,
       RECORD_REPLAY_DESC, epg_info, &info_buffer_length);

    if ((status == OK)
        && ((epg_info[0] & NON_RECORDABLE_MASK) == NON_RECORDABLE_MASK))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRecordableService: ",
            "Remote Booking is not allowed as it is non recordable service"));
        is_recordable_service = FALSE;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRecordableService:",
        "[is_recordable_service =%d]", is_recordable_service));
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
        LPSDVBEIM_GetSeriesInfo(event_locator, &is_series, &series_id);
        if (payload_series_id != series_id)
        {
            is_series = FALSE;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsValidSeriesEvent:",
        "[is_series =%d]", is_series));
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
    BOOLEAN is_remote_booking_allowed = FALSE;
    ULONG card_status = CA_CARD_REMOVED;

    service_locator.loc.srv_ref.service_id = event_locator->loc.evt_ref.service_id;
    service_locator.loc.srv_ref.transport_stream_id = event_locator->loc.evt_ref.transport_stream_id;
    service_locator.loc.srv_ref.original_network_id = event_locator->loc.evt_ref.original_network_id;
    service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;


    /* if the event to be booked for Record is of type PPV then
               booking will be rejected returning the error code
               REMOTE_BOOKING_STATUS_PPV_NOT_ALLOWED                       */

     if( (LPS_isPPVEvent(event_locator) == TRUE) &&
        (((FALSE == CLIENT_GetIsPPVRecordFromCDAllowed()) &&
          ((rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) ||
           (rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD))) ||
         ((FALSE == CLIENT_GetIsPPVReminderFromCDAllowed()) &&
          ((rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
          (rem_book_info->booking_option->event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)))))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_IPPV_REC_NOT_ALLOWED;
    }


#ifdef FEATURE_USB_XTVLITE
    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure)
        && (FALSE == LPSCONFIG_IsPVRFeatureAllowed (LPS_PLUGGABLE_DEVICE_FEATURE_REMOTE_BOOKING)))
    {
        reason_to_failure = REMOTE_BOOKING_STATUS_DEVICE_NOT_ALLOWED;
    }
#endif

    if ((REMOTE_BOOKING_STATUS_OK == reason_to_failure)
        && ((TRUE != LPSSERVICE_IsServiceInViewerBouqet(&service_locator))
        || (TRUE != IsTuningAllowedOnGivenService(&service_locator))))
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
        LPS_API_IsEventBooked(&rem_book_info->bookable_event->event_loc, 0,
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
            if (XSTATUS_OK == LPS_API_GetXtvLocatorFromDvbLocator(&rem_book_info->bookable_event->event_loc,
                    XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &xtv_event_locator))
            {
                if (XTRUE == LPS_API_IsEventLocked(&xtv_event_locator))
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
            card_status = LPSCONFIG_GetCardStatus();
            if (CA_CARD_READY == card_status)
            {
                if ((TRUE == IsRecordableService(&service_locator))
                    &&(TRUE == LPSCONFIG_IsXTVSupported()))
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

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRemoteBookingAllowed:",
                 "is_remote_booking_allowed [%d]", is_remote_booking_allowed));
    }

    *rem_book_status = reason_to_failure;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRemoteBookingAllowed:",
             "[ErrorStatus =%d]",reason_to_failure));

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

    xstatus = LPS_API_GetXTVEventBookingType(xtv_event_loc, &xtv_booking_type);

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
     _in_ BOOLEAN is_lock_check_required,
     _out_ REMOTE_DELETION_FAILURE_REASON *reason_code)
{
    XSTATUS xstatus = XSTATUS_OK;
    XTV_EVENT_DISK_INFO disk_info = {0x00};
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    BOOLEAN playback_status = FALSE;
    XBOOL is_ppv = XFALSE;
    LPS_BOOKING_PURCHASE_INFO ppv_info = {0x00};
    /* Look up table for the delete operation for various type of bookings.
       Deletion of individual TBRs are not supported as per
       the product behaviour */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XFALSE, XTRUE, XTRUE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE,
        XTRUE, XFALSE, XTRUE, XTRUE, XFALSE};

    *reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    /* Deletion not allowed if the entry is locked.  Return XSTATUS_IP_ERR_ACCESS_FORBIDDEN */
    if (is_lock_check_required == TRUE)
    {
        xstatus = LPS_API_GetXTVEventDiskInfo(xtv_event_loc, &disk_info);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_GetXTVEventDiskInfo: ",
            "xstatus:[%d],xtv_event_disk_store_type[%d]", xstatus,disk_info.xtv_event_disk_store_type));

        if (XSTATUS_OK == xstatus)
        {
            if(XTV_EVENT_DISK_STORING_TYPE_PERMANENTLY == disk_info.xtv_event_disk_store_type)
            {
                xstatus = XSTATUS_CANT_DEL;
                *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_LOCKED;
            }
            else
            {
                xstatus = XSTATUS_OK;
            }
        }
    }

    /* if the recording is currently being played, dont allow deletion from
        the client side */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_GetPlaybackStatus (xtv_event_loc, &playback_status);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_GetPlaybackStatus ",
            "xstatus:[%d],playback_status[%d]",xstatus,playback_status));

        if (XSTATUS_OK == xstatus)
        {
            if(TRUE == playback_status)
            {
                xstatus = XSTATUS_CANT_DEL;
                *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_CURRENTLY_PLAYING;
            }
            else
            {
                xstatus = XSTATUS_OK;
            }
        }
    }

    /* To check the deletion status of different booking types */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_GetXTVEventBookingType (xtv_event_loc, &xtv_booking_type);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_GetXTVEventBookingType ",
            "xstatus:[%d],xtv_booking_type[%d] ",xstatus,xtv_booking_type));

        if (XSTATUS_OK == xstatus)
        {
            xstatus = (xtv_booking_type < MAX_XTV_BOOKING_TYPE) ? XSTATUS_OK : XSTATUS_ERROR;

            if (XSTATUS_OK == xstatus)
            {
                if(FALSE == look_up_table[xtv_booking_type])
                {
                    xstatus = XSTATUS_CANT_DEL;
                    *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_NOT_ALLOWED;
                }
                else
                {
                    xstatus = XSTATUS_OK;
                }
            }
        }
    }

    /* PPV Content */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_IsPPVContent(xtv_event_loc, &is_ppv);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " XTVEIM_IsPPVContent ",
            "xstatus:[%d],is_ppv[%d] ",xstatus,is_ppv));

        if ((XSTATUS_OK == xstatus) && (XTRUE == is_ppv))
        {
            ppv_info.xtv_event_locator = *xtv_event_loc;

            /*ULive01747752 : In case of Silent purchase, ppv info wont be available till the purchase is done.
              Hence, status should be updated with the cancel purchase API, only if the ppv info available and
              the event is not viewed. */
            if (XSTATUS_OK == LPS_API_GetXTVEventPpvInfo(&ppv_info))
            {
                /* Cancel the purchase in case of IPPV content.  In case of OPPV,
                    no need to cancel the purchase*/
                xstatus = ((PPV_TYPE_IPPV == ppv_info.ppv_type) &&
                           (XFALSE == ppv_info.purchase_id_data.viewed)) ?
                           (XSTATUS) APICaEventCancelPurchase(ppv_info.purchase_slot_number) : XSTATUS_OK;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " REMOTEBOOKHELPER_CheckRemoteDeletionAllowed ",
        "xstatus:[%d] reason_code[%d]",xstatus, *reason_code));
    return xstatus;
}

static void ConvertXTVBookingStatusToRemoteBookingStatus(
    _in_ XTV_BOOKING_STATUS *xtv_booking_status,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ConvertXTVBookingStatusToRemoteBookingStatus: ",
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
    }
}

static BOOLEAN IsTuningAllowedOnGivenService(_in_ LOCATOR *locator)
{
    BOOLEAN             is_tunning_allowed          = TRUE;
    SERVICE_TYPE_MASK   service_mask                = SERV_TYPE_MASK_UNKNOWN;
    LOCATOR             serv_locator                = {0};
    SERVICE_CACHE_TYPE_MASK service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_UNKNOWN;
    SERVICE_TUNE_BLOCK_PARAMS client_serv_tune_block_param = {0};
    DVB_SERVICE_INFO serv_info = {0};

    if (CLIENT_GetServiceTuneBlockParam(&client_serv_tune_block_param) == OK)
    {
        if(locator->loc_type != LOCATOR_TYPE_DVB_SERVICE)
        {
           LPS_UTIL_GetServiceReferenceFromLocator(locator,&(serv_locator.loc.srv_ref));
           serv_locator.extra_info  =  locator->extra_info;
           serv_locator.loc_type  =  LOCATOR_TYPE_DVB_SERVICE;
        }
        else
        {
           serv_locator = *locator;
        }
        LPSSERVICE_GetDVBServiceInfo(&serv_locator,&serv_info);

        service_mask = LPSSERVICE_GetServTypeMaskFromServType(serv_info.serv_type);

        if ((service_mask & client_serv_tune_block_param.service_type_mask) == service_mask)
        {
            if (client_serv_tune_block_param.service_cache_type_mask == SERVICE_CACHE_TYPE_MASK_UNKNOWN)
            {
                is_tunning_allowed  = FALSE;
            }
            else
            {
                /* Convert locator type to new mask type */
                if (serv_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED)
                {
                    service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_FTA;
                }
                else if (serv_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI)
                {
                    service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_BROADCASTER;
                }

                if ((client_serv_tune_block_param.service_cache_type_mask & service_catch_type_mask) == service_catch_type_mask)
                {
                    is_tunning_allowed = IsCAPersonalBitSet(
                                                client_serv_tune_block_param.region_block_index,
                                                client_serv_tune_block_param.personal_bit_value);
                }
            }
        }
    }

    return is_tunning_allowed;
}

static BOOLEAN IsCAPersonalBitSet(_in_ UBYTE region_block_index , _in_ USHORT region_bit_location)
{
    STATUS  status                  = ERROR;
    UBYTE   region_block_count      = 0;
    UBYTE   region_block_size       = 0;
    UBYTE   *region_data_block      = NULL;
    BOOLEAN  is_bit_set             = FALSE;

    status = APICaRegionGetProperties(&region_block_count,&region_block_size);
    if ((status == OK) && (region_block_size > 0)&& (region_bit_location < (region_block_size * NO_BITS_IN_BYTE)))
    {
        region_data_block = (UBYTE*)APIMalloc(region_block_size);
        if (region_data_block != NULL)
        {
            status = APICaRegionBlockRead(region_block_index,region_data_block);
            if (status == OK)
            {
                is_bit_set = (region_data_block[region_bit_location / NO_BITS_IN_BYTE] &
                                (0x01 << (region_bit_location % NO_BITS_IN_BYTE)))?TRUE:FALSE;
            }
            APIFree(region_data_block);
        }
    }

    return is_bit_set;
}

static XSTATUS CommitBooking(_in_ REMOTE_BOOKING_INFO *rem_book_info,
    _in_ XTV_BOOKING_STATUS xtv_booking_status, _in_ XTV_BOOKING_TYPE old_booking_type,
    _out_ LOCATOR *booked_xtv_event_loc)
{
    XSIGNUP_ID xsignup_id     = ILLEGAL_XSIGNUP_ID;
    XBOOL is_commit_done = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPS_API_CommitBookedEvent(rem_book_info->booking_option->event_booking_type,
        xtv_booking_status, booked_xtv_event_loc, rem_book_info->config_params->xtv_commit_option,
        &is_commit_done, old_booking_type);

    if((XTV_BOOKING_TYPE_SERIES == rem_book_info->booking_option->event_booking_type)
        && (TRUE == is_commit_done))
    {
        xstatus = LPS_API_XSeriesBookSeries(booked_xtv_event_loc, &xsignup_id);
    }

    /* <TODO> :: The below function is dummy, it will be implemented once DataRetriever module moved from AppEngine */
    LPSBOOK_SetRMDinDisk(booked_xtv_event_loc, rem_book_info->booking_option->event_booking_type);

    return xstatus;
}

static BOOLEAN LPS_isPPVEvent(_in_ LOCATOR* evt_locator)
{

    BOOLEAN isPPVevent = FALSE;
    UBYTE event_content = 0;
    LPS_BOOKABLE_EVENT_INFO schedule_evt = {{0}};
    STATUS status = ERROR;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};

    schedule_evt.evt_grid_item.event_name = event_title;
    status = LPSDVBEIM_GetEventInfo(evt_locator,&schedule_evt,EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
    if (status == OK)
    {
        event_content = schedule_evt.evt_grid_item.event_content;
        event_content = event_content >> 4;

        if ((event_content & CONTENT_BIT_PPV_FLAG) == CONTENT_BIT_PPV_FLAG)
        {
            isPPVevent = TRUE;
        }
    }

    return isPPVevent;
}


