/*****************************************************************************
 *  Copyright (c) 2013  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_param_util.c
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent param mapping (LPS to PPM and vice versa)
 *                        implementation.
 *
 ******************************************************************************/
#include <stdbool.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* cmcf includes */
#include "diag_log.h"
/* General includes */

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
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#define MW_CORE
/* MSP Headers */
#include "mspif.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"

/* PPM API includes */
#include "apippm.h"

/* PPM internal includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_log.h"

typedef struct _PPM_LA_XTV_BOOKING_MAP {
    PPM_API_BOOKING_TYPE            booking_type;
    PPM_API_BOOKING_RECURRENCE      recurrence;
    PPM_API_BOOKING_STRATEGY        strategy;
    XTV_BOOKING_TYPE                xtv_booking_type;
} PPM_LA_XTV_BOOKING_MAP;

static const PPM_LA_XTV_BOOKING_MAP xtv_booking_map[] = {
    /* Reminder booking */
    {PPM_API_BOOKING_TYPE_REMIND, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, XTV_BOOKING_TYPE_SCHEDULE_REMIND},
    /* Schedule record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, XTV_BOOKING_TYPE_SCHEDULE_RECORD},
    /* Series record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, XTV_BOOKING_TYPE_SERIES},
    /* TBR Record - Once*/
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_TIMEBASE, XTV_BOOKING_TYPE_MANUAL_RECORD},
    /* TBR record - Multiple */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_TIMEBASE, XTV_BOOKING_TYPE_MANUAL_RECORD},
#ifdef FEATURE_IP_PDL
    /* IPEvent Booking */
    {PPM_API_BOOKING_TYPE_DOWNLOAD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_ON_DEMAND, XTV_BOOKING_TYPE_CONTENT_DOWNLOAD},
#endif
#ifdef ENABLE_SYNC_AND_GO
    /* Transcode booking */
    {PPM_API_BOOKING_TYPE_TRANSCODE, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_ON_DEMAND, XTV_BOOKING_TYPE_TRANSCODE},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    {PPM_API_BOOKING_TYPE_TRANSCODE, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, XTV_BOOKING_TYPE_SERIES_TRANSCODE}
#endif
#endif

};

static void getBookingTypeForUpdateRequest(PPM_INT_PARAMS *int_params,PPM_ADD_REQUEST_PARAMS *add_param);


/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMRecordNotificationType
******************************************************************************/
/*!
*  \brief         Maps XTV record type to PPM reminder type
*
*  \param[in]     reminder_type - XTV record type
*
*  \return        PPM_API_RECORD_NOTIFICATION_TYPE - PPM record type
******************************************************************************/
PPM_API_RECORD_NOTIFICATION_TYPE PPM_LA_MAP2_PPMRecordNotificationType(
                                XULONG                          record_type)
{
    PPM_API_RECORD_NOTIFICATION_TYPE ppm_record_type =
        PPM_API_RECORD_NOTIFICATION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMRecordNotificationType"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_PARAMS(("XTV record_type = %d", (uint32_t) record_type));

    switch (record_type)
    {
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
        ppm_record_type = PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED;
        break;
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
        ppm_record_type = PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED;
        break;
    case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
        ppm_record_type = PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED;
        break;
    default:
        PPM_LOG_ERROR(("INVALID record_type"));
        break;
    }

    PPM_LOG_RETURN(("ppm_record_type = %d", ppm_record_type));
    return ppm_record_type;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMRecordReasonType
******************************************************************************/
/*!
*  \brief
*
*  \param[in]     reminder_type - XTV record type
*
*  \return        PPM_API_RECORD_REASON - PPM record reason
******************************************************************************/
PPM_API_RECORD_REASON PPM_LA_MAP2_PPMRecordReasonType(
                                XULONG                          xrec_reason)
{
    PPM_API_RECORD_REASON rec_reason = PPM_API_RECORD_REASON_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMRecordReasonType"));
    PPM_LOG_FN_ENTRY();

    /* PPM_API_RECORD_REASON to IRecordReasonCode mapping is wrong */
    /* Presently not doing any mapping */
#if 0
    switch (xrec_reason)
    {
     case E_XREC_ERR_REASON_OK:
        rec_reason = PPM_API_RECORD_REASON_OK;
        break;
     case E_XREC_ERR_REASON_REQUESTED:
        rec_reason = PPM_API_RECORD_REASON_USER_REQUESTED;
        break;
     case E_XREC_ERR_REASON_RESTARTED:
        rec_reason = PPM_API_RECORD_REASON_RECORD_RESUMED;
        break;
     case E_XREC_ERR_REASON_TIME_PASSED:
        rec_reason = PPM_API_RECORD_REASON_TIME_PASSED;
        break;
     case E_XREC_ERR_REASON_NO_DISK:
        rec_reason = PPM_API_RECORD_REASON_LOW_DISK_SPACE;
        break;
     case E_XREC_ERR_REASON_RECORD_NEVER_ENDED:
        rec_reason = PPM_API_RECORD_REASON_RECORD_NEVER_ENDED;
        break;
     case E_XREC_ERR_REASON_PFR_FAILURE:
        rec_reason = PPM_API_RECORD_REASON_PFR_FAILURE;
        break;
     case E_XREC_ERR_REASON_TIMEOUT:
        rec_reason = PPM_API_RECORD_REASON_TIMEOUT;
        break;
     case E_XREC_ERR_REASON_TUNER_NOT_RELEASED:
        rec_reason = PPM_API_RECORD_REASON_TUNER_UNAVAILABLE;
        break;
     case E_XREC_ERR_REASON_PFR_SUCCESS:
        rec_reason = PPM_API_RECORD_REASON_PFR_SUCCESS;
        break;
     case E_XREC_ERR_UNREALIZE_FAIL:
        rec_reason = PPM_API_RECORD_REASON_UNREALIZE_FAIL;
        break;
     case E_XREC_ERR_REALIZE_FAIL:
        rec_reason = PPM_API_RECORD_REASON_REALIZE_FAIL;
        break;
     case E_XREC_ERR_SVL_FAIL:
        rec_reason = PPM_API_RECORD_REASON_SVL_FAIL;
        break;
     case E_XREC_ERR_SVL_INDEX_FAIL:
        rec_reason = PPM_API_RECORD_REASON_SVL_INDEX_FAIL;
        break;
     case E_XREC_ERR_CURRENT_EVENT_IS_LATER:
        rec_reason = PPM_API_RECORD_REASON_CURRENT_EVENT_IS_LATER;
        break;
     case E_XREC_WARN_REASON_CA_NORUN:
        rec_reason = PPM_API_RECORD_REASON_CA_NORUN;
        break;
     case E_XREC_WARN_REASON_CA_STOPPED:
        rec_reason = PPM_API_RECORD_REASON_CA_STOPPED;
        break;
     case E_XREC_ERR_REASON_FILE_ERROR:
        rec_reason = PPM_API_RECORD_REASON_FILE_ERROR;
        break;
     case E_XREC_WARN_REASON_WRONG_TIMING:
        rec_reason = PPM_API_RECORD_REASON_BOOKED_AFTER_PROGRAM_STARTED;
        break;
     case E_XREC_WARN_REASON_TUNE_FAILED:
        rec_reason = PPM_API_RECORD_REASON_TUNE_FAILED;
        break;
     case E_XREC_WARN_REASON_SERVICE_FAILED:
        rec_reason = PPM_API_RECORD_REASON_SERVICE_FAILED;
        break;
     case E_XREC_ERR_REASON_MW_SHUTDOWN:
        rec_reason = PPM_API_RECORD_REASON_MW_SHUTDOWN;
        break;
     case E_XREC_WARN_REASON_RECORD_FAILED:
        rec_reason = PPM_API_RECORD_REASON_RECORD_FAILED;
        break;
     case E_XREC_WARN_REASON_PROGRAM_FAILED:
        rec_reason = PPM_API_RECORD_REASON_PROGRAM_FAILED;
        break;
     case E_XREC_WARN_REASON_STREAM_FAILED:
        rec_reason = PPM_API_RECORD_REASON_STREAM_FAILED;
        break;
     case E_XREC_WARN_REASON_CONFLICT_USER_REQUEST:
        rec_reason = PPM_API_RECORD_REASON_CONFLICT_USER_REQUEST;
        break;
     case E_XREC_WARN_REASON_RECORD_STOPPED:
        rec_reason = PPM_API_RECORD_REASON_RECORD_STOPPED;
        break;
     case E_XREC_WARN_REASON_CA_NEED_CARD:
        rec_reason = PPM_API_RECORD_REASON_SMART_CARD_UNAVAILABLE;
        break;
     case E_XREC_WARN_REASON_CA_NO_ALLOW:
        rec_reason = PPM_API_RECORD_REASON_UNAUTHORIZED;
        break;
     case E_XREC_WARN_REASON_CA_UNKNOWN:
        rec_reason = PPM_API_RECORD_REASON_CA_UNKNOWN;
        break;
     case E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS:
        rec_reason = PPM_API_RECORD_REASON_SIGNAL_LOSS;
        break;
     case E_XREC_WARN_REASON_CONFLICT:
        rec_reason = PPM_API_RECORD_REASON_CONFLICTED;
        break;
     case E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE:
        rec_reason = PPM_API_RECORD_REASON_CONFLICT_SCHEDULE_CHANGE;
        break;
     case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:
        rec_reason = PPM_API_RECORD_REASON_SERVICE_NON_AVAILABLE;
        break;
     case E_XREC_ERR_FILE_LOST:
        rec_reason = PPM_API_RECORD_REASON_DELETED;
        break;
     case E_XREC_ERR_FILE_CHOP:
        rec_reason = PPM_API_RECORD_REASON_FILE_NOT_FULLY_SAVED;
        break;
     case E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE:
        rec_reason = PPM_API_RECORD_REASON_UNSUPPORTED_STREAM_TYPE;
        break;
     case E_XREC_ERR_REASON_DISK_CHECK:
        rec_reason = PPM_API_RECORD_REASON_DISK_CHECK;
        break;
     case E_XREC_ERR_REASON_UNKNOWN:
        rec_reason = PPM_API_RECORD_REASON_UNKNOWN_ERROR;
        break;
     case E_XREC_WARN_REASON_UNKNOWN:
         rec_reason = PPM_API_RECORD_REASON_UNKNOWN_ERROR;
         break;
     case E_XREC_WARN_REASON_WRONG_TIER_TABLE:
         rec_reason = PPM_API_RECORD_REASON_WRONG_TIER_TABLE;
         break;
     case E_XREC_WARN_REASON_CA_NO_PERMISSIONS:
         rec_reason = PPM_API_RECORD_REASON_CA_NO_PERMISSIONS;
         break;
     case E_XREC_ERR_REASON_WRONG_CONTENT_GROUP:
         rec_reason = PPM_API_RECORD_REASON_UNKNOWN_ERROR;
         break;
     case E_XREC_ERR_REASON_DISAPPEARED:
         rec_reason = PPM_API_RECORD_REASON_WRONG_CONTENT_GROUP;
         break;
     default:
        /* TODO : confirm the default return value */
        rec_reason = PPM_API_RECORD_REASON_OK;
        break;
    }
#endif
    rec_reason = (PPM_API_RECORD_REASON) xrec_reason;

    PPM_LOG_RETURN(("xrec_reason = [%ld], ppm rec_reason = [%d]", xrec_reason,
                    rec_reason));

    return rec_reason;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMReminderNotificationType
******************************************************************************/
/*!
*  \brief         Maps XTV reminder type to PPM reminder type
*
*  \param[in]     reminder_type - LPS reminder type
*
*  \return        PPM_API_REMINDER_NOTIFICATION_TYPE - PPM reminder type
*
******************************************************************************/
PPM_API_REMINDER_NOTIFICATION_TYPE PPM_LA_MAP2_PPMReminderNotificationType(
                                XULONG                          reminder_type)
{
    PPM_API_REMINDER_NOTIFICATION_TYPE ppm_reminder_type =
        PPM_API_REMINDER_NOTIFICATION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMReminderNotificationType"));
    PPM_LOG_FN_ENTRY();

    switch (reminder_type)
    {
    case XTV_REMINDER_NOTIFY_TYPE_REMIND:
        ppm_reminder_type = PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER;
        break;
    case XTV_REMINDER_NOTIFY_TYPE_TUNE:
        ppm_reminder_type = PPM_API_REMINDER_NOTIFICATION_TYPE_TUNE;
        break;
    default:
        break;
    }

    PPM_LOG_RETURN(("xreminder_type = [%ld], ppm_reminder_typen = [%d]",
                    reminder_type, ppm_reminder_type));

    return ppm_reminder_type;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMPropertyChangedNotificationType
******************************************************************************/
/*!
*  \brief         Maps LPS planner property changed notification, to PPM type.
*
*  \param[in]     property_changed - LPS property changed
*
*  \return        PPM_API_PROPERTY_CHANGED - PPM API property changed type (UPDATE)
*
******************************************************************************/
PPM_API_PROPERTY_CHANGED PPM_LA_MAP2_PPMPropertyChangedNotificationType(
                                XULONG                          property_changed)
{
    PPM_API_PROPERTY_CHANGED ppm_property_changed = PPM_API_PROPERTY_CHANGED_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMPropertyChangedNotificationType"));
    PPM_LOG_FN_ENTRY();

    switch (property_changed)
    {
/*
     Presently Start time and duration change are not posted by LPS.
     case :
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_START_TIME;
        break;
     case :
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_DURATION;
        break;
*/
     case E_XCATALOG_PROP_KEEP:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_KEEP_FLAG;
        break;

    case E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_TRANSCODE_BOOKING_STATUS;
        break;
    case E_XCATALOG_PROP_IS_BEING_TRANSFERRED:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_IS_BEING_TRANSFERRED;
        break;
    case E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_TOTAL_TRANSFER_COUNT;
        break;
    case E_XCATALOG_PROP_IS_FAILED:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_TRANSCODING_FAILED;
        break;

     /* LPS notifies Purchase property set notifications, but we will handle */
     /* this during PPV iteration                                            */
     case E_XCATALOG_PROP_PURCHASE_PACKETS:
     default:
        break;
    }

    PPM_LOG_RETURN(("property_changed = [%ld], ppm_property_changed = [%d]",
                    property_changed, ppm_property_changed));

    return ppm_property_changed;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMUpdateNotificationType
******************************************************************************/
/*!
*  \brief         Maps XTV update type to PPM update type
*
*  \param[in]     update_type - XTV update type
*
*  \return        PPM_API_UPDATE_NOTIFICATION_TYPE - PPM update type
*
******************************************************************************/
PPM_API_UPDATE_NOTIFICATION_TYPE PPM_LA_MAP2_PPMUpdateNotificationType(
                                XULONG                          update_type)
{
    PPM_API_UPDATE_NOTIFICATION_TYPE ppm_update_type =
        PPM_API_RECORD_NOTIFICATION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMUpdateNotificationType"));
    PPM_LOG_FN_ENTRY();

    switch (update_type)
    {
    case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
        ppm_update_type = PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED;
        break;
    case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
        ppm_update_type = PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;
        break;
    case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
        ppm_update_type = PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;
    default:
        break;
    }

    PPM_LOG_RETURN(("xupdate_type = [%ld], ppm_update_type = [%d]",
                    update_type, ppm_update_type));

    return ppm_update_type;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_XTVCancelOption
******************************************************************************/
/*!
*  \brief         Maps PPM Caqncellation type to XTV cancellation type
*
*  \param[in]     ppm_cancel_type - PPM Cancellation type one of
*                                   PPM_API_CANCELLATION_TYPE
*
*  \return        XTV_EVENT_CANCEL_OPTION - XTV cancellation type
*
******************************************************************************/
XTV_EVENT_CANCEL_OPTION PPM_LA_MAP2_XTVCancelOption(
                                PPM_API_CANCELLATION_TYPE       ppm_cancel_type)
{
    XTV_EVENT_CANCEL_OPTION xcancel = XTV_EVENT_CANCEL_OPTION_NONE;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_XTVCancelOption"));
    PPM_LOG_FN_ENTRY();

    switch (ppm_cancel_type)
    {
     case PPM_API_CANCELLATION_TYPE_STOP_ITEM:
        xcancel = XTV_EVENT_CANCEL_OPTION_RECORD_SUSPEND_BY_USER;
        break;
     case PPM_API_CANCELLATION_TYPE_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_ITEM_WITHOUT_SUPPRESSION;
        break;
     case PPM_API_CANCELLATION_TYPE_DELETE_ITEM:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE;
        break;
     case PPM_API_CANCELLATION_TYPE_DELETE_SERIES:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE;
        break;
     case PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED;
        break;
     case PPM_API_CANCELLATION_TYPE_DELETE_ALL_SAVED_RETAIN_EPISODE:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE;
        break;
    case PPM_API_CANCELLATION_TYPE_DELETE_RECORDINGS_RETAIN_EPISODES:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_RECORDINGS_RETAIN_EPISODES;
        break;
    case PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_ITEM:
       xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_TRANSCODE_ITEM;
       break;
   case PPM_API_CANCELLATION_TYPE_DELETE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM:
      xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM;
      break;
    case PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_ITEM;
        break;
    case PPM_API_CANCELLATION_TYPE_DELETE_TRANSCODE_SERIES_RETAIN_ALL_TRANSCODED:
        xcancel = XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_RETAIN_TRANSCODED;
        break;

     /* Not yet implemented */
     case PPM_API_CANCELLATION_TYPE_DELETE_PUSH:
     case PPM_API_CANCELLATION_TYPE_DELETE_PLANNER:
     default:
        xcancel = XTV_EVENT_CANCEL_OPTION_NONE;
        break;
    }

    PPM_LOG_RETURN(("ppm_cancel = [%d], xcancel = [%d]",
                    ppm_cancel_type, xcancel));

    return xcancel;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMRequestStatus
******************************************************************************/
/*!
*  \brief        : Map XTV Booking status to PPM request status
*
*  \param[in]    : booking_status - XTV booking status
*
*  \return       : int_status - PPM request status
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_MAP2_PPMRequestStatus(
                                XTV_BOOKING_STATUS              booking_status)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_MAP2_PPMRequestStatus"));
    PPM_LOG_FN_ENTRY();

    switch (booking_status)
    {
     case XTV_BOOKING_STATUS_EVENT_ALREADY_BOOKED:
        int_status = PPM_INT_STATUS_ALREADY_BOOKED;
        break;
     case XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT:
        int_status = PPM_INT_STATUS_MAXIMUM_BOOKINGS;
        break;
     case XTV_BOOKING_STATUS_CHANGE_STRATEGY:
         int_status = PPM_INT_STATUS_NOT_OK;
         break;
     case XTV_BOOKING_STATUS_RESUME_RECORDING:
         int_status = PPM_INT_STATUS_NOT_OK;
         break;
     case XTV_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT:
         int_status = PPM_INT_STATUS_MAXIMUM_COLLECTION_BOOKINGS;
         break;
     case XTV_BOOKING_STATUS_EXCEEDS_BOOKMARK_LIMIT:
         int_status = PPM_INT_STATUS_NOT_OK;
         break;
     case XTV_BOOKING_STATUS_XTV_NOT_SUPPORTED:
         int_status = PPM_INT_STATUS_NO_PVR_SUBSCRIPTION;
         break;
     case XTV_BOOKING_STATUS_CARD_NOT_INSERTED:
         int_status = PPM_INT_STATUS_CARD_NOT_PRESENT;
         break;
     case XTV_BOOKING_STATUS_CARD_NOT_PAIRED:
         int_status = PPM_INT_STATUS_CARD_NOT_PAIRED;
         break;
     case XTV_BOOKING_STATUS_EVENT_EXPIRED:
         int_status = PPM_INT_STATUS_INVALID_CONTENT;
         break;
     default:
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
    }

    PPM_LOG_RETURN(("booking_status = [%d], request_status = [%d]",
                    booking_status, int_status));

    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_GetXTVBookingType
******************************************************************************/
/*!
*  \brief        : Map XTV Booking status to PPM request status
*
*  \param[in]    : booking_status - XTV booking status
*
*  \return       : int_status - PPM request status
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_GetXTVBookingType(
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE               *xtv_booking_type)
{
    uint32_t idx = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_ADD_REQUEST_PARAMS *add_params = NULL;
    PPM_ADD_REQUEST_PARAMS update_request = {0};

    PPM_DECLARE_FUNCTION(("PPM_LA_GetXTVBookingType"));
    PPM_LOG_FN_ENTRY();

    /* Update PPM params for update operation to get the booking type and based on this
       event metadata sets with ppm booking request */
    if ((NULL != int_params) && (NULL != xtv_booking_type))
    {
        /* Updating booking type based on PPM request */
        if (PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type)
        {
            add_params = int_params->req_params.add;
        }
        else if (PPM_API_REQUEST_OPERATION_TYPE_UPDATE == int_params->request_type)
        {
            getBookingTypeForUpdateRequest(int_params, &update_request);
            add_params = &update_request;
        }
        else
        {
            PPM_LOG_ERROR(("Invalid Params"));
        }
    }

    if ((NULL == int_params) || (NULL == xtv_booking_type)
        || (NULL == add_params))
    {
        PPM_LOG_ERROR(("Invalid Params"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        return int_status;
    }

    /* booking recurrence is not set in droid always consider default as single */
    /* this is only for now, until droid cleans up                              */
    if (!PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE))
    {
        add_params->booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
    }

    for (idx = 0; idx < NELEMENTS(xtv_booking_map); idx++)
    {
        if ((xtv_booking_map[idx].booking_type == add_params->booking_type)
             && (xtv_booking_map[idx].recurrence == add_params->booking_recurrence)
             && (xtv_booking_map[idx].strategy == add_params->booking_strategy))
        {
            *xtv_booking_type = xtv_booking_map[idx].xtv_booking_type;
            int_status = PPM_INT_STATUS_OK;
            break;
        }
    }

    /* auto tune reminder is a special case */
    if ((XTV_BOOKING_TYPE_SCHEDULE_REMIND == *xtv_booking_type)
         && (PPM_INT_STATUS_OK == int_status)
         && (PPM_PMASK_CHECK(int_params->pmask, PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION)))
    {
        if (int_params->common_params->is_autotune)
        {
            *xtv_booking_type = XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
        }
    }

    PPM_LOG_RETURN(("xtv_booking_type = [%d], int_status = [%d]",
                    *xtv_booking_type, int_status));

    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMBookingType
******************************************************************************/
/*!
*  \brief        : Map XTV Booking type to PPM booking type
*
*  \param[in]    : xtv_booking_type - XTV booking type
*
*  \return       : int_status - PPM booking type
*
******************************************************************************/
PPM_API_BOOKING_TYPE PPM_LA_MAP2_PPMBookingType(
                                XTV_BOOKING_TYPE                xtv_booking_type)
{
    PPM_API_BOOKING_TYPE ppm_booking_type = PPM_API_BOOKING_TYPE_START;
    switch (xtv_booking_type)
    {
     case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
     case XTV_BOOKING_TYPE_MANUAL_RECORD:
     case XTV_BOOKING_TYPE_SERIES:
        ppm_booking_type = PPM_API_BOOKING_TYPE_RECORD;
        break;
     case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
     case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
        ppm_booking_type = PPM_API_BOOKING_TYPE_REMIND;
        break;
     case XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
        ppm_booking_type = PPM_API_BOOKING_TYPE_DOWNLOAD;
        break;
     case XTV_BOOKING_TYPE_XPUSH:
        ppm_booking_type = PPM_API_BOOKING_TYPE_XPUSH;
        break;
     case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
        ppm_booking_type = PPM_API_BOOKING_TYPE_REMOTE_RECORD;
        break;
     case XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND:
        ppm_booking_type = PPM_API_BOOKING_TYPE_REMOTE_REMIND;
        break;
     case XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD:
        ppm_booking_type = PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD;
        break;
     case XTV_BOOKING_TYPE_TRANSCODE:
     case XTV_BOOKING_TYPE_SERIES_TRANSCODE:
        ppm_booking_type = PPM_API_BOOKING_TYPE_TRANSCODE;
        break;

     case XTV_BOOKING_TYPE_LIVE:
     case XTV_BOOKING_TYPE_LEGACY_VOD:
     case XTV_BOOK_FOR_HISTORY:
     case XTV_BOOKING_TYPE_VOD:
     default:
        break;
    }

    return ppm_booking_type;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMBookingStrategy
******************************************************************************/
/*!
*  \brief        : Map XTV Booking type to PPM booking strategy
*
*  \param[in]    : xtv_booking_type - XTV booking type
*
*  \return       : int_status - PPM booking strategy
*
******************************************************************************/
PPM_API_BOOKING_STRATEGY PPM_LA_MAP2_PPMBookingStrategy(
                                XTV_BOOKING_TYPE                xtv_booking_type)
{
    PPM_API_BOOKING_STRATEGY ppm_booking_strategy = PPM_API_BOOKING_STRATEGY_START;

    switch (xtv_booking_type)
    {
        case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
        case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
        case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
        case XTV_BOOKING_TYPE_SERIES:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
        case XTV_BOOKING_TYPE_XPUSH:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND:
            ppm_booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            break;
        case XTV_BOOKING_TYPE_MANUAL_RECORD:
            ppm_booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;
            break;
        case XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD:
        case XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
        case XTV_BOOKING_TYPE_TRANSCODE:
        case XTV_BOOKING_TYPE_SERIES_TRANSCODE:
            ppm_booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;
            break;
        case XTV_BOOKING_TYPE_VOD:
        case XTV_BOOKING_TYPE_LIVE:
        case XTV_BOOKING_TYPE_LEGACY_VOD:
        case XTV_BOOK_FOR_HISTORY:
        default:
            break;
    }

    return ppm_booking_strategy;
}

/******************************************************************************
*  Function Name : PPM_LA_MAP2_PPMBookingRecurrence
******************************************************************************/
/*!
*  \brief        : Map XTV Booking status to PPM recurrence
*
*  \param[in]    : booking_status - XTV booking status
*
*  \return       : int_status - PPM booking recurrence
*
******************************************************************************/
PPM_API_BOOKING_RECURRENCE PPM_LA_MAP2_PPMBookingRecurrence(
                                XTV_BOOKING_TYPE                xtv_booking_type)
{
    PPM_API_BOOKING_RECURRENCE ppm_booking_recurrence = PPM_API_BOOKING_RECURRENCE_START;

    switch (xtv_booking_type)
    {
        case XTV_BOOKING_TYPE_SCHEDULE_RECORD:
        case XTV_BOOKING_TYPE_SCHEDULE_REMIND:
        case XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND:
        case XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
        case XTV_BOOKING_TYPE_MANUAL_RECORD:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD:
        case XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND:
        case XTV_BOOKING_TYPE_TRANSCODE:
            ppm_booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            break;
        case XTV_BOOKING_TYPE_XPUSH:
        case XTV_BOOKING_TYPE_SERIES:
        case XTV_BOOKING_TYPE_SERIES_TRANSCODE:
            ppm_booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            break;
        case XTV_BOOKING_TYPE_LIVE:
        case XTV_BOOKING_TYPE_LEGACY_VOD:
        case XTV_BOOK_FOR_HISTORY:
        case XTV_BOOKING_TYPE_VOD:
        default:
            break;
    }

    return ppm_booking_recurrence;
}

PPM_LA_INT_STATUS_MAPPER_TABLE mapper_table[] = {
    {PPM_LA_MAP_INPUT_TYPE_MSP_STATUS, PPM_LA_INT_MAP_MSPStatus}
};

PPM_INT_STATUS PPM_LA_INT_MAP_MSPStatus(MSP_STATUS msp_status)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_INT_MAP_MSPStatus"));
    PPM_LOG_FN_ENTRY();

    switch (msp_status)
    {
     case MSP_STATUS_OK:
     case MSP_STATUS_ASYNC:
        int_status = PPM_INT_STATUS_OK;
        break;
     case MSP_STATUS_ERR:
        int_status = PPM_INT_STATUS_NOT_OK;
        break;
     case MSP_STATUS_BUSY:
        int_status = PPM_INT_STATUS_SESSION_PROVIDER_BUSY;
        break;
    case MSP_STATUS_NOT_SUPPORTED:
        int_status = PPM_INT_STATUS_FEATURE_NOT_SUPPORTED;
        break;
    case MSP_STATUS_INVALID_HANDLE:
        int_status = PPM_INT_STATUS_INVALID_HANDLE;
        break;
    case MSP_STATUS_INVALID_REQUEST:
        int_status = PPM_INT_STATUS_INVALID_REQUEST_PARAMETER;
        break;
     default:
        break;
    }

    PPM_LOG_RETURN(("msp_status = [%ld], int_status = [%d]", msp_status,
                    int_status));

    return int_status;
}

PPM_INT_STATUS PPM_LA_MAP2_PPMIntStatus(PPM_LA_MAP_INPUT_TYPE input_type, uint32_t input_value)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    int l_indx = 0;

    for (l_indx = 0; l_indx < NELEMENTS(mapper_table); l_indx++)
    {
        if (mapper_table[l_indx].input_type == input_type)
        {
            int_status = mapper_table[l_indx].mapper_func(input_value);
            break;
        }
    }

    return int_status;
}

static void getBookingTypeForUpdateRequest(PPM_INT_PARAMS *int_params,PPM_ADD_REQUEST_PARAMS *add_param)
{
    PPM_DECLARE_FUNCTION("getBookingTypeForUpdateRequest");
    switch(int_params->req_params.update->update_type)
    {
        case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_RECORD;
            break;
        case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_REMIND;
            break;
        case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
            add_param->booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
            add_param->booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;
            add_param->booking_type = PPM_API_BOOKING_TYPE_RECORD;
            break;
        default:
            PPM_LOG_INFO(("Not Handled update Type"));
            break;
    }
}

