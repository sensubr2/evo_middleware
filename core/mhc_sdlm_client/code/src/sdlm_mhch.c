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
*  Task/Module Name    : SDLM MHCH (SDLM Media Highway Carousel Handler)
*  File Name           : sdlm_mhch.c
*  Author              : Shiv Kedia
*  Originated          : 25/08/2016
*
*  Description         : This file is an interface between MHC SDLM Client
*                      : and MHC. All the calls to MHC will be passed through
*                      : MHCH. MHCH registers a listener for callbacks from MHC
*                      : On events received from MHC, MHC handler will call the
*                      : callbacks registered by MHC SDLM Clients.
*                      : MHCH maintains internal state machines for source and
*                      : file, which is used for performing a particular
*                      : operation requested by Client.
*                      : MHCH Provides interface to  requests, start,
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
#include "apisdlm.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_cc_internal.h"

/*xtv includes*/
#include "x37_deviceman.h"
#include "deviceman.h"
/* Intermodule Includes */
#include "sdlm_mhch_if.h"
#include "sdlm_log.h"

/* Intramodule Includes */
#include "sdlm_mhch_int.h"

/* \brief  SDLM client name to be registered with Deviceman*/
#define SDLM_CLIENT "SDLM"

/*!
 * \brief  Log ID for SDLM Trace logs
 */
uint32_t g_sdlm_cc_logging_id;

/*!
 *  \brief  Global structure holds the client handle, sesison handle and state
 *          of the session.
 */
SDLM_MHCH_INT_SESSION_INFO g_sdlm_mhch_session_info;


static SDLM_INT_STATUS SDLM_MHCH_Reset(void);

/*!
 * \brief  Current Connection
 */
static uint32_t f_sdlm_current_connection = 0;

DEVICEMAN_CLIENT_HANDLE    sdlm_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
static XINIT_USER_HANDLE       sdlm_xinit_handle = XINIT_ILLEGAL_HANDLE;
SDLM_HDD_STATE hdd_state = SDLM_HDD_STATE_UNDEF;
/* CC state  */
SDLM_API_STATE_CHANGE_CALLBACK f_sdlm_state_callback_to_middleware;
void SDLM_HDD_PowerStateCallback(
                                  void * client_data,
                                  int32_t event_data_1,
                                  int32_t event_data_2);

uint16_t   xdev_command_tag;
/*Callback functions register for XTV storage device*/
static XSTATUS  SDLM_HDD_DeviceModeCallback(
                                  XINIT_MODE_BITMASK  mode,
                                  XULONG              user_data);



/*******************************************************************************
 *  Function Name : SDLM_MHCH_Init
 ******************************************************************************/
 /*!
 *  \brief          Initilized the SDLm MHCH handler.
 *                  This will read the MHC configuraton and will create a client with MHC.
 *
 *                  This is Synchronous call.
 *
 *  \param[in]     void
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                  SDLM_INT_STATUS_OK - Request executed successfully
 *                  SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Init()
{
    SDLM_INT_STATUS      status     = SDLM_INT_STATUS_OK;
    MHC_API_TAG          data       = NULL;
    MHC_API_STATUS       mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_CLIENT_INFO  client_info;
    SDLM_CFG_INFO        cfg_info = {0};
    XINIT_COMMAND_FUNCS command_function = {0};
    XSTATUS      xtv_status = XSTATUS_ERROR;
    bool                           enable_mhc_collection;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Init");
    SDLM_LOG_FN_ENTRY();

     (void)SDLM_MHCH_Reset();
 /*
    * Initializing MHCH to default
    */

 do{
        /*Registering the callback function to get the notification
              * like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
        command_function.entering_mode_func = SDLM_HDD_DeviceModeCallback;

        xtv_status = XINIT_RegisterCommandFuncs((XCHAR*)SDLM_CLIENT, command_function, 0, &sdlm_xinit_handle);
        if (X_OK != xtv_status)
        {
         status = SDLM_INT_STATUS_NOT_OK;
         SDLM_LOG_FATAL(("XINIT_RegisterCommandFuncs failed, xstatus:[0x%x]", status));
         break;
        }

        /*Devman register to get the HDD spin up and Spin down notification*/
        xtv_status = DEVICEMAN_RegisterClient ((char*)SDLM_CLIENT,F_DEVICEMAN_CLIENT_NOTIFY_DEVICE((int)E_DEVICEMAN_DEVICE_DISK1),SDLM_HDD_PowerStateCallback,NULL,&sdlm_deviceman_handle);
        if (X_OK != xtv_status)
        {
         status = SDLM_INT_STATUS_NOT_OK;
         SDLM_LOG_FATAL(("DEVICEMAN_RegisterClient failed, xstatus:[0x%x]", status));
         break;
        }

        enable_mhc_collection = SDLM_CFG_GetValidAppPID();

        if ( enable_mhc_collection == false )
        {
            status = SDLM_INT_STATUS_OK;
            SDLM_LOG_INFO(("mhc_sdlm_client skipping mhc sdlm pait data collection, as MHC_VALID_APP_PID = false in sdlm.cfg file "));
            break;
        }

        if(f_sdlm_state_callback_to_middleware != NULL)
        {
            SDLM_LOG_INFO(("Updating MW SDLM State: %d", SDLM_API_STATE_IDLE));
            f_sdlm_state_callback_to_middleware(SDLM_API_STATE_IDLE);
        }

        mhc_status = MHC_API_Init(data);
        status = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        if (status != SDLM_INT_STATUS_OK)
        {
            SDLM_LOG_FATAL(("MHC_API_Init Failed: mhc status 0x%X, Status 0x%X ", mhc_status, status));
            break;
        }

        (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_IDLE);
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_APPLICATION_NAME, &cfg_info);
        strcpy((char*)client_info.app_name, (char*)&cfg_info.application_name[0]);
        client_info.listener = SDLM_mhch_ClientListener;
        client_info.user_context = 0U;
        mhc_status = MHC_API_CLIENT_CreateClient(&client_info, &(g_sdlm_mhch_session_info.mhch_client_handle));
        status = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        if (status != SDLM_INT_STATUS_OK)
        {
            SDLM_LOG_FATAL(("MHC_API_CLIENT_CreateClient Failed mhc_status 0x%X status 0x%X", mhc_status, status));
            break;
        }

    }while(0);
    SDLM_LOG_FN_EXIT(status);
    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_Terminate
 ******************************************************************************/
 /*!
 *  \brief          SDLM.MHCH termination function.This will
 *                      Destroy the MHC client.
 *
 *                  This is Synchronous call.
 *
 *  \param[in]     void
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                  SDLM_INT_STATUS_OK - Request executed successfully
 *                  SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Terminate(void)
{
    SDLM_INT_STATUS   status     = SDLM_INT_STATUS_OK;
    MHC_API_TAG       data       = NULL;
    MHC_API_STATUS    mhc_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Terminate");

    if (g_sdlm_mhch_session_info.mhch_client_handle != MHC_API_INVALID_HANDLE)
    {
        mhc_status    = MHC_API_CLIENT_DestroyClient(
                            g_sdlm_mhch_session_info.mhch_client_handle);
        if (MHC_API_STATUS_OK == mhc_status)
        {
            g_sdlm_mhch_session_info.mhch_client_handle = MHC_API_INVALID_HANDLE;
            mhc_status = MHC_API_Term(data);
            SDLM_LOG_INFO(("MHC_API_Term: Status:%X ", mhc_status));
        }
        else
        {
            SDLM_LOG_ERROR(("MHC API DestroyClient Failed: Status:%X ", mhc_status));
        }
        /* convert MHC status to MHSI status */
        status = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);
    }

    if (DEVICEMAN_CLIENT_HANDLE_INVALID != sdlm_deviceman_handle)
    {
        DEVICEMAN_UnregisterClient (sdlm_deviceman_handle);
        sdlm_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
    }

    if (XINIT_ILLEGAL_HANDLE != sdlm_xinit_handle )
    {
        XINIT_UnregisterCommandFuncs(sdlm_xinit_handle);
        sdlm_xinit_handle = XINIT_ILLEGAL_HANDLE;
    }

    /*
    * Initializing SDLM MHCH to default
    */
    (void)SDLM_MHCH_Reset();
    SDLM_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : SDLM_MHCH_Start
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
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            Client should have been created already with MHC
 *
 *  \post           session will be crated with MHC
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Start(uint32_t media_conn)
{
    MHC_API_SESSION_INFO           session_info;
    SDLM_INT_STATUS                status = SDLM_INT_STATUS_NOT_OK;
    MHC_API_SESSION_EXTRA_DATA     session_extra_data;
    MHC_API_STATUS                 mhc_status;
    SDLM_MHCH_INT_SESSION_STATE    mhch_session_state;
    SDLM_CFG_INFO                  cfg_info;
    bool                           enable_mhc_collection;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Start");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_PARAMS(("media_connection hMC=0x%x", media_conn));

    mhch_session_state = SDLM_mhch_GetSessionState();

    enable_mhc_collection = SDLM_CFG_GetValidAppPID();

    if(mhch_session_state == SDLM_MHCH_INT_SESSION_STATE_IDLE &&
        enable_mhc_collection == true)
    {
        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_APPLICATION_PID, &cfg_info);

        session_info.app_pid = (uint16_t)cfg_info.application_pid;

        session_info.flags = (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC;

        if (session_info.app_pid == MHC_API_INVALID_PID)
        {
            session_info.flags |= (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID;
            SDLM_LOG_INFO(("Setting Invalid APP PID: 0x%x ",session_info.app_pid));
        }
        else
        {
            SDLM_LOG_INFO(("Setting valid APP PID: 0x%x",session_info.app_pid));
        }

        SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_SDLM_APPLICATION_ID, &cfg_info);

        session_info.app_id                      = (uint8_t)cfg_info.application_id;
        f_sdlm_current_connection = media_conn;
        session_info.media_connection      = f_sdlm_current_connection;
        //SDLM_CFG_RetrieveInfo(SDLM_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED, &cfg_info);

        session_info.max_open_files        = (uint16_t)cfg_info.max_files_to_be_acquired_at_a_time;

        session_info.extra_data_count      = 1U;
        session_info.extra_data            = &session_extra_data;
        session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data->data      = 0;

        SDLM_LOG_INFO(("Creating MHC session with app_id = %d, pid = %d, flags = 0x%X, mc = 0x%X",
                      session_info.app_id,
                      session_info.app_pid,
                      session_info.flags,
                      session_info.media_connection));

        (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_STARTING);


        mhc_status = MHC_API_SESSION_CreateSession(
                                g_sdlm_mhch_session_info.mhch_client_handle,
                                &(g_sdlm_mhch_session_info.mhch_session_handle),
                                &session_info);

        status     = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        SDLM_LOG_INFO(("session state 0x%X mhc_status 0x%X max_files %u status %u",
                       SDLM_mhch_GetSessionState(),
                       mhc_status,
                       cfg_info.max_files_to_be_acquired_at_a_time,
                       status));

        if(status == SDLM_INT_STATUS_OK)
        {
            SDLM_mhch_SetAppContainerAcqAlarm();

            SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE_WAITING);
            (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_STARTED);
        }
        else
        {
            SDLM_LOG_FATAL(("MHC Create Session failed"));
        }
    }

    SDLM_LOG_INFO(("session state 0x%X", SDLM_mhch_GetSessionState()));
    SDLM_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_Stop
 ******************************************************************************/
 /*!
 *  \brief          This function calls MHC to destroy the session created.
 *                  This will be destroyed when there is a change in SI language
 *
 *                  This is allowed if the session is not in following states.
 *                  SDLM_MHCH_INT_SESSION_STATE_IDLE,
 *                  SDLM_MHCH_INT_SESSION_STATE_CLOSING,
 *                  SDLM_MHCH_INT_SESSION_STATE_CLOSED.
 *
 *                  Then, Set the MHCH session state to Closing.
 *
 *                  This is Asynchronous call.
 *                  "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS" is expected
 *                  from MHC
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should have been created
 *
 *  \post           session will be destroyed
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Stop(void)
{
    SDLM_INT_STATUS                status = SDLM_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    SDLM_MHCH_INT_SESSION_STATE    mhch_session_state;
    bool                           enable_mhc_collection;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Stop");
    SDLM_LOG_FN_ENTRY();

    mhch_session_state = SDLM_mhch_GetSessionState();
    enable_mhc_collection = SDLM_CFG_GetValidAppPID();

    if((mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_IDLE) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_CLOSING) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_CLOSED) &&
       (enable_mhc_collection == true) )
    {
        (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_CLOSING);


        mhc_status = MHC_API_SESSION_DestroySession(
                               g_sdlm_mhch_session_info.mhch_session_handle);
        status     = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        if(status != SDLM_INT_STATUS_OK)
        {
            (void)SDLM_mhch_SetSessionState(mhch_session_state);
            SDLM_LOG_INFO(("MHC Destroy Session failed"));
        }

        SDLM_mhch_CancelAppContainerAcqAlarm();
    }

    SDLM_LOG_INFO(("session state 0x%X", SDLM_mhch_GetSessionState()));
    SDLM_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_Suspend
 ******************************************************************************/
 /*!
 *  \brief          This fuction calls MHC to suspend the session
 *                  This function will be called before assigning a new media
 *                  connection to the session. This happens on creation of new
 *                  xconnection, which is done on every channel change in PVR.
 *
 *                  This is allowed if the session is not in following states.
 *                  SDLM_MHCH_INT_SESSION_STATE_IDLE,
 *                  SDLM_MHCH_INT_SESSION_STATE_SUSPENDING,
 *                  SDLM_MHCH_INT_SESSION_STATE_SUSPENDED,
 *                  SDLM_MHCH_INT_SESSION_STATE_CLOSING,
 *                  SDLM_MHCH_INT_SESSION_STATE_CLOSED.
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
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should have been created
 *
 *  \post           session will be suspended
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Suspend(void)
{
    SDLM_INT_STATUS                status = SDLM_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    SDLM_MHCH_INT_SESSION_STATE    mhch_session_state;
    bool                           enable_mhc_collection;


    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Suspend");
    SDLM_LOG_FN_ENTRY();

    mhch_session_state = SDLM_mhch_GetSessionState();
    enable_mhc_collection = SDLM_CFG_GetValidAppPID();

    if((mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_IDLE) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_SUSPENDING) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_SUSPENDED) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_CLOSING) &&
       (mhch_session_state != SDLM_MHCH_INT_SESSION_STATE_CLOSED) &&
       (enable_mhc_collection == true) )
    {
        (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_SUSPENDING);


        mhc_status = MHC_API_SESSION_SuspendSession(
                                g_sdlm_mhch_session_info.mhch_session_handle);
        status     = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        /* ULive01465718
                *  If MHC API status is already suspened or suspend request in progress set the
                *  mhch state as suspending only and wait for the response from MHC */

        if(mhc_status == MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE ||
           mhc_status == MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS)
        {
            /* for both of these err status, mhc will give suspend request status notification */
            SDLM_LOG_INFO(("MHC suspended or suspend in progress status 0x%X", mhc_status));
        }
        else if(status != SDLM_INT_STATUS_OK)
        {
            (void)SDLM_mhch_SetSessionState(mhch_session_state);
            SDLM_LOG_FATAL(("MHC Suspend Failed mhc_status 0x%X mhch_state 0x%X",
                            mhc_status,
                            SDLM_mhch_GetSessionState()));
        }
        else
        {
            SDLM_LOG_INFO(("MHC Suspend Session Success"));
            SDLM_mhch_CancelAppContainerAcqAlarm();
        }
    }
    else if(mhch_session_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDED)
    {
        status = SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_SUSPENDING);

    }
    else
    {
        /* To Avoid Misra Warning */
    }

    SDLM_LOG_INFO(("session state 0x%X", SDLM_mhch_GetSessionState()));
    SDLM_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_AssignConnection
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
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should be in suspended state
 *
 *  \post           A new media connection will be assigned to the session.
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_AssignConnection(uint32_t media_connection)
{
    SDLM_INT_STATUS                status = SDLM_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    SDLM_MHCH_INT_SESSION_STATE    mhch_session_state;
    bool                           enable_mhc_collection;


    SDLM_DECLARE_FUNCTION("SDLM_MHCH_AssignConnection");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_PARAMS(("media_connection hMC=0x%x f_sdlm_current_connection =0x%x", media_connection,f_sdlm_current_connection));

    mhch_session_state = SDLM_mhch_GetSessionState();
    enable_mhc_collection = SDLM_CFG_GetValidAppPID();

    if (( mhch_session_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDED) &&
        (enable_mhc_collection == true) )
    {
       f_sdlm_current_connection = media_connection;
        mhc_status = MHC_API_SESSION_AssignConnection(
                            g_sdlm_mhch_session_info.mhch_session_handle,
                            f_sdlm_current_connection);
        status     = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);
    }
    SDLM_LOG_INFO(("session state 0x%X", SDLM_mhch_GetSessionState()));
    SDLM_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_Resume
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
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 *  \pre            1. Client should be created
 *                  2. Session should in suspended state
 *
 *  \post           Session will be resumed
 *
 ******************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_Resume(void)
{
    SDLM_INT_STATUS                status = SDLM_INT_STATUS_NOT_OK;
    MHC_API_STATUS                 mhc_status;
    SDLM_MHCH_INT_SESSION_STATE    mhch_session_state;
    bool                           enable_mhc_collection;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Resume");
    SDLM_LOG_FN_ENTRY();

    mhch_session_state = SDLM_mhch_GetSessionState();
    enable_mhc_collection = SDLM_CFG_GetValidAppPID();

    if(mhch_session_state == SDLM_MHCH_INT_SESSION_STATE_SUSPENDED &&
        (enable_mhc_collection == true) )
    {
        (void)SDLM_mhch_SetSessionState(SDLM_MHCH_INT_SESSION_STATE_RESUMING);

        mhc_status = MHC_API_SESSION_ResumeSession(g_sdlm_mhch_session_info.mhch_session_handle);
        status     = SDLM_mhch_ConvertMHCToSDLMStatus(mhc_status);

        if(status != SDLM_INT_STATUS_OK)
        {
            /*
                       * Re assign the previous session state if MHC resume fails.
                       */
            (void)SDLM_mhch_SetSessionState(mhch_session_state);
            SDLM_LOG_INFO(("MHC Resume Session Failed, status:0x%x",status));
        }
        else
        {
     //shiv       if (SDLM_Collection_IsCollectionPending())
            {
                SDLM_mhch_SetAppContainerAcqAlarm();
            }
        }
        /* ULive01465718
        * Dont set the mhch state as resumed if MHC API call returns OK , set the state as resumed only when MHC repsonds back */
    }

    SDLM_LOG_INFO(("session state 0x%X", SDLM_mhch_GetSessionState()));
    SDLM_LOG_FN_EXIT(status);

    return (status);
}



/*******************************************************************************
 *  Function Name : SDLM_mhch_SetSessionState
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
SDLM_INT_STATUS SDLM_mhch_SetSessionState(
                              SDLM_MHCH_INT_SESSION_STATE mhch_session_state)
{
    SDLM_CC_SOURCE_STATE         sdlm_source_state   = SDLM_CC_SOURCE_STATE_START;
    SDLM_CC_SOURCE_STATUS_REASON source_state_reason = SDLM_CC_SOURCE_STATUS_REASON_START;
    SDLM_INT_STATUS              status              = SDLM_INT_STATUS_NOT_OK;
    SDLM_MHCH_APP_CONT_STATE     app_cont_status     = SDLM_MHCH_APP_CONT_STATE_START;
    bool                         give_callback       = false;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_SetSessionState");

    SDLM_LOG_INFO(("session state 0x%X => 0x%X",
                    g_sdlm_mhch_session_info.mhch_session_state,
                    mhch_session_state));

    switch (mhch_session_state)
    {
        case SDLM_MHCH_INT_SESSION_STATE_IDLE:
        {
            /* This is the initial state of a session when there is no request
             * from CC. And MHCH will be moved to this state on session destroy
             * also
             */
            SDLM_ASSIGN_STATUS(
                g_sdlm_mhch_session_info.mhch_session_state,
                SDLM_MHCH_INT_SESSION_STATE_IDLE);

            status = SDLM_INT_STATUS_OK;
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_STARTING:
        {
            /* MHCH moves to this state ASA CC calls
             * SDLM_MHCH_Start(). The previous state must be idle.
             */
            if(g_sdlm_mhch_session_info.mhch_session_state ==
                                            SDLM_MHCH_INT_SESSION_STATE_IDLE)
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_STARTING);

                status = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_STARTED:
        {
            /* MHCH moves to this state only if the previous state is
             * STARTING. MHCH may not be moved to this state if application
             * container is acquired before return of the MHC create session
             * function.
             */
            if(g_sdlm_mhch_session_info.mhch_session_state ==
                                        SDLM_MHCH_INT_SESSION_STATE_STARTING)
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_STARTED);

                sdlm_source_state   = SDLM_CC_SOURCE_STATE_RUNNING;
                source_state_reason =
                    SDLM_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE;
                give_callback       = true;
                status              = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_RUNNING:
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
            if((g_sdlm_mhch_session_info.mhch_session_state ==
                                     SDLM_MHCH_INT_SESSION_STATE_STARTING) ||
               (g_sdlm_mhch_session_info.mhch_session_state ==
                                     SDLM_MHCH_INT_SESSION_STATE_STARTED) ||
               (g_sdlm_mhch_session_info.mhch_session_state ==
                                     SDLM_MHCH_INT_SESSION_STATE_RUNNING))
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_RUNNING);
                app_cont_status = SDLM_mhch_GetAppContStatus();
                if(app_cont_status == SDLM_MHCH_APP_CONT_STATE_TIMED_OUT)
                {
                    source_state_reason =
                              SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE;
                }
                else
                {
                    source_state_reason =
                              SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE;
                }
                sdlm_source_state   = SDLM_CC_SOURCE_STATE_RUNNING;
                give_callback       = true;
                status              = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_SUSPENDING:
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
            if((g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_STARTING) ||
               (g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_STARTED) ||
               (g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_RUNNING) ||
               (g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_RESUMING))
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_SUSPENDING);

                give_callback       = false;
            }
            /* This else case is required if MHC goes to suspended state by
             * itself on signal loss or on media connection change */
            else if(g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_SUSPENDED)
            {
                sdlm_source_state   = SDLM_CC_SOURCE_STATE_SUSPENDED;
                source_state_reason = SDLM_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
            }
            else
            {
                /* To avoid Misra Warning */
            }
            status              = SDLM_INT_STATUS_OK;
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_SUSPENDED:
        {
            /* MHCH moves to this state on listener event from MHC that state is
             * suspended
             */
            if(g_sdlm_mhch_session_info.mhch_session_state ==
                                     SDLM_MHCH_INT_SESSION_STATE_SUSPENDING)
                /* MHSI can be suspended even before moving to suspending state,
                 * becoz, MHC can suspend by itself when there is a sigal loss
                 * or on xconnection update
                 */
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_SUSPENDED);

                sdlm_source_state   = SDLM_CC_SOURCE_STATE_SUSPENDED;
                source_state_reason = SDLM_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
            }
            else
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_SUSPENDED);
                give_callback       = false;
            }
            status              = SDLM_INT_STATUS_OK;
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_RESUMING:
        {
            /* MHCH moves to this state only if the session is already suspended
             */
            if(g_sdlm_mhch_session_info.mhch_session_state ==
                                      SDLM_MHCH_INT_SESSION_STATE_SUSPENDED)
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_RESUMING);

                give_callback       = false;
                status              = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_RESUMED:
        {
            /* MHCH moves to this state only if the session is either in
             * RESUMING or SUSPENDED.
             * RESUMING - MHCH may not move to this state sometimes if MHC gives
             * the resumed callback.
             */
            if(g_sdlm_mhch_session_info.mhch_session_state ==
                                     SDLM_MHCH_INT_SESSION_STATE_RESUMING)
            {
                sdlm_source_state   = SDLM_CC_SOURCE_STATE_RUNNING;

                    SDLM_ASSIGN_STATUS(
                        g_sdlm_mhch_session_info.mhch_session_state,
                        SDLM_MHCH_INT_SESSION_STATE_RUNNING);

                app_cont_status = SDLM_mhch_GetAppContStatus();
                if(app_cont_status == SDLM_MHCH_APP_CONT_STATE_ACQUIRED)
                {
                    source_state_reason =
                          SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE;
                }
                else if(app_cont_status == SDLM_MHCH_APP_CONT_STATE_WAITING)
                {
                    source_state_reason =
                        SDLM_CC_SOURCE_STATUS_REASON_CHECKING_IS_DATA_COLLECTION_POSSIBLE;
                }
                else if(app_cont_status == SDLM_MHCH_APP_CONT_STATE_TIMED_OUT)
                {
                    source_state_reason =
                      SDLM_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE;
                }
                else
                {
                    source_state_reason = SDLM_CC_SOURCE_STATUS_REASON_START;
                }

                SDLM_LOG_WARN(("source_state on resumed: 0x%X", source_state_reason));

                give_callback       = true;
                status              = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_CLOSING:
        {
            if(g_sdlm_mhch_session_info.mhch_session_state !=
                                      SDLM_MHCH_INT_SESSION_STATE_IDLE)
            {
                SDLM_ASSIGN_STATUS(
                    g_sdlm_mhch_session_info.mhch_session_state,
                    SDLM_MHCH_INT_SESSION_STATE_CLOSING);

                give_callback = false;
                status        = SDLM_INT_STATUS_OK;
            }
        }
        break;

        case SDLM_MHCH_INT_SESSION_STATE_CLOSED:
        {
            if((g_sdlm_mhch_session_info.mhch_session_state ==
                                        SDLM_MHCH_INT_SESSION_STATE_CLOSING))
            {
                /* Session is no more active. so, appl cont status is false */

                sdlm_source_state   = SDLM_CC_SOURCE_STATE_STOPPED;
                source_state_reason = SDLM_CC_SOURCE_STATUS_REASON_OK;
                give_callback       = true;
                status              = SDLM_INT_STATUS_OK;
            }
        }
        break;

        default:
        {
            SDLM_LOG_INFO(("state change not handled 0x%X", mhch_session_state));
        }
        break;
    }

    if(give_callback)
    {
        SDLM_mhch_UpdateMWState();
    }

    if (status != SDLM_INT_STATUS_OK)
    {
        SDLM_LOG_ERROR(("Session state change failed status 0x%X", status));
    }

    return (status);
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_GetSessionState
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
SDLM_MHCH_INT_SESSION_STATE SDLM_mhch_GetSessionState(void)
{
    SDLM_DECLARE_FUNCTION("SDLM_mhch_GetSessionState");

    SDLM_LOG_INFO(("Current session state 0x%X",
                               g_sdlm_mhch_session_info.mhch_session_state));

    return (g_sdlm_mhch_session_info.mhch_session_state);
}


/*******************************************************************************
 *  Function Name : SDLM_MHCH_Reset
 ******************************************************************************/
 /*!
 *  \brief          This function initializes the internal varibale to default
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  Possible values are
 *                      SDLM_INT_STATUS_OK - Request executed successfully
 *                      SDLM_INT_STATUS_NOT_OK - Unknown error occured
 *
 ******************************************************************************/
static SDLM_INT_STATUS SDLM_MHCH_Reset(void)
{
    SDLM_INT_STATUS status = SDLM_INT_STATUS_OK;

    SDLM_DECLARE_FUNCTION("SDLM_MHCH_Reset");
    SDLM_LOG_FN_ENTRY();

    g_sdlm_mhch_session_info.mhch_client_handle  = MHC_API_INVALID_HANDLE;
    g_sdlm_mhch_session_info.mhch_session_handle = MHC_API_INVALID_HANDLE;

    g_sdlm_mhch_session_info.mhch_session_state = SDLM_MHCH_INT_SESSION_STATE_START;

    SDLM_LOG_FN_EXIT(status);

    return (status);
}

/* ULive01465718 */
/*******************************************************************************
 *  Function Name : SDLM_MHCH_EventHandler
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
void SDLM_MHCH_EventHandler(void *payload)
{
    SDLM_MHCH_EVENT_PAYLOAD *event_payload;
    SDLM_DECLARE_FUNCTION("SDLM_MHCH_EventHandler");

    event_payload = (SDLM_MHCH_EVENT_PAYLOAD*)payload;

    SDLM_LOG_INFO(("SDLM_MHCH_EventHandler handle_type 0x%X file_handle 0x%X event 0x%X payload 0x%X \n",
                    event_payload->handle_type,
                    event_payload->file_handle,
                    event_payload->event,
                    (&event_payload->listener_payload)));

    switch (event_payload->handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
        {
            SDLM_mhch_HandleListenerClientEvents(
                                                  event_payload->event,
                                                  &event_payload->listener_payload);
        }
        break;

        case MHC_API_HANDLE_TYPE_SESSION:
        {
            SDLM_mhch_HandleListenerSessionEvents(
                                                  event_payload->event,
                                                  &event_payload->listener_payload);
        }
        break;

        case MHC_API_HANDLE_TYPE_MODULE:
        {
            SDLM_mhch_HandleListenerModuleEvents(
                                                 event_payload->event,
                                                 &event_payload->listener_payload,
                                                 event_payload->file_handle);

        }
        break;

        default:
        {
            SDLM_LOG_INFO(("Module event not handled 0x%X", event_payload->event));
        }
        break;
    }
}


/*******************************************************************************
 *  Function Name : SDLM_mhch_UpdateMWState
 ******************************************************************************/
 /*!
 *  \brief          This function notifies the
 *                  middleware about the client state change
 *
 *  \return         none
 *
 *  \post           none
 *
 ******************************************************************************/
void SDLM_mhch_UpdateMWState(void)
{
    SDLM_API_STATE  sdlm_state = SDLM_API_STATE_UNDEF;
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_mhch_UpdateMWState");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("SDLM_mhch_UpdateMWState  mhch_session_state 0x%X", g_sdlm_mhch_session_info.mhch_session_state));

    switch (g_sdlm_mhch_session_info.mhch_session_state)
    {
        case SDLM_MHCH_INT_SESSION_STATE_STARTED:
        case SDLM_MHCH_INT_SESSION_STATE_RESUMING:
            sdlm_state = SDLM_API_STATE_RUNNING;
            SDLM_LOG_INFO(("SDLM_MHCH_INT_SESSION_STATE_RESUMING "));
            status = SDLM_INT_STATUS_OK;
            break;


        case SDLM_MHCH_INT_SESSION_STATE_SUSPENDED:
            sdlm_state = SDLM_API_STATE_SUSPENDED;
            SDLM_LOG_INFO(("SDLM_MHCH_INT_SESSION_STATE_SUSPENDED"));
            status = SDLM_INT_STATUS_OK;
            break;

        case SDLM_MHCH_INT_SESSION_STATE_CLOSING:
            SDLM_LOG_INFO(("SDLM_MHCH_INT_SESSION_STATE_CLOSING"));
            sdlm_state = SDLM_API_STATE_STOPPED;
            status = SDLM_INT_STATUS_OK;
            break;

        default:
            SDLM_LOG_INFO(("SDLM_mhch_UpdateMWState received update mw notification in mhch_session_state 0x%X ",
                g_sdlm_mhch_session_info.mhch_session_state));
            break;

    }


    if(status == SDLM_INT_STATUS_OK)
    {
        SDLM_LOG_INFO(("Updating Middleware State: to 0x%X", sdlm_state));
        if(f_sdlm_state_callback_to_middleware != NULL)
        {
            /* Notify only relevant states to Middleware */
            f_sdlm_state_callback_to_middleware(sdlm_state);
        }
    }

    SDLM_LOG_FN_EXIT(status);
}


/*******************************************************************************
 *  Function Name : SDLM_API_Set_StateChangeCb
 ******************************************************************************/
 /*!
 *  \brief          This function sets  the callback from middleware.
 *
 *  \return         none
 *
 *  \post           none
 *
 ******************************************************************************/
void SDLM_API_Set_StateChangeCb(SDLM_API_STATE_CHANGE_CALLBACK func_ptr)
{
    SDLM_DECLARE_FUNCTION("SDLM_API_Set_StateChangeCb");
    SDLM_LOG_FN_ENTRY();

    f_sdlm_state_callback_to_middleware = func_ptr;

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);

}


/*******************************************************************************
 *  Function Name : SDLM_mhch_GetCurrentMediaConnection
 ******************************************************************************/
 /*!
 *  \brief          This function returns the
 *                  current media connection
 *
 *  \return         media connection value
 *
 *  \post           current media connection value will be returned
 *
 ******************************************************************************/
uint32_t SDLM_mhch_GetCurrentMediaConnection(void)
{
    SDLM_DECLARE_FUNCTION("SDLM_API_Set_StateChangeCb");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
    return f_sdlm_current_connection;
}

/*****************************************************************************
 *  Function Name : SDLM_HDD_PowerStateCallback
 *****************************************************************************/
 /*!
 *  \brief       The deviceman callback notifying the power state and the disk suspend.
 *
 * \param[in]
 *  \return        void
 *
 *****************************************************************************/
void SDLM_HDD_PowerStateCallback(void * client_data,
                                             int32_t event_data_1,
                                             int32_t event_data_2)
{
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    SDLM_DECLARE_FUNCTION("SDLM_HDD_PowerStateCallback");
    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);
    SDLM_LOG_INFO(("Notify type = %d",notify_type));

    if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
    {
        /* This is given when the format is selected by user. Deviceman requests all the
         * client to stop all the disk activity. This requires acknowledgement to the devman after
         * processing the suspend request internally
        */
        xdev_command_tag = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
        SDLM_mhch_HDDFormatEventListener();
    }
    else
    {
        SDLM_LOG_INFO(("notification %d not handle ",notify_type));
    }
}

/*****************************************************************************
 *  Function Name : SDLM_HDD_DeviceModeCallback
 *****************************************************************************/
 /*!
 *  \brief          Callback function to get Entering Mode notification from XTV
 *
 * \param[in]
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  possible values are
 *                  SDLM_INT_STATUS_OK - Request executed successfully.
 *                  SDLM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  SDLM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static XSTATUS  SDLM_HDD_DeviceModeCallback(
                                  XINIT_MODE_BITMASK  mode,
                                  XULONG              user_data)
{
    XSTATUS devman_status = DEVICEMAN_ERROR;
    SDLM_DECLARE_FUNCTION("SDLM_HDD_DeviceModeCallback");
    SDLM_LOG_FN_ENTRY();

    if (mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    {
        SDLM_LOG_INFO(("STB is in PVR Mode"));
        hdd_state = SDLM_HDD_STATE_PVR;
        devman_status = DEVICEMAN_SetClientPowerNeed(sdlm_deviceman_handle,
                                           E_DEVICEMAN_DEVICE_DISK1,
                                           false);
        if (DEVICEMAN_OK != devman_status)
        {
            SDLM_LOG_FATAL(("DEVICEMAN_SetClientPowerNeed Failed  status:%d", devman_status));
        }
        devman_status = DEVICEMAN_SetClientPowerSave(sdlm_deviceman_handle,
                                               E_DEVICEMAN_DEVICE_DISK1,
                                               true);
        if (DEVICEMAN_OK != devman_status)
        {
           SDLM_LOG_FATAL(("DEVICEMAN_SetClientPowerSave Failed - status = %d",devman_status));
        }
    }
    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
    return devman_status;
}


#ifdef SDLM_GLOBAL_DATA_PRINT
void SDLM_Print_mhch_stats(void)
{
    uint8_t         file_index = 0U;

    SDLM_DECLARE_FUNCTION("SDLM_Print_mhch_stats");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_FATAL(("Session Info CHand 0x%X SHand 0x%x SState 0x%X",
                g_sdlm_mhch_session_info.mhch_client_handle,
                g_sdlm_mhch_session_info.mhch_session_handle,
                g_sdlm_mhch_session_info.mhch_session_state));

    for(;file_index < SDLM_MHCH_MAX_NUMBER_OF_FILES; file_index++)
    {
        SDLM_LOG_FATAL(("File Handle 0x%X State %u",
                        f_sdlm_mhch_fileinfo[file_index].module_handle,
                        f_sdlm_mhch_fileinfo[file_index].file_state));
    }
    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
}
#endif

