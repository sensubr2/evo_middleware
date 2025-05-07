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
*  Project Name        : MHSI
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : mhsi_cc_mhch_int.c
*  Author              : Sairam Guddenti
*  Originated          : 21/04/2010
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
#include "apimhsi.h"

/* Intermodule Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cfg.h"

/* Intermodule Includes */
#include "mhsi_cc_mhch_if.h"
#include "mhsi_log.h"

/* Intramodule Includes */
#include "mhsi_cc_mhch_int.h"


/* This is to keep the staus of the application container */
MHSI_CC_MHCH_APP_CONT_STATE mhsi_cc_mhch_appl_cont_acquired = MHSI_CC_MHCH_APP_CONT_STATE_START;

extern MHSI_CC_MHCH_INT_SESSION_INFO g_mhsi_cc_mhch_session_info;

static MHSI_INT_STATUS MHSI_CC_mhch_RequestResume(MHSI_CC_MHCH_INT_REASON reason);

#ifdef MHSI_ENABLE_SYSTEMALARM
SYSTEMALARM_ALARM_HANDLE f_app_acquisition_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_AppContainerAcqAlarmCallback
 ******************************************************************************/
/*!
 *  \brief          Callback function for the alarm configured by the
 *                      MHSI_CC_mhch_SetAppContainerAcqAlarm() call.
 *
 ******************************************************************************/
static void MHSI_CC_mhch_AppContainerAcqAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle )
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_AppContainerAcqAlarmCallback");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Application container acquisition alarm has triggered"));
    MHSI_PostEventToMhsiTask(MHSI_CC_MHCH_EV_APP_ACQUISITION_ALARM, NULL, 0U);

    MHSI_LOG_FN_EXIT(0U);
}
#endif /* MHSI_ENABLE_SYSTEMALARM */

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_SetAppContainerAcqAlarm
 ******************************************************************************/
/*!
 *  \brief          Set alarm to be triggered if MHC does not send
 *                      MHC_API_EVENT_SESSION_AC_ACQUIRED event within the
 *                      timeout value configured in MHSI configuration file.
 *
 *  \note           The alarm is set only for Fusion build, where system alarm's
 *                      API is available.
 *
 *  \post           The alarm callback is called when alarm is triggered before
 *                      it was cancelled.
 *
 ******************************************************************************/
void MHSI_CC_mhch_SetAppContainerAcqAlarm(void)
{
#ifdef MHSI_ENABLE_SYSTEMALARM
    SYSTEMALARM_ALARM_INFO  alarm_info;
    MHSI_CFG_ALL_INFO      *p_cfg_info;
    SYSTEM_STATUS           system_status;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_SetAppContainerAcqAlarm");
    MHSI_LOG_FN_ENTRY();

    if (SYSTEMALARM_HANDLE_ILLEGAL != f_app_acquisition_alarm_handle)
    {
        MHSI_LOG_WARN(("Application container acquisition alarm was set before, but not canceled. Canceling it now ..."));
        MHSI_CC_mhch_CancelAppContainerAcqAlarm();
    }

    MHSI_CFG_RetrieveAllInfo(&p_cfg_info);

    alarm_info.alarm_data.rel_info.callback     = MHSI_CC_mhch_AppContainerAcqAlarmCallback;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.is_absolute                      = false;
    alarm_info.alarm_data.rel_info.timeout      = p_cfg_info->app_container_acq_timeout * 1000U;
    alarm_info.alarm_data.rel_info.user_data    = 0U;

    system_status = SYSTEMALARM_Set(&alarm_info, &f_app_acquisition_alarm_handle);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        MHSI_LOG_ERROR(("SYSTEMALARM_Set()=0x%08X", system_status));
    }
    else
    {
        MHSI_LOG_INFO1(("Set application container acquisition alarm to %u seconds", p_cfg_info->app_container_acq_timeout));
    }

    MHSI_LOG_FN_EXIT(0U);
#endif /* MHSI_ENABLE_SYSTEMALARM */
}

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_CancelAppContainerAcqAlarm
 ******************************************************************************/
/*!
 *  \brief  Cancels alarm set with the MHSI_CC_mhch_SetAppContainerAcqAlarm() call.
 *
 ******************************************************************************/
void MHSI_CC_mhch_CancelAppContainerAcqAlarm(void)
{
#ifdef MHSI_ENABLE_SYSTEMALARM
    SYSTEM_STATUS        system_status;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_CancelAppContainerAcqAlarm");
    MHSI_LOG_FN_ENTRY();

    if (SYSTEMALARM_HANDLE_ILLEGAL != f_app_acquisition_alarm_handle)
    {
        system_status = SYSTEMALARM_Cancel(f_app_acquisition_alarm_handle);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            MHSI_LOG_ERROR(("SYSTEMALARM_Cancel()=0x%08X", system_status));
        }
        f_app_acquisition_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    MHSI_LOG_FN_EXIT(0U);
#endif /* MHSI_ENABLE_SYSTEMALARM */
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_HandleListenerClientEvents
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
void MHSI_CC_mhch_HandleListenerClientEvents(
                                                    MHC_API_EVENT client_event,
                                                    MHSI_CC_MHC_PAYLOAD_INFO   *payload)
{
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;
    MHC_API_APPLICATION_INFO *mhc_app_info;
    uint32_t current_media_connection = 0U;

/*lint -e(715)*/
    MHSI_DECLARE_FUNCTION("MHSI_mhch_HandleListenerClientEvents");

    payload= payload;

    switch(client_event)
    {
        /*
         * Client Events are not required to handle, because there are
         * no callbacks for the client events to CC
         */
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
        {
            mhch_session_state = MHSI_CC_mhch_GetSessionState();
            mhc_app_info = (MHC_API_APPLICATION_INFO *)&payload->app_info;
            current_media_connection = MHSI_CC_GetCurrentMediaConnection();

            if(NULL != mhc_app_info)
            {
                MHSI_LOG_INFO1(("Received MHC_API_EVENT_CLIENT_APPLICATION_FOUND, session_state:0x%x, media_connection:0x%x, curr_media_conn:0x%x",
                                mhch_session_state,
                                mhc_app_info->media_connection,
                                current_media_connection));
                if ((mhch_session_state == MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED) &&
                    (current_media_connection == mhc_app_info->media_connection))
                {
                    (void)MHSI_CC_mhch_RequestResume(MHSI_CC_MHCH_INT_REASON_REASON_APPLICATION_FOUND);
                }
            }
        }
        break;
        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
        default:
        {
            MHSI_LOG_INFO3(("session event not handled 0x%X", client_event));
        }
        break;
    }
/*lint -save -e(715)*/
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_HandleListenerSessionEvents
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
void MHSI_CC_mhch_HandleListenerSessionEvents(
                                           MHC_API_EVENT session_event,
                                           MHSI_CC_MHC_PAYLOAD_INFO   *payload)
{
    MHC_API_STATUS                  mhc_status = payload->status;
    MHSI_CC_MHCH_INT_SESSION_STATE int_state;

    MHSI_DECLARE_FUNCTION("MHSI_mhch_HandleListenerSessionEvents");

    payload = payload; /* KW MISRA */
    /*
     * Only Session Related events are handled here.
     */
    switch(session_event)

    {
        /*
         * Application Container is acquired
         * Change the App Cont status to Acquired
         */
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
        {
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_AC_ACQUIRED"));
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();

            MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE_ACQUIRED);

            (void)MHSI_CC_mhch_SetSessionState(
                                MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING);
        }
        break;

        /*
         * Application Container version changed
         * Change the App Cont status to Acquired
         */
        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
        {
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_AC_VERSION_CHANGED"));
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();

            MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE_ACQUIRED);

            (void)MHSI_CC_mhch_SetSessionState(
                                   MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING);
        }
        break;

        /*
         * Application Container timed out
         * Change the App Cont status to Timed out
         */
        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
        {
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            MHSI_CC_mhch_UpdateAppContStatus(
                                    MHSI_CC_MHCH_APP_CONT_STATE_TIMED_OUT);
            (void)MHSI_CC_mhch_SetSessionState(
                                   MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING);

        }
        break;

        /*
         * The Event comes either Only if Client requests to suspend.
         * Suspend happens in the following cases:
         *  1. Signal Loss 2. Media Connection Change
         */
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
        {
            int_state = MHSI_CC_mhch_GetSessionState();
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS mhc_status 0x%X int_state:0x%X", mhc_status, int_state));

            if (((mhc_status == MHC_API_STATUS_OK) ||
                (mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE)) &&
                (int_state == MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING) &&
                (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING) &&
                (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED))
            {
                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED);
            }
            else
            {
                MHSI_LOG_INFO3(("FAIL: Session Suspended failed mhc_status 0x%X int_state 0x%X", mhc_status, int_state));
            }
        }
        break;

        /*
         * This Event comes when MHC responds to the resume request sent by MHSI.
         * MHC does not resume by itself, Client should resume it.
         */
        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
        {
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS mhc_status 0x%X", mhc_status));

            if(mhc_status == MHC_API_STATUS_OK)
            {
    /* Below macro define is added as temporary fix until proper solution available (CQ859636)  */
#ifdef VAR_APPID
                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING);

                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_RESUMED);
#else
                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_RESUMED);
#endif /* VAR_APPID */

                MHSI_LOG_INFO3(("MHC Resume Success"));
            }
            else
            {
                /* MHC failed to resume. MHCH state to be set to SUSPENDED.
                   MHSI state should be RUNNING and client should be notified  */

                /* Update MHCH State to suspended */
                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED);

                /* Request to update the MHSI state to RUNNING */
                MHSI_CC_mhch_RequestStateChange(MHSI_CC_SOURCE_STATE_RUNNING, MHSI_CC_SOURCE_STATUS_REASON_OK);

                MHSI_LOG_ERROR(("FAIL: Session Resume failed mhc_status 0x%X", mhc_status));
            }
        }
        break;

        /*
         * This Event comes as response of session destroy request from MHSI.
         * When session destroys, change the application contaniner status to default
         */
        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
        {
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS mhc_status 0x%X", mhc_status));

            if (mhc_status != MHC_API_STATUS_OK)
            {
                MHSI_LOG_ERROR(("FAIL: Session Destroy failed mhc status 0x%X, MHCH shall be moved to state CLOSED", mhc_status));
            }

            MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE_START);

            (void)MHSI_CC_mhch_SetSessionState(
                             MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED);
        }
        break;

        /*
         * The Event comes either Only if MHC suspends by itself
         * Suspend happens in the following cases:
         *  1. Signal Loss 2. Media Connection Change
         */
        case MHC_API_EVENT_SESSION_SUSPENDED:
        {
            int_state = MHSI_CC_mhch_GetSessionState();
            MHSI_LOG_INFO1(("MHC_API_EVENT_SESSION_SUSPENDED Session Suspended from MHC mhc_status 0x%X int_state 0x%X", mhc_status, int_state));

            if(((mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE) ||
               (mhc_status == MHC_API_STATUS_MEDIA_CONNECTION_LOST) ||
               (mhc_status == MHC_API_STATUS_MEDIA_CONNECTION_INVALID) ||
               (mhc_status == MHC_API_STATUS_APPLICATION_NOT_FOUND) ||
               (mhc_status == MHC_API_STATUS_APP_ID_OR_PID_INVALID)) &&
               (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING) &&
               (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED) &&
               (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING) &&
               (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED) &&
               (int_state != MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING))
            {
                (void)MHSI_CC_mhch_SetSessionState(
                                  MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED);
            }
            else
            {
                MHSI_LOG_INFO3(("FAIL: Session Suspended Not Handled mhc_status 0x%X int_state 0x%X", mhc_status, int_state));
            }
        }
        break;
        default:
        {
            MHSI_LOG_INFO3(("session event not handled 0x%X", session_event));
        }
        break;
    }
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_HandleListenerModuleEvents
 ******************************************************************************/
 /*!
 *  \brief          This function handles the events related to the file given
 *                      by MHC
 *
 *  \param[in]      session_event - event indicates the current status of session
 *  \param[in]      payload - payload contains information for the event.
 *  \param[in]      file_handle - unique handle to identify a file
 *
 *  \pre            Listener should be registered with MHC
 *
 *  \post           Respective calbacks will be called based on the handle type.
 *
 ******************************************************************************/
void MHSI_CC_mhch_HandleListenerModuleEvents(
                                           MHC_API_EVENT  module_event,
                                           MHSI_CC_MHC_PAYLOAD_INFO    *payload,
                                           MHC_API_HANDLE file_handle)
{
    /*lint -e(550) -e(715)*/
    MHC_API_MODULE_DATA *           module_data;
    MHSI_CC_FILE_COLLECETD_PL       open_payload;
    MHSI_CC_FILE_FAILURE_PL         fail_payload;
    MHSI_CC_FILE_CANCELLED_PL       cancel_payload;
    MHC_API_STATUS                  mhc_status;
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_mhch_HandleListenerModuleEvents");

    switch(module_event)
    {
        /*
         * This Event comes when a module if acquired by MHC.
         * payload will be having the null terminated file name
         * Upon this event CC will get a callback with the state
         * and reason, and file handle for which the file has acquired
         * And also the version of the file acquired is sent
         */
        case MHC_API_EVENT_MODULE_OPENED:
        {
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();

            module_data              = (MHC_API_MODULE_DATA*)&payload->module_data;
            open_payload.file_handle = file_handle;
            open_payload.reason      =
                               MHSI_CC_FILE_COLLECTION_STATUS_REASON_OK;
            open_payload.version     = module_data->version;

            status = MHSI_CC_mhch_SetFileState(
                                   file_handle,
                                   MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED,
                                   &open_payload);
        }
        break;

        /*
         * MHC deletes the module upon this event.So, there is no version.
         * CC will be informed for deleting module when listener
         * gets the delete request status event from MHC.
         * So, no need to delete module explicitly from CC.
         * Delete the data associated with the module handle in MHCH.
         */
        case MHC_API_EVENT_MODULE_TIMED_OUT:
        {
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();

            fail_payload.file_handle     = file_handle;
            fail_payload.reason =
                         MHSI_CC_FILE_COLLECTION_STATUS_REASON_TIME_OUT;

            status = MHSI_CC_mhch_SetFileState(
                                   file_handle,
                                   MHSI_CC_MHCH_INT_FILE_STATE_TIME_OUT,
                                   &fail_payload);
        }
        break;

        /*
         * MHC deletes the module upon this event.So, there is no version.
         * CC will get callback for deleting module also when listener
         * gets the delete request status event from MHC.
         * So, no need to delete module explicitly from CC.
         * Delete the data associated with the module handle in MHCH.
         */
        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
        {
            fail_payload.file_handle = file_handle;
            fail_payload.reason      =
               MHSI_CC_FILE_COLLECTION_STATUS_REASON_ACQUISITION_FAILURE;

            status = MHSI_CC_mhch_SetFileState(
                                   file_handle,
                                   MHSI_CC_MHCH_INT_FILE_STATE_FAILED,
                                   &fail_payload);
        }
        break;

        /*
         * This Event comes only when the module with the MHC is deleted
         */
        case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
        {
            /*lint -save -e923 */
            /* We are suppressing this because MHC itself sending it like this */
            mhc_status                 = (MHC_API_STATUS)payload->status;
            /*lint -restore */

            cancel_payload.file_handle = file_handle;

            if(mhc_status == MHC_API_STATUS_OK)
            {
                status = MHSI_CC_mhch_SetFileState(
                                       file_handle,
                                       MHSI_CC_MHCH_INT_FILE_STATE_DELETED,
                                       &cancel_payload);
            }
            else
            {
                MHSI_LOG_INFO3(("handle 0x%X mhc status 0x%X",
                      cancel_payload.file_handle,
                      mhc_status));
            }
        }
        break;

        /*
         * This Event comes only when there is a version update for the
         * file given for monitoring.
         */
        case MHC_API_EVENT_MODULE_VERSION_CHANGED:
        {
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();

            module_data              = (MHC_API_MODULE_DATA*)&payload->module_data;
            open_payload.file_handle = file_handle;
            open_payload.reason      =
                               MHSI_CC_FILE_COLLECTION_STATUS_REASON_OK;
            open_payload.version     = module_data->version;


            status = MHSI_CC_mhch_SetFileState(
                         file_handle,
                         MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED,
                         &open_payload);
        }
        break;

        /*
         * This Event comes when MHC closes the file.
         * The is closed when going for Monitoring.
         */
        case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
        {
            /*lint -save -e923 */
            /* We are suppressing this because MHC itself sending it like this */
            mhc_status = (MHC_API_STATUS)payload->status;
            /*lint -restore */

            if(mhc_status == MHC_API_STATUS_OK)
            {
                status = MHSI_CC_mhch_SetFileState(
                                file_handle,
                                MHSI_CC_MHCH_INT_FILE_STATE_CLOSED,
                                &cancel_payload);
            }
            else
            {
                MHSI_LOG_INFO3(("mhc status 0x%X", mhc_status));
            }
        }
        break;

        default:
        {
            MHSI_LOG_INFO3(("Module event not handled 0x%X", module_event));
        }
        break;
    }
/*lint -save -e(550) -e(715)*/
}

/* ULive01465718 - update mhch state in MHSI task context itself instead of doing
    it in MHC task context , this is to avoid sync issues between mhsi and mhc */
/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_ClientListener
 ******************************************************************************/
 /*!
 *  \brief          This function is registered as listener to MHC by MHCH.
 *                  It handles all the events posted by MHC and calls the
 *                  respective calbacks to SDAL to take action based on the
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
void MHSI_CC_mhch_ClientListener(
                        uint32_t            user_context,
                        MHC_API_HANDLE_TYPE handle_type,
                        MHC_API_HANDLE      file_handle,
                        MHC_API_EVENT       event,
                        MHC_API_TAG         payload )
{
    /*lint -e(550) -e(715) -e(529)*/
    MHSI_CC_MHCH_EVENT_PAYLOAD event_payload;
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_ClientListener");
#ifdef ENABLE_LP64_SUPPORT
    MHSI_LOG_INFO1(("handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X",
                    handle_type,
                    file_handle,
                    event,
                    (uintptr_t)payload));
#else
    MHSI_LOG_INFO1(("handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X",
                    handle_type,
                    file_handle,
                    event,
                    (uint32_t)payload));
#endif 

    event_payload.handle_type = handle_type;
    event_payload.file_handle = file_handle;
    event_payload.event       = event;

    (void)memset(&event_payload.listener_payload, 0, sizeof(event_payload.listener_payload));

    if(NULL != payload)
    {
        switch(handle_type)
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
                MHSI_LOG_ERROR(("Unknown type %d", handle_type));
            }
            break;
        }
    }

    if((MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS == event) &&
       (MHC_API_HANDLE_TYPE_CLIENT == handle_type))
    {
        MHSI_LOG_WARN(("Not posting event 0x%X", event));
    }
    else
    {
        status = MHSI_PostEventToMhsiTask(
                                          MHSI_CC_MHCH_EV_HANDLE_LISTENER,
                                          &event_payload,
                                          sizeof(MHSI_CC_MHCH_EVENT_PAYLOAD));
    }
    /*lint -save -e(550) -e(715) -e(529)*/
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_ConvertMHSIToMHCStorageType
 ******************************************************************************/
 /*!
 *  \brief          This function converts MHSI storage type to MHC storage type
 *
 *  \param[in]      storage_section - storage_section specifies the storage
 *                  area to store the file acquired
 *
 *  \return         returns the storage type in MHC storage type
 *                      MHC_API_MODULE_STORAGE_TYPE - mhc storage type
 *
 ******************************************************************************/
MHC_API_MODULE_STORAGE_TYPE MHSI_CC_mhch_ConvertMHSIToMHCStorageType(
                                    MHSI_API_STORAGE_FILE_SYSTEM storage_file_system)
{
    MHC_API_MODULE_STORAGE_TYPE storage_type = MHC_API_MODULE_STORAGE_TYPE_START;

    switch (storage_file_system)
    {
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            storage_type = MHC_API_MODULE_STORAGE_TYPE_BFS;
        }
        break;

        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            storage_type = MHC_API_MODULE_STORAGE_TYPE_POSIX;
        }
        break;

        default:
        break;
    }

    return (storage_type);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_ConvertMHCToMHSIStatus
 ******************************************************************************/
 /*!
 *  \brief          This function Converts the MHC api status to MHSI internal
 *                  status
 *
 *  \param[in]      mhc_status - mhc status returned by MHC function
 *
 *  \return         status - MHSI internal status
 *
 *  \post           MHC status will be converted into MHSI internal status
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_mhch_ConvertMHCToMHSIStatus(MHC_API_STATUS mhc_status)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_ConvertMHCToMHSIStatus");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("mhc_status 0x%x", mhc_status));
    switch(mhc_status)
    {
        case MHC_API_STATUS_MHC_ALREADY_INITIALIZED:
        case MHC_API_STATUS_MODULE_ALREADY_MONITORED:
        case MHC_API_STATUS_OK:
        {
            status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHC_API_STATUS_SESSION_INVALID_MEDIA_CONNECTION:
        {
            status = MHSI_INT_STATUS_INVALID_MEDIA_CONNECTION;
        }
        break;

        default:
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_AssignFileState
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which assigns the state
 *                  of a particular file based on file handle
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *  \param[in]      file_state - state of the file
 *
 *  \pre            Valid file handle should be present
 *
 *  \post           File will be moved to the respective state
 *
 ******************************************************************************/
void MHSI_CC_mhch_AssignFileState(
                                MHSI_CC_HANDLE              file_handle,
                                MHSI_CC_MHCH_INT_FILE_STATE file_collection_state)
{
    uint32_t*       file_state_ptr;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_AssignFileState");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file handle 0x%X file coll state 0x%X",
                     file_handle,
                     file_collection_state));

    status = MHSI_CC_mhch_GetFileStatePtr(file_handle, &file_state_ptr);

    if((status == MHSI_INT_STATUS_OK))
    {
        MHSI_ASSIGN_STATUS(file_state_ptr[0], file_collection_state);
    }
    MHSI_LOG_INFO3(("file state found 0x%X", status));

    MHSI_LOG_FN_EXIT(status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_SetFileState
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which Sets the state
 *                  of a particular file based on file handle
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *  \param[in]      file_state - state of the file
 *  \param[in]      payload - payload to give a callback to CC
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *
 *  \pre            Valid file handle should be present
 *
 *  \post           File will be moved to the respective state
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_mhch_SetFileState(
                                MHSI_CC_HANDLE              file_handle,
                                MHSI_CC_MHCH_INT_FILE_STATE file_collection_state,
                                void*                       payload)
{
    uint32_t*       file_state_ptr;
    uint32_t        file_collection_event = 0U;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool            give_callback = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_SetFileState");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_mhch_GetFileStatePtr(file_handle, &file_state_ptr);

    MHSI_LOG_INFO3(("monitoring for file GetFileState 0x%X for file 0x%X",status,file_handle));

    MHSI_LOG_PARAMS(("file handle 0x%X file state 0x%X payload 0x%X",
                     file_handle,
                     file_collection_state,
                     payload));

    if((status == MHSI_INT_STATUS_OK))
    {
        switch(file_collection_state)
        {
            case MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING:
            {
                /* No need of previous states, so, assign the new state */
                MHSI_ASSIGN_STATUS(
                                  file_state_ptr[0],
                                  MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING);

                status = MHSI_INT_STATUS_OK;
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED:
            {
                /*
                 * No need of previous states, so, assign the new state
                 * It will reset the acquiring state automatically if it is
                 * assigned
                 */
                    MHSI_SET_STATUS(
                                  file_state_ptr[0],
                                  MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED);

                file_collection_event = MHSI_CC_EV_FILE_COLLECTED;
                give_callback         = true;
                status                = MHSI_INT_STATUS_OK;
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_TIME_OUT:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING)
                {
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_TIME_OUT);

                    file_collection_event = MHSI_CC_EV_FILE_COLLECTION_FAILED;
                    give_callback         = true;
                    status                = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_FAILED:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING)
                {
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_FAILED);

                    file_collection_event = MHSI_CC_EV_FILE_COLLECTION_FAILED;
                    give_callback         = true;
                    status                = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_MONITORING:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_MONITORING)
                {
                    MHSI_LOG_INFO1(("This file is already in Monitored"));
                }
                else if((file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED) ||
                        (file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED))
                {
                    MHSI_RESET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED);

                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_MONITORING);

                    status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    /* To avoid Misra warning (Rule 14.10) */
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_MONITORING)
                {
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED);

                    file_collection_event = MHSI_CC_EV_FILE_VERSION_CHANGED;
                    give_callback         = true;
                    status                = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_DISABLE_MONITORING:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_MONITORING)
                {
                    MHSI_RESET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_MONITORING);

                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_DISABLE_MONITORING);

                    status                = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_CLOSING:
            {
                /*
                 * Need to chk the logic. Curently we are closing only for
                 * dir.db becoz we go for dir.db monitoring only
                 */
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED)
                {
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_CLOSING);

                    status = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_CLOSED:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_CLOSING)
                {
                    MHSI_RESET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_CLOSING);
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_CLOSED);

                    status = MHSI_INT_STATUS_OK;
                }
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_DELETING:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_DELETED)
                {
                    MHSI_CC_mhch_DeleteHandle(file_handle);
                    file_collection_event =
                                       MHSI_CC_EV_FILE_COLLECTION_CANCELLED;
                    give_callback         = true;
                }
                else
                {
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_DELETING);
                }

                status = MHSI_INT_STATUS_OK;
            }
            break;

            case MHSI_CC_MHCH_INT_FILE_STATE_DELETED:
            {
                if(file_state_ptr[0] & MHSI_CC_MHCH_INT_FILE_STATE_DELETING)
                {
                    MHSI_CC_mhch_DeleteHandle(file_handle);

                    file_collection_event =
                                       MHSI_CC_EV_FILE_COLLECTION_CANCELLED;
                    give_callback         = true;

                    /*
                     * Here no need to reset deleting state becoz we have
                     * already deleted file slot
                     */
                }
                else
                {
                     /*
                      * This else handles Timeout and Failed Cases.
                      * No need to have separate condn check
                      */
                    MHSI_SET_STATUS(
                                    file_state_ptr[0],
                                    MHSI_CC_MHCH_INT_FILE_STATE_DELETED);
                }
                status = MHSI_INT_STATUS_OK;
            }
            break;

            default:
            {
                MHSI_LOG_INFO3(("file state not handled 0x%X", file_collection_event));
            }
            break;
        }
    }

    if(give_callback)
    {
        MHSI_CC_mhch_FileCollectionStatusCalback(
                                                 file_collection_event,
                                                 payload);
    }

    if(status != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Set File State failed file_handle 0x%X file_collection_state 0x%X status 0x%X",
              file_handle,
              file_collection_state,
              status));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_UpdateAppContStatus
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which Sets the status
 *                  of the application containetr
 *
 *  \param[in]      ac_acquired - unique handle to identify the file
 *
 ******************************************************************************/
void MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE ac_acquired)
{
    mhsi_cc_mhch_appl_cont_acquired = ac_acquired;
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetAppContStatus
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
MHSI_CC_MHCH_APP_CONT_STATE MHSI_CC_mhch_GetAppContStatus(void)
{
    return (mhsi_cc_mhch_appl_cont_acquired);
}

#ifdef MHSI_GLOBAL_DATA_PRINT
void MHSI_Print_MHCH_Int_Stats(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_Print_MHCH_Int_Stats");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FATAL((" %u", mhsi_cc_mhch_appl_cont_acquired));
}
#endif

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_RequestResume
 ******************************************************************************/
 /*!
 *  \brief         This is an internal function to MHCH which requests MHSI resume
 *
 *  \param[in]  reason - The reason behind requesting Resume (enum MHSI_CC_MHCH_INT_REASON)
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_mhch_RequestResume(MHSI_CC_MHCH_INT_REASON reason)
{
    MHSI_INT_STATUS   status  = MHSI_INT_STATUS_OK;
    MHSI_CC_MHCH_INT_EVENT_PL mhch_int_event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_RequestResume");
    MHSI_LOG_FN_ENTRY();

    mhch_int_event_payload.action = MHSI_CC_MHCH_INT_ACTION_RESUME;
    mhch_int_event_payload.reason = reason;

    /* Post the Start event to MHSI Task */
    status = MHSI_PostEventToMhsiTask(
                            MHSI_CC_EV_SDAL_HANDLE_EVENT,
                            &mhch_int_event_payload,
                            sizeof(MHSI_CC_MHCH_INT_EVENT_PL));
    if(status != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Failed while posting event MHSI_CC_EV_SDAL_HANDLE_EVENT for Resume with reason:0x%x, status:0x%X",
                        reason,
                        status));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}
