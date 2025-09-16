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
*  Task/Module Name    : PPS Local Agent Implementation
*  File Name           : ppm_local_agent.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of Local Agent.
*
******************************************************************************/

#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"
#include "xsignup.h"

/* cmcf includes */
#include "diag_log.h"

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
#include "apievent.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* PPM API includes */
#include "apippm.h"

/* MSP Headers */
#include "mspif.h"

/* LPS API includes */
#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_event.h"
#include "lpsapi_util.h"
#include "lpsapi_book.h"
#include "lpsapi_remotebook.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"
#include "lpsapi_signup.h"
#include "lpsapi_xpush.h"

/* PPM internal includes */
#include "ppm_internal.h"
#include "ppm_event.h"
#include "ppm_task.h"
#include "ppm_agents.h"
#include "ppm_client.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_local_agent.h"
#include "ppm_local_agent_booking.h"
#include "ppm_local_agent_update.h"
#include "ppm_local_agent_cancel.h"
#include "ppm_local_agent_fetch.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_local_agent_msp.h"
#include "ppm_log.h"

/*-----------------------------S T A T I C ----------------------------------*/
static PPM_INT_STATUS PPM_LocalAgent_EventHandler(
                                uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        payload_length);

static void PPM_LPS_XTVNotificationHandler(
                                const void                     *payload,
                                uint32_t                        payload_length);

/* LPS notifications */
static STATUS PPM_LPS_XTVNotificationClBk(
                                LPS_XTV_NOTIFY_PARAMS        *notify_params);

static STATUS PPM_LPS_ProcessedEventClBk(
                                LPS_CLIENT_ID                 lps_client_id,
                                LPS_EVENT_NOTIFY_PAYLOAD     *payload,
                                BOOLEAN                       is_propagate);

/* Notifications */
static void PPM_LocalAgent_NotifyReminder(void *payload);
static void PPM_LocalAgent_NotifyRecord(void *payload);
static void PPM_LocalAgent_NotifyUpdate(void *payload);

/* Agent functions */
static PPM_INT_STATUS PPM_LocalAgent_ExecuteRequest(
                                PPM_API_REQUEST_HANDLE        request_handle);

static PPM_INT_STATUS PPM_LocalAgent_DestroyRequest(
                                PPM_API_REQUEST_HANDLE        request_handle);

static PPM_INT_STATUS PPM_LocalAgent_NotifySecExpiry(void);

#ifdef ENABLE_SYNC_AND_GO
static STATUS PPM_LocalAgent_TransferEvClBk(ULONG event, void *payload);
#endif

/* Handler for Data2IRD message from CASM to PPM local agent*/
static void PPM_LocalAgent_Data2IRD_Handler(const void *payload);

/***********Static global varibles ****************/
static LPS_CLIENT_ID f_ppm_lps_client_id = LPS_INVALID_CLIENT_ID;

static PPM_AGENT_BASE_INTERFACES local_agent_if = {
    PPM_LocalAgent_ExecuteRequest,
    PPM_LocalAgent_DestroyRequest,
    PPM_LocalAgent_NotifySecExpiry
};

/******************************************************************************
*  Function Name : PPM_LocalAgent_Initialise
******************************************************************************/
/*!
*  \brief         Initialize PPM Local agent (XTV, psclite)
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_Initialise(void)
{
    PPM_INT_STATUS           ppm_status = PPM_INT_STATUS_NOT_OK;
    STATUS                   lps_status = ERROR;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_Initialise"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK !=
        PPM_RegisterEventBaseHandlers(PPM_LOCAL_AGENT_EVENT_BASE,
                                      PPM_LocalAgent_EventHandler))
    {
        PPM_LOG_ERROR(("Registering event handlers for LOCAL Failed"));
    }
    else if (PPM_INT_STATUS_OK !=
             PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_LOCAL_MASK,
                                              &local_agent_if))
    {
        PPM_LOG_ERROR(("Registering PPM interfaces falied"));
    }
    else
    {
        LPS_API_RegisterXTVEventNotificationClBk(PPM_LPS_XTVNotificationClBk);

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
        lps_status = LPS_API_AddClient((UBYTE *)"PPM", &f_ppm_lps_client_id);
#else
        lps_status = LPS_API_AddClient("PPM", &f_ppm_lps_client_id);
#endif

        PPM_LOG_INFO(("LPS Add Client status = [%d]", lps_status));

        if (lps_status == OK)
        {
            PPM_LOG_INFO(("Regiseter with LPS for Event Notification with client id[0x%lX]",
                          f_ppm_lps_client_id));

            LPS_API_RegisterLPSEventNotificationClBk(f_ppm_lps_client_id,
                                                     LPS_EVENT_MASK_ALL,
                                                     PPM_LPS_ProcessedEventClBk);

            ppm_status = PPM_INT_STATUS_OK;
        }
#if ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO))
        /* Initialize MSP */
        ppm_status |= PPM_LocalAgent_MSPInit();
#endif
    }

#ifdef ENABLE_SYNC_AND_GO
if (PPM_INT_STATUS_OK == ppm_status)
{
    /* Register callback with Core for content transfer request to CD */
    if (OK != APIRegisterNotificationHandlerCB("PPM",
                                EV_REQUEST_START_CONTENT_TRANSFER,
                                PPM_LocalAgent_TransferEvClBk))
    {
        PPM_LOG_ERROR(("Registering transfer event callback Failed"));
        ppm_status = PPM_INT_STATUS_NOT_OK;
    }
}
#endif

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_Terminate
******************************************************************************/
/*!
*  \brief         Terminate PPM Local agent (XTV, psclite)
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_Terminate(void)
{
    PPM_INT_STATUS           ppm_status = PPM_INT_STATUS_OK;
    STATUS                   lps_status = ERROR;

    PPM_DECLARE_FUNCTION(("PPM_XtvAgentTerminate"));
    PPM_LOG_FN_ENTRY();

    LPS_API_RegisterXTVEventNotificationClBk(NULL);

    LPS_API_RegisterLPSEventNotificationClBk(LPS_INVALID_CLIENT_ID, LPS_EV_NONE,
                                             NULL);

    lps_status = LPS_API_RemoveClient(f_ppm_lps_client_id);

    if (lps_status == OK)
    {
        PPM_LOG_INFO((" LPS_API_RemoveClient with LPS for client id[0x%lX], status=[0x%X]",
                      f_ppm_lps_client_id, lps_status));
    }
    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_NotifyReminder
******************************************************************************/
/*!
*  \brief         Notify XTV reminder notification to PPM
*
*  \param[in]     payload - reminder payload
*  \param[out]    None
*
*  \return        None
*
******************************************************************************/
static void PPM_LocalAgent_NotifyReminder(void *payload)
{
    LPS_NOTIFY_REMINDER_PAYLOAD *reminder = NULL;
    PPM_API_REMINDER_NOTIFICATION_TYPE rem_type =
    PPM_API_REMINDER_NOTIFICATION_TYPE_START;
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    BOOLEAN is_accept_by_default = TRUE;
    BOOLEAN is_native_app_active = FALSE;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_NotifyReminder"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        reminder = (LPS_NOTIFY_REMINDER_PAYLOAD *) payload;

        rem_type =
            PPM_LA_MAP2_PPMReminderNotificationType(reminder->reminder_type);

        PPM_LOG_INFO(("REM EV : xpid = [%ld] rem_type = [%d]",
                      reminder->xtv_locator.loc.xtv_prog_id, rem_type));

        if (OK ==
            LPS_API_UTIL_GetContentIdentifierFromLocator(&(reminder->xtv_locator),
                                                         content_identifier))
        {
            PPM_NotifyReminderEvent(content_identifier, rem_type);
#ifdef FEATURE_OPEN_APP_SUPPORT
            is_accept_by_default = CLIENT_IsReminderAcceptByDefaultEnabled();

            /*This Change is to accept reminders internally.Reason for this change
            is there is no mandate for HTML EPG to respond in response to reminder
            notification (Open App Support).Call this API immediately after sending
            reminder notification.*/
            if ((is_accept_by_default == TRUE) && (XSTATUS_OK != LPS_API_BookedEventAccepted(&(reminder->xtv_locator))))
            {
                PPM_LOG_ERROR(("LPS_API_BookedEventAccepted Failed!!!"));
            }
            else if ( is_accept_by_default == FALSE )
            {
                /*This change is to accept reminder in case if the UI-UX APP is inactive and
                  system event handling is enabled */
                if(OK == ENGAPISystemIsApplicationActive(&is_native_app_active))
                {
                    if((is_native_app_active == FALSE) &&
                        (XSTATUS_OK != LPS_API_BookedEventAccepted(&(reminder->xtv_locator))))
                    {
                       PPM_LOG_ERROR(("LPS_API_BookedEventAccepted Failed!!!"));
                    }
                }
            }
#endif /*FEATURE_OPEN_APP_SUPPORT*/
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_NotifyRecord
******************************************************************************/
/*!
*  \brief         Notify XTV record notification to PPM
*
*  \param[in]     payload - Record payload
*  \param[out]    None
*
*  \return        None
*
******************************************************************************/
void PPM_LocalAgent_NotifyRecord(void *payload)
{
    LPS_NOTIFY_RECORD_PAYLOAD *record = NULL;
    PPM_API_RECORD_NOTIFICATION_TYPE rec_notification_type =
        PPM_API_RECORD_NOTIFICATION_TYPE_START;
    PPM_API_RECORD_REASON rec_reason = PPM_API_RECORD_REASON_START;
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_NotifyRecord"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        record = (LPS_NOTIFY_RECORD_PAYLOAD *) payload;

        rec_notification_type =
            PPM_LA_MAP2_PPMRecordNotificationType(record->notification_reason);
        rec_reason =
            PPM_LA_MAP2_PPMRecordReasonType(record->extra_data.record_failure_reason);

        PPM_LOG_INFO(("REC EV : xpid = [%ld], notification_type = [%d], rec_reason = [%d]",
                      record->xtv_locator.loc.xtv_prog_id, rec_notification_type,
                      rec_reason));

        if (OK ==
            LPS_API_UTIL_GetContentIdentifierFromLocator(&(record->xtv_locator),
                                                         content_identifier))
        {
            PPM_NotifyRecordEvent(content_identifier, rec_notification_type,
                                  rec_reason);
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_NotifyUpdate
******************************************************************************/
/*!
*  \brief         Notify XTV planner update notification to PPM
*
*  \param[in]     payload - update payload
*
*  \return        None
*
******************************************************************************/
void PPM_LocalAgent_NotifyUpdate(void *payload)
{
    LPS_NOTIFY_PROGRAM_PAYLOAD *update = NULL;
    PPM_API_UPDATE_NOTIFICATION_INFO update_info = { 0 };
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_NotifyUpdate"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        update = (LPS_NOTIFY_PROGRAM_PAYLOAD *)payload;

        if (OK !=
            LPS_API_UTIL_GetContentIdentifierFromLocator(&(update->xtv_locator),
                                                         content_identifier))
        {
            PPM_LOG_FATAL(("Content idetifier fetch failed, restricting the update notification"));
            return;
        }

        /* Notification for planner item DELETE */
        if (E_XCATALOG_NOTIFY_PROGRAM_DELETED == update->notification_reason)
        {
            PPM_LOG_INFO(("UPDATE EV : planner item deleted"));

            update_info.event_notification_type =
                PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;

            update_info.data.booking_type.type =
                PPM_LA_MAP2_PPMBookingType(update->extra_data.booking_type);

            PPM_NotifyUpdateEvent(content_identifier, &update_info);
        }
        /* Notification for planner item UPDATE */
        else if (E_XCATALOG_NOTIFY_PROGRAM_UPDATED ==
                 update->notification_reason)
        {
            PPM_LOG_INFO(("UPDATE EV : planner item updated"));
            update_info.event_notification_type =
                PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;

            update_info.data.property_changed =
                PPM_LA_MAP2_PPMPropertyChangedNotificationType(update->extra_data.xproperty_type);

            update_info.extra_data[0] = update->pl_extra_data[0];

            PPM_NotifyUpdateEvent(content_identifier, &update_info);
        }
        /* Notification for planner item ADD */
        else if (E_XCATALOG_NOTIFY_PROGRAM_ADDED ==
                 update->notification_reason)
        {
            PPM_LOG_INFO(("UPDATE EV : planner item added"));

#ifdef ENABLE_SYNC_AND_GO
            LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification(
                                            update->xtv_locator.loc.xtv_prog_id);
#endif /* ENABLE_SYNC_AND_GO */

            update_info.event_notification_type =
                PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED;

            update_info.data.booking_type.type =
                PPM_LA_MAP2_PPMBookingType(update->extra_data.booking_type);
            update_info.data.booking_type.recurrence =
                PPM_LA_MAP2_PPMBookingRecurrence(update->extra_data.booking_type);
            update_info.data.booking_type.strategy =
                PPM_LA_MAP2_PPMBookingStrategy(update->extra_data.booking_type);

            PPM_NotifyUpdateEvent(content_identifier, &update_info);
        }
        else
        {
            /* do nothing */
            PPM_LOG_ERROR(("Unknown notification type"));
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LPS_XTVNotificationClBk
******************************************************************************/
/*!
*  \brief         Raw XTV events posted to PPM via LPS, to be self posted in
*                 PPM context for processing
*
*  \param[in]     notify_params - XTV notification params
*
*  \return        STATUS    OK  - Success
*
******************************************************************************/
static STATUS PPM_LPS_XTVNotificationClBk(
                                LPS_XTV_NOTIFY_PARAMS        *notify_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LPS_XTVNotificationClBk"));
    PPM_LOG_FN_ENTRY();

    if (NULL != notify_params)
    {
        int_status =
            PPM_PostEventToPPMTask(PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS,
                                   (const void *) notify_params,
                                   sizeof(LPS_XTV_NOTIFY_PARAMS));
    }

    PPM_LOG_FN_EXIT(int_status);
    return ((int_status == PPM_INT_STATUS_OK) ? OK : ERROR);
}

/******************************************************************************
*  Function Name : PPM_LPS_ProcessedEventClBk
******************************************************************************/
/*!
*  \brief         XTV event nofification to PPM, after processing in PPM context
*
*  \param[in]     payload       - LPS event payload
*  \param[in]     is_propagate  -
*
*  \return        STATUS    OK  - Success
*
******************************************************************************/
static STATUS PPM_LPS_ProcessedEventClBk(
                                LPS_CLIENT_ID                 lps_client_id,
                                LPS_EVENT_NOTIFY_PAYLOAD     *payload,
                                BOOLEAN                       is_propagate)
{
    PPM_DECLARE_FUNCTION(("PPM_LPS_ProcessedEventClBk"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("lps_event_id = [%d], lps_client_id=[0x%lX]",
                  payload->lps_event_id,lps_client_id));

    switch (payload->lps_event_id)
    {
    case LPS_EV_XCATALOG_NOTIFY_REMIND:
        PPM_LocalAgent_NotifyReminder(&(payload->payload.rem_payload));
        break;

    case LPS_EV_XCATALOG_NOTIFY_RECORD:
        PPM_LocalAgent_NotifyRecord(&(payload->payload.rec_payload));
        break;

    case LPS_EV_XCATALOG_NOTIFY_PROGRAM:
        PPM_LocalAgent_NotifyUpdate(&(payload->payload.prog_payload));
        break;

    case LPS_EV_NONE:
    default:
        break;
    }

    PPM_LOG_FN_EXIT (OK);
    return (OK);
}

/******************************************************************************
*  Function Name : PPM_LPS_XTVNotificationHandler
******************************************************************************/
/*!
*  \brief         XTV event notification from LPS
*
*  \param[in]     payload        - XTV event payload
*  \param[in]     payload_length - length of XTV event payload
*
*  \return        None
*
******************************************************************************/
static void PPM_LPS_XTVNotificationHandler(const void          *payload,
                                           uint32_t             payload_length)
{
    LPS_XTV_NOTIFY_PARAMS   *params = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LPS_XTVNotificationHandler"));
    PPM_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        params = (LPS_XTV_NOTIFY_PARAMS *) payload;
        params->handlerFunc((void *)payload, TRUE);
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_EventHandler
******************************************************************************/
/*!
*  \brief         This function function handels all events posted to ppm
*                 local agent.
*
*  \param[in]     event          - events to ppm local agent
*  \param[in]     payload        - payload for corresponding event
*  \param[in]     payload_length - length of the payload
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_EventHandler(
                                uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        payload_length)
{
    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_EventHandler"));
    PPM_LOG_FN_ENTRY();

    switch (event)
    {
     case PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS:
        PPM_LOG_INFO(("Received XTV event"));
        PPM_LPS_XTVNotificationHandler(payload, payload_length);
        break;
#ifndef FEATURE_VWS_SUPPORT
#if defined FEATURE_UPNP_MEDIASERVER || defined ENABLE_SYNC_AND_GO
     case PPM_LOCAL_AGENT_SRS_BOOKING_EVENT:
        PPM_LOG_INFO(("Received SRS event"));
        LPS_API_REMOTESRSACTION_Handler(payload);
        break;
     case PPM_LOCAL_AGENT_CDS_PLANNER_EVENT:
        PPM_LOG_INFO(("Received CDS event"));
        LPS_API_REMOTECDSACTION_Handler(payload);
        break;
#endif
#endif/*FEATURE_VWS_SUPPORT*/
#if ((defined FEATURE_REMOTE_BOOKING) || (defined FEATURE_XPUSH))
     case PPM_LOCAL_AGENT_DATA2IRD_EVENT:
        PPM_LOG_INFO(("Received PPM_LOCAL_AGENT_DATA2IRD_EVENT event"));
        PPM_LocalAgent_Data2IRD_Handler(payload);
        break;
#endif
#if (defined(FEATURE_XPUSH) && !defined(FEATURE_TARGETTED_PUSH))
     case PPM_LOCAL_AGENT_CRID_EVENT:
        LPS_API_XPUSH_CridHandler(payload);
        PPM_LOG_INFO(("Received CRID event"));
        break;
#endif
#ifdef ENABLE_SYNC_AND_GO
    case PPM_LOCAL_AGENT_TRANSFER_START_EVENT:
        PPM_LOG_INFO(("Received transfer event"));
        LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest(payload);
        break;
#endif
    default:
        break;
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return (PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_ExecuteRequest
******************************************************************************/
/*!
*  \brief         Execute request for target type - PPM_API_TARGET_TYPE_LOCAL_PVR
*
*  \param[in]     request_handle - request handle from PPM_API_CreateRequest
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_ExecuteRequest(
                                PPM_API_REQUEST_HANDLE           request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;
    uint32_t request_count = 0;
    PPM_INT_PARAMS_ARR *int_params_arr = NULL;
    PPM_API_RESPONSE_EXTRA_INFO extra_info = {0};
    PPM_API_RESPONSE_EXTRA_INFO *extra_info_ptr = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_ExecuteRequest"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (PPM_INT_STATUS_OK !=
            PPM_GetRequestSession(request_handle, &request_session))
        {
            int_status = PPM_INT_STATUS_INVALID_HANDLE;
            PPM_LOG_ERROR(("Invalid Request Handle"));
            break;
        }

        request_count =
            PPM_UTIL_GetRequest_CountByTarget(request_session->int_param_list,
                                              PPM_API_TARGET_TYPE_LOCAL_PVR);

        PPM_LOG_INFO(("request_count = [%d]", request_count));

        /* Param array is dynamically allocated */
        int_params_arr =
            PPM_Malloc(sizeof(PPM_INT_PARAMS_ARR) * request_count);

        if (NULL == int_params_arr)
        {
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
            PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
            break;
        }

        /* Get request param set for LOCAL */
        if (PPM_INT_STATUS_OK !=
            PPM_UTIL_GetRequest_ParamsByTarget(request_session->int_param_list,
                                               PPM_API_TARGET_TYPE_LOCAL_PVR,
                                               int_params_arr, request_count))
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Unable to retrieve param array for target : LOCAL"));
            break;
        }

        switch (request_session->operation_type)
        {
        case PPM_API_REQUEST_OPERATION_TYPE_ADD:
            /* Booking always returns a content id */
            int_status =
                PPM_LocalAgent_AddBooking(request_handle, request_count,
                                          int_params_arr, &extra_info);
            break;
        case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
            /* Presently, extra info is used only for pust to PDL conversion,
               which returns content id*/
            int_status =
                PPM_LocalAgent_UpdateBookingProp(request_handle, request_count,
                                                 int_params_arr, &extra_info);
            break;
        case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
            int_status =
                PPM_LocalAgent_CancelBooking(request_handle, request_count,
                                             int_params_arr);
            break;
        case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
            int_status =
                PPM_LocalAgent_Fetch(request_handle, int_params_arr, &extra_info);
            break;
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
        case PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL:
            int_status =
                PPM_LocalAgent_MSPSessionControl(request_handle, request_count,
                                                 int_params_arr);
            break;
#endif
        default:
            break;
        }
    } while (0);

    PPM_SAFE_FREE(int_params_arr);

    if (PPM_INT_STATUS_DEFER_EXEC_RESPONSE != int_status)
    {
        /* Send the extra info only if available */
        if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_NONE != extra_info.type)
        {
            extra_info_ptr = &extra_info;
        }
        PPM_Agent_RequestExecResponse(request_handle, PPM_AGENT_LOCAL_MASK,
                                      int_status, extra_info_ptr);

        /* Release the memory allocated. */
        if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_NONE != extra_info.type)
        {
            PPM_SAFE_FREE(extra_info.info.dest_identifier);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}


/******************************************************************************
*  Function Name : PPM_LocalAgent_DestroyRequest
******************************************************************************/
/*!
*  \brief         Destroy PPM request for target type -
*                 PPM_API_TARGET_TYPE_LOCAL_PVR
*
*  \param[in]     request_handle - PPM request handle got from
*                                  PPM_API_CreateRequest
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_DestroyRequest(
                                PPM_API_REQUEST_HANDLE           request_handle)
{
    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    /* Not holding any data related to request, so nothing to free up */

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return (PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_NotifySecExpiry
******************************************************************************/
/*!
*  \brief         Notify sec expiry to LPS.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_NotifySecExpiry(void)
{
/*  These logs are very repititive, so commenting them out
    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_NotifySecExpiry"));
    PPM_LOG_FN_ENTRY();
*/
    LPS_API_SecondHandler();

    /* PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK); */
    return (PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_Data2IRD_Handler
******************************************************************************/
/*!
*  \brief         Handle Data2IRD planner action EMM in PPM local agent.
*
*  \param[in]     payload : data2ird payload
*
*  \return        void
*
******************************************************************************/
static void PPM_LocalAgent_Data2IRD_Handler(_in_ const void *payload)
{
    STATUS status       = ERROR;
    UBYTE *action_type = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_Data2IRD_Handler"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        action_type = (UBYTE *)payload;
        switch (*action_type)
        {
#ifdef FEATURE_REMOTE_BOOKING
        case CA_DATA2IRD_ACTION_TYPE_REMOTE_BOOKING:
            status = LPS_API_REMOTEBOOK_ProcessRemoteBooking((UBYTE *)payload);
            PPM_LOG_INFO(("LPS_API_REMOTEBOOK_ProcessRemoteBooking status = [%d]",
                          status));
        break;
#endif /* FEATURE_REMOTE_BOOKING */

#ifdef FEATURE_XPUSH
        case CA_DATA2IRD_ACTION_TYPE_TARGET_XPUSH:
            status = LPS_API_XPUSH_ProcessEMMPushRequest((UBYTE *)payload);
            PPM_LOG_INFO(("Data2IRD_Handler[XTVPUSH_ProcessEMMPushRequest status %d] ",
                          status));
        break;
#endif
        default:
            PPM_LOG_ERROR(("Unhandled Data2IRD action action_type = [%d]", *action_type));
        break;
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}

#ifdef ENABLE_SYNC_AND_GO
/******************************************************************************
*  Function Name : PPM_LocalAgent_TransferEvClBk
******************************************************************************/
/*!
*  \brief         Callback from Core to trigger transfer. This callback will be
*                 invoked from SVM task when SVM gets a request from MS/HTTP client
*
*  \param[in]     event
*  \param[in]     payload
*  \param[out]    None
*
*  \return        OK - successful
*                 ERROR - failure
*
******************************************************************************/
static STATUS PPM_LocalAgent_TransferEvClBk(ULONG event, void *payload)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PL_REQUEST_START_CONTENT_TRANSFER *content_tx_pl = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_TransferEvClBk"));
    PPM_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        content_tx_pl = (PL_REQUEST_START_CONTENT_TRANSFER *)payload;

        int_status =
            PPM_PostEventToPPMTask(PPM_LOCAL_AGENT_TRANSFER_START_EVENT,
                                   (void *)content_tx_pl,
                                   sizeof(PL_REQUEST_START_CONTENT_TRANSFER));
        PPM_LOG_INFO(("TRANSFER_START_EVENT post status = [%d]", int_status));
    }

    return (PPM_INT_STATUS_OK == int_status) ? OK : ERROR;
}

#endif /* ENABLE_SYNC_AND_GO */

