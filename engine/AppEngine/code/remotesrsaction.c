/******************************************************************************
*       Copyright (c) 2006       : NDS - News Digital Systems                 *
*                                                                             *
*           P R O P R I E T A R Y       C O N F I D E N T I A L               *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Remote Action Handling Module                       *
*  File Name           :  remotesrsaction                                     *
*  Author              :  Chinnusamy                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with SRS module                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.00.0.00  $$Author:        $$Date:   Dec 16 2011 17:26:02  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#ifdef FEATURE_UPNP_MEDIASERVER
#include "device.h"

#include <string.h>
#include <stdio.h>

/* XTV specific headers */
#include "xtv1_037.h"
#include "suppress.h"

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
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

/* MSP Headers */
#include "mspif.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* *LPS headers*/
#include "lpsapi_init.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_common.h"
#include "lpsapi_util.h"
#include "lpsapi_book.h"
#include "remotebookhelper.h"
#include "lpsapi_manrec.h"
#include "lpsapi_remotesrsaction.h"

/* AppEngine Includes */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "session.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvmanrec.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"

/* For SafeC Includes */
#include "safe_lib.h"

/* generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params) EPGE_REMOTESRSACTION_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/***************Static API declarations*******************/
static STATUS ProcessCancelBookingOptions(
    _in_ USHORT action_id, _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessGetSignupIdsRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessGetBookingsInSignupRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessGetSignupDetailsRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessBookPDLEventRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS ProcessPDLBookingConfirmationRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data);

static STATUS UpdateSignupIdListToSRS(_in_ SIGNUP_TYPE signup_type,
    _in_ ULONG private_data);

static STATUS UpdateSignupBookingListToSRS(
    _in_ XSIGNUP_ID xsignup_id, _in_ XTV_EVENT_LIST *xtv_event_list,
    _in_ ULONG private_data, _in_ UBYTE status_code);

static STATUS UpdateSignupDetailsToSRS(
    _in_ SRS_REPLY_SIGNUP_DETAILS *signup_details, _in_ ULONG private_data);

static STATUS ParseGetSignupIdsDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ SIGNUP_TYPE *signup_type);

static STATUS ParseGetSignupIdDetailsDesc(
    _in_ UBYTE *srs_desc, _in_ USHORT desc_length, _out_ XSIGNUP_ID *xsignup_id);

#ifdef FEATURE_IP_PDL
static STATUS ParseBookPDLEventDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ LOCATOR *loc, _out_ ULONG *purchase_required,
    _out_ UBYTE **offer_id);

static STATUS ParsePDLBookingConfirmationDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ REMOTE_ACTION_PAYLOAD *action_payload);

static void ProcessPDLBookingCancel(
    _in_ ULONG private_data, _in_out_ REMOTE_ACTION_PAYLOAD *action_payload,
    _in_out_ BOOLEAN *is_update_required, _in_out_ ULONG *srs_cancelling_status);
#endif /*FEATURE_IP_PDL*/

static XSTATUS FillSignupIdListToBuffer(_in_ UBYTE **list_buffer,
    _in_ USHORT bufsize_inbytes, _in_ XTV_COLLECTION_TYPE collection_type,
    _out_ ULONG *num_signup_filled);

/* For Debugiing only */
static void DumpBuffer(_in_ UBYTE* byte_array, _in_ USHORT arr_size);
static void DumpReplyBuffer(_in_ UBYTE* byte_array, _in_ UBYTE* desc_len_ref);

/***************External API definitions******************************************************/


STATUS REMOTESRSACTION_Handler(_in_ void *payload)
{
    PL_UMS_SRS_ACTION_REQUEST *srs_payload = (PL_UMS_SRS_ACTION_REQUEST *)payload;
    USHORT action_id = 0;
    UBYTE *desc_buffer = NULL;
    ULONG private_data = 0;
    USHORT desc_length = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" REMOTESRSACTION_Handler Entered "));

    if ((NULL == srs_payload) || (NULL == srs_payload->desc_buffer))
    {
        EPGE_ERROR_DBG((" REMOTESRSACTION_Handler: NULL payload "));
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
    EPGE_DBG((" REMOTESRSACTION_Handler: ActionID = %d desc_length = %d "
      " private_data = %ld ", action_id, desc_length, private_data));

    DumpBuffer(srs_payload->desc_buffer, (desc_length + 4));

    switch (action_id)
    {
        /* If PPM is enabled, below SRS actions handled through PPM */
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
        case SRS_ACTION_BOOK_BY_SCHED:
        case SRS_ACTION_BOOK_SERIES:
        case SRS_ACTION_BOOK_REVIEW_BUFFER:
        case SRS_ACTION_UNLINK_BOOKING:
        case SRS_ACTION_UNSUBSCRIBE_SERIES:
        case SRS_ACTION_BOOK_BY_TIME:
        case SRS_ACTION_RESUME_RECORDING:
        case SRS_ACTION_STOP_AND_SAVE:
#ifdef FEATURE_SYNC_AND_GO
        /*Book a future event: Book for Record and Transcode */
        case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED:
        /* Book a series - book series for Record and Transcode */
        case SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES:
        /* Update schedule: update properties of requested record/series*/
        case SRS_ACTION_UPDATE_SCHEDULE:
#endif
        {
            status = LPS_API_REMOTESRSACTION_ProcessActions(action_id, desc_buffer,
                desc_length, private_data);
        }
        break;
#endif

        case SRS_ACTION_REMOVE_BOOKING_EX:
        case SRS_ACTION_REMOVE_BOOKING:
        {
            status = ProcessCancelBookingOptions(action_id, desc_buffer, desc_length,
                private_data);
        }
        break;

        case SRS_ACTION_GET_SIGNUP_IDS:
        {
            status = ProcessGetSignupIdsRequest(desc_buffer, desc_length,
                private_data);
        }
        break;

        case SRS_ACTION_GET_BOOKINGS_IN_SIGNUP:
        {
            status = ProcessGetBookingsInSignupRequest(desc_buffer, desc_length,
                private_data);
        }
        break;

        case SRS_ACTION_GET_SIGNUP_DETAILS:
        {
            status = ProcessGetSignupDetailsRequest(desc_buffer, desc_length,
                private_data);
        }
        break;

        case SRS_ACTION_BOOK_PDL_EVENT:
        {
            status = ProcessBookPDLEventRequest(desc_buffer, desc_length, private_data);
        }
        break;

        case SRS_ACTION_CONFIRM_PDL_PURCHASE:
        {
            status = ProcessPDLBookingConfirmationRequest(desc_buffer, desc_length, private_data);
        }
        break;

        default:
        {
            EPGE_ERROR_DBG((" REMOTESRSACTION_Handler: Undefined action type "
                                "[ ActionID =%d ] ", action_id));
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
            status = STATUS_NOT_HANDLED;
#else
            status = ERROR;
#endif
        }
        break;
    }

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    /* With PPM Enabled, Upnp SRS actions are posted to both PPM & App tasks.
     * But action being handled in any one of the task only, so the payload should not
     * be freed if the action is not handled by the one.
     */
    if (STATUS_NOT_HANDLED != status)
#endif
    {
        /* Descriptor buffer has to be freed once the payload has been interpreted
           as it is allocated by UPNP Manager
         */
        APIUpnpFreePayloadBuffer(srs_payload->desc_buffer);
    }


    EPGE_DBG(("REMOTESRSACTION_Handler: status %u", status));

    EPGE_EXIT_DBG((" REMOTESRSACTION_Handler "));
    return status;
}

STATUS REMOTESRSACTION_NotifySignupActions(_in_ XSIGNUP_ID signup_id,
    _in_ USHORT signup_action_done, _in_ XTV_COLLECTION_TYPE collection_type)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" REMOTESRSACTION_NotifySignupActions Entered "));

    EPGE_DBG((" REMOTESRSACTION_NotifySignupActions: SignupID -%ld action_done - %d ",
        signup_id, signup_action_done));

    status = LPS_API_REMOTESRSACTION_NotifySignupActions(signup_id, signup_action_done,
        collection_type);

    EPGE_EXIT_DBG((" REMOTESRSACTION_NotifySignupActions "));
    return status;
}

STATUS REMOTESRSACTION_UpdateCommandStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;
    LOCATOR ip_loc = {0};
    LOCATOR xtv_evt_loc = {0};
    ULONG srs_error_code = SRS_STATUS_OK;
    SRS_ACTION_REPLY_DATA  reply_data = {{0}};

    EPGE_ENTRY_DBG((" REMOTESRSACTION_UpdateCommandStatus Entered "));
    EPGE_DBG((" REMOTESRSACTION_UpdateCommandStatus Entered "));

    REMOTESRSACTION_MapEPGFailuesToSRSErrors(response_event->reason, &srs_error_code);

    switch (response_event->request_event.action_type)
    {
        case REMOTE_ACTION_PDL_EVENT_BOOKING_EX:
#ifdef FEATURE_IP_PDL
            /*Below condition to support the deprecated action id REMOTE_ACTION_PDL_EVENT_BOOKING*/
            if (response_event->locator.loc.xtv_prog_id == 0)
            {
                ip_loc.loc.ip_evt_loc = response_event->request_event.data.remote_pdl_params.locator.loc.ip_evt_loc;
                ip_loc.loc_type = LOCATOR_TYPE_IP_EVENT;
                XTVEIM_GetXTVLocatorFromIPLocator(&ip_loc, &xtv_evt_loc);
                response_event->locator.loc.xtv_prog_id = xtv_evt_loc.loc.xtv_prog_id;
            }
            reply_data.requested_action_id = SRS_ACTION_BOOK_PDL_EVENT;
#endif /*FEATURE_IP_PDL*/
            break;

        case REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING:
#ifdef FEATURE_IP_PDL
            reply_data.requested_action_id = SRS_ACTION_REMOVE_BOOKING;
#endif /*FEATURE_IP_PDL*/
            break;

        case REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING:
#ifdef FEATURE_IP_PDL
            reply_data.requested_action_id = SRS_ACTION_CONFIRM_PDL_PURCHASE;
#endif /*FEATURE_IP_PDL*/
            break;

        default:
            break;
    }
    reply_data.data.xtv_prog_id = response_event->locator.loc.xtv_prog_id;
    reply_data.private_data = response_event->request_event.handle;
    reply_data.action_status = srs_error_code;

    status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);

    EPGE_DBG((" REMOTESRSACTION_UpdateCommandStatus : returned : status[%d]", status));
    EPGE_EXIT_DBG((" REMOTESRSACTION_UpdateCommandStatus "));
    return status;
}

void REMOTESRSACTION_MapEPGFailuesToSRSErrors(
    _in_ REMOTE_ACTION_FAILURE_REASONS  failure_reason,
    _out_ ULONG                         *srs_error_code)
{
    EPGE_DBG((" REMOTESRSACTION_MapEPGFailuesToSRSErrors: status: %d ", failure_reason));

    switch (failure_reason)
    {
        case FAILURE_NONE:
        case ALREADY_BOOKED: /*Needs to map to correct code once proper SRS code availabe.*/
            *srs_error_code = SRS_STATUS_OK;
            break;

        case CONTENT_NOT_FOUND:
            *srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
            break;

        case ACTION_NOT_ALLOWED:
            *srs_error_code = SRS_ERR_CODE_ACTION_NOT_ALLOWED;
            break;

        case EPG_BUSY:
            *srs_error_code = SRS_ERR_CODE_SYSTEM_BUSY;
            break;

        case MAX_SESSION_EXCEEDED:
            *srs_error_code = SRS_ERR_CODE_MAX_BOOKINGS_REACHED;
            break;

        case INVALID_LOCATOR:
            *srs_error_code = SRS_ERR_CODE_INVALID_LOCATOR;
            break;

        case CA_PROBLEM:
            *srs_error_code = SRS_ERR_CODE_CA_ERROR;
            break;

        case BOOKING_FAILED:
            *srs_error_code = SRS_ERR_CODE_BOOKING_FAILED;
            break;

        case FECM_VALIDATION_ERROR:
            *srs_error_code = SRS_ERR_CODE_FECM_VALIDATION_ERROR;
            break;

        case PURCHASE_IN_PROGRESS:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_IN_PROGRESS;
            break;

        case FTA_SCAN_IN_PROGRESS:
            *srs_error_code = SRS_ERR_CODE_FTA_SCAN_IN_PROGRESS;
            break;

        case SESSION_EXPIRED:
            *srs_error_code = SRS_ERR_CODE_SESSION_EXPIRED;
            break;

        case PURCHASE_REQUIRED:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_REQUIRED;
            break;

        case TEMP_BOOKING_FOR_PURCHASE:
            *srs_error_code = SRS_ERR_CODE_TEMP_BOOKING_FOR_PURCHASE;
            break;

        case CARD_NOT_AVAILABLE:
            *srs_error_code = SRS_ERR_CODE_CARD_NOT_INSERTED;
            break;

        case INVALID_SUBSCRIPTION:
            *srs_error_code = SRS_ERR_CODE_INVALID_SUBSCRIPTION;
            break;

        case NETWORK_ERROR:
            *srs_error_code = SRS_ERR_CODE_NETWORK_ERROR;
            break;

        case DOWNLOAD_FAILED:
        case SESSION_ERROR:
            *srs_error_code = SRS_ERR_CODE_DOWNLOAD_FAILED;
            break;

        case PURCHASE_PROBLEM:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_FAILED;
            break;

        case NO_PDL_SUBSCRIPTION:
            *srs_error_code = SRS_ERR_CODE_NO_PDL_SUBSCRIPTION;
            break;

        case INVALID_INPUT_VALUE:
            *srs_error_code = SRS_ERR_CODE_INVALID_INPUT_VALUE;
            break;

        case CONFLICT_EXISTS:
            *srs_error_code = SRS_ERR_CODE_CONFLICT_EXISTS;
            break;

        case NO_DISK_CONNECTED:
            *srs_error_code = SRS_ERR_CODE_NO_DISK_CONNECTED;
            break;

        case DISK_FULL:
            *srs_error_code = SRS_ERR_CODE_DISK_FULL;
            break;

        case DISK_ERROR:
            *srs_error_code = SRS_ERR_CODE_DISK_ERROR;
            break;

        case ITEM_CURRENTLY_PLAYING:
            *srs_error_code = SRS_ERR_CODE_ITEM_CURRENTLY_PLAYING;
            break;

        case PURCHASE_FAILED_INSUFFICIENT_CREDIT:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT;
            break;

        case PURCHASE_FAILED_CARD_ERROR:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_FAILED_CARD_ERROR;
            break;

        case CANNOT_PROCESS_OFFER_CARD_ERROR:
            *srs_error_code = SRS_ERR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR;
            break;

        case PURCHASE_FAILED_PPV_SLOTS_FULL:
            *srs_error_code = SRS_ERR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL;
            break;

        case ACTIVE_RECORD_TASK:
            *srs_error_code = SRS_ERR_CODE_ACTIVE_RECORD_TASK;
            break;

        case IPPV_PURCHASE_NOT_ALLOWED:
            *srs_error_code = SRS_ERR_IPPV_PURCHASE_NOT_ALLOWED;
            break;

        case REQUIRED_PROPERTY:
            *srs_error_code = SRS_ERR_CODE_REQUIRED_PROPERTY;
            break;

        default:
            *srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
            break;
    }
    EPGE_DBG(("REMOTESRSACTION_MapEPGFailuesToSRSErrors: retunred srs_error_code [%d]", *srs_error_code));
}

static STATUS ProcessCancelBookingOptions(
    _in_ USHORT action_id, _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
#ifdef FEATURE_IP_PDL
    REMOTE_ACTION_PAYLOAD action_payload = {0};
    BOOLEAN is_download = FALSE;
#endif /* FEATURE_IP_PDL */
    SRS_CANCEL_BOOKING_PAYLOAD cancel_cmd_payload = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    BOOLEAN is_update_required = TRUE; /*var. to check if response for CD required or not*/
    USHORT booking_id_index = 0;
    USHORT num_xtv_prog = 0;
    ULONG *xtv_prog_list = NULL;
    BOOLEAN is_temp = FALSE;

    if(SRS_ACTION_REMOVE_BOOKING == action_id)
    {
        status = LPS_API_REMOTESRSACTION_ParseRemoveBookPayload(payload,
                        desc_lengh, &cancel_cmd_payload);
        EPGE_DBG(("ProcessCancelBookingOptions: "
                "LPS_API_REMOTESRSACTION_ParseRemoveBookPayload:status [%d]", status));
        if(status == OK)
        {
            /* Converting single xtv_prog_id (cancel_cmd_payload.cancel_item.xtv_prog_id) to xtv_prog_list */
            num_xtv_prog = 1;
            xtv_prog_list = APIMalloc((num_xtv_prog * sizeof(ULONG)));
            if (NULL != xtv_prog_list)
            {
                memzero_s(xtv_prog_list, (num_xtv_prog * sizeof(ULONG)));
                *xtv_prog_list = cancel_cmd_payload.cancel_item.xtv_prog_id;
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("ProcessCancelBookingOptions: memory allocation failed"));
            }
        }
    }
    else
    {
        status = LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings(
                        payload, desc_lengh, &num_xtv_prog);
        EPGE_DBG(("ProcessCancelBookingOptions: "
                "LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetNumBookings:"
                "status [%d] num_xtv_prog[%d]", status, num_xtv_prog));
        if(status == OK)
        {
            xtv_prog_list = APIMalloc((num_xtv_prog * sizeof(ULONG)));
            if (NULL != (xtv_prog_list))
            {
                memzero_s(xtv_prog_list, (num_xtv_prog * sizeof(ULONG)));
                status = LPS_API_REMOTESRSACTION_ParseRemoveBookPayloadExGetBookings(
                            payload, desc_lengh, num_xtv_prog, &xtv_prog_list);
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("ProcessCancelBookingOptions: memory allocation failed"));
            }
        }
    }
    if(status == OK)
    {
        for(booking_id_index = 0; booking_id_index < num_xtv_prog; booking_id_index++)
        {
            cancel_cmd_payload.cancel_item.xtv_prog_id = xtv_prog_list[booking_id_index];

#ifdef FEATURE_IP_PDL
            action_payload.data.remote_pdl_params.locator.loc.xtv_prog_id =
                                    cancel_cmd_payload.cancel_item.xtv_prog_id;

            is_download = FALSE;
            xstatus = ENGAPIXtvEimIsDownloadEvent(
                &action_payload.data.remote_pdl_params.locator, &is_download);
            EPGE_DBG((" ProcessCancelBookingOptions: is_download[%d] xstatus[%d]", is_download, xstatus));

            is_temp = FALSE;
            xstatus |= ENGAPIXtvEimIsTempEvent(
                &action_payload.data.remote_pdl_params.locator, &is_temp);
            EPGE_DBG((" ProcessCancelBookingOptions: is_temp[%d] xstatus[%d]", is_temp, xstatus));

            /*
             * When CLIENT_IsRemotePDLDeletionHandledInternallyInEngine() enabled,
             * PDL event which made temporary bookings will be deleted by EPG
             * and other VOD and recordings are deleted by Engine
             */
            if ((xstatus == XSTATUS_OK) && (is_download == TRUE)
                && ((CLIENT_IsRemotePDLDeletionHandledInternallyInEngine() == FALSE) || (is_temp == TRUE)))
            {
                ProcessPDLBookingCancel(private_data,
                        &action_payload, &is_update_required, &srs_error_code);
            }
            else
#endif /*FEATURE_IP_PDL*/
            {
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
                cancel_cmd_payload.xtv_cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE;
                LPS_API_REMOTESRSACTION_CancelBookingOptions(&cancel_cmd_payload, &srs_error_code);
#else
                is_update_required = FALSE;
                status = STATUS_NOT_HANDLED;
#endif
            }
            if(srs_error_code != SRS_STATUS_OK)
            {
                EPGE_ERROR_DBG(("ProcessCancelBookingOptions: canceling  %d event is failed",
                                  cancel_cmd_payload.cancel_item.xtv_prog_id));
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG((" ProcessCancelBookingOptions: Parsing Desc. Failed "));
    }
    if(NULL != xtv_prog_list)
    {
        APIFree(xtv_prog_list);
    }
    if(TRUE == is_update_required)
    {
        /* Updating the status back to SRS module */
        reply_data.action_status = srs_error_code;
        reply_data.private_data = private_data;
        reply_data.requested_action_id = action_id;
        reply_data.data.xtv_prog_id = cancel_cmd_payload.cancel_item.xtv_prog_id;
        status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
    }
    EPGE_DBG((" ProcessCancelBookingOptions: status [%d]", status));
    return status;
}

static STATUS ProcessGetSignupIdsRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    SIGNUP_TYPE signup_type = SIGNUP_TYPE_ALL;
    STATUS status = ERROR;

    ParseGetSignupIdsDesc(payload, desc_lengh, &signup_type);
    status = UpdateSignupIdListToSRS(signup_type, private_data);

    return status;
}

static STATUS ProcessGetBookingsInSignupRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    XTV_EVENT_FILTER xtv_evt_filter = {0};
    XTV_EVENT_LIST xtv_event_list = {0};
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_NONE;
    XTV_COLLECTION_INFO collection_info = {0};
    XSIGNUP_ID xsignup_id = ILLEGAL_XSIGNUP_ID;
    XULONG xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_NONE;

    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE status_code = SRS_ERR_CODE_NO_SUCH_SIGNUP;
    XBOOL is_signup_found = XFALSE;

    status = ParseGetSignupIdDetailsDesc(payload, desc_lengh, &xsignup_id);

    if ((OK != status) || (ILLEGAL_XSIGNUP_ID != xsignup_id))
    {
        is_signup_found = XTVSIGNUP_IsSignupFound(xsignup_id, &collection_type);
        EPGE_DBG((" ProcessGetBookingsInSignupRequest: xsignup_id %lu ", xsignup_id));

        if (XTRUE == is_signup_found)
        {
            collection_info.signup_id = xsignup_id;
            collection_info.collection_type = collection_type;

            ENGAPIXtvSignupGetCollectionInfo(&collection_info);

            EPGE_DBG((" ProcessGetBookingsInSignupRequest: collection type %u ",
                collection_info.collection_type));

            if (XTV_COLLECTION_TYPE_SERIES == collection_info.collection_type)
            {
                xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL;
            }
            else if (XTV_COLLECTION_TYPE_XPUSH == collection_info.collection_type)
            {
                xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_XPUSH_ALL;
            }
            else if (XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE == collection_info.collection_type)
            {
                xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL;
            }

            xtv_evt_filter.xtv_evt_filter_mask =
                XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
            xtv_evt_filter.xtv_evt_filter_xfilter_type = xtv_evt_filter_xfilter_type;
            xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
            xtv_evt_filter.xtv_evt_filter_signup_id = xsignup_id;
            xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_event_list);

            if ((XSTATUS_OK == xstatus) &&
                (0 < xtv_event_list.xtv_event_id_list_size))
            {
                status_code = SRS_STATUS_OK;
            }
            else
            {
                status_code = SRS_ERR_CODE_NO_BOOKINGS_IN_SIGNUP;
            }
        }
    }

    status = UpdateSignupBookingListToSRS(xsignup_id, &xtv_event_list,
        private_data, status_code);

    if (XTRUE == is_signup_found)
    {
        ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
    }

    return status;
}

static STATUS ProcessGetSignupDetailsRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
    XTV_EVENT_FILTER xtv_evt_filter = {0};
    XTV_EVENT_LIST xtv_event_list = {0};
    SRS_REPLY_SIGNUP_DETAILS signup_details = {0};
    LOCATOR locator = {0};
    XTV_COLLECTION_INFO collection_info = {0};

    XSIGNUP_ID xsignup_id = ILLEGAL_XSIGNUP_ID;
    XULONG xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_NONE;

    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_NONE;
    MANUAL_RECORD_FREQUENCY man_rec_freq = MANUAL_RECORD_FREQUENCY_ONCE;
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    USHORT loop_index = 0;

    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_signup_found = XFALSE;
    UBYTE   title_str[MAX_DVB_TITLE + 1] = {0};
    USHORT  dvbstrlen =0;

    signup_details.status_code = SRS_STATUS_OK;
    /* Not required parsing status, as because SRS excepting only one error
     * SRS_ERR_CODE_NO_SUCH_SIGNUP which is handled below
     */
    ParseGetSignupIdDetailsDesc(payload, desc_lengh, &xsignup_id);

    is_signup_found = XTVSIGNUP_IsSignupFound(xsignup_id, &collection_type);
    EPGE_DBG((" ProcessGetSignupDetailsRequest: xsignup_id %lu "
        "collection type %u", xsignup_id, collection_type));

    if (XTRUE == is_signup_found)
    {
        collection_info.signup_id = xsignup_id;
        collection_info.collection_type = collection_type;

        xstatus = ENGAPIXtvSignupGetCollectionInfo(&collection_info);
        signup_details.xsignup_id = xsignup_id;
        LPS_API_REMOTESRSACTION_MapXTVColectionTypeToSRSSignupType(
            collection_info.collection_type, &signup_details.signup_type);
    }
    else
    {
        signup_details.status_code = SRS_ERR_CODE_NO_SUCH_SIGNUP;
    }

    if (XSTATUS_OK == xstatus)
    {
        if (SIGNUP_TYPE_SERIES == signup_details.signup_type)
        {
            XTVSIGNUP_GetGroupIdFromSignupId(
                xsignup_id, collection_info.collection_type, &signup_details.refs.series_id);
            xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL;
        }
        else if (SIGNUP_TYPE_PUSH == signup_details.signup_type)
        {
            XTVSIGNUP_GetGroupIdFromSignupId(
                xsignup_id, collection_info.collection_type, &signup_details.refs.push_id);

            xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_XPUSH_ALL;
        }
        else if (SIGNUP_TYPE_TBR == signup_details.signup_type)
        {
            ENGAPIXtvSignupGetManualRecordServiceLocator(xsignup_id, &locator);

            signup_details.refs.serv_ref = locator.loc.srv_ref;
            ENGAPIXtvSignupGetManualRecordFrequency(xsignup_id, (XULONG *)&man_rec_freq);
            LPS_API_REMOTESRSACTION_MapManualRecFreqXTVToSRS(
                            man_rec_freq, &signup_details.srs_freq_type);

            xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL;
        }

        signup_details.max_num_of_recordings = collection_info.max_recorded_series_events;

        /* ULive02357119 [Viasat SDP PVR 7140] Box crashes at time of Series recording using CD APP */
        ENGAPIXtvSignupGetPropNumber(xsignup_id, collection_info.collection_type,
            XTV_PROP_BOOKING_TIME_MASK, &signup_details.active_perid_start_time);

        signup_details.active_perid_end_time = collection_info.expiration_date;

        /* TRUE(1) if expired, no booking will be allowed here after */
        signup_details.signup_state = APPBASE_IsTimeExpired(
            collection_info.expiration_date);

        /* To get number of bookings & any abnormal bookings in that list */
        xtv_evt_filter.xtv_evt_filter_mask =
            XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
        xtv_evt_filter.xtv_evt_filter_xfilter_type = xtv_evt_filter_xfilter_type;
        xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
        xtv_evt_filter.xtv_evt_filter_signup_id = xsignup_id;

        xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_event_list);
        signup_details.num_of_bookings = xtv_event_list.xtv_event_id_list_size;

        if (XSTATUS_OK == xstatus)
        {
            for(loop_index = 0;
                loop_index < xtv_event_list.xtv_event_id_list_size;
                loop_index++)
            {
                locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                locator.loc.xtv_prog_id = xtv_event_list.xtv_event_id_list[loop_index];

                if (XSTATUS_OK == xstatus)
                {
                    XTVEIM_GetXTVEventRecordStatus(&locator, &record_status);

                    if ((XTV_EVENT_RECORD_STATUS_FAILED == record_status) ||
                        (XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED == record_status))
                    {
                        signup_details.abnormal_booking_exist = TRUE;
                        break;
                    }
                }
                else
                {
                    signup_details.abnormal_booking_exist = TRUE;
                    break;
                }
            }
        }

        ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);

        xstatus = ENGAPIXtvSignupGetGroupName(xsignup_id, collection_info.collection_type,
            signup_details.title_name);

        memcpy(title_str, (UBYTE *)signup_details.title_name, MAX_DVB_TITLE);
        DvbStringLength((const UBYTE *)title_str, &dvbstrlen);
        memset(signup_details.title_name,0,MAX_DVB_TITLE+1);
        if(UMS_DM_MW_ConvertEncTypeDVBToUTF8(signup_details.title_name,(UBYTE *) title_str,dvbstrlen,MAX_DVB_TITLE+1)!= OK)
        {
            memcpy(signup_details.title_name, title_str,MAX_DVB_TITLE);
        }

        signup_details.title_name[MAX_SERIES_EVENT_NAME - 1] = '\0';
        signup_details.title_length = (strlen((const char *)signup_details.title_name));
    }

    status = UpdateSignupDetailsToSRS(&signup_details, private_data);

    return status;
}

static STATUS ProcessBookPDLEventRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
#ifdef FEATURE_IP_PDL
    REMOTE_ACTION_PAYLOAD action_payload= {0};
    LOCATOR loc = {0};
    UBYTE *offer_id_str = NULL;
    ULONG purchase_required = 0;
#endif/*FEATURE_IP_PDL*/
    STATUS status = ERROR;
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_ACTION_FAILED;

#ifdef FEATURE_IP_PDL
    status = ParseBookPDLEventDesc(payload,
                desc_lengh, &loc, &purchase_required, &offer_id_str);
    if (OK == status)
    {
        if (CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_CONTENT_DOWNLOAD)
        {
            action_payload.action_type = REMOTE_ACTION_PDL_EVENT_BOOKING_EX;
            action_payload.handle = private_data;
            action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
            action_payload.data.remote_pdl_params.locator = loc;
            action_payload.data.remote_pdl_params.pdl_data.purchase_required = purchase_required;
            action_payload.data.remote_pdl_params.offer_id = 0;
            if (offer_id_str != NULL)
            {
                APPBASE_Atoi(offer_id_str,
                    &(action_payload.data.remote_pdl_params.offer_id));
            }

            status = REMOTEACTION_NotifyRemoteAction(&action_payload);
        }
        else
        {
            srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
            status = ERROR;
            EPGE_ERROR_DBG((" ProcessBookPDLEventRequest: PVR capability is not supported"));
        }

        if(offer_id_str != NULL)
        {
            APIFree(offer_id_str);
        }
    }
    else
    {
        srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
        EPGE_ERROR_DBG(("ProcessBookPDLEventRequest: Parsing Desc. Failed "));
    }
#endif/*FEATURE_IP_PDL*/

    if (status != OK)
    {
        /* Updating the status back to SRS module */
        reply_data.action_status = srs_error_code;
        reply_data.private_data = private_data;
        reply_data.requested_action_id = SRS_ACTION_BOOK_PDL_EVENT;

        status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
    }
    return status;
}

static STATUS ProcessPDLBookingConfirmationRequest(
    _in_ UBYTE *payload, _in_ USHORT desc_lengh, _in_ ULONG private_data)
{
#ifdef FEATURE_IP_PDL
    REMOTE_ACTION_PAYLOAD action_payload= {0};
    XSTATUS xstatus = XSTATUS_ERROR;
#endif/*FEATURE_IP_PDL*/
    STATUS status = ERROR;
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    ULONG srs_error_code = SRS_ERR_CODE_ACTION_FAILED;

#ifdef FEATURE_IP_PDL
    status = ParsePDLBookingConfirmationDesc(payload, desc_lengh, &action_payload);
    if (OK == status)
    {
        xstatus = LPS_API_IsValidXTVProgramID(action_payload.data.remote_pdl_params.locator.loc.xtv_prog_id);

        /*Engine needs to check the xtv_prog_id with XTV, if it's a valid request then the request
        shall go to Application else Engine shall send a response to CD with INVALID_REQUEST.
        NOTE:- xtv_id will be invalid when CD sends/takes the action after timeout. As of now this
        timer value is 1 MINUTE which is maintained in Application. So as per the design on timer
        expiries, application cancels the temporary booking which they have done as part of PDL
        booking (SRS_ACTION_BOOK_PDL_EVENT) request, and they don't listen for further
        notification for that perticular asset.*/
        if (xstatus == XSTATUS_OK)
        {
            action_payload.action_type = REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING;
            action_payload.handle = private_data;
            action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;

            status = REMOTEACTION_NotifyRemoteAction(&action_payload);

            if (action_payload.data.remote_pdl_params.pdl_data.fecm != NULL)
            {
                APIFree(action_payload.data.remote_pdl_params.pdl_data.fecm);
                EPGE_DBG(("ProcessConfirmPDLBookingRequest Memory is freed as it is allocated by AppEngine"));
            }
        }
        else
        {
            EPGE_ERROR_DBG((" ProcessPDLBookingConfirmationRequest: Entry doesn't exit in catalog "));
            /*Updating the error code as it has been updated in doc (MOR-API-148)*/
            srs_error_code = SRS_ERR_CODE_NO_SUCH_BOOKING;
            status = ERROR;
        }
    }
    else
    {
        srs_error_code = SRS_ERR_CODE_INVALID_REQUEST;
        EPGE_ERROR_DBG((" ProcessPDLBookingConfirmationRequest: Parsing Desc. Failed "));
    }
#endif/*FEATURE_IP_PDL*/

    if (status != OK)
    {
        /* Updating the status back to SRS module */
        reply_data.action_status = srs_error_code;
        reply_data.private_data = private_data;
        reply_data.requested_action_id = SRS_ACTION_CONFIRM_PDL_PURCHASE;

        status = LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
    }
    return status;
}

static STATUS UpdateSignupIdListToSRS(_in_ SIGNUP_TYPE signup_type,
    _in_ ULONG private_data)
{
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    UBYTE *pt_num_signups = NULL;
    UBYTE *pt_status_code = NULL;
    ULONG num_of_signup = 0;
    USHORT bufsize_inbytes = 0;
    STATUS status = ERROR;
    UBYTE reply_desc[SRS_REPLY_SIGNUP_LIST_DESC_SZ] = {0};

    buf_data = reply_desc;

    /* "Reply signup_ids - Syntax"
     * The descriptor will be in uimsbf format.
     *
     * Action ID        - [2 Bytes](SRS_ACTION_REPLY_SIGNUPS)
     * desc_length      - [2 Bytes]
     * Private Data     - [4 Bytes]
     * Status Code      - [1 byte]
     * if (NO_ERROR = status)
     * Number of signups - [2 Bytes]
     * signup ids        - [4 Bytes]
     */

    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, SRS_ACTION_REPLY_SIGNUPS);
    desc_length = buf_data;
    /* Incremented by 2 as value of desc length assigned at last */
    buf_data += sizeof(USHORT);

    /* Assigning private data */
    APPEND_ULONG_TO_BE_PAYLOAD(buf_data, private_data);
    pt_status_code = buf_data;
    buf_data += sizeof(UBYTE);

    pt_num_signups = buf_data;
    buf_data += sizeof(USHORT);

    /* remaining reply buffer size to fill signups */
    bufsize_inbytes = (SRS_REPLY_SIGNUP_LIST_DESC_SZ - (buf_data - reply_desc));

    switch (signup_type)
    {
        case SIGNUP_TYPE_ALL:
        {
#ifdef FEATURE_XPUSH
            FillSignupIdListToBuffer(&buf_data, bufsize_inbytes,
                XTV_COLLECTION_TYPE_XPUSH, &num_of_signup);
            /* remaining reply buffer size to fill user signups */
            bufsize_inbytes = (SRS_REPLY_SIGNUP_LIST_DESC_SZ - (buf_data - reply_desc));
#endif /* FEATURE_XPUSH */
            FillSignupIdListToBuffer(&buf_data, bufsize_inbytes,
                XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE, &num_of_signup);
        }
            break;

#ifdef FEATURE_XPUSH
        case SIGNUP_TYPE_PUSH:
        {
            FillSignupIdListToBuffer(&buf_data, bufsize_inbytes,
                XTV_COLLECTION_TYPE_XPUSH, &num_of_signup);
        }
            break;
#endif /* FEATURE_XPUSH */

        case SIGNUP_TYPE_TBR:
        {
            FillSignupIdListToBuffer(&buf_data, bufsize_inbytes,
                XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE, &num_of_signup);
        }
            break;

        case SIGNUP_TYPE_SERIES:
        {
            FillSignupIdListToBuffer(&buf_data, bufsize_inbytes,
                XTV_COLLECTION_TYPE_SERIES, &num_of_signup);
        }
            break;

        default:
        {
            EPGE_ERROR_DBG((" UpdateSignupIdListToSRS: Invalid SignUpType "));
        }
            break;
    }

    if (num_of_signup)
    {
        *pt_status_code = SRS_STATUS_OK;
        APPEND_USHORT_TO_BE_PAYLOAD(pt_num_signups, num_of_signup);
    }
    else
    {
        *pt_status_code = SRS_ERR_CODE_NO_SIGNUPS;
    }

    /* Assign Desc length exclude action_id & desc. length fields */
    APPEND_USHORT_TO_BE_PAYLOAD(desc_length,
        ((buf_data - reply_desc) - sizeof(ULONG)));

    DumpReplyBuffer(reply_desc, desc_length);

    status = APIUmsSrsSendActionReply(reply_desc);
    if (OK != status)
    {
        EPGE_ERROR_DBG((" UpdateSignupIdListToSRS: error status: %d ", status));
    }

    return status;
}

static STATUS UpdateSignupBookingListToSRS(
    _in_ XSIGNUP_ID xsignup_id, _in_ XTV_EVENT_LIST *xtv_event_list,
    _in_ ULONG private_data, _in_ UBYTE status_code)
{
    UBYTE *reply_desc = NULL;
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    XPROGRAM_ID *xtv_event_id_list = NULL;
    USHORT loopcount = 0;
    USHORT list_size = 0;
    STATUS status = ERROR;

    list_size = xtv_event_list->xtv_event_id_list_size;
    xtv_event_id_list = xtv_event_list->xtv_event_id_list;

    /* Memory allocated for the size of static payload data and addition of
     * number of booking ids appended into the reply buffer */
    reply_desc = (UBYTE *)APIMalloc(((size_t)
        ((sizeof(ULONG)*list_size)+SRS_REPLY_BOOKING_LIST_DESC_STATIC_PAYLOAD_SZ)));

    if (NULL != reply_desc)
    {
        buf_data = reply_desc;

        /* "Reply bookings_in_signup Desc - Syntax"
         * The descriptor will be in uimsbf format.
         *
         * Action ID        - [2 Bytes](SRS_ACTION_REPLY_BOOKINGS_IN_SIGNUP)
         * desc_length      - [2 Bytes]
         * Private Data     - [4 Bytes]
         * Status Code      - [1 byte]
         * if (NO_ERROR = status)
         * signup ID        - [4 Bytes]
         * Num of Bookings  - [4 Bytes]
         * booking ids      - [4 Bytes]
         */

        APPEND_USHORT_TO_BE_PAYLOAD(buf_data, SRS_ACTION_REPLY_BOOKINGS_IN_SIGNUP);
        desc_length = buf_data;
        /* Incremented by 2 as value of desc length assigned at last */
        buf_data += sizeof(USHORT);

        /* Assigning private data */
        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, private_data);
        *buf_data++ = status_code;

        if (SRS_STATUS_OK == status_code)
        {
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, xsignup_id);
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, list_size);

            for (loopcount = 0; loopcount < list_size; loopcount++)
            {
                APPEND_ULONG_TO_BE_PAYLOAD(
                    buf_data, xtv_event_id_list[loopcount]);
            }
        }
        /* Assign Desc length exclude action_id & desc. length fields */
        APPEND_USHORT_TO_BE_PAYLOAD(desc_length,
            ((buf_data - reply_desc) - sizeof(ULONG)));

        DumpReplyBuffer(reply_desc, desc_length);

        status = APIUmsSrsSendActionReply(reply_desc);
        if (OK != status)
        {
            EPGE_ERROR_DBG((" UpdateSignupBookingListToSRS: error status: %d ", status));
        }

        APIFree(((void *)reply_desc));
    }

    return status;
}

static STATUS UpdateSignupDetailsToSRS(
    _in_ SRS_REPLY_SIGNUP_DETAILS *signup_details, _in_ ULONG private_data)
{
    UBYTE *buf_data = NULL;
    UBYTE *desc_length = NULL;
    STATUS status = ERROR;

    UBYTE reply_desc[SRS_REPLY_SIGNUP_DETAILS_DESC_SZ] = {0};

    buf_data = reply_desc;

    /* "Reply Signup Details desc - Syntax"
     * The descriptor will be in uimsbf format.
     *
     * Action ID        - [2 Bytes](SRS_ACTION_REPLY_SIGNUP_DETAILS)
     * desc_length      - [2 Bytes]
     * Private Data     - [4 Bytes]
     * Status Code      - [1 byte]
     *
     * if (NO_ERROR = status)
     * signup ID        - [4 Bytes]
     * signup type      - [1 Byte]
     *
     * if (Signup_type = Series)
     * Series ID        - [4 Bytes]
     * Reserved         - [8 Bytes]
     * else if (signup_type == Push)
     * Push ID          - [4 Bytes]
     * Reserved         - [8 Bytes]
     * else if (signup_type == TBR)
     * Orig_network_id  - [2 Bytes]
     * Transport_id     - [2 Bytes]
     * Service_id       - [2 Bytes]
     * Reserved         - [8 Bytes]
     *
     * SignupFrequency  - [1 Byte]
     * Max num recordings - [4 Bytes]
     * Active period start time - [4 Bytes]
     * Active period end time - [4 Bytes]
     * Signup state           - [1 Byte]
     * Abnormal booking exist - [1 Byte]
     * Num of bookings        - [1 Byte]
     * Title length           - [1 Byte]
     * Title                  - [x Bytes]
     */
    APPEND_USHORT_TO_BE_PAYLOAD(buf_data, SRS_ACTION_REPLY_SIGNUP_DETAILS);

    desc_length = buf_data;
    /* Incremented by 2 as value of desc length assigned at last */
    buf_data += sizeof(USHORT);

    /* Assigning private data */
    APPEND_ULONG_TO_BE_PAYLOAD(buf_data, private_data);
    *buf_data++ = signup_details->status_code;

    if (SRS_STATUS_OK == signup_details->status_code)
    {
        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->xsignup_id);
        *buf_data++ = signup_details->signup_type;

        if (SIGNUP_TYPE_SERIES == signup_details->signup_type)
        {
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->refs.series_id);
        }
        else if (SIGNUP_TYPE_PUSH == signup_details->signup_type)
        {
            APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->refs.push_id);
        }
        else if (SIGNUP_TYPE_TBR == signup_details->signup_type)
        {
            APPEND_USHORT_TO_BE_PAYLOAD(buf_data,
                signup_details->refs.serv_ref.original_network_id);

            APPEND_USHORT_TO_BE_PAYLOAD(buf_data,
                signup_details->refs.serv_ref.transport_stream_id);

            APPEND_USHORT_TO_BE_PAYLOAD(buf_data,
                signup_details->refs.serv_ref.service_id);
        }

        /* Reserved bytes */
        buf_data += 8;

        APPEND_UBYTE_TO_PAYLOAD(buf_data, signup_details->srs_freq_type);

        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->max_num_of_recordings);
        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->active_perid_start_time);
        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->active_perid_end_time);

        APPEND_UBYTE_TO_PAYLOAD(buf_data, signup_details->signup_state);
        APPEND_UBYTE_TO_PAYLOAD(buf_data, signup_details->abnormal_booking_exist);

        APPEND_ULONG_TO_BE_PAYLOAD(buf_data, signup_details->num_of_bookings);

        APPEND_USHORT_TO_BE_PAYLOAD(buf_data, signup_details->title_length);
        memcpy(buf_data, signup_details->title_name,
            signup_details->title_length);
        buf_data += signup_details->title_length;
    }
    /* Assign Desc length exclude action_id & desc. length fields */
    APPEND_USHORT_TO_BE_PAYLOAD(desc_length,
        ((buf_data - reply_desc) - sizeof(ULONG)));

    DumpReplyBuffer(reply_desc, desc_length);

    status = APIUmsSrsSendActionReply(reply_desc);
    if (OK != status)
    {
        EPGE_ERROR_DBG((" UpdateSignupDetailsToSRS: error status: %d ", status));
    }

    return status;
}

static STATUS ParseGetSignupIdsDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ SIGNUP_TYPE *signup_type)
{
    UBYTE *bufdata = NULL;

    STATUS status = OK;

    /* "'Get SignUp Ids' desc. - Syntax"
     * Action ID       - [2 Bytes ]
     * desc_length     - [2 Bytes]
     * private_data    - [4 Bytes]
     * signup_type     - [1 Byte]
     */

    bufdata = srs_desc;
    if (SRS_GET_SIGNUP_IDS_DESC_LENGTH > desc_length)
    {
        EPGE_ERROR_DBG((" ParseRemoveSeriesDescPayload: Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* get signup type for filtering */
        GET_UBYTE_FROM_PAYLOAD(*signup_type, bufdata);
    }

    return status;
}

static STATUS ParseGetSignupIdDetailsDesc(
    _in_ UBYTE *srs_desc, _in_ USHORT desc_length, _out_ XSIGNUP_ID *xsignup_id)
{
    UBYTE *bufdata = NULL;

    STATUS status = OK;

    /* "'Get Signup Details/get bookings in signup' desc. - Syntax"
     * Action ID        - [2 Bytes ]
     * desc_length      - [2 Bytes]
     * private_data      - [4 Bytes]
     * signup_id     - [4 Byte]
     */

    bufdata = srs_desc;
    if (SRS_GET_BOOKINGS_IN_SIGNUP_DESC_LENGTH > desc_length)
    {
        EPGE_ERROR_DBG((" ParseRemoveSeriesDescPayload: Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* get signup id */
        GET_ULONG_FROM_BE_PAYLOAD(*xsignup_id, bufdata);
    }

    return status;
}

#ifdef FEATURE_IP_PDL
static STATUS ParseBookPDLEventDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ LOCATOR *loc, _out_ ULONG *purchase_required, _out_ UBYTE **offer_id)
{
    UBYTE *bufdata = NULL;
    STATUS status = OK;
    UBYTE *content_id= NULL;
    USHORT offer_id_len = 0;
    USHORT content_id_length_ex = 0;
    USHORT content_id_len = 0;

    /* "BookByPDL Event desc. - Syntax"
     * Action ID              - [2 Bytes ]
     * desc_length          - [2 Bytes]
     * private_data         - [4 Bytes]
     * purchase_required - [4 Bytes]
     * content_id length   - [2 Bytes]
     * content_id             - [x Bytes]
     *.offer_id length       - [2 Bytes]
     * offer_id             - [x Bytes]
     */

    bufdata = srs_desc;
    EPGE_DBG((" ParseBookPDLEventDesc: desc_length %d ", desc_length));
    if (SRS_BOOK_PDL_EVENT_DESC_LENGTH > desc_length)
    {
        EPGE_ERROR_DBG((" ParseBookPDLEventDesc: Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /*get purchase_required*/
        GET_ULONG_FROM_BE_PAYLOAD(*purchase_required, bufdata);

        /*get length of content_identifier*/
        GET_USHORT_FROM_BE_PAYLOAD(content_id_len, bufdata);
        if (content_id_len > EPGE_MAX_LOCATOR_URI_LENGTH)
        {
            content_id_length_ex = content_id_len - EPGE_MAX_LOCATOR_URI_LENGTH;
            content_id_len = EPGE_MAX_LOCATOR_URI_LENGTH;
        }

        /* get content_identifier */
        content_id = (UBYTE*)APIMalloc((sizeof(UBYTE) * (content_id_len+1)));
        if (content_id != NULL)
        {
            memset(content_id, 0, (sizeof(UBYTE) * (content_id_len+1)));
            strncpy((char *)content_id, (const char *)bufdata, content_id_len);
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            APPBASE_GetLocatorFromCU(content_id, loc);
#endif /*FEATURE_UNIFIED_CONTENT_IDENTIFIER*/
            APIFree(content_id);
        }

        if (desc_length > (content_id_len + SRS_BOOK_PDL_EVENT_DESC_LENGTH))
        {
            bufdata += (content_id_len + content_id_length_ex);

            /*get length of offer_id */
            GET_USHORT_FROM_BE_PAYLOAD(offer_id_len, bufdata);

            /* get offer_id */
            if (offer_id_len > 0)
            {
                *offer_id = (UBYTE *)APIMalloc(sizeof(UBYTE) * (offer_id_len + 1));
                if (*offer_id != NULL)
                {
                    memset(*offer_id, 0, (sizeof(UBYTE) * (offer_id_len + 1)));
                    APIStrnCpy(*offer_id, bufdata, (offer_id_len + 1));
                }
            }
        }
    }
    return status;
}

static STATUS ParsePDLBookingConfirmationDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length, _out_ REMOTE_ACTION_PAYLOAD *action_payload)
{
    UBYTE *bufdata = NULL;
    STATUS status = OK;
    USHORT fecm_len = 0;
    UBYTE pin_length = NULL;
    UBYTE pin[REMOTE_ACTION_PIN_MAX_LENGTH + 1] = {0};

    /* "PDL Booking Confirmation Event desc. - Syntax"
     * Action ID        - [2 Bytes ]
     * desc_length    - [2 Bytes]
     * private_data   - [4 Bytes]
     * booking_id     - [4 Bytes]
     * Fecm_length   - [2 Bytes]
     * Fecm             - [x Bytes]
     * Pin_length   - [1 Bytes]
     * Pin             - [x Bytes]
     */

    bufdata = srs_desc;
    EPGE_DBG((" ParsePDLBookingConfirmationDesc: desc_length %d ", desc_length));
    if (SRS_CONFIRM_PDL_PURCHASE_DESC_LENGTH > desc_length)
    {
        EPGE_ERROR_DBG((" ParsePDLBookingConfirmationDesc: Invalid Payload "));
        status = ERROR;
    }

    if (OK == status)
    {
        /* This comment has to be removed once integration testing done
         *
         * This use case deferred from the Viasat where FECM is not filled currently, and there
         * is no validation being done in application as well. This is just kept for future uses so
         * APIs don't change.
         */

        /* get booking id */
        GET_ULONG_FROM_BE_PAYLOAD(
            action_payload->data.remote_pdl_params.locator.loc.xtv_prog_id, bufdata);

        /*get length of fecm*/
        GET_USHORT_FROM_BE_PAYLOAD(fecm_len, bufdata);
        if (fecm_len > CASM_MAX_PURCHASE_BUNDLE_SIZE)
        {
            fecm_len = CASM_MAX_PURCHASE_BUNDLE_SIZE;
        }

        /* get fecm */
        action_payload->data.remote_pdl_params.pdl_data.fecm =
            (UBYTE*)APIMalloc((sizeof(UBYTE) * (fecm_len+1)));
        if (action_payload->data.remote_pdl_params.pdl_data.fecm != NULL)
        {
            memset(action_payload->data.remote_pdl_params.pdl_data.fecm, 0,
                (sizeof(UBYTE) * (fecm_len+1)));
            strncpy((char *)action_payload->data.remote_pdl_params.pdl_data.fecm,
                (const char *)bufdata, fecm_len);
        }
        else
        {
            status = ERROR;
        }
        bufdata += fecm_len;

        if (status == OK)
        {
            /* get length of pin */
            GET_UBYTE_FROM_PAYLOAD(pin_length, bufdata);

            if (pin_length == REMOTE_ACTION_PIN_MAX_LENGTH)
            {
                /* get pin */
                APIStrnCpy(pin, bufdata, pin_length + 1);
                status = REMOTEACTION_DecryptPIN(pin, action_payload->data.remote_pdl_params.pin);

                EPGE_DBG(("ParsePDLBookingConfirmationDesc: decoded pin:[%02x %02x %02x %02x]",
                    action_payload->data.remote_pdl_params.pin[0], action_payload->data.remote_pdl_params.pin[1],
                    action_payload->data.remote_pdl_params.pin[2], action_payload->data.remote_pdl_params.pin[3]));
            }
        }
    }
    return status;
}

static void ProcessPDLBookingCancel(
    _in_ ULONG private_data, _in_out_ REMOTE_ACTION_PAYLOAD *action_payload,
    _in_out_ BOOLEAN *is_update_required, _in_out_ ULONG *srs_cancelling_status)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPS_API_IsValidXTVProgramID(action_payload->data.remote_pdl_params.locator.loc.xtv_prog_id);

    /*Engine needs to check the xtv_prog_id with XTV, if it's a valid request then the request
    shall go to Application else Engine shall send a response to CD with INVALID_REQUEST.
    NOTE:- xtv_id will be invalid when CD sends/takes the action after timeout. As of now this
    timer value is 1 MINUTE which is maintained in Application. So as per the design on timer
    expiries, application cancels the temporary booking which they have done as part of PDL
    booking (SRS_ACTION_BOOK_PDL_EVENT) request, and they don't listen for further
    notification for that perticular asset.*/
    if(xstatus == XSTATUS_OK)
    {
        action_payload->action_type = REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING;
        action_payload->handle = private_data;
        action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;

        status = REMOTEACTION_NotifyRemoteAction(action_payload);
        /*Engine doesn't need to send the response to CD here. As response
         will be send sepratly by application after finishing there operations*/
         if (OK == status)
        {
            *is_update_required = FALSE;
	     *srs_cancelling_status = SRS_STATUS_OK;
        }
         else
        {
            *is_update_required = TRUE;
            *srs_cancelling_status = SRS_ERR_CODE_ACTION_FAILED;
        }
    }
    else
    {
        *srs_cancelling_status = SRS_ERR_CODE_NO_SUCH_BOOKING;
        EPGE_ERROR_DBG((" ProcessPDLBookingCancel: Invalid locator"));
    }
    EPGE_DBG((" ProcessPDLBookingCancel is_update_required[%d] srs_cancelling_status%d]",
        *is_update_required, *srs_cancelling_status));
}

#endif /*FEATURE_IP_PDL*/

static XSTATUS FillSignupIdListToBuffer(_in_ UBYTE **list_buffer,
    _in_ USHORT bufsize_inbytes, _in_ XTV_COLLECTION_TYPE collection_type,
    _out_ ULONG *num_signup_filled)
{
    XTV_COLLECTION_FILTER collection_filter = {0};
    XTV_COLLECTION_EVENT_FILTER xtv_collection_event_filter = {0};
    XSIGNUP_ID *xsignup_id = NULL;
    UBYTE *buf_data = NULL;
    ULONG num_of_signup = 0;

    USHORT loopcount = 0;

    XSTATUS xstatus = XSTATUS_OK;

    buf_data = *list_buffer;
    collection_filter.collection_type = collection_type;

    xstatus = ENGAPIXtvSignupCreateSignupIdListCache(
        &collection_filter, &xtv_collection_event_filter, &num_of_signup);

    if ((XSTATUS_OK == xstatus) && (num_of_signup))
    {
        xstatus = ENGAPIXtvSignupGetSignupIdListCache(&xsignup_id,
            collection_filter.collection_type);

        if (XSTATUS_OK == xstatus)
        {
            if ((num_of_signup * sizeof(XSIGNUP_ID)) > bufsize_inbytes)
            {
                num_of_signup = bufsize_inbytes / sizeof(XSIGNUP_ID);
            }

            *num_signup_filled += num_of_signup;

            for (loopcount = 0; loopcount < num_of_signup; loopcount++)
            {
                APPEND_ULONG_TO_BE_PAYLOAD(buf_data, xsignup_id[loopcount]);
            }
        }

        *list_buffer = buf_data;
        ENGAPIXtvSignupDestorySignupIdListCache(collection_type);
    }

    EPGE_DBG((" FillSignupIdListToBuffer collection_type %d num_of_signup %lu",
        collection_type, num_of_signup));

    return xstatus;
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

    EPGE_DBG((" DumpBuffer from Engine SRS Handler \n"));

    if (NULL != byte_array)
    {
        for (;loop_count < arr_size; loop_count++)
        {
            EPGE_DBG((" 0x%x ", byte_array[loop_count]));
        }
        EPGE_DBG(("\n"));
    }
#endif /* _DEBUG */
}
#endif /* FEATURE_UPNP_MEDIASERVER */
