/*******************************************************************************
 *            Copyright (c) 2014       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_remotesrsaction.c
 *  \brief event booking in LPS.
 *
 *  This module is responsible for booking the events from Upnp-SRS module
 *
 *  \see lpsapi_book.h
 *  \see lps_book.h
 *
 *  $$Author: $ Chinnusamy
 */

#include "type.h"
#ifdef FEATURE_UPNP_MEDIASERVER
#include "device.h"

#include <string.h>
#include <stdio.h>

/* XTV specific headers */
#include "xtv1_037.h"
#include "suppress.h"
#include "xsignup.h"

/* Core Includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_srs.h"
#include "api_upnp.h"
#include "apidld.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apidbm.h"
#include "locator.h"
#include "service_common.h"

/* MSP Headers */
#include "mspif.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"
#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_util.h"
#include "remotebookhelper.h"
#include "lpsapi_remotesrsaction.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"

#include "lps_init.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_config.h"
#include "lps_debug.h"

/***********Defines************************************************************/
#define BOOKBY_SCHDULE_DESC_BOOKTYPE_MASK (0xC0)
#define BOOKBY_TIME_DESC_BOOKFREQ_MASK (0x0F)
#define BITS_PER_UBYTE (8)
#define BOOKING_TYPE_PAYLOAD_SIZE (2)
#define MAXIMUM_RECORDINGS_ON_DISK_FOR_REMOTE_BOOKING (20)

#define SRS_BOOKBY_SCHDULE_DESC_LENGTH 13 /* In Bytes */
#define SRS_BOOKBY_SERIESID_DESC_LENGTH 24
#define SRS_BOOKBY_RB_DESC_LENGTH 12
#define SRS_CANCEL_BOOKING_DESC_LENGTH 8
#define SRS_RESUME_BOOKING_DESC_LENGTH 8
#define SRS_BOOKBY_TIME_DESC_LENGTH 24

#define SRS_ACTION_REPLY_DESC_SZ 24

#define MAP_SRS_DAY_TO_ENG(srs_day) \
    (((UBYTE)srs_day << 1) | ((DAY_SUN & srs_day) >> 6))

/***************Enumurations***************************************************/

/***************Structures*****************************************************/

typedef struct _SRS_BOOKBY_TIME_PAYLOAD
{
    XTV_EVENT_BOOKING_OPTION xtv_booking_option;
    ULONG active_period_start_time;
    ULONG active_period_end_time;
}SRS_BOOKBY_TIME_PAYLOAD;

/***************Static API declarations*******************/
static STATUS ProcessScheduleBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static STATUS ProcessSeriesBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static STATUS ProcessBookReviewBufferRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static STATUS ProcessManualRecBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static STATUS ProcessUnlinkBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessUnsubscribeSeriesRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessCancelBookingOptions(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessResumeRecordingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static STATUS ProcessStopAndSaveRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);

static void BookReviewBufferEvent(_in_ LOCATOR *rb_event_locator,
    _out_ ULONG *srs_error_code, _out_ ULONG *xtv_booked_prog_id);

static void CancelBookingOptions( _in_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload,
   _out_ ULONG *cancel_booking_status);

static void DoManualRecordBooking(_in_ XTV_EVENT_BOOKING_OPTION * xtv_booking_option,
    _in_ LOCATOR * service_locator, _out_ ULONG *xtv_id, _out_ ULONG *srs_error_code);

static STATUS ParseBookByScheduleDesc( _in_ UBYTE *srs_desc, _in_ USHORT desc_length,
    _out_ LOCATOR *evt_locator, _out_ XTV_BOOKING_TYPE *booking_type);

static STATUS ParseSeriesBookingDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ SRS_SERIES_BOOKING_PAYLOAD *cmd_payload);

static STATUS ParseBookReviewBufferDesc(_in_ UBYTE *SRS_desc,
    _in_ USHORT desc_length, _out_ LOCATOR *event_locator);

static STATUS ParseBookByTimeDesc(_in_ UBYTE *srs_desc, _in_ USHORT desc_length,
    _out_ LOCATOR *serv_loc, _out_ SRS_BOOKBY_TIME_PAYLOAD *book_by_time_payload);

static STATUS ParseResumeBookingDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ ULONG* booked_prog_id);

static STATUS ParseRemoveBookingDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload);

static STATUS ParseRemoveBookingDescPayloadExGetNumBookings(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ USHORT *num_bookings);

static STATUS ParseRemoveBookingDescPayloadExGetBookings(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _in_ USHORT num_bookings, _out_ ULONG **xtv_prog_list);

static void MapXTVEventCancelOptionFromSRSCancelOption(
                                SRS_CANCEL_OPTION       srs_cancel_option,
                                XTV_EVENT_CANCEL_OPTION *xtv_cancel_option);

static STATUS ParseRemoveSeriesDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload);

static void MapRemoteBookingStatusToSRSErrorCodes
    (_in_ REMOTE_BOOKING_STATUS booking_state, _out_ ULONG *error_code);

static void MapManualBookingStatusToSRSErrorCode(
    _in_ XTV_BOOKING_STATUS booking_state, _out_ ULONG *srs_error_code);

static void MapManualRecFreqSRSToXTV(
    _in_ BOOKING_FREQUENCY srs_type, _out_ MANUAL_RECORD_FREQUENCY *man_rec_freq);

static STATUS NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action, _in_ SIGNUP_TYPE srs_signup_type);

#ifdef FEATURE_IP_PDL
static void GetSessionHandleFromXProgId(_in_ XPROGRAM_ID xprog_id,
                                        _out_ MEDIA_SESSION_HANDLE *media_session_handle);
#endif

static BOOLEAN IsAnyItemDeletableInSeries(_in_ XSIGNUP_ID xsignup_id, _out_ REMOTE_DELETION_FAILURE_REASON *reason_code);
static XSTATUS DoPreCheckForLockedEventsInSeries(_in_ XSIGNUP_ID xsignup_id,
            _out_ REMOTE_DELETION_FAILURE_REASON *reason_code);

/* For Debugging only */
static void DumpBuffer(_in_ UBYTE* byte_array, _in_ USHORT arr_size);
static void DumpReplyBuffer(_in_ UBYTE* byte_array, _in_ UBYTE* desc_len_ref);

static XSTATUS GetSeriesIdFromXtvLocator(_in_ LOCATOR   *xtv_locator,
                                         _out_ BOOLEAN  *is_series,
                                         _out_ USHORT   *series_id);

/***************External API definitions******************************************************/
STATUS LPS_API_REMOTESRSACTION_Handler(_in_ void *payload)
{
    PL_UMS_SRS_ACTION_REQUEST *srs_payload = (PL_UMS_SRS_ACTION_REQUEST *)payload;
    USHORT action_id = 0;
    UBYTE *desc_buffer = NULL;
    ULONG private_data = 0;
    USHORT desc_length = 0;
    STATUS status = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_Handler",
        "Entry"));

    if ((NULL == srs_payload) || (NULL == srs_payload->desc_buffer))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_REMOTESRSACTION_Handler: ",
           "NULL payload"));
        return status;
    }

    desc_buffer = srs_payload->desc_buffer;

    /* The below three fields are generic for all descriptors */
    GET_USHORT_FROM_BE_PAYLOAD(action_id, desc_buffer);
    GET_USHORT_FROM_BE_PAYLOAD(desc_length, desc_buffer);

    /* The private data is like unique handle for every request which will be
     * returned as it is back when replying the action status
     */
    GET_ULONG_FROM_BE_PAYLOAD(private_data, desc_buffer);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_Handler:",
        " ActionID = %d desc_length = %d private_data = %ld ", action_id, desc_length,
        private_data));

    DumpBuffer(srs_payload->desc_buffer, (desc_length + 4));
    status = LPS_API_REMOTESRSACTION_ProcessActions(action_id, desc_buffer, desc_length, private_data);

    /* With PPM Enabled, Upnp SRS actions are posted to both PPM & App tasks.
     * But action being handled in any one of the task only, so the payload should not
     * be freed if the action is not handled by the one.
     */
    if (STATUS_NOT_HANDLED != status)
    {
        /* Descriptor buffer has to be freed once the payload has been interpreted
           as it is allocated by UPNP Manager
         */
        APIUpnpFreePayloadBuffer(srs_payload->desc_buffer);
    }
    else
    {
        status = ERROR;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_ProcessUpnpSrsPlannerActions: ",
        "status %u", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_ProcessUpnpSrsPlannerActions",
        "Exit"));

    return status;
}

STATUS LPS_API_REMOTESRSACTION_ProcessActions(_in_ USHORT action_id,
    _in_ UBYTE *desc_buffer, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    STATUS status = ERROR;

    if ((NULL == desc_buffer) || (0 == desc_length))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ProcessActions: ",
           "NULL payload"));

        return status;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ProcessActions",
        "Entry"));

    switch (action_id)
    {
    case SRS_ACTION_BOOK_BY_SCHED:
    {
        status = ProcessScheduleBookingRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_BOOK_SERIES:
    {
        status = ProcessSeriesBookingRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_BOOK_REVIEW_BUFFER:
    {
        /* For this usecase integration testing has to be done
         * UMS/SRS plug-in dependent on XTV plugins to get the ReviewBuffer
         * CATALOG to generate this request, This use case deferred for
         * CD Development WP4(SRS) scope
         */
        status = ProcessBookReviewBufferRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_UNLINK_BOOKING:
    {
        status = ProcessUnlinkBookingRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_UNSUBSCRIBE_SERIES:
    {
        status = ProcessUnsubscribeSeriesRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_BOOK_BY_TIME:
    {
        /* This comment has to be removed once integration testing done
         * Integration testing will be done once the service container ready
         * for WP2
         */
        status = ProcessManualRecBookingRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_REMOVE_BOOKING:
    {
        status = ProcessCancelBookingOptions(desc_buffer, desc_length,
            private_data);
    }
    break;

    case SRS_ACTION_RESUME_RECORDING:
    {
        status = ProcessResumeRecordingRequest(desc_buffer, desc_length,
            private_data);
    }
        break;

    case SRS_ACTION_STOP_AND_SAVE:
    {
        status = ProcessStopAndSaveRequest(desc_buffer, desc_length,
            private_data);
    }
    break;

#ifdef FEATURE_SYNC_AND_GO
    /*Book a future event: Book for Record and Transcode */
    case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED:
    {
        status = LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest(
                    desc_buffer, desc_length, private_data);
    }
    break;

    /* Book a series - book series for Record and Transcode */
    case SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES:
    {
        status = LPS_REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode(
                    desc_buffer, desc_length, private_data);
    }
    break;

    /* Update schedule: update properties of requested record/series*/

    case SRS_ACTION_UPDATE_SCHEDULE:
    {
        status = LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest(
                    desc_buffer, desc_length, private_data);
    }
    break;

#endif /* FEATURE_SYNC_AND_GO*/

    default:
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_ProcessActions: ",
            "Undefined action type [ ActionID =%d ] ", action_id));
        status = STATUS_NOT_HANDLED;
    }
    break;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_REMOTESRSACTION_ProcessActions",
        "Exit"));
    LPS_MUTEX_UNLOCK;

    return status;
}

XSTATUS LPS_API_REMOTESRSACTION_ProcessResumeRecording(
    _in_ LOCATOR *xtv_event_loc, _in_out_ ULONG *xtv_booked_prog_id, _out_ ULONG *srs_error_code)
{
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    LOCATOR event_locator = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == xtv_event_loc) || (NULL == xtv_booked_prog_id) || (NULL == srs_error_code))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_ProcessResumeRecording: ",
            "NULL Input parameters "));
        return xstatus;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ProcessResumeRecording",
        "Entry"));

    xstatus = LPS_API_GetXTVEventSchedulerEventLocator(xtv_event_loc,
        &event_locator);

    if (XSTATUS_OK == xstatus)
    {
        LPS_API_GetXTVEventBookingType(xtv_event_loc, &booking_type);

        /* There is no use cases currently to allow the resume recording
         * except below booking types
         */
        if ((XTV_BOOKING_TYPE_SCHEDULE_RECORD == booking_type)
            || (XTV_BOOKING_TYPE_SERIES == booking_type)
            || (XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD == booking_type))
        {
            xstatus = LPSREMOTESRSACTION_BookScheduleEvent(&event_locator, booking_type, srs_error_code,
                xtv_booked_prog_id);
        }
        else
        {
            *srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
        }
    }
    else
    {
        *srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_REMOTESRSACTION_ProcessResumeRecording",
        "Exit"));
    LPS_MUTEX_UNLOCK;

    return xstatus;
}

void LPS_API_REMOTESRSACTION_CancelBookingOptions(
    _in_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload, _out_ ULONG *srs_cancelling_status)
{
    if ((NULL == cancel_cmd_payload) || (NULL == srs_cancelling_status))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_CancelBookingOptions: ",
            "NULL inputs "));
        return;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_CancelBookingOptions",
        "Entry"));

    CancelBookingOptions(cancel_cmd_payload, srs_cancelling_status);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_REMOTESRSACTION_CancelBookingOptions",
        "Exit"));
    LPS_MUTEX_UNLOCK;
}

STATUS LPS_API_REMOTESRSACTION_ParseResumeRecordingPayload(
    _in_ UBYTE *srs_desc_payload, _in_ USHORT desc_length, _out_ ULONG* booked_prog_id)
{
    STATUS status = ERROR;

    if ((NULL == srs_desc_payload) || (NULL == booked_prog_id) || (0 == desc_length))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_ParseResumeRecordingPayload: ",
            "NULL inputs "));
        return status;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ParseResumeRecordingPayload",
        "Entry"));

    status = ParseResumeBookingDescPayload(srs_desc_payload, desc_length, booked_prog_id);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"LPS_API_REMOTESRSACTION_ParseResumeRecordingPayload",
        "Exit"));
    return status;
}

STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayload(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload)
{
    STATUS status = ERROR;

    if ((NULL == desc_payload) || (NULL == cancel_cmd_payload) || (0 == desc_length))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_ParseRemoveBookPayload: ",
            "NULL inputs "));
        return status;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ParseRemoveBookPayload",
        "Entry"));

    status = ParseRemoveBookingDescPayload(desc_payload, desc_length, cancel_cmd_payload);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_REMOTESRSACTION_ParseRemoveBookPayload",
        "Exit"));
    return status;
}

STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _out_ USHORT *num_bookings)
{
    STATUS status = ERROR;

    if ((NULL == desc_payload) || (NULL == num_bookings) || (0 == desc_length))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            " LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings: ", "NULL inputs "));
        return status;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings:", "Entry"));

    status = ParseRemoveBookingDescPayloadExGetNumBookings(desc_payload, desc_length, num_bookings);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings:", "Exit"));
    return status;
}

STATUS LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings(
    _in_ UBYTE *desc_payload, _in_ USHORT desc_length,
    _in_ USHORT num_bookings, _out_ ULONG **xtv_prog_list)
{
    STATUS status = ERROR;

    if ((NULL == desc_payload) || (0 == num_bookings) || (NULL == xtv_prog_list))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            " LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings: ", "NULL inputs "));
        return status;
    }
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings:", "Entry"));

    status = ParseRemoveBookingDescPayloadExGetBookings(desc_payload, desc_length, num_bookings, xtv_prog_list);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings:", "Exit"));
    return status;
}

XSTATUS LPSREMOTESRSACTION_BookScheduleEvent(_in_ LOCATOR *evt_locator,
    _in_ XTV_BOOKING_TYPE booking_type, _out_ ULONG *srs_error_code,
    _out_ ULONG *xtv_prog_id)
{
    REMOTE_BOOKING_INFO rem_book_info = {0};
    REMOTE_BOOKING_CONFIG_PARAMS rem_book_config_params = {0};
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    XTV_EVENT_BOOKING_OPTION booking_option = {0};
    LOCATOR booked_xtv_event_loc = {0};
    REMOTE_BOOKING_STATUS remote_booking_status = REMOTE_BOOKING_STATUS_OK;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    XSTATUS xstatus =XSTATUS_ERROR;

    /* Currently ppv event booking not allowed from Companon Device
     * as it might requires pin entry pop-ups.
     *
     * will be be done in future
     */

    rem_book_config_params.ppv_event_allowed = FALSE;
    rem_book_config_params.xtv_commit_option =
       (USHORT) XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT;
    rem_book_config_params.booking_source = REMOTE_BOOKING_SOURCE_COMPANION_DEVICE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSREMOTESRSACTION_BookScheduleEvent: ",
        "Parsing of Book by schedule desc. success "));

    bookable_event.event_loc = *evt_locator;
    bookable_event.event_info.evt_grid.event_title = event_title;

    booking_option.event_booking_priority =
        CLIENT_GetUserExplicitEventBookingPriority();

    booking_option.event_booking_type = booking_type;
    booking_option.event_disk_partition_type = XQUOTA_ID_USER;
    booking_option.event_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;

    rem_book_info.bookable_event = &bookable_event;
    rem_book_info.booking_option = &booking_option;
    rem_book_info.config_params = &rem_book_config_params;
    rem_book_info.series_id = ILLEGAL_SERIES_ID;

    xstatus = REMOTEBOOKHELPER_EventBooking(&rem_book_info,
        &remote_booking_status, &booked_xtv_event_loc);

    /* This case should happen only if caller of REMOTEBOOK_BookEvent sends invalid inputs */
    if (XSTATUS_OK == xstatus)
    {
        *xtv_prog_id = booked_xtv_event_loc.loc.xtv_prog_id;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSREMOTESRSACTION_BookScheduleEvent: ",
            "xtv_prog_id %lu", *xtv_prog_id));
    }
    else
    {
        /*ULive01908283 - Error code 720 is displaying if user tries to book same event which
        was already booked by another CD */
        if (remote_booking_status == REMOTE_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
        {
            LPS_API_GetXtvLocatorFromDvbLocator(evt_locator,
                XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &booked_xtv_event_loc);
            *xtv_prog_id = booked_xtv_event_loc.loc.xtv_prog_id;
            xstatus = XSTATUS_OK;
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookScheduleEvent: ",
                "[NULL Inputs] "));
        }
    }

    MapRemoteBookingStatusToSRSErrorCodes(remote_booking_status, srs_error_code);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSREMOTESRSACTION_BookScheduleEvent: ",
        "xstatus %u booked_prog_id %lu", xstatus, *xtv_prog_id));

    return xstatus;
}

static XSTATUS GetSeriesIdFromXtvLocator(_in_ LOCATOR   *xtv_locator,
                                         _out_ BOOLEAN  *is_series,
                                         _out_ USHORT   *series_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG  xseries_id = ILLEGAL_SERIES_ID;
    LOCATOR event_locator = {0};

    xstatus = LPS_API_GetXTVEventSchedulerEventLocator(xtv_locator, &event_locator);
    if (XSTATUS_OK == xstatus)
    {
        if (OK != LPSDVBEIM_GetSeriesInfo(&event_locator, is_series, series_id))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " GetSeriesIdFromXtvLocator: ",
                "LPSDVBEIM_GetSeriesInfo: Failed to get dvb event info. Try to get from catalog"));
            if (XSTATUS_OK == LPS_API_UTIL_GetSeriesId(xtv_locator, &xseries_id))
            {
                *is_series = (ILLEGAL_SERIES_ID != xseries_id) ? TRUE : FALSE;
                *series_id = (USHORT)xseries_id;
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " GetSeriesIdFromXtvLocator: ",
        "xstatus[%X] is_series[%d] series_id[%d]", xstatus, *is_series, *series_id));
    return xstatus;
}

XSTATUS LPSREMOTESRSACTION_BookSeries(_in_ SRS_SERIES_BOOKING_PAYLOAD *cmd_payload,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status, _out_ XSIGNUP_ID *xsignup_id)
{
    LOCATOR xtv_locator = {0};
    USHORT series_id = ILLEGAL_SERIES_ID;
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_series = FALSE;
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */

    *remote_booking_status = REMOTE_BOOKING_STATUS_OK;
    if(XSTATUS_OK != LPS_API_IsValidXTVProgramID(cmd_payload->xtv_prog_id))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries: ",
            "Input Fails -Not a Valid XTV programme ID "));

        *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND;
    }
    else
    {
        xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_locator.loc.xtv_prog_id = cmd_payload->xtv_prog_id;

        xstatus = GetSeriesIdFromXtvLocator(&xtv_locator, &is_series, &series_id);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSREMOTESRSACTION_BookSeries :",
            "GetSeriesIdFromXtvLocator: xstatus[%X] is_series[%d] series_id[%d] cmd_payload->series_id[%d] cmd_payload->xtv_prog_id[%d]",
            xstatus, is_series, series_id, cmd_payload->series_id, cmd_payload->xtv_prog_id));

        if (XSTATUS_OK == xstatus)
        {
            if ((FALSE == is_series) || (series_id != cmd_payload->series_id))
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries: ",
                    "Input Fails -Not a Valid Series ID "));
                *remote_booking_status = REMOTE_BOOKING_STATUS_INVALID_SERIESID;
            }

            /* Avoid merge to series for reminder events and other than record events */
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
            xstatus = LPS_API_GetXTVEventBookingType(&xtv_locator, &booking_type);
            if ((XSTATUS_OK == xstatus) &&
                (XTV_BOOKING_TYPE_SCHEDULE_RECORD != booking_type) &&
                (XTV_BOOKING_TYPE_SERIES != booking_type) &&
                (XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD != booking_type))
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries: ",
                    "Input received for other than record event - Can't merge remote event"));
                *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND;
            }
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries: ",
                "Input Fails -dvb locator not found "));
            *remote_booking_status = REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND;
        }
    }

    if (REMOTE_BOOKING_STATUS_OK == *remote_booking_status)
    {
        xstatus = LPS_API_XSeriesBookSeries(&xtv_locator, xsignup_id);
        if (XSTATUS_OK == xstatus)
        {
            if (cmd_payload->active_period_start_time)
            {
                LPS_API_XSignupSetPropNumber(*xsignup_id, XTV_COLLECTION_TYPE_SERIES,
                    XTV_PROP_BOOKING_TIME_MASK, cmd_payload->active_period_start_time);
            }

            if (cmd_payload->active_period_end_time)
            {
                LPS_API_XSignupSetPropNumber(*xsignup_id, XTV_COLLECTION_TYPE_SERIES,
                    XTV_PROP_EXPIRATION_DATE_MASK, cmd_payload->active_period_end_time);
            }

            if (cmd_payload->max_num_of_recs)
            {
                LPS_API_XSignupSetPropNumber(*xsignup_id, XTV_COLLECTION_TYPE_SERIES,
                    XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK, cmd_payload->max_num_of_recs);
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries: ",
                "Failed -with unknown reason "));
            *remote_booking_status = REMOTE_BOOKING_STATUS_UNKNOWN_ERROR;
        }
    }

    return xstatus;
}

STATUS LPS_API_REMOTESRSACTION_UpdateSRSActionReply(_in_ SRS_ACTION_REPLY_DATA *reply_data)
{
    STATUS status = ERROR;
    UBYTE *desc_length = NULL;
    UBYTE reply_desc[SRS_ACTION_REPLY_DESC_SZ] = {0};
    ULONG xtv_id = 0;

    UBYTE *buf_data = reply_desc;

    /*
     * "Action Reply descriptor"
     * The descriptor will be in uimsbf format
     *
     * Action (SRS_ACTION_REPLY)                       2 Bytes
     * Length                                          2 Bytes
     * Private_data                                    4 Bytes
     * Requested_action                                2 Bytes
     * Status (or) error_code                          1 Byte
     * If(status == OK) Booking_id or signup_id        4 Bytes
     */

    /* Assigning reply descriptor action ID[SRS_ACTION_REPLY] */
    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, SRS_ACTION_REPLY);
    /* Assigning descriptor length */
    desc_length = buf_data;
    buf_data += sizeof(USHORT);

    /* Assigning private data */
    APPEND_ULONG_TO_BE_PAYLOAD(buf_data, reply_data->private_data);

    /* Assigning requested action ID */
    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, reply_data->requested_action_id);
    /* Assigning error status */
    *buf_data++ =  reply_data->action_status;

    /* Assigning xtv_prog_id / signup id */
    if (TRUE == reply_data->is_signup_reply)
    {
        xtv_id = reply_data->data.xtv_signup_id;
    }
    else
    {
        xtv_id = reply_data->data.xtv_prog_id;
    }
    APPEND_ULONG_TO_BE_PAYLOAD(buf_data, xtv_id);

    /* Assign Desc length exclude action_id & desc. length fields */
    APPEND_USHORT_TO_BE_PAYLOAD(desc_length,
        ((buf_data - reply_desc) - sizeof(ULONG)));

    DumpReplyBuffer(reply_desc, desc_length);

    status = APIUmsSrsSendActionReply(reply_desc);
    if (OK == status)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_UpdateSRSActionReply: ",
            "Action Reply Updated Sucessfully "));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTESRSACTION_UpdateSRSActionReply: ",
            "status: %d ", status));
    }

    return status;
}

static STATUS ProcessScheduleBookingRequest(_in_ UBYTE *payload,
    _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA  reply_data = {{0}};
    LOCATOR evt_locator = {0};
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    ULONG xtv_prog_id = 0;
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    STATUS status = OK;

    evt_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
    status = ParseBookByScheduleDesc(payload, desc_length, &evt_locator,
        &booking_type);

    if (OK == status)
    {
        /*If the new booking type is supported other than Record and Remind then the conditional check needs to be modified*/
        if ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||(((booking_type == XTV_BOOKING_TYPE_SCHEDULE_RECORD) || (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD))&&
        (CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)))
        {
            LPSREMOTESRSACTION_BookScheduleEvent(&evt_locator, booking_type, &srs_error_code,
                &xtv_prog_id);
        }
        else
        {
            srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
            status = ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessScheduleBookingRequest: ",
                "PVR capability is not supported"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessScheduleBookingRequest: ",
            "Parsing Desc. Failed "));
    }

    reply_data.private_data = private_data;
    reply_data.action_status = srs_error_code;
    reply_data.requested_action_id = SRS_ACTION_BOOK_BY_SCHED;
    reply_data.data.xtv_prog_id = xtv_prog_id;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessSeriesBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    SRS_SERIES_BOOKING_PAYLOAD cmd_payload = {0};
    XSIGNUP_ID xsignup_id = ILLEGAL_XSIGNUP_ID;
    REMOTE_BOOKING_STATUS remote_booking_status = REMOTE_BOOKING_STATUS_INVALID_REQUEST;
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    STATUS status = ERROR;

    status = ParseSeriesBookingDesc(payload, desc_length, &cmd_payload);
    if (OK == status)
    {
        if (CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_SERIES)
        {
            LPSREMOTESRSACTION_BookSeries(&cmd_payload, &remote_booking_status, &xsignup_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessSeriesBookingRequest: ",
                "Book series status %u ", remote_booking_status));
        }
        else
        {
            srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
            status = ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessSeriesBookingRequest: ",
                "PVR capability is not supported"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessSeriesBookingRequest: ",
            "Parsing Desc. Failed "));
    }

    MapRemoteBookingStatusToSRSErrorCodes(remote_booking_status, &srs_error_code);
    reply_data.action_status = srs_error_code;
    reply_data.private_data = private_data;
    reply_data.requested_action_id = SRS_ACTION_BOOK_SERIES;
    reply_data.data.xtv_signup_id = xsignup_id;
    reply_data.is_signup_reply = TRUE;
    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessBookReviewBufferRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    LOCATOR event_locator = {0};
    LOCATOR rb_event_locator = {0};
    ULONG xtv_booked_prog_id = 0;
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    STATUS status = ERROR;

    event_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
    status = ParseBookReviewBufferDesc(payload, desc_length, &event_locator);

    /* Checking the event ref which is going to be added to XTV General catalog
    is in RB catalog. if yes then go for RB booking with XTV prog id */
    status |= LPS_API_GetXtvLocatorFromDvbLocator(&event_locator,
                XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER, &rb_event_locator);

    if (OK == status)
    {
       if (CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
       {
            BookReviewBufferEvent(&rb_event_locator, &srs_error_code,
                &xtv_booked_prog_id);
       }
       else
       {
            srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
            status = ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessBookReviewBufferRequest: ",
                "PVR capability is not supported"));
       }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessBookReviewBufferRequest: ",
            "Parse payload/Get RB XTV Locator failed "));
    }

    reply_data.action_status = srs_error_code;
    reply_data.requested_action_id = SRS_ACTION_BOOK_REVIEW_BUFFER;
    reply_data.private_data = private_data;
    reply_data.data.xtv_prog_id = xtv_booked_prog_id;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessManualRecBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_BOOKBY_TIME_PAYLOAD book_by_time_payload = {{0}};
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    LOCATOR serv_locator = {0};
    ULONG xtv_id = 0;
    STATUS status = ERROR;

    status = ParseBookByTimeDesc(payload, desc_length, &serv_locator, &book_by_time_payload);

    if (OK == status)
    {
        if (CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_MANUAL_RECORD)
        {
            DoManualRecordBooking(&book_by_time_payload.xtv_booking_option,
                &serv_locator, &xtv_id, &reply_data.action_status);

            if (MANUAL_RECORD_FREQUENCY_ONCE ==
                book_by_time_payload.xtv_booking_option.manual_record_option.manual_record_frequency)
            {
                reply_data.data.xtv_prog_id = xtv_id;
            }
            else
            {
                reply_data.data.xtv_signup_id = xtv_id;
                reply_data.is_signup_reply = TRUE;
            }
        }
        else
        {
            reply_data.action_status = SRS_ERR_CODE_ACTION_FAILED;
            status = ERROR;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessManualRecBookingRequest: ",
                "PVR capability is not supported"));
        }
    }
    else
    {
        reply_data.action_status = SRS_ERR_CODE_INVALID_REQUEST;
    }

    reply_data.requested_action_id = SRS_ACTION_BOOK_BY_TIME;
    reply_data.private_data = private_data;
    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessResumeRecordingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    ULONG xtv_booked_prog_id = 0;
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    LOCATOR xtv_event_loc = {0};
#ifdef FEATURE_IP_PDL
    MEDIA_SESSION_HANDLE session_handle = 0;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
#endif

    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    BOOLEAN is_download = FALSE;

    status = ParseResumeBookingDescPayload(payload, desc_length, &xtv_booked_prog_id);

    if (OK == status)
    {
        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = xtv_booked_prog_id;

        xstatus = LPS_API_IsDownloadEvent(&xtv_event_loc, &is_download);
        /* To check fectching property from XCATALOG should not be failed */
        if (XSTATUS_OK != xstatus)
        {
            srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
        }
    }

    if (XSTATUS_OK == xstatus)
    {
        srs_error_code = SRS_STATUS_OK;
        if (is_download)
        {
#ifdef FEATURE_IP_PDL
            GetSessionHandleFromXProgId(xtv_booked_prog_id, &session_handle);
            if (session_handle != INVALID_HANDLE_VALUE)
            {
                /* If operation_option is E_SESSION_START_NOW, then PDL download
                 * will resume immediately based on the VOD setting in the EPG.
                 * Earlier operation_option was E_SESSION_START_IN_TURN, then
                 * asset used to go for queued state and MSP never used to move it
                 * out from Queued state. So changing the option from E_SESSION_START_IN_TURN
                 * to E_SESSION_START_NOW.
                 */
                msp_status = MSP_StartSession(session_handle, E_SESSION_START_NOW);

                if ((MSP_STATUS_ASYNC == msp_status) || (MSP_STATUS_OK == msp_status))
                {
                    status = OK;
                }

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessResumeRecordingRequest: ",
                    "Event download resume status %d ", status));

                if(OK != status)
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessResumeRecordingRequest: ",
                        "resume download failed "));
                    srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
                }
            }
            else
#endif
            {
                srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
            }

        }
        else
        {
            LPS_API_REMOTESRSACTION_ProcessResumeRecording(&xtv_event_loc, &xtv_booked_prog_id,
                &srs_error_code);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessResumeRecordingRequest: ",
        "SRS error status %lu ", srs_error_code));

    /* Updating the status back to SRS module */
    reply_data.action_status = srs_error_code;
    reply_data.private_data = private_data;
    reply_data.requested_action_id = SRS_ACTION_RESUME_RECORDING;
    reply_data.data.xtv_prog_id = xtv_booked_prog_id;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessStopAndSaveRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    SRS_CANCEL_BOOKING_PAYLOAD cancel_cmd_payload = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    LOCATOR xtv_event_loc = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    BOOLEAN is_download = FALSE;
#ifdef FEATURE_IP_PDL
    MEDIA_SESSION_HANDLE session_handle = 0;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
#endif

    status = ParseRemoveBookingDescPayload(payload, desc_length, &cancel_cmd_payload);

    /* Checking the downloadable property, if yes the downloading shall be paused */
    if (OK == status)
    {
        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;

        xstatus = LPS_API_IsDownloadEvent(&xtv_event_loc, &is_download);
        if (XSTATUS_OK != xstatus)
        {
            srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
        }
    }

    if (XSTATUS_OK == xstatus)
    {
        srs_error_code = SRS_STATUS_OK;

        if (is_download)
        {
#ifdef FEATURE_IP_PDL

            GetSessionHandleFromXProgId(xtv_event_loc.loc.xtv_prog_id, &session_handle);
            if (session_handle != INVALID_HANDLE_VALUE)
            {
                msp_status = MSP_StopSession(session_handle);

                if ((MSP_STATUS_ASYNC == msp_status) || (MSP_STATUS_OK == msp_status))
                {
                    status = OK;
                }

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessStopAndSaveRequest: ",
                    "Event download pause status %d ", status));

                if(OK != status)
                {
                    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessStopAndSaveRequest: ",
                        "pause download failed "));

                    srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
                }
            }
#endif
        }
        else
        {
            cancel_cmd_payload.xtv_cancel_option =
                XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER;
            CancelBookingOptions(&cancel_cmd_payload, &srs_error_code);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessStopAndSaveRequest: ",
        "SRS error status %lu ", srs_error_code));

    /* Updating the status back to SRS module */
    reply_data.action_status = srs_error_code;
    reply_data.private_data = private_data;
    reply_data.requested_action_id = SRS_ACTION_STOP_AND_SAVE;
    reply_data.data.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessUnlinkBookingRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    LOCATOR xtv_event_locator = {0};
    SRS_CANCEL_BOOKING_PAYLOAD cancel_cmd_payload = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;

    status = ParseRemoveBookingDescPayload(payload, desc_lengh, &cancel_cmd_payload);

    if (OK == status)
    {
        srs_error_code = SRS_STATUS_OK;
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_locator.loc.xtv_prog_id =
            cancel_cmd_payload.cancel_item.xtv_prog_id;

        if ((XFALSE == LPS_API_IsEventLocked(&xtv_event_locator)))
        {
            xstatus = LPS_API_UnlinkBookingFromSeries(&xtv_event_locator);

            if (XCATALOG_WARN_DIDNT_FIND_BY_ID == xstatus)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessUnlinkBookingRequest: ",
                    "No such event in catalogue "));
                srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
            }
            else if (XSTATUS_OK != xstatus)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessUnlinkBookingRequest: ",
                    " Operation failed "));
                srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
            }
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessUnlinkBookingRequest: ",
            "Operation failed "));
        srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessUnlinkBookingRequest: ",
        "SRS error status %lu", srs_error_code));
    reply_data.data.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;
    reply_data.action_status = srs_error_code;
    reply_data.private_data = private_data;
    reply_data.requested_action_id = SRS_ACTION_UNLINK_BOOKING;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessUnsubscribeSeriesRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    SRS_CANCEL_BOOKING_PAYLOAD cancel_cmd_payload = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;

    STATUS status = ERROR;

    status = ParseRemoveSeriesDescPayload(payload, desc_lengh, &cancel_cmd_payload);
    /* Doing the cancellation based on the request */
    if (OK == status)
    {
        CancelBookingOptions(&cancel_cmd_payload, &srs_error_code);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessUnsubscribeSeriesRequest: ",
            "Parsing Desc. Failed "));
    }

    reply_data.data.xtv_signup_id = cancel_cmd_payload.cancel_item.xsignup_id;
    reply_data.is_signup_reply = TRUE;
    reply_data.action_status = srs_error_code;
    reply_data.private_data = private_data;
    reply_data.requested_action_id = SRS_ACTION_UNSUBSCRIBE_SERIES;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    return status;
}

static STATUS ProcessCancelBookingOptions(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    SRS_CANCEL_BOOKING_PAYLOAD cancel_cmd_payload = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    STATUS status = ERROR;
    BOOLEAN is_update_required = FALSE; /*var. to check if response for CD required or not*/
    LOCATOR xtv_event_loc = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_download = FALSE;

    status = ParseRemoveBookingDescPayload(payload, desc_lengh, &cancel_cmd_payload);
    if (status == OK)
    {
#ifdef FEATURE_IP_PDL
        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;

        xstatus = LPS_API_IsDownloadEvent(&xtv_event_loc, &is_download);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessCancelBookingOptions: ",
            "is_download[%d] xstatus[%d]", is_download, xstatus));
        /* Doing the cancellation based on the request */
        if ((xstatus == XSTATUS_OK) && (is_download == TRUE))
        {
            status = STATUS_NOT_HANDLED;
        }
        else
#endif /*FEATURE_IP_PDL*/
        {
            cancel_cmd_payload.xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE;
            CancelBookingOptions(&cancel_cmd_payload, &srs_error_code);
            is_update_required = TRUE;
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ProcessCancelBookingOptions: ",
            "Parsing Desc. Failed "));
    }

    if (TRUE == is_update_required)
    {
        /* Updating the status back to SRS module */
        reply_data.action_status = srs_error_code;
        reply_data.private_data = private_data;
        reply_data.requested_action_id = SRS_ACTION_REMOVE_BOOKING;
        reply_data.data.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;

        status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ProcessCancelBookingOptions:",
        " status [%d]", status));
    return status;
}

static void BookReviewBufferEvent(_in_ LOCATOR *rb_event_locator,
    _out_ ULONG *srs_error_code, _out_ ULONG *xtv_booked_prog_id)
{
    LOCATOR booked_xtv_event_loc = {0};
    XTV_BOOKING_STATUS booking_state = XTV_BOOKING_STATUS_NONE;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR current_live_locator = {0};
    DVB_SERVICE_INFO serv_info = {0};

    *srs_error_code = SRS_STATUS_OK;

    LPSCONFIG_GetCurrentDecoderServiceLocator(LPSCONFIG_GetPrimaryContextId(),
        &current_live_locator);

    LPSSERVICE_GetDVBServiceInfo(&current_live_locator, &serv_info);
    xstatus = LPS_API_BookReviewBufferEvent(rb_event_locator,
        &serv_info, &booked_xtv_event_loc, &booking_state);

    if (XSTATUS_OK == xstatus)
    {
        *xtv_booked_prog_id = booked_xtv_event_loc.loc.xtv_prog_id;
    }
    else
    {
        *srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " BookReviewBufferEvent: ",
        "booking state %lu ", *srs_error_code));
}

static BOOLEAN IsAnyItemDeletableInSeries(_in_ XSIGNUP_ID xsignup_id, _out_ REMOTE_DELETION_FAILURE_REASON *reason_code)
{
    XSTATUS             xstatus = XSTATUS_ERROR;
    XTV_EVENT_FILTER    xtv_evt_filter = {0};
    XTV_EVENT_LIST      xtv_evt_list = {0};
    LOCATOR             xtv_event_locator = {0};
    USHORT              event_idx = 0;
    XULONG              event_list_size = 0;
    BOOLEAN             can_delete = XFALSE;
    BOOLEAN             playback_status = FALSE;

    xtv_evt_filter.xtv_evt_filter_xfilter_type  = XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL;
    xtv_evt_filter.xtv_evt_filter_xsort_type    = XTV_EVENT_XSORT_TYPE_NONE;
    xtv_evt_filter.xtv_evt_filter_mask          = (XTV_EVENT_FILTER_XFILTER_MASK |
                                                        XTV_EVENT_FILTER_XSORT_MASK);
    xtv_evt_filter.xtv_evt_filter_signup_id     = xsignup_id;

    xstatus = LPS_API_GetActualEventListSize(&xtv_evt_filter, &event_list_size);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " IsAnyItemDeletableInSeries: ",
        "LPS_API_GetActualEventListSize: xstatus: %u event_list_size %d xsignup_id: %d",
        xstatus, event_list_size, xsignup_id));

    *reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    if ((xstatus == XSTATUS_OK) && (event_list_size != 0))
    {
        xtv_evt_list.xtv_event_id_list = (XPROGRAM_ID *)APIMalloc(event_list_size * sizeof(XPROGRAM_ID));
        xtv_evt_list.xtv_event_id_list_size = event_list_size;

        if (NULL != xtv_evt_list.xtv_event_id_list)
        {
            xstatus = LPS_API_GetEventList(&xtv_evt_filter, &xtv_evt_list);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " IsAnyItemDeletableInSeries: ",
                "LPS_API_GetEventList: xstatus: %u xtv_evt_list.xtv_event_id_list_size %d",
                xstatus, xtv_evt_list.xtv_event_id_list_size));

            if ((XSTATUS_OK == xstatus) &&
                (0 < xtv_evt_list.xtv_event_id_list_size))
            {
                xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

                for (event_idx = 0; event_idx < xtv_evt_list.xtv_event_id_list_size; event_idx ++)
                {
                    xtv_event_locator.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[event_idx];
                    if (XTRUE == LPS_API_IsEventLocked(&xtv_event_locator))
                    {
                        *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_LOCKED;
                        can_delete = TRUE;
                        break;
                    }
                    else if ((XSTATUS_OK == LPS_API_GetPlaybackStatus(&xtv_event_locator, &playback_status)) &&
                                                (TRUE == playback_status))
                    {
                        can_delete = TRUE;
                        *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_CURRENTLY_PLAYING;
                        break;
                    }
                }
            }
        }
    }

    if (xtv_evt_list.xtv_event_id_list != NULL)
    {
        APIFree(xtv_evt_list.xtv_event_id_list);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " IsAnyItemDeletableInSeries: ",
        "can_delete %d", can_delete));

    return can_delete;
}

/*
 * If SUPPORT_SRS_EXTENDED_ERROR_CODE is defined,
 * cancel request should support the proper error codes instead of generic error
 */
static XSTATUS DoPreCheckForLockedEventsInSeries(_in_ XSIGNUP_ID xsignup_id,
            _out_ REMOTE_DELETION_FAILURE_REASON *reason_code)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;

    xstatus = LPS_API_XSignupGetPropNumber(
                    xsignup_id,
                    XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                    XTV_PROP_PIN_PROTECTED_MASK, &disk_store_type);

    /*Check whether the Series itself is locked*/
    if (XTV_EVENT_DISK_STORING_TYPE_PERMANENTLY == disk_store_type)
    {
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
        *reason_code = REMOTE_DELETION_FAILURE_REASON_ITEM_LOCKED;
        xstatus = XSTATUS_CANT_DEL;
#else
        *reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;
        xstatus = XSTATUS_ERROR;
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */
    }
    else /*Check whether the episodes of the Series is locked*/
    {
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
        if (TRUE == IsAnyItemDeletableInSeries(xsignup_id, reason_code))
        {
            xstatus = XSTATUS_CANT_DEL;
        }
        else
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */
        {
            *reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;
            xstatus = XSTATUS_OK;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoPreCheckForLockedEventsInSeries: ",
        "xstatus %u disk_store_type %d reason_code %d", xstatus, disk_store_type, *reason_code));

    return xstatus;
}

static void CancelBookingOptions(_in_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload,
   _out_ ULONG *srs_cancelling_status)
{
    LOCATOR xtv_event_locator = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    *srs_cancelling_status = SRS_STATUS_OK;
    if ((TRUE == cancel_cmd_payload->is_signup_item)
         && ((XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE == cancel_cmd_payload->xtv_cancel_option)
         || (XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED == cancel_cmd_payload->xtv_cancel_option)
         || (XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP == cancel_cmd_payload->xtv_cancel_option)
         || (XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE == cancel_cmd_payload->xtv_cancel_option)))
    {
        xstatus = DoPreCheckForLockedEventsInSeries(cancel_cmd_payload->cancel_item.xsignup_id,
                        &reason_code);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " CancelBookingOptions: ",
            "DoPreCheckForLockedEventsInSeries xstatus=%u reason_code=%d",
                        xstatus, reason_code));

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPS_API_XSeriesDeleteSeries(cancel_cmd_payload->cancel_item.xsignup_id,
                        cancel_cmd_payload->xtv_cancel_option);
        }
    }
    else
    {
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_locator.loc.xtv_prog_id = cancel_cmd_payload->cancel_item.xtv_prog_id;

        xstatus = REMOTEBOOKHELPER_CancelBooking(&xtv_event_locator,
                          cancel_cmd_payload->xtv_cancel_option,
                          &reason_code);
    }

    LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes(xstatus, reason_code, srs_cancelling_status);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " CancelBookingOptions: ",
        "cancel booking state %lu reason_code=%d", *srs_cancelling_status, reason_code));
}

static void DoManualRecordBooking(_in_ XTV_EVENT_BOOKING_OPTION * xtv_booking_option,
    _in_ LOCATOR * service_locator, _out_ ULONG *xtv_id, _out_ ULONG *srs_error_code)
{
    XTV_BOOKING_STATUS booking_state = XTV_BOOKING_STATUS_NONE;
    LOCATOR xtv_event_loc;
    XTV_COLLECTION_INFO xtv_collection_info;
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL      is_commit_done = XFALSE;
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};

    *srs_error_code = SRS_STATUS_OK;

    xtv_booking_option->event_booking_priority =
        CLIENT_GetUserExplicitEventBookingPriority();

    xtv_booking_option->event_disk_partition_type = XQUOTA_ID_USER;
    xtv_booking_option->event_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoManualRecordBooking: ",
        "booking on frequency %d", xtv_booking_option->manual_record_option.manual_record_frequency));

    if (MANUAL_RECORD_FREQUENCY_ONCE == xtv_booking_option->manual_record_option.manual_record_frequency)
    {
        bookable_event.event_loc = *service_locator;
        /* record_replay_info will not be assigned in this as it is not required
         * for booking */
        LPSSERVICE_GetDVBServiceInfo(service_locator, &bookable_event.service_info);
        bookable_event.ext_service_info.title = srv_title;
        bookable_event.ext_service_info.title_length = MAX_DVB_TITLE;
        LPSSERVICE_GetDVBServiceExtendedInfo(service_locator, &bookable_event.ext_service_info);

        xstatus = LPS_API_ManrecBookOnceManualRecord(&bookable_event,
            xtv_booking_option, &xtv_event_loc, &booking_state);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoManualRecordBooking: ",
            "XTV Once booking status %d ", xstatus));
        *xtv_id = xtv_event_loc.loc.xtv_prog_id;

        if(XSTATUS_OK == xstatus)
        {
            xstatus = LPS_API_CommitBookedEvent(xtv_booking_option->event_booking_type,
                booking_state, &xtv_event_loc, XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
                &is_commit_done, XTV_BOOKING_TYPE_UNKNOWN);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoManualRecordBooking: ",
                "XTV Commit Once booking return status %d ", xstatus));
        }
    }
    else
    {
        /* Assigning '0' meant to unlimit the expiry date of booking */
        /* xtv_booking_option->manual_record_option.manual_record_end_time = 0; */
        xstatus = LPS_API_ManrecBookRecurranceManualRecord(
            service_locator, xtv_booking_option, &booking_state, &xtv_collection_info);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoManualRecordBooking: ",
            "XTV Recurrence booking status %d ", xstatus));

        *xtv_id = xtv_collection_info.signup_id;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DoManualRecordBooking: ",
        "booking state %d ", booking_state));

    if (XSTATUS_OK != xstatus)
    {
        MapManualBookingStatusToSRSErrorCode(booking_state, srs_error_code);
    }
}

static STATUS ParseBookByScheduleDesc( _in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ LOCATOR *evt_locator, _out_ XTV_BOOKING_TYPE *booking_type)
{
    BOOKING_TYPE srs_book_type = BOOK_FOR_RECORD;
    STATUS status = OK;
    UBYTE *bufdata = NULL;
    UBYTE byteData  = 0;

    /* "Book By Schedule Desc - Syntax"
     * The descriptor will be in uimsbf format.
     *
     * Action ID        - [2 Bytes]
     * desc_length      - [2 Bytes]
     * Private Data     - [4 Bytes]
     * Event ID         - [2 Bytes]
     * Service_id       - [2 Bytes]
     * Transport_id     - [2 Bytes]
     * Orig_network_id  - [2 Bytes]
     * booking type     - [2 bit] {'0'- for reminder;'1'- for record}
     * reserved         - [6 bits]
     */

    bufdata = srs_desc;
    /*Skip ActionID, desc_length and private_data parsing as it already done */
    if (SRS_BOOKBY_SCHDULE_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseBookByScheduleDesc: ",
            "Invalid Payload "));
        status = ERROR;
    }
    else
    {
        evt_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;

        /*Assign EventID*/
        GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.event_id, bufdata);
        /*Assign ServiceID*/
        GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.service_id, bufdata);
        /*Assign TransportStreamID*/
        GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.transport_stream_id, bufdata);
        /*Assign Orig_net_id*/
        GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.original_network_id, bufdata);
        /*Assign byteData*/
        GET_UBYTE_FROM_PAYLOAD(byteData, bufdata);
        srs_book_type = ((byteData & BOOKBY_SCHDULE_DESC_BOOKTYPE_MASK) >>
            (BITS_PER_UBYTE - BOOKING_TYPE_PAYLOAD_SIZE));

        if (BOOK_FOR_RECORD == srs_book_type)
        {
#if defined(SRS_HANDLE_SERVER_SIDE_CONFLICTS)

            /***************************************************************************************************
                In case of MRDVR Booking from Client, Multiple clients can have same booking server.
                If clients book multiple events starting at same time it will result in conflicts being shown
                at server side. This is not expected to happen.
                An event booked as remote booking will have lowest priority & conflicts will not be shown.
            ***************************************************************************************************/

            *booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;

#else   /* SRS_HANDLE_SERVER_SIDE_CONFLICTS */

            *booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;

#endif  /* SRS_HANDLE_SERVER_SIDE_CONFLICTS */
        }
        else if (BOOK_FOR_REMINDER == srs_book_type)
        {
            *booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
        }
        else
        {
            status = ERROR;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseBookByScheduleDesc: ",
            "Payload [eventID %d] [ServiceID %d] [TsID %d] [OnId %d] [SRS Bookingype %d]",
            evt_locator->loc.evt_ref.event_id, evt_locator->loc.evt_ref.service_id,
            evt_locator->loc.evt_ref.transport_stream_id,
            evt_locator->loc.evt_ref.original_network_id, srs_book_type));
    }

    return status;
}

static STATUS ParseSeriesBookingDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ SRS_SERIES_BOOKING_PAYLOAD *cmd_payload)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;

    /* "Book By SeriedID Desc - Syntax"
     * The descriptor will be in uimsbf format.
     * Existing booked event to be converted to series
     *
     * Action ID                    - [2 Bytes]
     * desc_length                  - [2 Bytes]
     * Private Data                 - [4 Bytes]
     * SeriesID                     - [4 Bytes]
     * Booking_id                   - [4 Bytes]
     * Max num recordings           - [4 Bytes]
     * Active Period start time     - [4 Bytes]
     * Active Period end time       - [4 Bytes]
     */

    bufdata = srs_desc;
    if (SRS_BOOKBY_SERIESID_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseSeriesBookingDesc: ",
            "Invalid Payload "));
        status = ERROR;
    }
    else
    {
        /* Assign Seried ID */
        GET_ULONG_FROM_BE_PAYLOAD(cmd_payload->series_id, bufdata);
        /* Assign XTV Program ID */
        GET_ULONG_FROM_BE_PAYLOAD(cmd_payload->xtv_prog_id, bufdata);
        /* Assign Maximm number of recordings */
        GET_ULONG_FROM_BE_PAYLOAD(cmd_payload->max_num_of_recs, bufdata);
        /* Assign start time of recording */
        GET_ULONG_FROM_BE_PAYLOAD(cmd_payload->active_period_start_time, bufdata);
        /* Assign end time of recording */
        GET_ULONG_FROM_BE_PAYLOAD(cmd_payload->active_period_end_time, bufdata);
    }

    return status;
}

static STATUS ParseBookReviewBufferDesc(_in_ UBYTE *srs_desc,
      _in_ USHORT desc_length, _out_ LOCATOR *event_locator)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;

    /* "Book ReviewBuffer Desc - Syntax"
     * The descriptor will be in uimsbf format.
     *
     * Action ID            - [2 Bytes]
     * desc_length          - [2 Bytes]
     * Private Data         - [4 Bytes]
     * event_id             - [2 Bytes]
     * service_id           - [2 Bytes]
     * transport_stream_id  - [2 Bytes]
     * original_network_id  - [2 Bytes]
     */

    bufdata = srs_desc;
    if (SRS_BOOKBY_RB_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseBookReviewBufferDesc: ",
            "Invalid Payload "));
        status = ERROR;
    }
    else
    {
        event_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
        /* Assign ReviewBuffer event id */
        GET_USHORT_FROM_BE_PAYLOAD(event_locator->loc.evt_ref.event_id, bufdata);
        GET_USHORT_FROM_BE_PAYLOAD(event_locator->loc.evt_ref.service_id, bufdata);
        GET_USHORT_FROM_BE_PAYLOAD(event_locator->loc.evt_ref.transport_stream_id, bufdata);
        GET_USHORT_FROM_BE_PAYLOAD(event_locator->loc.evt_ref.original_network_id, bufdata);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseBookReviewBufferDesc: ",
            "Payload [eventID %u] [ServiceID %u] [TsID %u] [OnId %u] ",
                  event_locator->loc.evt_ref.event_id,
                  event_locator->loc.evt_ref.service_id,
                  event_locator->loc.evt_ref.transport_stream_id,
                  event_locator->loc.evt_ref.original_network_id));
    }

    return status;
}

static STATUS ParseBookByTimeDesc(_in_ UBYTE *srs_desc, _in_ USHORT desc_length,
    _out_ LOCATOR *serv_loc, _out_ SRS_BOOKBY_TIME_PAYLOAD *book_by_time_payload)
{
    XTV_EVENT_BOOKING_OPTION *xtv_booking_option = NULL;
    UBYTE *bufdata = NULL;
    ULONG start_time = 0;
    ULONG duration = 0;
    STATUS status = OK;
    UBYTE srs_booking_type = 0;
    UBYTE srs_man_rec_freq = 0;
    UBYTE byteData = 0;


    xtv_booking_option = &book_by_time_payload->xtv_booking_option;

    /* "Book By Time Desc - Syntax"
     * The descriptor will be in uimsbf format.
     * This descriptor fields yet to be finalized
     *
     * Action ID        - [2 Bytes - SRS_ACTION_BOOKING_BY_TIME]
     * desc_length      - [2 Bytes]
     * Private Data    - [4 Bytes]
     * ServiceID        - [2 Bytes]
     * Transport_id     - [2 Bytes]
     * Orig_network_id  - [2 Bytes]
     * Booking_type     - [2 bits]
     * Reserved         - [2 bits]
     * Booking Freq.    - [4 bits]
     * Days             - [1 byte]
     * ansi_Date_Time   - [4 Bytes]
     * Duration         - [4 Bytes]
     * Max recording    - [1 Byte]
     * Active period start time  - [1 Byte]
     * Active period end time    - [1 Byte]
     * TitleLength      - [1 Byte]
     * Title            - [x Bytes]
     */

    /*Skip ActionID, desc_length and private_data parsing as it already done */
    bufdata = srs_desc;
    if (SRS_BOOKBY_TIME_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseBookByTimeDesc: ",
            " Invalid Payload "));
        status = ERROR;
    }
    else
    {
        serv_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;

        /* Assign ServiceID */
        GET_USHORT_FROM_BE_PAYLOAD(serv_loc->loc.evt_ref.service_id, bufdata);
        /* Assign TS ID */
        GET_USHORT_FROM_BE_PAYLOAD(serv_loc->loc.evt_ref.transport_stream_id, bufdata);
        /* Assign ONID */
        GET_USHORT_FROM_BE_PAYLOAD(serv_loc->loc.evt_ref.original_network_id, bufdata);
        /*Assign byteData*/
        GET_UBYTE_FROM_PAYLOAD(byteData, bufdata);

        /* Assign booking type can be reminder/record */
        srs_booking_type = ((byteData & BOOKBY_SCHDULE_DESC_BOOKTYPE_MASK) >>
                                (BITS_PER_UBYTE - BOOKING_TYPE_PAYLOAD_SIZE));

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseBookByTimeDesc: ",
            "Payload [ServiceID %u] [TsID %u] [OnId %u] booking Type [%d] ",
                  serv_loc->loc.evt_ref.service_id,
                  serv_loc->loc.evt_ref.transport_stream_id,
                  serv_loc->loc.evt_ref.original_network_id,
                  srs_booking_type));

        /* To check Manual Booking done only for recording */
        if (srs_booking_type)
        {
            xtv_booking_option->event_booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
            srs_man_rec_freq = (byteData & BOOKBY_TIME_DESC_BOOKFREQ_MASK);

            MapManualRecFreqSRSToXTV(srs_man_rec_freq,
                (MANUAL_RECORD_FREQUENCY *)&xtv_booking_option->manual_record_option.manual_record_frequency);

            GET_UBYTE_FROM_PAYLOAD(byteData, bufdata);

            xtv_booking_option->manual_record_option.manual_record_select_days =
                MAP_SRS_DAY_TO_ENG(byteData);

            GET_ULONG_FROM_BE_PAYLOAD(start_time, bufdata);
            xtv_booking_option->manual_record_option.manual_record_start_time = start_time;

            GET_ULONG_FROM_BE_PAYLOAD(duration, bufdata);
            xtv_booking_option->manual_record_option.manual_record_duration = duration;

            GET_ULONG_FROM_BE_PAYLOAD(
                xtv_booking_option->manual_record_option.number_of_recordings_on_disk, bufdata);

            GET_ULONG_FROM_BE_PAYLOAD(
                book_by_time_payload->active_period_start_time, bufdata);

            GET_ULONG_FROM_BE_PAYLOAD(
                xtv_booking_option->manual_record_option.manual_record_end_time, bufdata);

            /*Assign Title length*/
            GET_UBYTE_FROM_PAYLOAD(byteData, bufdata);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseBookByTimeDesc: ",
                "Start time[%ld] Duration_ms[%ld] srs_RecFreq[%d]", start_time, duration,
                srs_man_rec_freq));

            if (byteData > EPGE_NV_MAX_EVENT_NAME_SIZE)
            {
                byteData = EPGE_NV_MAX_EVENT_NAME_SIZE;
            }

            strncpy((char *)xtv_booking_option->manual_record_option.manual_record_title,
                        (const char *)bufdata, byteData);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseBookByTimeDesc: ",
                "Unsupported request "));
            status = ERROR;
        }
    }

     return status;
}

static STATUS ParseResumeBookingDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ ULONG* booked_prog_id)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;

    /* The syntax of Resume booking descriptor
     * Action ID            - [2 Bytes ]
     * desc_length          - [2 Bytes]
     * private_data          - [4 Bytes]
     * XTV Booked progID    - [4 Bytes]
     */

    bufdata = srs_desc_payload;
    if (SRS_RESUME_BOOKING_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseResumeBookingDescPayload: ",
            "Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* Assign Booked event ID */
        GET_ULONG_FROM_BE_PAYLOAD(*booked_prog_id, bufdata);
    }

    return status;
}

static STATUS ParseRemoveBookingDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;

    /* The syntax of RemoveBooking/UnlinkBooking/StopRecording descriptors
     * Action ID            - [2 Bytes ]
     * desc_length          - [2 Bytes]
     * private_data         - [4 Bytes]
     * XTV Booked progID    - [4 Bytes]
     */

    bufdata = srs_desc_payload;
    if (SRS_CANCEL_BOOKING_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseRemoveBookingDescPayload: ",
            "Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* Assign Booked event ID */
        GET_ULONG_FROM_BE_PAYLOAD(cancel_cmd_payload->cancel_item.xtv_prog_id, bufdata);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseRemoveBookingDescPayload: ",
        "XTB id to be cancelled [%ld]", cancel_cmd_payload->cancel_item.xtv_prog_id));

    return status;
}

static STATUS ParseRemoveBookingDescPayloadExGetNumBookings(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ USHORT *num_bookings)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;
    UBYTE booking_id_index = 0;

    /* The syntax of RemoveBookingEx
     * Action ID                     - [2 Bytes]
     * desc_length                   - [2 Bytes]
     * private_data                  - [4 Bytes]
     * Num of XTV Booked ProgID      - [2 Bytes]
     * List of XTV Booked progIDs    - [Num * 4 Bytes]
     */

    bufdata = srs_desc_payload;
    if (SRS_CANCEL_BOOKING_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseRemoveBookingDescPayloadExGetNumBookings: ",
            "Invalid Payload "));
        status = ERROR;
    }
    if (OK == status)
    {
         /*Assign num prog length*/
        GET_USHORT_FROM_BE_PAYLOAD(*num_bookings, bufdata);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ParseRemoveBookingDescPayloadExGetNumBookings: ",
        "number of bookings to be cancelled [%d]", (*num_bookings)));
    return status;
}

static STATUS ParseRemoveBookingDescPayloadExGetBookings(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _in_ USHORT num_bookings, _out_ ULONG **xtv_prog_list)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;
    USHORT actual_num_bookings = 0;
    UBYTE booking_id_index = 0;

    /* The syntax of RemoveBookingEx
     * Action ID                     - [2 Bytes]
     * desc_length                   - [2 Bytes]
     * private_data                  - [4 Bytes]
     * Num of XTV Booked ProgID      - [2 Bytes]
     * List of XTV Booked progIDs    - [Num * 4 Bytes]
     */

    bufdata = srs_desc_payload;
    if (SRS_CANCEL_BOOKING_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseRemoveBookingDescPayloadExGetBookings: ",
            "Invalid Payload "));
        status = ERROR;
    }
    if (OK == status)
    {
         /*Assign num prog length*/
        GET_USHORT_FROM_BE_PAYLOAD(actual_num_bookings, bufdata);
        if (num_bookings <= actual_num_bookings)
        {
            for (booking_id_index = 0; booking_id_index < num_bookings; booking_id_index++)
            {
                GET_ULONG_FROM_BE_PAYLOAD((*xtv_prog_list)[booking_id_index], bufdata);
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseRemoveBookingDescPayloadExGetBookings: ",
                "num_bookings[%d] received more than actual[%d]", num_bookings, actual_num_bookings));
            status = ERROR;
        }
    }

    return status;
}

static void MapXTVEventCancelOptionFromSRSCancelOption(
                                SRS_CANCEL_OPTION       srs_cancel_option,
                                XTV_EVENT_CANCEL_OPTION *xtv_cancel_option)
{
    switch (srs_cancel_option)
    {
        case SRS_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
        {
            *xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED;
        }
            break;
        case SRS_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP:
        {
            *xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP;
        }
            break;
        case SRS_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
        {
            *xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE;
        }
            break;
        case SRS_CANCEL_OPTION_DELETE_ALL_EPISODE:
        default:
        {
            /* Added Delete all episode as default to make sure legacy option working */
            *xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE;
        }
            break;
    }
}

static STATUS ParseRemoveSeriesDescPayload(_in_ UBYTE *srs_desc_payload,
    _in_ USHORT desc_length, _out_ SRS_CANCEL_BOOKING_PAYLOAD *cancel_cmd_payload)
{
    STATUS status = OK;
    UBYTE *bufdata = NULL;
    UBYTE cancel_option = 0;
    /* "Unsubscribe Series desc. - Syntax"
     * Action ID        - [2 Bytes ]
     * desc_length      - [2 Bytes]
     * private_data     - [4 Bytes]
     * XTV signupID     - [4 Bytes]
     * Cancel option    - [1 Byte]
     */

    bufdata = srs_desc_payload;
    if (SRS_CANCEL_BOOKING_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseRemoveSeriesDescPayload: ",
            "Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* Assign XTV signupID */
        GET_ULONG_FROM_BE_PAYLOAD(cancel_cmd_payload->cancel_item.xsignup_id, bufdata);
        GET_UBYTE_FROM_PAYLOAD(cancel_option, bufdata);

        cancel_cmd_payload->is_signup_item = TRUE;
        MapXTVEventCancelOptionFromSRSCancelOption((SRS_CANCEL_OPTION)cancel_option,
                                                    &cancel_cmd_payload->xtv_cancel_option);
    }
    return status;
}

static void MapRemoteBookingStatusToSRSErrorCodes
    (_in_ REMOTE_BOOKING_STATUS booking_state, _out_ ULONG *error_code)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapRemoteBookingStatusToSRSErrorCodes: ",
        "remote booking state: %u ", booking_state));

    if (NULL != error_code)
    {
        switch (booking_state)
        {
            case REMOTE_BOOKING_STATUS_OK:
            case REMOTE_BOOKING_STATUS_EVENT_ALREADY_BOOKED:
            {
                *error_code = SRS_STATUS_OK;
            }
            break;

            case REMOTE_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT:
            {
                *error_code = SRS_ERR_CODE_MAX_SIGNUPS_REACHED;
            }
            break;

            case REMOTE_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT:
            {
                *error_code = SRS_ERR_CODE_MAX_BOOKINGS_REACHED;
            }
            break;

            case REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND:
            {
                *error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
            }
            break;

            case REMOTE_BOOKING_STATUS_INVALID_REQUEST:
            {
                *error_code = SRS_ERR_CODE_INVALID_REQUEST;
            }
            break;

            case REMOTE_BOOKING_STATUS_CONFLICT_EXIST:
            {
                *error_code = SRS_ERR_CODE_CONFLICT_EXISTS;
            }
            break;

            case REMOTE_BOOKING_STATUS_IPPV_REC_NOT_ALLOWED:
            {
                *error_code = SRS_ERR_IPPV_PURCHASE_NOT_ALLOWED;
            }
            break;

            case REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED:
            {
                *error_code = SRS_ERR_CODE_INVALID_SUBSCRIPTION;
            }
            break;

            case REMOTE_BOOKING_STATUS_DISK_FULL:
            {
                *error_code = SRS_ERR_CODE_DISK_FULL;
            }
            break;

            case REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED:   /* No break*/
            case REMOTE_BOOKING_STATUS_CARD_NOT_PAIRED:     /* No break*/
            case REMOTE_BOOKING_STATUS_PPV_NOT_ALLOWED:     /* No break*/
            case REMOTE_BOOKING_STATUS_SERVICE_NOTINVIEW:   /* No break*/
            case REMOTE_BOOKING_STATUS_INVALID_SERIESID:    /* No break*/
            case REMOTE_BOOKING_STATUS_COMMIT_FAILED:       /* No break*/
            case REMOTE_BOOKING_STATUS_UNKNOWN_ERROR:       /* No break*/
            case REMOTE_BOOKING_STATUS_DEVICE_NOT_ALLOWED:  /* No break*/
            /* The error code has to be handled when PIN entry for SRS taken up */
            case REMOTE_BOOKING_STATUS_PIN_ENTRY_REQUIRED:  /* No break*/
            default:
            {
                *error_code = SRS_ERR_CODE_BOOKING_FAILED;
            }
            break;
        }
    }
}

void LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes( _in_ XSTATUS xstatus,
    _in_ REMOTE_DELETION_FAILURE_REASON reason_code, _out_ ULONG *srs_error_code)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes: ",
        "reason_code: %d Xstate: %u ", reason_code, xstatus));

    switch (xstatus)
    {
        case XSTATUS_OK:
        case XSTATUS_ASYNCHRONOUS:
        {
            *srs_error_code = SRS_STATUS_OK;
        }
        break;

        case W_XSIGNUP_NO_ITEM:
        {
            *srs_error_code = SRS_ERR_CODE_NO_SUCH_SIGNUP;
        }
        break;

        case XCATALOG_WARN_DIDNT_FIND_BY_ID:
        {
            *srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
        }
        break;

        case XSTATUS_CANT_DEL: /* No break */
        {
            switch(reason_code)
            {
/*
 * The current behaviour is even though item is locked or
 * currently playing the error code returned is SRS_ERR_CODE_ACTION_FAILED.
 * However for DBS project, the proper error code should be returned.
 */
#ifdef SUPPORT_SRS_EXTENDED_ERROR_CODE
                case REMOTE_DELETION_FAILURE_REASON_ITEM_LOCKED:
                {
                    *srs_error_code = SRS_ERR_CODE_ITEM_OBJECT_RESTRICTED;
                }
                break;

                case REMOTE_DELETION_FAILURE_REASON_ITEM_CURRENTLY_PLAYING:
                {
                    *srs_error_code = SRS_ERR_CODE_ITEM_CURRENTLY_PLAYING;
                }
                break;

                case REMOTE_DELETION_FAILURE_REASON_ITEM_NOT_ALLOWED: /* No Break */
                case REMOTE_DELETION_FAILURE_REASON_NONE: /* No Break */
#endif /* SUPPORT_SRS_EXTENDED_ERROR_CODE */
                default:
                {
                    *srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
                }
                break;
            }
        }
        break;

        default:
        {
             *srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
        }
        break;
    }
}

/* This API shall be called only when TBR booking failed to map XTV error codes
 * to SRS error codes
 */
static void MapManualBookingStatusToSRSErrorCode(
    _in_ XTV_BOOKING_STATUS booking_state, _out_ ULONG *srs_error_code)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapManualBookingStatusToSRSErrorCode: ",
        "xtv booking_state: %u ", booking_state));

    switch (booking_state)
    {
        case XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT:
        {
            *srs_error_code = SRS_ERR_CODE_MAX_BOOKINGS_REACHED;
        }
        break;

        case XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT:
        {
            *srs_error_code = SRS_ERR_CODE_MAX_SIGNUPS_REACHED;
        }
        break;

        case XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED:
        {
            *srs_error_code = SRS_STATUS_OK;
        }
        break;

        default:
        {
            *srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
        }
        break;
    }
}

void LPS_API_REMOTESRSACTION_MapManualRecFreqXTVToSRS(
    _in_ MANUAL_RECORD_FREQUENCY man_rec_freq, _out_ BOOKING_FREQUENCY *srs_type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " LPS_API_REMOTESRSACTION_MapManualRecFreqXTVToSRS:",
            " xtv booking frequency: %u ", man_rec_freq));

    switch (man_rec_freq)
    {
        case MANUAL_RECORD_FREQUENCY_DAILY:
        {
            *srs_type = BOOKING_FREQ_DAILY;
        }
        break;

        case MANUAL_RECORD_FREQUENCY_ONCE:
        {
            *srs_type = BOOKING_FREQ_ONCE;
        }
        break;

        case MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY:
        {
            *srs_type = BOOKING_FREQ_MON_FRI;
        }
        break;

        case MANUAL_RECORD_FREQUENCY_SUNDAY_TO_THURSDAY:
        {
            *srs_type = BOOKING_FREQ_SUN_THU;
        }
        break;

        case MANUAL_RECORD_FREQUENCY_WEEKEND:
        {
            *srs_type = BOOKING_FREQ_SAT_SUN;
        }
        break;

        case MANUAL_RECORD_FREQUENCY_WEEKLY:
        {
            *srs_type = BOOKING_FREQ_WEEKLY;
        }
        break;

        default:
        {
            *srs_type = BOOKING_FREQ_INVALID;
        }
        break;
    }
}

static void MapManualRecFreqSRSToXTV(
    _in_ BOOKING_FREQUENCY srs_type, _out_ MANUAL_RECORD_FREQUENCY *man_rec_freq)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapManualRecFreqSRSToXTV: ",
        "srs booking frequency: %u ", srs_type));

    switch (srs_type)
    {
        case BOOKING_FREQ_DAILY:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_DAILY;
        }
        break;

        case BOOKING_FREQ_ONCE:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_ONCE;
        }
        break;

        case BOOKING_FREQ_MON_FRI:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY;
        }
        break;

        case BOOKING_FREQ_SUN_THU:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_SUNDAY_TO_THURSDAY;
        }
        break;

        case BOOKING_FREQ_SAT_SUN:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_WEEKEND;
        }
        break;

        case BOOKING_FREQ_WEEKLY:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_WEEKLY;
        }
        break;

        default:
        {
            *man_rec_freq = MANUAL_RECORD_FREQUENCY_SELECT_DAYS + 1;
        }
        break;
    }
}

static void DumpReplyBuffer(_in_ UBYTE* byte_array, _in_ UBYTE* desc_len_ref)
{
#ifdef _DEBUG
    USHORT desc_len = 0;

    desc_len_ref -= 2;
    GET_USHORT_FROM_BE_PAYLOAD(desc_len, desc_len_ref);
    DumpBuffer(byte_array, (desc_len + 4));
#endif /* _DEBUG */
}

static void DumpBuffer(_in_ UBYTE* byte_array, _in_ USHORT arr_size)
{
#ifdef _DEBUG
    USHORT loop_count = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " DumpBuffer ", "from LPS SRS Handler \n"));

    if (NULL != byte_array)
    {
        for (;loop_count < arr_size; loop_count++)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "", " 0x%x ",
                byte_array[loop_count]));
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "", "\n"));
    }
#endif /* _DEBUG */
}

void LPS_API_REMOTESRSACTION_MapXTVColectionTypeToSRSSignupType(
    _in_ XTV_COLLECTION_TYPE collection_type, _out_ SIGNUP_TYPE *srs_signup_type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTESRSACTION_MapXTVColectionTypeToSRSSignupType: ",
                     "xtv collection_type: %u ", collection_type));

    switch (collection_type)
    {
        case XTV_COLLECTION_TYPE_XPUSH:
        {
            *srs_signup_type = SIGNUP_TYPE_PUSH;
        }
        break;

        case XTV_COLLECTION_TYPE_SERIES:
        {
            *srs_signup_type = SIGNUP_TYPE_SERIES;
        }
        break;

        case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
        {
            *srs_signup_type = SIGNUP_TYPE_TBR;
        }
        break;

        default:
        {
            *srs_signup_type = SIGNUP_TYPE_ALL;
        }
        break;
    }
}

static STATUS NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action, _in_ SIGNUP_TYPE srs_signup_type)
{
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    STATUS status = ERROR;
    UBYTE notification_desc[SRS_NOTIFICATION_DESC_SZ] = {0};

     /* "Notify Descriptors format - Syntax"
     * The descriptor will be in uimsbf format.
     *
     * Action ID        - [2 Bytes]
     * desc_length      - [2 Bytes]
     * num of signups   - [2 Bytes]
     * Signupid         - [4 Bytes]
     * type             - [1 Bytes]
     */
    buf_data = notification_desc;
    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, signup_action);
    desc_length = buf_data;

    /* Incremented by 2 as value of desc length assigned at last */
    buf_data += sizeof(USHORT);

    /* Assigning Num of signups notified in this desc.
     * But currently, Engine receives signup notifications only for
     * single signup id and not for group of ids
     */
    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, 1);
    APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_id);

    if (SRS_NOTIFY_SIGNUPS_ADDED == signup_action)
    {
        APPEND_UBYTE_TO_PAYLOAD(buf_data, srs_signup_type);
    }

    /* Assigning desc length */
    APPEND_USHORT_TO_BE_PAYLOAD(desc_length,
        ((buf_data - notification_desc) - sizeof(ULONG)));

    DumpReplyBuffer(notification_desc, desc_length);

    status = APIUmsSrsNotify(notification_desc);

    return status;
}

STATUS LPS_API_REMOTESRSACTION_NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action_done, _in_ XTV_COLLECTION_TYPE collection_type)
{
    SIGNUP_TYPE srs_signup_type = SIGNUP_TYPE_ALL;
    STATUS status = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTESRSACTION_NotifySignupActions", "Entry"));

    LPS_MSG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
             "LPS_API_REMOTESRSACTION_NotifySignupActions",
             "SignupID [%ld] action_done [%d]", signup_id, signup_action_done));

    LPS_API_REMOTESRSACTION_MapXTVColectionTypeToSRSSignupType(
                                collection_type, &srs_signup_type);

    status = NotifySignupActions(signup_id, signup_action_done, srs_signup_type);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
                   "LPS_API_REMOTESRSACTION_NotifySignupActions", "Exit"));

    return status;
}

#ifdef FEATURE_IP_PDL
static void GetSessionHandleFromXProgId(_in_ XPROGRAM_ID xprog_id,
                                        _out_ MEDIA_SESSION_HANDLE *media_session_handle)
{
    MEDIA_SESSION_QUERY_INFO media_session_query = {0};

    media_session_query.query_type = E_QUERY_BY_XPROGRAM_ID;
    media_session_query.type.prog_id = xprog_id;
    MSP_FindSession(media_session_query, media_session_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "GetSessionHandleFromXProgId",
                " media_session_handle[%lu]", *media_session_handle));
}
#endif

#endif /* FEATURE_UPNP_MEDIASERVER */

