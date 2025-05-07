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
*  File Name           : mhsi_cc_mhch.c
*  Author              : Sairam Guddenti
*  Originated          : 20/04/2010
*
*  Description         : This file is an interface between Content Controller(CC)
*                      : and MHC. All the calls to MHC will be passed through
*                      : MHCH. MHCH registers a listener for callbacks from MHC
*                      : On events received from MHC, MHC handler will call the
*                      : callbacks registered by Content Controller.
*                      : MHCH maintains internal state machines for source and
*                      : file, which is used for performing a particular
*                      : operation requested by CC.
*                      : MHCH Provides interface to all run level requests, start,
*                      : stop, pause, resume and assign connection.
*
******************************************************************************/

/* General Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <unistd.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemutil_thread.h"

/* API Includes */
#include "apimhc.h"
#include "apimhsi.h"

/* Intermodule Includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"

/* Intermodule Includes */
#include "mhsi_cc_mhch_if.h"
#include "mhsi_log.h"

/* Intramodule Includes */
#include "mhsi_cc_mhch_int.h"

/*!
 *  \brief  global array of structures holds the file handle file name and file
 *          state
 */
MHSI_CC_MHCH_FILE_INFO f_mhsi_mhch_fileinfo[MHSI_MHCH_MAX_NUMBER_OF_FILES];

/*!
 *  \brief  Pointer holds the address of the global file name handle structure
 */
MHSI_CC_MHCH_FILE_INFO* f_mhsi_mhch_fileinfoptr;

/*!
 *  \brief  Global structure holds the client handle, sesison handle and state
 *          of the session.
 */
MHSI_CC_MHCH_INT_SESSION_INFO g_mhsi_cc_mhch_session_info;

/*!
 *  \brief  calback functions registered by SDAL to notify session and file,
 *          state and reason to CC.
 */
MHSI_CC_MHCH_NOTIFY_TO_CC_CB f_mhsi_cc_mhch_notify_cc_handlers;


static MHSI_CC_MHCH_INT_FILE_STATE MHSI_CC_mhch_GetFileState(
                        MHSI_CC_HANDLE file_handle);

static MHSI_INT_STATUS MHSI_CC_MHCH_Reset(void);

static uint8_t MHSI_CC_mhch_GetFreeSlotInFileList(void);

static void MHSI_CC_mhch_StateChangeCalback(
                        MHSI_CC_SOURCE_STATE         session_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason);

/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_HandleRunLevel
 ******************************************************************************/
 /*!
 *  \brief          MHCH RunLevel to be handled.
 *
 *                  This is Synchronous call.
 *
 *  \param[in]      mhsi_api_runlevel - MHSI API RUN LEVEL
 *                  MHSI_API_RUN_LEVEL_INITIALISE - Initialize the internal
 *                      structures, variables to default values.
 *                  MHSI_API_RUN_LEVEL_PREPARE - Nothing to be done.
 *                  MHSI_API_RUN_LEVEL_ACTIVE - Initialize MHC. If it is
 *                      successful, create Client with MHC for notifications.
 *                  MHSI_API_RUN_LEVEL_PVR - Nothing to do.
 *                  MHSI_API_RUN_LEVEL_STANDBY - Nothing to be done.
 *                  MHSI_API_RUN_LEVEL_SHUTDOWN - Destory the client created
 *                      with MHC. If success terminate MHC and reset all the
 *                      internal stuructures and variable to default.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_HandleRunLevel(MHSI_API_RUN_LEVEL mhsi_api_runlevel)
{
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_OK;
    MHC_API_TAG         data = NULL;
    MHC_API_STATUS      mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_CLIENT_INFO client_info;
    MHSI_CFG_INFO       cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_HandleRunLevel");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("MHSI_CC_MHCH_HandleRunLevel %u", mhsi_api_runlevel));

    switch (mhsi_api_runlevel)
    {
        case MHSI_API_RUN_LEVEL_INITIALISE:
        {
            (void)MHSI_CC_MHCH_Reset();
            (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_IDLE);
        }
        break;

        case MHSI_API_RUN_LEVEL_PREPARE:
        case MHSI_API_RUN_LEVEL_PVR:
        case MHSI_API_RUN_LEVEL_STANDBY:
        {
            /* nothing to do */
        }
        break;

        case MHSI_API_RUN_LEVEL_ACTIVE:
        {
            /*
             * Initializing MHCH to default
             */
            mhc_status    = MHC_API_Init(data);
            status = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

            if(status == MHSI_INT_STATUS_OK)
            {
            	MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MHSI_APPLICATION_NAME, &cfg_info);

                strcpy((char*)client_info.app_name, (char*)&cfg_info.application_name[0]);
                client_info.listener = MHSI_CC_mhch_ClientListener;
                client_info.user_context = 0U;

                mhc_status    = MHC_API_CLIENT_CreateClient(
                                    &client_info,
                                    &(g_mhsi_cc_mhch_session_info.mhch_client_handle));

                status = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);
                if(status != MHSI_INT_STATUS_OK)
                {
                    MHSI_LOG_FATAL(("MHC_API_CLIENT_CreateClient Failed mhc_status 0x%X status 0x%X",
                                     mhc_status,
                                     status));
                }
            }
            else
            {
                MHSI_LOG_FATAL(("MHC_API_Init Failed: mhc status 0x%X, Status 0x%X ", mhc_status, status));
            }
        }
        break;

        case MHSI_API_RUN_LEVEL_SHUTDOWN:
        {
            if(g_mhsi_cc_mhch_session_info.mhch_client_handle != MHC_API_INVALID_HANDLE)
            {
                mhc_status    = MHC_API_CLIENT_DestroyClient(
                                    g_mhsi_cc_mhch_session_info.mhch_client_handle);
                if ( MHC_API_STATUS_OK == mhc_status )
                {
                    g_mhsi_cc_mhch_session_info.mhch_client_handle = MHC_API_INVALID_HANDLE;
                    mhc_status    = MHC_API_Term(data);
                    MHSI_LOG_INFO3(("MHC Term: Status:%X ", mhc_status ));
                }
                else
                {
                    MHSI_LOG_ERROR(("MHC API DestroyClient Failed: Status:%X ", mhc_status ));
                }
                /* convert MHC status to MHSI status */
                status = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);
            }
            /*
             * Initializing MHCH to default
             */
            (void)MHSI_CC_MHCH_Reset();
        }
        break;

        case MHSI_API_RUN_LEVEL_START:
        case MHSI_API_RUN_LEVEL_END:
        default:
        {
            MHSI_LOG_ERROR(("MHSI_CC_MHCH_HandleRunLevel Runlevel Not Handled 0x%X",
                             mhsi_api_runlevel));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Configure
 ******************************************************************************/
 /*!
 *  \brief          This function initializes MHC and creates client with mHC.
 *                  The application name is hardcoded as "MHSI".
 *
 *                  This is Synchronous Call.
 *
 *  \param[in]      state_change_calback - callback to be sent on session
 *                  state change
 *  \param[in]      file_collection_status_calbback - callback to be sent on file
 *                  collection state change
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Configure(
    MHSI_CC_MHCH_STATE_CHANGE_CALLBACK state_change_callback,
    MHSI_CC_MHCH_FILE_COLECTION_STATUS_CALLBACK file_collection_status_callback)
{
    MHSI_INT_STATUS     return_status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Configure");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("state_change_cb 0x%X file_coll_status_cb 0x%X",
                    state_change_callback,
                    file_collection_status_callback));

    /* Initialize calback Handlers to notify SDAL on listener events from MHC */
    f_mhsi_cc_mhch_notify_cc_handlers.state_change_callback           =
                                                  state_change_callback;
    f_mhsi_cc_mhch_notify_cc_handlers.file_collection_status_callback =
                                                  file_collection_status_callback;

    MHSI_LOG_FN_EXIT(return_status);

    return (return_status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Start
 ******************************************************************************/
 /*!
 *  \brief          This function calls MHC to create a session with MHC.
 *                  The Application container time out is given as zero. so, MHC
 *                  will give the default time out to acquire aplication
 *                  container.
 *                  Application id and application pid are hardcoded now.
 *                  The input Xconnection value will be given to acquire
 *                  applicaiton container.
 *
 *                  This is Asynchronous call.
 *                  "MHC_API_EVENT_SESSION_AC_ACQUIRED"  or
 *                  "MHC_API_EVENT_SESSION_AC_TIMED_OUT" is expected from MHC.
 *
 *                  MHCH gives callback to SDAL saying that the source state
 *                  is running but awaiting for application contaniner.
 *                  And the application container state wil be changed once MHCH
 *                  receives the above stated events.
 *
 *
 *  \param[in]      media_connection - media connection to acquire files
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            Client should have been created already with MHC
 *
 *  \post           session will be crated with MHC
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Start(uint32_t media_connection)
{
    MHC_API_SESSION_INFO           session_info;
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_SESSION_EXTRA_DATA     session_extra_data[2];
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;
    MHSI_CFG_INFO                  cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Start");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("media_connection hMC=0x%x", media_connection));

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if(mhch_session_state == MHSI_CC_MHCH_INT_SESSION_STATE_IDLE)
    {
        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MHSI_APPLICATION_PID, &cfg_info);

        session_info.app_pid = (uint16_t)cfg_info.application_pid;

        session_info.flags = (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC;

        if (session_info.app_pid == MHC_API_INVALID_PID)
        {
            session_info.flags |= (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID;
            MHSI_LOG_INFO3(("Setting Invalid APP PID: 0x%x ",session_info.app_pid));
        }
        else
        {
            MHSI_LOG_INFO3(("Setting valid APP PID: 0x%x",session_info.app_pid));
        }


        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MHSI_APPLICATION_ID, &cfg_info);
        session_info.app_id                = (uint8_t)cfg_info.application_id;
        session_info.media_connection      = media_connection;
        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED, &cfg_info);
#ifdef MHSI_FS_BFS_USED
        /* CQ 1741514 - Given as a temporary fix to Bharti, need to be removed once actual fix is delivered */
        session_info.max_open_files        = ((uint16_t)cfg_info.max_files_to_be_acquired_at_a_time + 1);
#else
        session_info.max_open_files        = (uint16_t)cfg_info.max_files_to_be_acquired_at_a_time;
#endif
        session_info.extra_data_count      = 2U;
        session_extra_data[0].data_type    = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_extra_data[0].data         = 0;

        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MHSI_APPLICATION_BLOCK_SIZE, &cfg_info);
        session_extra_data[1].data_type    = MHC_API_SESSION_DATA_TYPE_APP_BLOCK_SIZE;
        session_extra_data[1].data         = &cfg_info.app_block_size;
        session_info.extra_data            = session_extra_data;

/* Below macro define is added as temporary fix until proper solution available (CQ859636)  */
#ifdef VAR_APPID
        session_info.flags |= (uint32_t)MHC_API_SESSION_FLAG_APP_ID_INVALID;
        session_info.flags |= (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID;
#endif /* VAR_APPID */

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        session_info.flags |= MHC_API_SESSION_FLAG_OPEN_FILTER;
#endif

        MHSI_LOG_MIL(("Creating MHC session with app_id = %d, pid = %d, flags = 0x%X, mc = 0x%X",
                      session_info.app_id,
                      session_info.app_pid,
                      session_info.flags,
                      session_info.media_connection));

        (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_STARTING);

        mhc_status = MHC_API_SESSION_CreateSession(
                                g_mhsi_cc_mhch_session_info.mhch_client_handle,
                                &(g_mhsi_cc_mhch_session_info.mhch_session_handle),
                                &session_info);
        status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

        MHSI_LOG_INFO3(("session state 0x%X mhc_status 0x%X max_files %u status %u",
                       MHSI_CC_mhch_GetSessionState(),
                       mhc_status,
                       cfg_info.max_files_to_be_acquired_at_a_time,
                       status));

        if(status == MHSI_INT_STATUS_OK)
        {
            MHSI_CC_mhch_SetAppContainerAcqAlarm();

            MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE_WAITING);
            (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_STARTED);
        }
        else
        {
            MHSI_LOG_FATAL(("MHC Create Session failed"));
        }
    }

    MHSI_LOG_INFO3(("session state 0x%X", MHSI_CC_mhch_GetSessionState()));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Stop
 ******************************************************************************/
 /*!
 *  \brief          This function calls MHC to destroy the session created.
 *                  This will be destroyed when there is a change in SI language
 *
 *                  This is allowed if the session is not in following states.
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_IDLE,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED.
 *
 *                  Then, Set the MHCH session state to Closing.
 *
 *                  This is Asynchronous call.
 *                  "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS" is expected
 *                  from MHC
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should have been created
 *
 *  \post           session will be destroyed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Stop(void)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Stop");
    MHSI_LOG_FN_ENTRY();

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if((mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_IDLE) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED))
    {
        (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING);

        mhc_status = MHC_API_SESSION_DestroySession(
                               g_mhsi_cc_mhch_session_info.mhch_session_handle);
        status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

        if(status != MHSI_INT_STATUS_OK)
        {
            (void)MHSI_CC_mhch_SetSessionState(mhch_session_state);
            MHSI_LOG_INFO3(("MHC Destroy Session failed"));
        }

        MHSI_CC_mhch_CancelAppContainerAcqAlarm();
    }

    MHSI_LOG_INFO3(("session state 0x%X", MHSI_CC_mhch_GetSessionState()));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Suspend
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to suspend the session
 *                  This function will be called before assigning a new media
 *                  connection to the session. This happens on creation of new
 *                  xconnection, which is done on every channel change in PVR.
 *
 *                  This is allowed if the session is not in following states.
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_IDLE,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING,
 *                  MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED.
 *
 *                  Suspend should be allowed even if the session is in resuming
 *                  state.
 *
 *                  This is Asynchronous call.
 *                  MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS or
 *                  MHC_API_EVENT_SESSION_SUSPENDED is expected from MHC.
 *
 *                  Move the MHCH state to Suspending on requesting MHC to
 *                  suspend. If the MHC is already suspended and MHC has got an
 *                  event, then give an immediate callback to SDAL as it is
 *                  suspended.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should have been created
 *
 *  \post           session will be suspended
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Suspend(void)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Suspend");
    MHSI_LOG_FN_ENTRY();

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if((mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_IDLE) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING) &&
       (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED))
    {
        (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING);

        mhc_status = MHC_API_SESSION_SuspendSession(
                                g_mhsi_cc_mhch_session_info.mhch_session_handle);
        status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

        /* ULive01465718
                *  If MHC API status is already suspened or suspend request in progress set the
                *  mhch state as suspending only and wait for the response from MHC */

        if(mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE ||
           mhc_status == MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS)
        {
            /* for both of these err status, mhc will give suspend request status notification */
            MHSI_LOG_INFO1(("MHC suspended or suspend in progress status 0x%X", mhc_status));
        }
        else if(status != MHSI_INT_STATUS_OK)
        {
            (void)MHSI_CC_mhch_SetSessionState(mhch_session_state);
            MHSI_LOG_FATAL(("MHC Suspend Failed mhc_status 0x%X mhch_state 0x%X",
                            mhc_status,
                            MHSI_CC_mhch_GetSessionState()));
        }
        else
        {
            MHSI_LOG_INFO3(("MHC Suspend Session Success"));
            MHSI_CC_mhch_CancelAppContainerAcqAlarm();
        }
    }
    else if(mhch_session_state == MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED)
    {
        status = MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING);
    }
    else
    {
        /* To Avoid Misra Warning */
    }

    MHSI_LOG_INFO3(("session state 0x%X", MHSI_CC_mhch_GetSessionState()));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_AssignConnection
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to assign a new connection to the
 *                  session created. This function will be called for assigning
 *                  a new media connection to the session. This happens on
 *                  creation of new xconnection, which is done on every channel
 *                  change in PVR.
 *
 *                  This is Synchronous call.
 *
 *  \param[in]      media_connection - xconnection to be assigned for session
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should be in suspended state
 *
 *  \post           A new media connection will be assigned to the session.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_AssignConnection(uint32_t media_connection)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_AssignConnection");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("media_connection hMC=0x%x", media_connection));

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if(mhch_session_state == MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED)
    {
        mhc_status = MHC_API_SESSION_AssignConnection(
                            g_mhsi_cc_mhch_session_info.mhch_session_handle,
                            media_connection);
        status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);
    }

    MHSI_LOG_INFO3(("session state 0x%X", MHSI_CC_mhch_GetSessionState()));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Resume
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to resume the suspended session.
 *                  On Resume API success, change the session state to resumed.
 *                  Otherwise reassign the previous state.
 *
 *                  This is Asynchronous call.
 *                  MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS is expected
 *                  from MHC.
 *
 *                  Move the MHCH state to Resuming before requesting MHC.
 *                  it will be moved Resumed immediately on MHC Resume API
 *                  success. Because we proceed for acquiring files only on
 *                  application container state. Even if we reuest immediately
 *                  if the there is any problem MHC will pur into its Queue.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should in suspended state
 *
 *  \post           Session will be resumed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Resume(void)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Resume");
    MHSI_LOG_FN_ENTRY();

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if(mhch_session_state == MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED)
    {
        (void)MHSI_CC_mhch_SetSessionState(MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING);

        mhc_status = MHC_API_SESSION_ResumeSession(g_mhsi_cc_mhch_session_info.mhch_session_handle);
        status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

        if(status != MHSI_INT_STATUS_OK)
        {
            /*
             * Re assign the previous session state if MHC resume fails.
             */
            (void)MHSI_CC_mhch_SetSessionState(mhch_session_state);
            MHSI_LOG_INFO3(("MHC Resume Session Failed, status:0x%x",status));
        }
        else
        {
            if (MHSI_CC_Collection_IsCollectionPending())
            {
                MHSI_CC_mhch_SetAppContainerAcqAlarm();
            }
        }
        /* ULive01465718
        * Dont set the mhch state as resumed if MHC API call returns OK , set the state as resumed only when MHC repsonds back */
    }

    MHSI_LOG_INFO3(("session state 0x%X", MHSI_CC_mhch_GetSessionState()));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_AcquireFile
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to acquire file.
 *                  The file request will be given to MHC by file_name.
 *                  On success MHC will acquire file and stores it in the memory
 *                  area given by SDAL: stores in file if it is in BFS and
 *                  stores into disk if the storage area specified is HDD.
 *                  And a file handle will be returned on opening a file.
 *                  This will be used by CC when the file is collected, to know
 *                  which file is collected.
 *
 *                  This is Asynchronous call.
 *                  "MHC_API_EVENT_MODULE_OPENED"
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT"
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED"
 *                  Events are expected on MHC API Request.
 *
 *                  MHCH supports a maximum of 10 requests. So, if SDAL tried to
 *                  open more than this count, it returns
 *                  MHSI_INT_STATUS_MAX_FILES_OPENED.
 *
 *                  MHCH stores the file handle and the current state of the
 *                  file. Its required to know which module is notified by MHC
 *                  on acuisition or on failures. So that MHCH can inform to the
 *                  above layer.
 *
 *  \param[in]      file_name - file to be acquired.
 *  \param[in]      storage_filename - file path where the file to be stored
 *  \param[in]      file_storage_type - memory area where the file to be stored
 *  \param[out]     file_handle - unique handle to identify the file
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *                      MHSI_INT_STATUS_MAX_FILES_OPENED - Max files are already
 *                          opened by CC
 *
 *  \pre            1. Client should be created
 *                  2. Session should be created
 *
 *  \post           File request will be given to MHC
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_AcquireFile(
                        char *                       file_name,
                        char *                       storage_filename,
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        MHSI_CC_HANDLE *             file_handle)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    MHC_API_MODULE_STORAGE_TYPE    storage_type;
    MHSI_CC_MHCH_APP_CONT_STATE    app_cont_state;
    uint8_t                        file_index;
    bool                           flag = false;
    MHC_API_HANDLE                 mhc_api_handle = 0;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_AcquireFile");
    MHSI_LOG_FN_ENTRY();

    storage_filename = storage_filename;

    MHSI_LOG_PARAMS(("file_name %s storage_filename %s storage_type %u",
                    file_name,
                    storage_filename,
                    storage_file_system));
    do
    {
        app_cont_state = MHSI_CC_mhch_GetAppContStatus();
        if(app_cont_state == MHSI_CC_MHCH_APP_CONT_STATE_ACQUIRED)
        {
            storage_type = MHSI_CC_mhch_ConvertMHSIToMHCStorageType(storage_file_system);
            file_index   = MHSI_CC_mhch_GetFreeSlotInFileList();

            if(file_index == MHSI_MHCH_IVALID_FILE_INDEX)
            {
                status = MHSI_INT_STATUS_MAX_FILES_OPENED;
                break;
            }

            mhc_status = MHC_API_ACNM_OpenModuleByName(
                        g_mhsi_cc_mhch_session_info.mhch_session_handle,
                        &mhc_api_handle,
                        (uint8_t*)file_name,
                        storage_type,
                        (void*)storage_filename);
            f_mhsi_mhch_fileinfoptr[file_index].module_handle = (uint32_t)mhc_api_handle;
            status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

            if(status == MHSI_INT_STATUS_OK)
            {
                *file_handle = f_mhsi_mhch_fileinfoptr[file_index].module_handle;
                MHSI_LOG_INFO3(("file state 0x%X", f_mhsi_mhch_fileinfoptr[file_index].file_state));
                /*
                 * Acquiring State will be set when going for requesting MHC to
                 * acquire a file.
                 * Due to priority of the threads, the file can be acquired
                 * before the return of this function. In that case file state
                 * will be moved to Acquired before moving to Acquiring itself.
                 * So, no need to move the state to Acquiring if it is already
                 * Acquired.
                 */
                if(!(f_mhsi_mhch_fileinfoptr[file_index].file_state &
                                           MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED))
                {
                    MHSI_CC_mhch_AssignFileState(
                                  f_mhsi_mhch_fileinfoptr[file_index].module_handle,
                                  MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING);
                }
            }
            else
            {
                MHSI_LOG_INFO1(("MHC Open Module by name Failed mhc_status 0x%X", mhc_status));
            }
        }
        else
        {
            MHSI_LOG_ERROR(("App Container is not acquired state %u", app_cont_state));
        }
    }while(flag);

    MHSI_LOG_INFO3(("file_handle 0x%X", *file_handle));
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_CancelFileAcquisition
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to delete a particular file.
 *                  And the same will be deleted from internal MHCH data.
 *
 *                  This is Asynchronous Call.
 *                  "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS" Event is
 *                      expected MHC.
 *
 *                  MHCH requests for deleting the file only if the file handle
 *                  exists with it and moves the state to Deleting.
 *
 *                  MHC_API_MODULE_DeleteModule should be called only if the
 *                  file is acquired or its requested but not acquired yet.
 *                  In other cases, MHCH should not call MHC to delete because
 *                  MHCH deletes the module by itself and informs listener.
 *
 *                  Move the state to MHSI_INT_STATUS_FILE_CANCEL_FAILED if the
 *                  MHC Delete API fails.
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should be created
 *                  3. File should have been requested
 *
 *  \post           1. The temporary File data will be deleted from MHC
 *                  2. Client should delete the file from BFS explicitly.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_CancelFileAcquisition(MHSI_CC_HANDLE file_handle)
{
    MHSI_INT_STATUS                status = MHSI_INT_STATUS_OK;
    MHC_API_STATUS                 mhc_status;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;
    MHSI_CC_MHCH_INT_FILE_STATE    file_state;
    MHSI_CC_FILE_CANCELLED_PL      cancel_payload;
    bool                           isfileexists = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_CancelFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_handle 0x%X", file_handle));

    mhch_session_state = MHSI_CC_mhch_GetSessionState();

    if((mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING) &&
         (mhch_session_state != MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED))
    {
        isfileexists = MHSI_CC_mhch_IsFileHandleExist(file_handle);
        if(isfileexists)
        {
            file_state = MHSI_CC_mhch_GetFileState(file_handle);
            cancel_payload.file_handle = file_handle;
            status = MHSI_CC_mhch_SetFileState(
                            file_handle,
                            MHSI_CC_MHCH_INT_FILE_STATE_DELETING,
                            &cancel_payload);

            /*
             * Module should be deleted only if it is acquired.
             * MHC deletes the module by itself in time out.
             * And delete is allowed if CC cancels the file before it's acquired
             * If the files is already deleted, it will be notified to MHCH
             * through listener. MHCH should not call the Delete API in this case
             */
            if((file_state & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED) ||
                ((file_state & MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING) &&
                (!(file_state & MHSI_CC_MHCH_INT_FILE_STATE_TIME_OUT))))
            {
                /*
                 *  MHC has changed as not to give DELETE_REQUEST_STATUS for FAILED files
                 *  So, if any file is failed, MHCH has to give a calback immeditely to CC as file
                 *  is cancelled. Soon, we may have to modify for time out also as we are
                 *  requesting them to remove for Time out case also.
                 *  The reason is DELETE_REQUEST_STATUS is expected to come only if client
                 *  requests MHC to delete a module which can happen only if we are cancelling
                 *  acquisition for update in between or the file is acquired.
                 */
                if(file_state & MHSI_CC_MHCH_INT_FILE_STATE_FAILED)
                {
                    status = MHSI_CC_mhch_SetFileState(
                                    file_handle,
                                    MHSI_CC_MHCH_INT_FILE_STATE_DELETED,
                                    &cancel_payload);
                }
                else
                {
                    mhc_status = MHC_API_MODULE_DeleteModule((uint32_t)file_handle);
                    status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);
                    if(status != MHSI_INT_STATUS_OK)
                    {
                        MHSI_LOG_INFO3(("MHC delete module failed"));
                        status = MHSI_INT_STATUS_FILE_CANCEL_FAILED;
                        MHSI_CC_mhch_AssignFileState(
                                file_handle,
                                file_state);
                    }
                }
            }
            else
            {
                MHSI_LOG_INFO1(("No need to call MHC Delete API file_state 0x%X", file_state));
            }

        }
        else
        {
            MHSI_LOG_INFO3(("File Handle not found"));
            status = MHSI_INT_STATUS_FILE_HANDLE_NOT_FOUND;
        }
    }
    else
    {
        MHSI_LOG_INFO3(("session not running session state 0x%X",
                       MHSI_CC_mhch_GetSessionState()));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Monitor
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to monitor a particular file. This is
 *                  one shot monitoring, MHC will monitor this file only once.
 *                  It is MHSI's responsibilty to set for monitoring whenever required.
 *
 *                  This is Asynchronous call.
 *                  "MHC_API_EVENT_MODULE_VERSION_CHANGED" is expected from MHC
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *  \param[in]      monitor_enable - enables or disbales monitoring a file
 *                      TRUE - Enable Monitoring
 *                      FALSE - Disables Monitoring
 *  \param[in]      update_storage_file_name - file path to store for the version
 *                  change
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should be created
 *                  3. File state should be CLOSED
 *
 *  \post           File will be given for Monitoring for version updates
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_Monitor(
                                        MHSI_CC_HANDLE file_handle,
                                        bool           monitor_enable,
                                        char *         update_storage_file_name)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;
    MHC_API_STATUS              mhc_status;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Monitor");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_handle %u monitor_enable %d storage_filename %s",
                    file_handle,
                    monitor_enable,
                    update_storage_file_name));

    /* CQ789441 - MHSI should handle One shot Monitoring */
    if(monitor_enable)
    {
        status = MHSI_CC_mhch_SetFileState(
                                         file_handle,
                                         MHSI_CC_MHCH_INT_FILE_STATE_MONITORING,
                                         NULL);
        MHSI_LOG_INFO3(("monitoring for file SetFileState 0x%X",status));


        if(status == MHSI_INT_STATUS_OK)
        {
            mhc_status = MHC_API_MODULE_MonitorModuleEx(
                                                    (MHC_API_HANDLE)file_handle,
                                                    MHC_API_MODULE_MONITOR_ONCE,
                                           (uint8_t *)update_storage_file_name);
            status = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

            if(status != MHSI_INT_STATUS_OK)
            {
                status = MHSI_INT_STATUS_FILE_MONITOR_FAILED;
                MHSI_LOG_ERROR(("MHC Monitor API Failed for enabling monitoring mhc_status 0x%X",
                                                        mhc_status));
            }
        }
    }
    else
    {
        status = MHSI_CC_mhch_SetFileState(
                             file_handle,
                             MHSI_CC_MHCH_INT_FILE_STATE_DISABLE_MONITORING,
                             NULL);
        if(status == MHSI_INT_STATUS_OK)
        {
            mhc_status = MHC_API_MODULE_MonitorModuleEx(
                                                    (MHC_API_HANDLE)file_handle,
                                                    MHC_API_MODULE_MONITOR_DISABLE,
                                                    (uint8_t*)update_storage_file_name);
            status     = MHSI_CC_mhch_ConvertMHCToMHSIStatus(mhc_status);

            if(status != MHSI_INT_STATUS_OK)
            {
                status = MHSI_INT_STATUS_FILE_DISABLE_MONITOR_FAILED;
                MHSI_LOG_ERROR(("MHC Monitor API Failed for Disabling monitoring mhc_status 0x%X",
                                                        mhc_status));
            }
        }
        else
        {
            MHSI_LOG_ERROR(("MHCH is not correct state"));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_DeleteHandle
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which deletes the file
 *                  handle entry. Failure is not expected.
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *
 *  \pre            Valid file handle should exist
 *
 *  \post           File will be deleted from the global data maintained by MHCH
 *
 ******************************************************************************/
void MHSI_CC_mhch_DeleteHandle(MHC_API_HANDLE file_handle)
{
    uint8_t                     file_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_DeleteHandle");

    MHSI_LOG_PARAMS(("file_handle 0x%X", file_handle));

    file_index = MHSI_CC_mhch_GetFileIndex(file_handle);

    f_mhsi_mhch_fileinfoptr[file_index].module_handle =
                                                 MHC_API_INVALID_HANDLE;
    f_mhsi_mhch_fileinfoptr[file_index].file_state =
                           MHSI_CC_MHCH_INT_FILE_STATE_START;
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_SetSessionState
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which updates the
 *                  session state.
 *
 *  \param[in]      mhch_session_state - state of session currently running
 *
 *  \post           Session will be moved to the respective state
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_mhch_SetSessionState(
                              MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state)
{
    MHSI_CC_SOURCE_STATE         mhsi_source_state = MHSI_CC_SOURCE_STATE_START;
    MHSI_CC_SOURCE_STATUS_REASON source_state_reason = MHSI_CC_SOURCE_STATUS_REASON_START;
    MHSI_INT_STATUS              status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_MHCH_APP_CONT_STATE  app_cont_status = MHSI_CC_MHCH_APP_CONT_STATE_START;
    bool                         give_callback = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_SetSessionState");

    MHSI_LOG_INFO1(("session state 0x%X => 0x%X",
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    mhch_session_state));

    switch(mhch_session_state)
    {
        case MHSI_CC_MHCH_INT_SESSION_STATE_IDLE:
        {
            /* This is the initial state of a session when there is no request
             * from CC. And MHCH will be moved to this state on session destroy
             * also
             */
            MHSI_ASSIGN_STATUS(
                g_mhsi_cc_mhch_session_info.mhch_session_state,
                MHSI_CC_MHCH_INT_SESSION_STATE_IDLE);

            status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_STARTING:
        {
            /* MHCH moves to this state ASA CC calls
             * MHSI_CC_MHCH_Start(). The previous state must be idle.
             */
            if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                            MHSI_CC_MHCH_INT_SESSION_STATE_IDLE)
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_STARTING);

                status = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_STARTED:
        {
            /* MHCH moves to this state only if the previous state is
             * STARTING. MHCH may not be moved to this state if application
             * container is acquired before return of the MHC create session
             * function.
             */
            if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                        MHSI_CC_MHCH_INT_SESSION_STATE_STARTING)
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_STARTED);

                mhsi_source_state   = MHSI_CC_SOURCE_STATE_RUNNING;
                source_state_reason =
                    MHSI_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE;
                give_callback       = true;
                status              = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING:
        {   /* A Session can go to running state only if it is in either of the
             * three states
             * 1. STARTING - which is before calling MHC to create a session
             * 2. STARTED  - MHCH will move to this state on successful return
             *               of MHC create session. MHCH may not move to this
             *               state if the Appliacation container is acquired
             *               before return of MHC session create.This is handled
             *               properly by checking the current sesison state
             *               while moving to next state.
             * 3. RUNNING  - This state is handled when MHCH Listener gets
             *               AC Acquired or Timed Out*/
            if((g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                     MHSI_CC_MHCH_INT_SESSION_STATE_STARTING) ||
               (g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                     MHSI_CC_MHCH_INT_SESSION_STATE_STARTED) ||
               (g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                     MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING))
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING);
                app_cont_status = MHSI_CC_mhch_GetAppContStatus();
                if(app_cont_status == MHSI_CC_MHCH_APP_CONT_STATE_TIMED_OUT)
                {
                    source_state_reason =
                              MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE;
                }
                else
                {
                    source_state_reason =
                              MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE;
                }
                mhsi_source_state   = MHSI_CC_SOURCE_STATE_RUNNING;
                give_callback       = true;
                status              = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING:
        {
            /* MHCH moves to this state before calling MHC to suspend the session.
             * It is possible from any of the below state.
             * STARTING - MHCH Can be starting state when suspend happens
             *
             * STARTED - CC can move MHCH to this state just after creating
             *           session
             * RUNNING - This happens on channel change.
             *
             * RESUMING - Suspending should be allowed even while resuming -
             *          because the media conncetion can change very fast
             *
             */
            if((g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_STARTING) ||
               (g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_STARTED) ||
               (g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING) ||
               (g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING))
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING);

                give_callback       = false;
            }
            /* This else case is required if MHC goes to suspended state by
             * itself on signal loss or on media connection change */
            else if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED)
            {
                mhsi_source_state   = MHSI_CC_SOURCE_STATE_SUSPENDED;
                source_state_reason = MHSI_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
            }
            else
            {
                /* To avoid Misra Warning */
            }
            status              = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED:
        {
            /* MHCH moves to this state on listener event from MHC that state is
             * suspended
             */
            if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                     MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING)
                /* MHSI can be suspended even before moving to suspending state,
                 * becoz, MHC can suspend by itself when there is a sigal loss
                 * or on xconnection update
                 */
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED);

                mhsi_source_state   = MHSI_CC_SOURCE_STATE_SUSPENDED;
                source_state_reason = MHSI_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
            }
            else
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED);
                give_callback       = false;
            }
            status              = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING:
        {
            /* MHCH moves to this state only if the session is already suspended
             */
            if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                      MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED)
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING);

                give_callback       = false;
                status              = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_RESUMED:
        {
            /* MHCH moves to this state only if the session is either in
             * RESUMING or SUSPENDED.
             * RESUMING - MHCH may not move to this state sometimes if MHC gives
             * the resumed callback.
             */
            if(g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                     MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING)
            {
                mhsi_source_state   = MHSI_CC_SOURCE_STATE_RUNNING;

                    MHSI_ASSIGN_STATUS(
                        g_mhsi_cc_mhch_session_info.mhch_session_state,
                        MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING);

                app_cont_status = MHSI_CC_mhch_GetAppContStatus();
                if(app_cont_status == MHSI_CC_MHCH_APP_CONT_STATE_ACQUIRED)
                {
                    source_state_reason =
                          MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE;
                }
                else if(app_cont_status == MHSI_CC_MHCH_APP_CONT_STATE_WAITING)
                {
                    source_state_reason =
                        MHSI_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE;
                }
                else if(app_cont_status == MHSI_CC_MHCH_APP_CONT_STATE_TIMED_OUT)
                {
                    source_state_reason =
                      MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE;
                }
                else
                {
                    source_state_reason = MHSI_CC_SOURCE_STATUS_REASON_START;
                }

                MHSI_LOG_WARN(("source_state on resumed: 0x%X", source_state_reason));

                give_callback       = true;
                status              = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING:
        {
            if(g_mhsi_cc_mhch_session_info.mhch_session_state !=
                                      MHSI_CC_MHCH_INT_SESSION_STATE_IDLE)
            {
                MHSI_ASSIGN_STATUS(
                    g_mhsi_cc_mhch_session_info.mhch_session_state,
                    MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING);

                give_callback = false;
                status        = MHSI_INT_STATUS_OK;
            }
        }
        break;

        case MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED:
        {
            if((g_mhsi_cc_mhch_session_info.mhch_session_state ==
                                        MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING))
            {
                MHSI_CC_mhch_ClearAllFileInfo();
                /* Session is no more active. so, appl cont status is false */

                mhsi_source_state   = MHSI_CC_SOURCE_STATE_STOPPED;
                source_state_reason = MHSI_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
                status              = MHSI_INT_STATUS_OK;
            }
        }
        break;

        default:
        {
            MHSI_LOG_INFO3(("state change not handled 0x%X", mhch_session_state));
        }
        break;
    }

    if(give_callback)
    {
        MHSI_CC_mhch_StateChangeCalback(
                                        mhsi_source_state,
                                        source_state_reason);
    }

    if(status != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Session state change failed status 0x%X", status));
    }

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetSessionState
 ******************************************************************************/
 /*!
 *  \brief          This function returns the
 *                  current session state
 *
 *  \return         session state
 *
 *  \post           current session state will be returned
 *
 ******************************************************************************/
MHSI_CC_MHCH_INT_SESSION_STATE MHSI_CC_mhch_GetSessionState(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_GetSessionState");

    MHSI_LOG_INFO3(("Current session state 0x%X",
                               g_mhsi_cc_mhch_session_info.mhch_session_state));

    return (g_mhsi_cc_mhch_session_info.mhch_session_state);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetFileState
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which returns the state
 *                  of the file based on the file handle
 *
 *  \param[in]      file_handle - unique handle to identify the file
 *
 *  \return         file state of the particular file handle
 *
 *  \pre            Valid file handle should be present
 *
 *  \post           File will be moved to the respective state
 *
 ******************************************************************************/
static MHSI_CC_MHCH_INT_FILE_STATE MHSI_CC_mhch_GetFileState(MHSI_CC_HANDLE file_handle)
{
    uint8_t                     file_index;
    MHSI_CC_MHCH_INT_FILE_STATE file_state = MHSI_CC_MHCH_INT_FILE_STATE_START;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_GetFileState");

    MHSI_LOG_PARAMS(("file_handle 0x%X", file_handle));

    for(file_index = 0U; file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        if(f_mhsi_mhch_fileinfoptr[file_index].module_handle == file_handle)
        {
            file_state = f_mhsi_mhch_fileinfoptr[file_index].file_state;
            break;
        }
    }

    return (file_state);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_StateChangeCalback
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which calls the state
 *                  change calback registered by SDAL for sending the state
 *                  change to CC.
 *
 *  \param[in]      source_state - tells the source state.
 *  \param[in]      reason - tells the reason for moving the source to
 *                  particular state.
 *
 *  \pre            MHCH listener should get an event from MHC
 *
 *  \post           CC will be informed about the current source state with
 *                  the reason.
 *
 ******************************************************************************/
static void MHSI_CC_mhch_StateChangeCalback(
                                     MHSI_CC_SOURCE_STATE         source_state,
                                     MHSI_CC_SOURCE_STATUS_REASON reason)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_State_Change_Calback");

    MHSI_LOG_INFO3(("source_state 0x%X reason 0x%X state_change_cb 0x%X",
                     source_state,
                     reason,
                     f_mhsi_cc_mhch_notify_cc_handlers.state_change_callback));

    if(f_mhsi_cc_mhch_notify_cc_handlers.state_change_callback)
    {
        f_mhsi_cc_mhch_notify_cc_handlers.state_change_callback(
                                                source_state,
                                                reason);
    }
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_FileCollectionStatusCalback
 ******************************************************************************/
 /*!
 *  \brief          This is an internal function to MHCH which calls the file
 *                  collection status calback registered by SDAL for sending the
 *                  collection status change to CC.
 *
 *  \param[in]      file_collection_event - tells about the state of the file.
 *  \param[in]      payload - payload will have information required by the
 *                  the event
 *
 *  \pre            MHCH listener should get an event from MHC
 *
 *  \post           CC will be informed about the current file state with
 *                  the reason.
 *
 ******************************************************************************/
void MHSI_CC_mhch_FileCollectionStatusCalback(
                                              uint32_t file_collection_event,
                                              void*    payload)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_FileCollectionStatusCalback");
    MHSI_LOG_FN_ENTRY();

    payload = payload;

    if(f_mhsi_cc_mhch_notify_cc_handlers.file_collection_status_callback)
    {
        f_mhsi_cc_mhch_notify_cc_handlers.file_collection_status_callback(
                            file_collection_event,
                            payload);
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_ClearAllFileInfo
 ******************************************************************************/
 /*!
 *  \brief          This function flushes all the file information stored
 *
 *  \post           All the files information will be flushed
 *
 ******************************************************************************/
void MHSI_CC_mhch_ClearAllFileInfo(void)
{
    uint8_t file_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_ClearAllFileInfo");

    g_mhsi_cc_mhch_session_info.mhch_session_handle = MHC_API_INVALID_HANDLE;
    /* This can be changed to STOPPED also, Currently it is put to IDLE */
    g_mhsi_cc_mhch_session_info.mhch_session_state  = MHSI_CC_MHCH_INT_SESSION_STATE_IDLE;

    for(file_index = 0U; file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        f_mhsi_mhch_fileinfoptr[file_index].module_handle =
                                                         MHC_API_INVALID_HANDLE;
        f_mhsi_mhch_fileinfoptr[file_index].file_state    =
                                              MHSI_CC_MHCH_INT_FILE_STATE_START;
    }

    MHSI_LOG_INFO3(("***All the file info flushed***"));
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetFreeSlotInFileList
 ******************************************************************************/
 /*!
 *  \brief          This function returns the index of the free slot available
 *                  in the global array of structures to store the information
 *                  about the requested file for acquisition.
 *
 *  \return         file_index - returns the free slot index
 *
 *  \post           Returns the free slot index in global array of strictures
 *
 ******************************************************************************/
static uint8_t MHSI_CC_mhch_GetFreeSlotInFileList(void)
{
    uint8_t file_index;
    bool empty_slot_found = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_GetFreeSlotInFileList");

    for(file_index = 0U;file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        if(f_mhsi_mhch_fileinfoptr[file_index].file_state ==
                                    MHSI_CC_MHCH_INT_FILE_STATE_START)
        {
            empty_slot_found = true;
            break;
        }
    }

    if(!empty_slot_found)
    {
        file_index = MHSI_MHCH_IVALID_FILE_INDEX;
    }

    MHSI_LOG_INFO3(("file index 0x%X", file_index));

    return (file_index);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_IsFileHandleExist
 ******************************************************************************/
 /*!
 *  \brief          This function Checks whether the given file handle exists
 *                  or not.
 *
 *  \param[in]      file_handle - file handle to search
 *
 *  \return         bool - file exists ot not
 *                      true  - file exists
 *                      false - file does not exist
 *
 *  \post           Returns the free slot index in global array of strictures
 *
 ******************************************************************************/
bool MHSI_CC_mhch_IsFileHandleExist(MHSI_CC_HANDLE file_handle)
{
    uint8_t handle_index;
    bool    file_exist = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_IsFileHandleExist");
    MHSI_LOG_FN_ENTRY();

    for(handle_index = 0U;handle_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; handle_index++)
    {
        if(f_mhsi_mhch_fileinfoptr[handle_index].module_handle == file_handle)
        {
            file_exist = true;
            break;
        }
    }

    MHSI_LOG_INFO3(("file exist 0x%X", file_exist));

    MHSI_LOG_FN_EXIT(file_exist);

    return (file_exist);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetFileIndex
 ******************************************************************************/
 /*!
 *  \brief          This function returns the file index of the file handle.
 *
 *  \param[in]      file_handle - file handle to search
 *
 *  \return         file_index - file index of file handle
 *
 *  \post           Returns the free slot index in global array of strictures
 *
 ******************************************************************************/
uint8_t MHSI_CC_mhch_GetFileIndex(MHSI_CC_HANDLE file_handle)
{
    uint8_t file_index;
    bool    file_exist = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_GetFileIndex");

    for(file_index = 0U;file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        if(f_mhsi_mhch_fileinfoptr[file_index].module_handle == file_handle)
        {
            file_exist = true;
            break;
        }
    }

    if(!file_exist)
    {
        MHSI_LOG_ERROR(("FAILED to get file Index for file_handle %u",
                            file_handle));
        file_index = MHSI_MHCH_IVALID_FILE_INDEX;
    }

    return (file_index);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_GetFileStatePtr
 ******************************************************************************/
 /*!
 *  \brief          This function returns the global file pointer stored for the
 *                  file handle.
 *
 *  \param[in]      file_handle    - unique handle to identify a file
 *  \param[out]     file_state_ptr - which will have the file state address
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_mhch_GetFileStatePtr(
                                             MHC_API_HANDLE file_handle,
                                             uint32_t**     file_state_ptr)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint8_t file_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_GetFileStatePtr");
    MHSI_LOG_FN_ENTRY();

    file_index = MHSI_CC_mhch_GetFileIndex(file_handle);
    if(file_index != MHSI_MHCH_IVALID_FILE_INDEX)
    {
        *file_state_ptr = &(f_mhsi_mhch_fileinfoptr[file_index].file_state);
        status = MHSI_INT_STATUS_OK;
    }

    if(*file_state_ptr != NULL)
    {
        MHSI_LOG_INFO3(("file index 0x%X file handle 0x%X status 0x%X file state ptr 0x%X static 0x%X file state 0x%X",
                       file_index,
                       file_handle,
                       status,
                       *file_state_ptr,
                       &(f_mhsi_mhch_fileinfoptr[file_index].file_state),
                       f_mhsi_mhch_fileinfoptr[file_index].file_state));
    }
    else
    {
        MHSI_LOG_INFO3(("MHSI_CC_mhch_GetFileStatePtr file file_index 0x%X for file_handle 0x%X",file_index,file_handle));

    }
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_Reset
 ******************************************************************************/
 /*!
 *  \brief          This function initializes the internal varibale to default
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_MHCH_Reset(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint8_t         file_index = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Reset");
    MHSI_LOG_FN_ENTRY();

    g_mhsi_cc_mhch_session_info.mhch_client_handle  = MHC_API_INVALID_HANDLE;
    g_mhsi_cc_mhch_session_info.mhch_session_handle = MHC_API_INVALID_HANDLE;

    f_mhsi_cc_mhch_notify_cc_handlers.state_change_callback           = NULL;
    f_mhsi_cc_mhch_notify_cc_handlers.file_collection_status_callback = NULL;

    g_mhsi_cc_mhch_session_info.mhch_session_state = MHSI_CC_MHCH_INT_SESSION_STATE_START;

    f_mhsi_mhch_fileinfoptr = f_mhsi_mhch_fileinfo;

    for(file_index = file_index;file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        f_mhsi_mhch_fileinfoptr[file_index].module_handle =
                                                         MHC_API_INVALID_HANDLE;
        f_mhsi_mhch_fileinfoptr[file_index].file_state    =
                                              MHSI_CC_MHCH_INT_FILE_STATE_START;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/* ULive01465718 */
/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_EventHandler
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
void MHSI_CC_MHCH_EventHandler(void *payload)
{
    MHSI_CC_MHCH_EVENT_PAYLOAD *event_payload;
    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_EventHandler");

    event_payload = (MHSI_CC_MHCH_EVENT_PAYLOAD*)payload;

    MHSI_LOG_INFO1(("handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X",
                    event_payload->handle_type,
                    event_payload->file_handle,
                    event_payload->event,
                    (&event_payload->listener_payload)));

    switch(event_payload->handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
        {
            MHSI_CC_mhch_HandleListenerClientEvents(
                                                  event_payload->event,
                                                  &event_payload->listener_payload);
        }
        break;

        case MHC_API_HANDLE_TYPE_SESSION:
        {
            MHSI_CC_mhch_HandleListenerSessionEvents(
                                                  event_payload->event,
                                                  &event_payload->listener_payload);
        }
        break;

        case MHC_API_HANDLE_TYPE_MODULE:
        {
            MHSI_CC_mhch_HandleListenerModuleEvents(
                                                 event_payload->event,
                                                 &event_payload->listener_payload,
                                                 event_payload->file_handle);
        }
        break;

        default:
        {
            MHSI_LOG_INFO3(("Module event not handled 0x%X", event_payload->event));
        }
        break;
    }
}

#ifdef MHSI_GLOBAL_DATA_PRINT
void MHSI_Print_mhch_stats(void)
{
    uint8_t         file_index = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_Print_mhch_stats");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FATAL(("Session Info CHand 0x%X SHand 0x%x SState 0x%X",
                g_mhsi_cc_mhch_session_info.mhch_client_handle,
                g_mhsi_cc_mhch_session_info.mhch_session_handle,
                g_mhsi_cc_mhch_session_info.mhch_session_state));

    for(;file_index < MHSI_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        MHSI_LOG_FATAL(("File Handle 0x%X State %u",
                        f_mhsi_mhch_fileinfo[file_index].module_handle,
                        f_mhsi_mhch_fileinfo[file_index].file_state));
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}
#endif

/*******************************************************************************
 *  Function Name : MHSI_CC_MHCH_HandleEvents
 ******************************************************************************/
 /*!
 *  \brief        This fuction handles the event
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *
 *
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_MHCH_HandleEvents(void *event_payload)
{
    MHSI_INT_STATUS            status  = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_MHCH_INT_EVENT_PL *payload = (MHSI_CC_MHCH_INT_EVENT_PL *)event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_HandleEvents");
    MHSI_LOG_FN_ENTRY();


    MHSI_LOG_INFO3(("Action Requested: 0x%x, reason: 0x%x", payload->action, payload->reason));

    switch(payload->action)
    {
        case MHSI_CC_MHCH_INT_ACTION_RESUME:
        {
            status = MHSI_CC_MHCH_Resume();
        }
        break;

        default:
        {
            MHSI_LOG_ERROR(("Unsupported action:0x%x , reason: 0x%x",payload->action, payload->reason));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_CC_mhch_RequestStateChange
 ******************************************************************************/
 /*!
 *  \brief          This function accept the request to change the MHSI state.
 *                  This is performed via state change callback registered by CC.
 *
 *  \param[in]      source_state - tells the source state.
 *  \param[in]      reason - tells the reason for moving the source to
 *                  particular state.
 *
 *
 *  \post           CC will be informed about the current source state with
 *                  the reason.
 *
 ******************************************************************************/
void MHSI_CC_mhch_RequestStateChange(
                                     MHSI_CC_SOURCE_STATE         source_state,
                                     MHSI_CC_SOURCE_STATUS_REASON reason)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_mhch_RequestStateChange");

    MHSI_LOG_INFO3(("source_state 0x%X reason 0x%X",
                     source_state,
                     reason));
    MHSI_CC_mhch_StateChangeCalback(source_state, reason);
}


