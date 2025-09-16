/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_la.c
 *       Author       : ShrinivasK,
 *       Created      : 10/10/2014 12:24:20 PM
 *       Originated   :
 *       Description  : PPM Local Agent with EMD support
 *
 *******************************************************************************/
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "locator.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_agents.h"
#include "ppm_task.h"
#include "ppm_client.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_dp.h"
#include "ppm_local_agent.h"
#include "ppm_la_booking.h"
#include "ppm_la_cancel.h"
#include "ppm_la_reminder.h"
#include "ppm_la_update.h"
#include "ppm_log.h"

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static PPM_INT_STATUS PPM_LA_ExecuteRequest(
                                PPM_API_REQUEST_HANDLE          request_handle);

static PPM_INT_STATUS PPM_LA_DestroyRequest(
                                PPM_API_REQUEST_HANDLE          request_handle);

static PPM_INT_STATUS PPM_LA_NotifySecExpiry( void );

static void PPM_EMD_Callback(   DBC_CLIENT_HANDLE               client_handle,
                                uint32_t                        event,
                                void                           *payload);

static PPM_INT_STATUS PPM_LA_EventHandler(
                                uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        payload_length);

static void PPM_LA_PlannerDBNotificationHandler(const void          *payload,
                                           uint32_t             payload_length);

static void PPM_LocalAgent_NotifyUpdate(void *payload);

static void PPM_LA_Data2IRD_Handler(const void *payload);

static PPM_API_PROPERTY_CHANGED MAP2_PPMPropertyChangedNotificationType(
                                ULONG      property_changed);

typedef struct _PPM_DB_NOTIFY_PAYLOAD{
    DBP_NOTIFY_PL dbp_notify_pl;
    PPM_API_UPDATE_NOTIFICATION_INFO update_notification_info;
} PPM_DB_NOTIFY_PAYLOAD;

static PPM_AGENT_BASE_INTERFACES local_agent_if = {
    PPM_LA_ExecuteRequest,
    PPM_LA_DestroyRequest,
    PPM_LA_NotifySecExpiry
};

DBC_CLIENT_INFO client_info = { "PPM_LA_AGENT", PPM_EMD_Callback};
DBC_CLIENT_HANDLE f_dbc_client_handle = 0;

/*******************************************************************************
*                        External Function Definition                          *
*******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_Initialise( void )
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_Initialise"));
    PPM_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(DBC_RegisterClient(&client_info, &f_dbc_client_handle)))
    {
        PPM_LOG_INFO(("Failed to register with DBC_RegisterClient"));
    }
    else if (!SYSTEM_STATUS_IS_OK(DBP_RegisterClientHandle(f_dbc_client_handle)))
    {
        PPM_LOG_INFO(("Failed to register with DBP_RegisterClientHandle"));
    }
    else if (PPM_INT_STATUS_OK !=
             PPM_RegisterEventBaseHandlers(PPM_LOCAL_AGENT_EVENT_BASE,
                                           PPM_LA_EventHandler))
    {
        PPM_LOG_INFO(("Failed to register event handler"));
    }
    else if (PPM_INT_STATUS_OK !=
             PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_LOCAL_MASK,
                                              &local_agent_if))
    {
        PPM_LOG_INFO(("Failed to register agent interfaces"));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;

#if ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO))
        /* Initialize MSP */
        int_status |= PPM_LocalAgent_MSPInit();
#endif
    }

    /* Reminder list has to be recreated whenever changes in 'E_XSETUP_PROP_TIME_BEFORE_TUNE'
     * of XSETUP property */
    if (PPM_INT_STATUS_OK != PPM_LA_REMINDER_CreateReminderListToNotify())
    {
        PPM_LOG_WARN(("Failed to create reminder list in bootup"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

PPM_INT_STATUS PPM_LocalAgent_Terminate(void)
{
    DBP_DeregisterClientHandle(f_dbc_client_handle);
    DBC_DeRegisterClient(f_dbc_client_handle);
    f_dbc_client_handle = (DBC_CLIENT_HANDLE)0;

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
static PPM_INT_STATUS PPM_LA_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_REQUEST_SESSION *request_session = NULL;
    uint32_t request_count = 0;
    PPM_INT_PARAMS_ARR *int_params_arr = NULL;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    PPM_API_RESPONSE_EXTRA_INFO extra_info = {0};
    PPM_API_RESPONSE_EXTRA_INFO *extra_info_ptr = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LA_ExecuteRequest"));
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
            extra_info.info.dest_identifier = content_identifier;
            int_status =
                PPM_LA_AddBooking(request_handle, request_count,
                                    int_params_arr, &extra_info);
            break;
        case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
            /* Presently, extra info is used only for pust to PDL conversion,
               which returns content id*/
            extra_info.info.dest_identifier = content_identifier;
            int_status =
                PPM_LA_UpdateBookingProp(request_handle, request_count,
                                           int_params_arr, &extra_info);
            break;
        case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
            int_status =
                PPM_LA_CancelBooking(request_handle, request_count,
                                       int_params_arr);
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
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LA_DestroyRequest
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
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_DECLARE_FUNCTION(("PPM_LA_DestroyRequest"));
    PPM_LOG_FN_ENTRY();

    /* Not holding any data related to request, so nothing to free up */

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return (PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LA_EventHandler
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
static PPM_INT_STATUS PPM_LA_EventHandler(
                                uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        payload_length)
{
    PPM_DECLARE_FUNCTION(("PPM_LA_EventHandler"));
    PPM_LOG_FN_ENTRY();

    switch (event)
    {
     case PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS:
        PPM_LOG_INFO(("Received PLANNER DB event"));
        PPM_LA_PlannerDBNotificationHandler(payload, payload_length);
        break;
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
#if ((defined FEATURE_REMOTE_BOOKING) || (defined FEATURE_XPUSH))
     case PPM_LOCAL_AGENT_DATA2IRD_EVENT:
        PPM_LOG_INFO(("Received PPM_LOCAL_AGENT_DATA2IRD_EVENT event"));
        PPM_LA_Data2IRD_Handler(payload);
        break;
#endif
#if (defined(FEATURE_XPUSH) && !defined(FEATURE_TARGETTED_PUSH))
     case PPM_LOCAL_AGENT_CRID_EVENT:
        PPM_LOG_INFO(("PPM_LOCAL_AGENT_CRID_EVENT : CRID event NA"));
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
*  Function Name : PPM_LA_PlannerDBNotificationHandler
******************************************************************************/
/*!
*  \brief         EMD PlannerDB event notification from LPS
*
*  \param[in]     payload        - PlannerDB event payload
*  \param[in]     payload_length - length of XTV event payload
*
*  \return        None
*
******************************************************************************/
static void PPM_LA_PlannerDBNotificationHandler(const void          *payload,
                                           uint32_t             payload_length)
{
    PPM_DB_NOTIFY_PAYLOAD *pl = (PPM_DB_NOTIFY_PAYLOAD *)payload;

    PPM_DECLARE_FUNCTION(("PPM_LA_PlannerDBNotificationHandler"));
    PPM_LOG_FN_ENTRY();

    if (NULL != pl)
    {
        switch(pl->dbp_notify_pl.reason)
        {
            case DBP_NOTIFY_PROGRAM_DELETED:
            case DBP_NOTIFY_PROGRAM_ADDED:
            case DBP_NOTIFY_PROGRAM_UPDATED:
                PPM_LocalAgent_NotifyUpdate((void *)payload);
                break;
            case DBP_NOTIFY_PROGRAM_REMINDER:
                PPM_LA_REMINDER_handleXTVReminderNotification(pl->dbp_notify_pl.identifier);
                break;
            case DBP_NOTIFY_PROGRAM_RECORD_FAIL:
            case DBP_NOTIFY_PROGRAM_RECORD_START:
            case DBP_NOTIFY_PROGRAM_RECORD_STOP:
                break;
            default:
                break;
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
static void PPM_LocalAgent_NotifyUpdate(void *payload)
{
    PPM_DB_NOTIFY_PAYLOAD    *pl = (PPM_DB_NOTIFY_PAYLOAD *)payload;
    unsigned char content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    USHORT free_slot = INVALID_SLOT_NUMBER;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_NotifyUpdate"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        if (OK !=
            LPS_API_UTIL_GetContentIdentifierFromProgramId(pl->dbp_notify_pl.identifier, content_identifier))
        {
            PPM_LOG_FATAL(("Content idetifier fetch failed, restricting the update notification"));
            return;
        }

        /* Notification for planner item DELETE */
        if (DBP_NOTIFY_PROGRAM_DELETED == pl->dbp_notify_pl.reason)
        {
            PPM_LOG_INFO(("UPDATE EV : planner item deleted"));

            /* Refreshing reminder cache list maintaining in PPM
              *
              * In case of conflict scenarios, Application resolves the conflict through URCM, but internal PPM's
              * reminder list not getting updated. So removing that event throught the notifiation
              * 'DBP_NOTIFY_PROGRAM_DELETED'
              */
            if (PPM_API_BOOKING_TYPE_REMIND ==
                    (PPM_API_BOOKING_TYPE_REMIND & pl->update_notification_info.data.booking_type.type))
            {
                PPM_LA_REMINDER_ClearAutoTuneInformation(pl->dbp_notify_pl.identifier);
                if  (TRUE == PPM_LA_REMINDER_IsEventExistsInCache(pl->dbp_notify_pl.identifier, &free_slot))
                {
                    PPM_LA_REMINDER_ClearReminderInformation(pl->dbp_notify_pl.identifier);
                    PPM_LA_REMINDER_UpdateNextReminderEvent();
                    PPM_LA_REMINDER_UpdateReminders();
                }
            }

            pl->update_notification_info.event_notification_type =
                            PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED;
        }
        /* Notification for planner item UPDATE */
        else if (DBP_NOTIFY_PROGRAM_UPDATED ==
                 pl->dbp_notify_pl.reason)
        {
            PPM_LOG_INFO(("UPDATE EV : planner item updated"));
            pl->update_notification_info.event_notification_type =
                                PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED;

            pl->update_notification_info.data.property_changed =
                MAP2_PPMPropertyChangedNotificationType(pl->dbp_notify_pl.result.unsigned_val);
        }
        /* Notification for planner item ADD */
        else if (DBP_NOTIFY_PROGRAM_ADDED ==
                 pl->dbp_notify_pl.reason)
        {
            PPM_LOG_INFO(("ADDED EV : planner item added"));

            /* TODO : Handle LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification*/

            pl->update_notification_info.event_notification_type =
                                PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED;

            if ((PPM_API_BOOKING_TYPE_REMIND == pl->update_notification_info.data.booking_type.type) ||
                (PPM_API_BOOKING_TYPE_REMOTE_REMIND == pl->update_notification_info.data.booking_type.type))
            {
                PPM_LA_REMINDER_CheckForReminderNotification(pl->dbp_notify_pl.identifier);
            }
            /* TODO:: Needs to check for Record booking type updates */
        }

        PPM_NotifyUpdateEvent(content_identifier, &(pl->update_notification_info));
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}
/******************************************************************************
*  Function Name : PPM_LA_Data2IRD_Handler
******************************************************************************/
/*!
*  \brief         Handle Data2IRD planner action EMM in PPM local agent.
*
*  \param[in]     payload : data2ird payload
*
*  \return        void
*
******************************************************************************/
static void PPM_LA_Data2IRD_Handler(const void *payload)
{
    UBYTE *action_type = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_Data2IRD_Handler"));
    PPM_LOG_FN_ENTRY();

    if (payload != NULL)
    {
        action_type = (UBYTE *)payload;
        switch (*action_type)
        {
            /* TODO : YTI */
            default:
                PPM_LOG_ERROR(("Unhandled Data2IRD action action_type = [%d]", *action_type));
            break;
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}
/******************************************************************************
*  Function Name : PPM_LA_NotifySecExpiry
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
static PPM_INT_STATUS PPM_LA_NotifySecExpiry(void)
{
    /* LPS second handler trigger Auto tune notifications */
    LPS_API_SecondHandler();
    /* Updates cache info & removes expired reminder events from DBP */
    PPM_LA_REMINDER_SecondHandler();
    /* Notifying normal reminders to application */
    PPM_LA_REMINDER_NotifyReminders();

    return (PPM_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_LA_NotifySecExpiry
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
static void PPM_EMD_Callback(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload)
{
    PPM_DB_NOTIFY_PAYLOAD ppm_db_notify_payload = {{0}};

    PPM_DECLARE_FUNCTION(("PPM_EMD_Callback"));
    PPM_LOG_FN_ENTRY();

    if ((f_dbc_client_handle == client_handle) && (payload != NULL))
    {
        /* Temporary workaround until service,event,network DBs sends client notification
            with proper client handle */
        switch(((PPM_DB_NOTIFY_PAYLOAD *)payload)->dbp_notify_pl.reason)
        {
            case DBP_NOTIFY_PROGRAM_DELETED:
            case DBP_NOTIFY_PROGRAM_ADDED:
            case DBP_NOTIFY_PROGRAM_UPDATED:
            case DBP_NOTIFY_PROGRAM_REMINDER:
                PPM_LOG_INFO(("pl->reason %ld\n", ((DBP_NOTIFY_PL *)payload)->reason));

                ppm_db_notify_payload.dbp_notify_pl = *((DBP_NOTIFY_PL *)payload);

                PPM_DP_GetBookingTypeByProgID(((DBP_NOTIFY_PL *)payload)->identifier,
                    &ppm_db_notify_payload.update_notification_info.data.booking_type.type,
                    &ppm_db_notify_payload.update_notification_info.data.booking_type.strategy,
                    &ppm_db_notify_payload.update_notification_info.data.booking_type.recurrence);

                PPM_PostEventToPPMTask(PPM_LOCAL_AGENT_NOTIFY_XTV_EVENTS,
                                       (const void *) &ppm_db_notify_payload,
                                       sizeof(PPM_DB_NOTIFY_PAYLOAD));
                break;

            default:
                break;
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

static PPM_API_PROPERTY_CHANGED MAP2_PPMPropertyChangedNotificationType(
                                ULONG      property_changed)
{
    PPM_API_PROPERTY_CHANGED ppm_property_changed = PPM_API_PROPERTY_CHANGED_START;

    PPM_DECLARE_FUNCTION(("MAP2_PPMPropertyChangedNotificationType"));
    PPM_LOG_FN_ENTRY();

    switch (property_changed)
    {
     case EMD_PLANNER_PROP_KEEP_FLAG:
        ppm_property_changed = PPM_API_PROPERTY_CHANGED_KEEP_FLAG;
        break;

     default:
        break;
    }

    PPM_LOG_RETURN(("property_changed = [%ld], ppm_property_changed = [%d]",
                    property_changed, ppm_property_changed));

    return ppm_property_changed;
}

