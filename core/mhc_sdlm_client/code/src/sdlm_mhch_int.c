/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHC SDLM Client
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : sdlm_mhch_int.c
*  Author              : Shiv Kedia
*  Originated          : 27/08/2016
*
*  Description         : This file is internal to the MHC Handler.
*                      : This file has the listener which is to be registered
*                      : with MHC and all the event handlers posted by MHC.
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemalarm.h"

/* API Includes */
#include "apimhc.h"
//#include "apisdlm.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
//#include "sdlm_cc_iftoqc.h"
#include "sdlm_cc_internal.h"
#include "sdlm_cfg.h"

/* Intermodule Includes */
#include "sdlm_mhch_if.h"
#include "sdlm_log.h"

/* Intramodule Includes */
#include "sdlm_mhch_int.h"
#include "sdlm_module_handler.h"

/* This is to keep the staus of the application container */
SDLM_MHCH_APP_CONT_STATE sdlm_cc_mhch_appl_cont_acquired = SDLM_MHCH_APP_CONT_STATE_START;

extern SDLM_MHCH_INT_SESSION_INFO g_sdlm_mhch_session_info;

static SDLM_INT_STATUS SDLM_mhch_RequestResume(SDLM_MHCH_INT_REASON reason);

#ifdef SDLM_ENABLE_SYSTEMALARM
SYSTEMALARM_ALARM_HANDLE f_app_acquisition_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

/*******************************************************************************
 *  Function Name : SDLM_mhch_AppContainerAcqAlarmCallback
 ******************************************************************************/
/*!
 *  \brief          Callback function for the alarm configured by the
 *                      SDLM_mhch_SetAppContainerAcqAlarm() call.
 *
 ******************************************************************************/
static void SDLM_mhch_AppContainerAcqAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle )
{
    SDLM_DECLARE_FUNCTION("SDLM_mhch_AppContainerAcqAlarmCallback");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("Application container acquisition alarm has triggered"));
    SDLM_PostEventToSDLMTask(SDLM_CC_MHCH_EV_APP_ACQUISITION_ALARM, NULL, 0U);

    SDLM_LOG_FN_EXIT(0U);
}
#endif /* SDLM_ENABLE_SYSTEMALARM */

/*******************************************************************************
 *  Function Name : SDLM_mhch_SetAppContainerAcqAlarm
 ******************************************************************************/
/*!
 *  \brief          Set alarm to be triggered if MHC does not send
 *                      MHC_API_EVENT_SESSION_AC_ACQUIRED event within the
 *                      timeout value configured in SDLM configuration file.
 *
 *  \note           The alarm is set only for Fusion build, where system alarm's
 *                      API is available.
 *
 *  \post           The alarm callback is called when alarm is triggered before
 *                      it was cancelled.
 *
 ******************************************************************************/
void SDLM_mhch_SetAppContainerAcqAlarm(void)
{
#ifdef SDLM_ENABLE_SYSTEMALARM
    SYSTEMALARM_ALARM_INFO  alarm_info;
    SDLM_CFG_ALL_INFO      *p_cfg_info;
    SYSTEM_STATUS           system_status;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_SetAppContainerAcqAlarm");
    SDLM_LOG_FN_ENTRY();

    if (SYSTEMALARM_HANDLE_ILLEGAL != f_app_acquisition_alarm_handle)
    {
        SDLM_LOG_WARN(("Application container acquisition alarm was set before, but not canceled. Canceling it now ..."));
        SDLM_mhch_CancelAppContainerAcqAlarm();
    }

    SDLM_CFG_RetrieveAllInfo(&p_cfg_info);

    alarm_info.alarm_data.rel_info.callback     = SDLM_mhch_AppContainerAcqAlarmCallback;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.is_absolute                      = false;
    alarm_info.alarm_data.rel_info.timeout      = p_cfg_info->app_container_acq_timeout * 1000U;
    alarm_info.alarm_data.rel_info.user_data    = 0U;

    system_status = SYSTEMALARM_Set(&alarm_info, &f_app_acquisition_alarm_handle);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        SDLM_LOG_ERROR(("SYSTEMALARM_Set()=0x%08X", system_status));
    }
    else
    {
        SDLM_LOG_INFO(("Set application container acquisition alarm to %u seconds", p_cfg_info->app_container_acq_timeout));
    }

    SDLM_LOG_FN_EXIT(0U);
#endif /* SDLM_ENABLE_SYSTEMALARM */
}

/*******************************************************************************
 *  Function Name : SDLM_mhch_CancelAppContainerAcqAlarm
 ******************************************************************************/
/*!
 *  \brief  Cancels alarm set with the SDLM_mhch_SetAppContainerAcqAlarm() call.
 *
 ******************************************************************************/
void SDLM_mhch_CancelAppContainerAcqAlarm(void)
{
#ifdef SDLM_ENABLE_SYSTEMALARM
    SYSTEM_STATUS        system_status;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_CancelAppContainerAcqAlarm");
    SDLM_LOG_FN_ENTRY();

    if (SYSTEMALARM_HANDLE_ILLEGAL != f_app_acquisition_alarm_handle)
    {
        system_status = SYSTEMALARM_Cancel(f_app_acquisition_alarm_handle);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            SDLM_LOG_ERROR(("SYSTEMALARM_Cancel()=0x%08X", system_status));
        }
        f_app_acquisition_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    SDLM_LOG_FN_EXIT(0U);
#endif /* SDLM_ENABLE_SYSTEMALARM */
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_HandleListenerClientEvents
 ******************************************************************************/
 /*!
 *  \brief          This function handles the events related to the client given
 *                      by MHC
 *
 *  \param[in]      client_event - event indicates the current status of client
 *  \param[in]      payload - payload contains information for the event.
 *
 *  \pre            Listener should be registered with MHC
 *
 *  \post           Respective calbacks will be called based on the handle type.
 *
 ******************************************************************************/
void SDLM_mhch_HandleListenerClientEvents(
                                                    MHC_API_EVENT client_event,
                                                    SDLM_MHC_PAYLOAD_INFO   *payload)
{
    SDLM_MHCH_INT_SESSION_STATE mhch_session_state;
    MHC_API_APPLICATION_INFO *mhc_app_info;
    uint32_t current_media_connection = 0U;

/*lint -e(715)*/
    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleListenerClientEvents");

    payload= payload;

    switch(client_event)
    {
        /*
         * Client Events are not required to handle, because there are
         * no callbacks for the client events to CC
         */
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
        {
            mhch_session_state = SDLM_mhch_GetSessionState();
            mhc_app_info = (MHC_API_APPLICATION_INFO *)&payload->app_info;
            current_media_connection = SDLM_mhch_GetCurrentMediaConnection();

            if(NULL != mhc_app_info)
            {
                SDLM_LOG_INFO(("Received MHC_API_EVENT_CLIENT_APPLICATION_FOUND, session_state:0x%x, media_connection:0x%x, curr_media_conn:0x%x",
                                mhch_session_state,
                                mhc_app_info->media_connection,
                                current_media_connection));
                if ((mhch_session_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDED) &&
                    (current_media_connection == mhc_app_info->media_connection))
                {
                    (void)SDLM_mhch_RequestResume(SDLM_MHCH_INT_REASON_REASON_APPLICATION_FOUND);
                }
            }
        }
        break;
        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
        default:
        {
            SDLM_LOG_INFO(("session event not handled 0x%X", client_event));
        }
        break;
    }
/*lint -save -e(715)*/
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_HandleListenerSessionEvents
 ******************************************************************************/
 /*!
 *  \brief          This function handles the events related to the session given
 *                      by MHC
 *
 *  \param[in]      session_event - event indicates the current status of session
 *  \param[in]      payload - payload contains information for the event.
 *
 *  \pre            Listener should be registered with MHC
 *
 *  \post           Respective calbacks will be called based on the handle type.
 *
 ******************************************************************************/
void SDLM_mhch_HandleListenerSessionEvents(
                                           MHC_API_EVENT session_event,
                                           SDLM_MHC_PAYLOAD_INFO   *payload)
{
    MHC_API_STATUS                  mhc_status = payload->status;
    SDLM_MHCH_INT_SESSION_STATE int_state;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_HandleListenerSessionEvents");

    payload = payload; /* KW MISRA */
    /*
     * Only Session Related events are handled here.
     */
    SDLM_LOG_INFO(("SDLM_mhch_HandleListenerSessionEvents session_event=%d",session_event));
    switch(session_event)

    {
        /*
         * Application Container is acquired
         * Change the App Cont status to Acquired
         */
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
        {
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_AC_ACQUIRED"));

            SDLM_mhch_CancelAppContainerAcqAlarm();

            SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE_ACQUIRED);

            (void)SDLM_mhch_SetSessionState(
                                SDLM_MHCH_INT_SESSION_STATE_RUNNING);
            (void) SDLM_MHCH_AppContainerHandler(TRUE);

        }
        break;

        /*
         * Application Container version changed
         * Change the App Cont status to Acquired
         */
        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
        {
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_AC_VERSION_CHANGED"));
            SDLM_mhch_CancelAppContainerAcqAlarm();

            SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE_ACQUIRED);

            (void)SDLM_mhch_SetSessionState(
                                   SDLM_MHCH_INT_SESSION_STATE_RUNNING);
        }
        break;

        /*
         * Application Container timed out
         * Change the App Cont status to Timed out
         */
        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
        {
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            SDLM_mhch_UpdateAppContStatus(
                                    SDLM_MHCH_APP_CONT_STATE_TIMED_OUT);
            (void)SDLM_mhch_SetSessionState(
                                   SDLM_MHCH_INT_SESSION_STATE_RUNNING);

        }
        break;

        /*
         * The Event comes either Only if Client requests to suspend.
         * Suspend happens in the following cases:
         *  1. Signal Loss 2. Media Connection Change
         */
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
        {
            int_state = SDLM_mhch_GetSessionState();
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS mhc_status 0x%X", mhc_status));

            if (((mhc_status == MHC_API_STATUS_OK) ||
                (mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE)) &&
                (int_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDING) &&
                (int_state != SDLM_MHCH_INT_SESSION_STATE_CLOSING) &&
                (int_state != SDLM_MHCH_INT_SESSION_STATE_CLOSED))
            {
                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_SUSPENDED);
            }
            else
            {
                SDLM_LOG_INFO(("FAIL: Session Suspended failed mhc_status 0x%X", mhc_status));
            }
        }
        break;

        /*
         * This Event comes when MHC responds to the resume request sent by SDLM.
         * MHC does not resume by itself, Client should resume it.
         */
        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
        {
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS mhc_status 0x%X", mhc_status));

            if(mhc_status == MHC_API_STATUS_OK)
            {
    /* Below macro define is added as temporary fix until proper solution available (CQ859636)  */
#ifdef VAR_APPID
                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_RESUMING);

                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_RESUMED);
#else
                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_RESUMED);
#endif /* VAR_APPID */

                SDLM_LOG_INFO(("MHC Resume Success"));

            }
            else
            {
                /* MHC failed to resume. MHCH state to be set to SUSPENDED.
                   SDLM state should be RUNNING and client should be notified  */

                /* Update MHCH State to suspended */
                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_SUSPENDED);

                SDLM_LOG_ERROR(("FAIL: Session Resume failed mhc_status 0x%X", mhc_status));
            }
        }
        break;

        /*
         * This Event comes as response of session destroy request from SDLM.
         * When session destroys, change the application contaniner status to default
         */
        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
        {
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS mhc_status 0x%X", mhc_status));

            if (mhc_status != MHC_API_STATUS_OK)
            {
                SDLM_LOG_ERROR(("FAIL: Session Destroy failed mhc status 0x%X, MHCH shall be moved to state CLOSED", mhc_status));
            }

            SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE_START);

            (void)SDLM_mhch_SetSessionState(
                             SDLM_MHCH_INT_SESSION_STATE_CLOSED);
        }
        break;

        /*
         * The Event comes either Only if MHC suspends by itself
         * Suspend happens in the following cases:
         *  1. Signal Loss 2. Media Connection Change
         */
        case MHC_API_EVENT_SESSION_SUSPENDED:
        {
            int_state = SDLM_mhch_GetSessionState();
            SDLM_LOG_INFO(("MHC_API_EVENT_SESSION_SUSPENDED Session Suspended from MHC mhc_status 0x%X", mhc_status));

            if(((mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE) ||
               (mhc_status == MHC_API_STATUS_MEDIA_CONNECTION_LOST) ||
               (mhc_status == MHC_API_STATUS_MEDIA_CONNECTION_INVALID) ||
               (mhc_status == MHC_API_STATUS_APPLICATION_NOT_FOUND) ||
               (mhc_status == MHC_API_STATUS_APP_ID_OR_PID_INVALID)) &&
               (int_state != SDLM_MHCH_INT_SESSION_STATE_CLOSING) &&
               (int_state != SDLM_MHCH_INT_SESSION_STATE_CLOSED) &&
               (int_state != SDLM_MHCH_INT_SESSION_STATE_SUSPENDING) &&
               (int_state != SDLM_MHCH_INT_SESSION_STATE_SUSPENDED) &&
               (int_state != SDLM_MHCH_INT_SESSION_STATE_RESUMING))
            {
                (void)SDLM_mhch_SetSessionState(
                                  SDLM_MHCH_INT_SESSION_STATE_SUSPENDED);
            }
            else
            {
                SDLM_LOG_INFO(("FAIL: Session Suspended Not Handled mhc_status 0x%X", mhc_status));
            }
        }
        break;
        default:
        {
            SDLM_LOG_INFO(("session event not handled 0x%X", session_event));
        }
        break;
    }
}


 /*******************************************************************************
 *  Function Name : SDLM_mhch_ClientListener
 ******************************************************************************/
 /*!
 *  \brief          This function is registered as listener to MHC by MHCH.
 *                  It handles all the events posted by MHC and calls the
 *                  respective calbacks to SDLM to take action based on the
 *                  state changes of source and file
 *
 *  \param[in]      user_context - user context (Not used Currently)
 *  \param[in]      handle_type - handle type specifies for which handle the
 *                      event is posted Ex: client, session, module
 *  \param[in]      file_handle - unique handle to identify a file
 *  \param[in]      event - event indicates the current status of the file
 *  \param[in]      payload - payload contains information for the event.
 *
 *  \pre            Listener should be registered with MHC
 *
 *  \post           Respective calbacks will be called based on the handle type.
 *
 ******************************************************************************/
void SDLM_mhch_ClientListener(
                        uint32_t            user_context,
                        MHC_API_HANDLE_TYPE handle_type,
                        MHC_API_HANDLE      file_handle,
                        MHC_API_EVENT       event,
                        MHC_API_TAG         payload )
{
    /*lint -e(550) -e(715) -e(529)*/
    SDLM_MHCH_EVENT_PAYLOAD event_payload;
    SDLM_INT_STATUS         status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_ClientListener");
#ifdef ENABLE_LP64_SUPPORT
        SDLM_LOG_INFO(("handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X",
                    handle_type,
                    file_handle,
                    event,
                    (void *)payload));
#else
    SDLM_LOG_INFO(("handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X",
                    handle_type,
                    file_handle,
                    event,
                    (uint32_t)payload));
#endif /* ENABLE_LP64_SUPPORT */
    event_payload.handle_type = handle_type;
    event_payload.file_handle = file_handle;
    event_payload.event       = event;

    (void)memset(&event_payload.listener_payload, 0, sizeof(event_payload.listener_payload));

    if (NULL != payload)
    {
        switch (handle_type)
        {
            case MHC_API_HANDLE_TYPE_CLIENT:
            {
                switch(event)
                {
                    case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                    case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
                    {
                        event_payload.listener_payload.status =(MHC_API_STATUS)payload;
                    }
                    break;

                    case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                    {
                        event_payload.listener_payload.app_info = (*(MHC_API_APPLICATION_INFO*)payload);
                    }
                    break;

                    default:
                        break;
                }
            }
            break;

            case MHC_API_HANDLE_TYPE_SESSION:
            {
                event_payload.listener_payload.status = (MHC_API_STATUS)payload;
            }
            break;

            case MHC_API_HANDLE_TYPE_MODULE:
            {
                switch(event)
                {
                    case MHC_API_EVENT_MODULE_OPENED:
                    {
                        event_payload.listener_payload.module_data = (*(MHC_API_MODULE_DATA*)payload);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_VERSION_CHANGED:
                    {
                        event_payload.listener_payload.module_data.version = (*(uint8_t*)payload);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
                    case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                    {
                        event_payload.listener_payload.status = (MHC_API_STATUS)payload;
                    }
                    break;

                    default:
                    break;
                }
            }
            break;

            default:
            {
                SDLM_LOG_ERROR(("Unknown type %d", handle_type));
            }
            break;
        }
    }

    if ((MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS == event) &&
       (MHC_API_HANDLE_TYPE_CLIENT == handle_type))
    {
        SDLM_LOG_WARN(("Not posting event 0x%X", event));
    }
    else
    {
        status = SDLM_PostEventToSDLMTask(
                                          SDLM_CC_MHCH_EV_HANDLE_LISTENER,
                                          &event_payload,
                                          sizeof(SDLM_MHCH_EVENT_PAYLOAD));
    }
    /*lint -save -e(550) -e(715) -e(529)*/
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_ConvertMHCToSDLMStatus
 ******************************************************************************/
 /*!
 *  \brief          This function Converts the MHC api status to SDLM internal
 *                  status
 *
 *  \param[in]      mhc_status - mhc status returned by MHC function
 *
 *  \return         status - SDLM internal status
 *
 *  \post           MHC status will be converted into SDLM internal status
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_mhch_ConvertMHCToSDLMStatus(MHC_API_STATUS mhc_status)
{
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_ConvertMHCToSDLMStatus");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("mhc_status 0x%x", mhc_status));
    switch (mhc_status)
    {
        case MHC_API_STATUS_MHC_ALREADY_INITIALIZED:
        case MHC_API_STATUS_MODULE_ALREADY_MONITORED:
        case MHC_API_STATUS_OK:
        {
            status = SDLM_INT_STATUS_OK;
        }
        break;

        case MHC_API_STATUS_SESSION_INVALID_MEDIA_CONNECTION:
        {
            status = SDLM_INT_STATUS_INVALID_MEDIA_CONNECTION;
        }
        break;

        default:
        break;
    }

    SDLM_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_UpdateAppContStatus
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which Sets the status
 *                  of the application containetr
 *
 *  \param[in]      ac_acquired - unique handle to identify the file
 *
 ******************************************************************************/
void SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE ac_acquired)
{
    sdlm_cc_mhch_appl_cont_acquired = ac_acquired;
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_GetAppContStatus
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which returns the
 *                  status of the application containetr
 *
 *  \return         bool - Tells whether application ontainer acquired or not
 *                      true - application container acquired
 *                      false - application container not acquired
 *
 ******************************************************************************/
SDLM_MHCH_APP_CONT_STATE SDLM_mhch_GetAppContStatus(void)
{
    return (sdlm_cc_mhch_appl_cont_acquired);
}

#ifdef SDLM_GLOBAL_DATA_PRINT
void SDLM_Print_MHCH_Int_Stats(void)
{
    SDLM_DECLARE_FUNCTION("SDLM_Print_MHCH_Int_Stats");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_FATAL((" %u", sdlm_cc_mhch_appl_cont_acquired));
}
#endif

/*******************************************************************************
 *  Function Name : SDLM_mhch_RequestResume
 ******************************************************************************/
 /*!
 *  \brief         This is an internal function to MHCH which requests SDLM resume
 *
 *  \param[in]  reason - The reason behind requesting Resume (enum SDLM_MHCH_INT_REASON)
 *
 ******************************************************************************/
static SDLM_INT_STATUS SDLM_mhch_RequestResume(SDLM_MHCH_INT_REASON reason)
{
    SDLM_INT_STATUS   status  = SDLM_INT_STATUS_OK;
    SDLM_MHCH_INT_EVENT_PL mhch_int_event_payload;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_RequestResume");
    SDLM_LOG_FN_ENTRY();

    mhch_int_event_payload.action = SDLM_MHCH_INT_ACTION_RESUME;
    mhch_int_event_payload.reason = reason;

    /* Post the Start event to SDLM Task */
    status = SDLM_PostEventToSDLMTask(
                            SDLM_CC_EV_RESUME_SDLM,
                            &mhch_int_event_payload,
                            sizeof(SDLM_MHCH_INT_EVENT_PL));
    if(status != SDLM_INT_STATUS_OK)
    {
        SDLM_LOG_ERROR(("Failed while posting event SDLM_EV_SDAL_HANDLE_EVENT for Resume with reason:0x%x, status:0x%X",
                        reason,
                        status));
    }

    SDLM_LOG_FN_EXIT(status);

    return(status);
}

 /*******************************************************************************
 *  Function Name : SDLM_mhch_HDDFormatEventListener
 ******************************************************************************/
 /*!
 *  \brief          This function listen to Format notification 
                                from Xdevman
 *
 ******************************************************************************/
void SDLM_mhch_HDDFormatEventListener()
{
     SDLM_INT_STATUS   status  = SDLM_INT_STATUS_OK;
     SDLM_DECLARE_FUNCTION("SDLM_mhch_HDDFormatEventListener");
     SDLM_LOG_FN_ENTRY();

     /* Post the Start event to SDLM Task */
     status = SDLM_PostEventToSDLMTask(SDLM_CC_MHCH_EV_HDD_FORMAT_STARTED, NULL, 0U);
     if(status != SDLM_INT_STATUS_OK)
     {
        SDLM_LOG_ERROR(("Failed while posting event SDLM_CC_MHCH_EV_HDD_FORMAT_STARTED status:0x%X",status));
     }
     SDLM_LOG_FN_EXIT(0U);
}


