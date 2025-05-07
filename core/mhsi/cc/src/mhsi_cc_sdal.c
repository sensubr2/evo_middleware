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
*  Task/Module Name    : SDAL (Source Data Abstraction Layer)
*  File Name           : mhsi_cc_sdal.c
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file is an interface to Content Controller(CC)
*                      : for data abstraction. SDAL selects a particular
*                      : source based on the input given by CC.
*                      : Abstracts data from different sources like MHC,
*                      : IP and etc by calling corresponding handlers.
*                      : Currently only MHC will be used as source.
*                      : Provides interfaces to enable file collection,
*                      : disable file collection, monitoring file.
*                      : Example: Call MHCH when the source type is MHC.
*                      : Provides interface to all run level requests, start,
*                      : stop, pause, resume and assign connection.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhsi.h"

/* Common includes*/
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_log.h"

/* Internal includes*/
#include "mhsi_cc_sdal_if.h"
#include "mhsi_cc_mhch_if.h"

/*!
 *  \brief  This structure stores the callbacks registered by CC through SDAL.
 *          These calbacks will used by MHCH to inform the source and file state changes
 *  \Parameter description:
 *          MHSI_CC_MHCH_State_Change_Callback - call back used to inform the
 *                          state chnage to CC
 *          MHSI_CC_MHCH_File_Collection_Status_Callback - calback to inform the
 *                          file state change
 */
typedef struct MHSI_CC_SDAL_NOTIFY_TO_CC_CB_TAG
{
    MHSI_CC_SDAL_STATE_CHANGE_CALLBACK          state_change_callback;
    MHSI_CC_SDAL_FILE_COLECTION_STATUS_CALLBACK file_collection_status_callback;
}MHSI_CC_SDAL_NOTIFY_TO_CC_CB;

/*!
 *  \brief  File Source Type
 */
static MHSI_INT_FILE_SOURCE_TYPE f_mhsi_cc_sdal_source_type;

/*!
 * \brief  Callbacks registered by CC for notifications
 */
static MHSI_CC_SDAL_NOTIFY_TO_CC_CB f_mhsi_cc_sdal_notify_cc_calbacks;

/*!
 * \brief Internal functions of SDAL
 */

static void MHSI_CC_sdal_MhchStateChangeHandler(
                        MHSI_CC_SOURCE_STATE         source_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason);

static void MHSI_CC_sdal_MhchFileCollectionStatusHandler(
                        uint32_t     file_collection_event,
                        void*        payload);

static void MHSI_CC_sdal_Reset(void);

/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_HandleRunLevel
 ******************************************************************************/
 /*!
 *  \brief          Runlevel for the SDAL is handled
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      run_level - MHSI API RULEVEL
 *                  MHSI_API_RUN_LEVEL_INITIALISE - Initialize the internal
 *                      structures, variables to default values.
 *                  MHSI_API_RUN_LEVEL_PREPARE - Nothing to be done.
 *                  MHSI_API_RUN_LEVEL_ACTIVE - Nothing to be done.
 *                  MHSI_API_RUN_LEVEL_PVR - Nothing to do.
 *                  MHSI_API_RUN_LEVEL_STANDBY - Nothing to be done.
 *                  MHSI_API_RUN_LEVEL_SHUTDOWN - Initialize the internal
 *                      structures, variables to default values.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *
 *  \post           Component state will be moved to Initialize
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_HandleRunLevel(MHSI_API_RUN_LEVEL run_level)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_HandleRunLevel");
    MHSI_LOG_FN_ENTRY();

    switch (run_level)
    {
        case MHSI_API_RUN_LEVEL_INITIALISE:
        case MHSI_API_RUN_LEVEL_SHUTDOWN:
        {
            /* Initialise or Terminate */
            MHSI_CC_sdal_Reset();
        }
        break;

        case MHSI_API_RUN_LEVEL_PREPARE:
        case MHSI_API_RUN_LEVEL_ACTIVE:
        case MHSI_API_RUN_LEVEL_PVR:
        case MHSI_API_RUN_LEVEL_STANDBY:
        {
            /* nothing to do */
        }
        break;

        case MHSI_API_RUN_LEVEL_START:
        case MHSI_API_RUN_LEVEL_END:
        default:
        {
            MHSI_LOG_ERROR(("Runlevel Not Handled 0x%X",run_level));
        }
        break;
    }
    status = MHSI_CC_MHCH_HandleRunLevel(run_level);

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Configure
 ******************************************************************************/
 /*!
 *  \brief          This function calls corresponding low level layers based on
 *                  the sources enabled.
 *
 *                  This is Synchronous Call.
 *
 *  \param[in]      source          - bitmask which tells the source to be used
 *  \param[in]      state_change_callback - source state change calback to be
 *                  registered with the respective source. This calback will be
 *                  used to send the source state change by MHCH or DSMCC etc.
 *  \param[in]      file_status_calback  - file status calback to be registered
 *                  with the respective source.This calback will be used to
 *                  send the source state change by MHCH or DSMCC etc.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to start MHSI.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Configure(
                MHSI_INT_FILE_SOURCE_TYPE                   source,
                MHSI_CC_SDAL_STATE_CHANGE_CALLBACK          state_change_callback,
                MHSI_CC_SDAL_FILE_COLECTION_STATUS_CALLBACK file_status_callback)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Configure");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("source %d state_change_cb 0x%X file_status_cb 0x%X",
                        source,
                        state_change_callback,
                        file_status_callback));

    MHSI_SET_STATUS(f_mhsi_cc_sdal_source_type, source);

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        f_mhsi_cc_sdal_notify_cc_calbacks.state_change_callback =
                                                    state_change_callback;
        f_mhsi_cc_sdal_notify_cc_calbacks.file_collection_status_callback =
                                                    file_status_callback;

        status = MHSI_CC_MHCH_Configure(
                                MHSI_CC_sdal_MhchStateChangeHandler,
                                MHSI_CC_sdal_MhchFileCollectionStatusHandler);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Start
 ******************************************************************************/
 /*!
 *  \brief          This function initiates the data collection which is done by
 *                  lower layers.
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      media_conn - media connection to start the session
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            SDAL should be configured
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Start(uint32_t media_conn)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Start");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("media_connection hMC=0x%x", media_conn));

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_Start(media_conn);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Stop
 ******************************************************************************/
 /*!
 *  \brief          This function stops and clears all the sources used by SDAL
 *
 *                  This is Asynchronous Call.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            SDAL should be started
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to stop MHSI
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Stop(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Stop");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_Stop();
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Suspend
 ******************************************************************************/
 /*!
 *  \brief          This function suspends the acquisition of data
 *                  Usually it is done to assign a new media connection to
 *                  acquire data
 *
 *                  This is Asynchronous Call.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            SDAL should be started
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to suspend MHSI
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Suspend(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Suspend");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_Suspend();
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_AssignConnection
 ******************************************************************************/
 /*!
 *  \brief          This function assigns a new media connection to acquire data
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      media_conn - media connection to assign to a session if the
 *                  source is MHC.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            Suspended before Assigning connection to a session
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to assign connection to a particular
 *                  session
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_AssignConnection(uint32_t media_conn)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_AssignConnection");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("media_connection hMC=0x%x", media_conn));

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_AssignConnection(media_conn);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Resume
 ******************************************************************************/
 /*!
 *  \brief          This function resumes the source to continue MHSI data
 *                  collection based on the source configured.
 *
 *                  This is Asynchronous Call.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            MHSI should be in Suspended state
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to resume MHSI
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Resume(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Resume");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_Resume();
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_AcquireFile
 ******************************************************************************/
 /*!
 *  \brief          Based on the source to be used, this function will call
 *                  corresponding source handler and will collect the file.
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      file_source - which tells the source to be selected to
 *                  acquire file
 *  \param[in]      file_name - Acquire the file with this file name
 *  \param[in]      storage_filename - file path to store the file collected
 *  \param[in]      file_storage_type - storage area to store the files
 *                      Ex: BFS
 *  \param[out]     file_handle - unique handle for a file to identify
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            The source should be running
 *                  Ex: MHC - Application container should be acquired
 *
 *  \post           Calls respective lower layer to take action based on
 *                  the source configured to acquire file
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_AcquireFile(
                        MHSI_INT_FILE_SOURCE_TYPE    file_source,
                        char *                       file_name,
                        char *                       storage_filename,
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        MHSI_CC_HANDLE *             file_handle)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_AcquireFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_source %u file_name %s storage_filename %s storage_type %u",
                      file_source,
                      file_name,
                      storage_filename,
                      storage_file_system));

    if(file_source == MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_AcquireFile(
                        file_name,
                        storage_filename,
                        storage_file_system,
                        file_handle);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_CancelFileAcquisition
 ******************************************************************************/
 /*!
 *  \brief          Based on the source to be used this function will call
 *                  corresponding source handler and to cancel acquisition.
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      file_source - source to be used to collect or cancel file.
 *  \param[in]      file_handle - file handle of the file to cancel acquisition
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            File should have been already requested by CC
 *
 *  \post           File will be cancelled based on the source configured
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_CancelFileAcquisition(
                        MHSI_INT_FILE_SOURCE_TYPE file_source,
                        MHSI_CC_HANDLE            file_handle)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_CancelFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_source %u file_handle %u",
                        file_source,
                        file_handle));

    if(file_source == MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_CancelFileAcquisition(file_handle);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_Monitor
 ******************************************************************************/
 /*!
 *  \brief          Based on the source to be used this function will call
 *                  corresponding source handler to monitor the the file.
 *
 *                  This is Asynchronous Call.
 *
 *  \param[in]      file_handle - file handle of the file to monitor
 *  \param[in]      monitor_enable - enables or disables monitoring a file
 *  \param[in]      file_source - source to be used to monitor the file
 *  \param[in]      update_storage_file_name - file path to store if version
 *                      update available
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Request executed successfully
 *                      MHSI_INT_STATUS_NOT_OK - Unknown error occured
 *                      MHSI_INT_STATUS_SDAL_SOURCE_INCORRECT - Source is
 *                          incorrect
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \pre            File should have already been acquired
 *
 *  \post           File will be given to respective source configured
 *                  for monitoring
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_Monitor(
                        MHSI_CC_HANDLE            file_handle,
                        bool                      monitor_enable,
                        MHSI_INT_FILE_SOURCE_TYPE file_source,
                        char *                    update_storage_file_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_Monitor");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_handle %u monitor %d source %d storage_filename %s",
                        file_handle,
                        monitor_enable,
                        file_source,
                        update_storage_file_name));

    if(file_source == MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_Monitor(
                        file_handle,
                        monitor_enable,
                        update_storage_file_name);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_sdal_MhchStateChangeHandler
 ******************************************************************************/
 /*!
 *  \brief          This function is called from MHCH on source state machine
 *                  change and it calls the callback registered by CC
 *
 *  \param[in]      source_state - state of the source
 *  \param[in]      reason - reason explains about the state moved to
 *
 ******************************************************************************/
static void MHSI_CC_sdal_MhchStateChangeHandler(
                        MHSI_CC_SOURCE_STATE         source_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_sdal_MhchStateChangeHandler");

    MHSI_LOG_PARAMS(("session_state 0x%X reason 0x%X state_change_cb 0x%X",
                        source_state,
                        reason,
                        f_mhsi_cc_sdal_notify_cc_calbacks.state_change_callback));

    if(f_mhsi_cc_sdal_notify_cc_calbacks.state_change_callback)
    {
        f_mhsi_cc_sdal_notify_cc_calbacks.state_change_callback(
                        source_state,
                        reason);
    }
}

/*******************************************************************************
 *  Function Name : MHSI_CC_sdal_MhchFileCollectionStatusHandler
 ******************************************************************************/
 /*!
 *  \brief          This function is called from MHCH on file collection status
 *                  change and it calls the callback registered by CC
 *
 *  \param[in]      file_collection_event - file collection status event
 *  \param[in]      payload - information about the event
 *
 ******************************************************************************/
static void MHSI_CC_sdal_MhchFileCollectionStatusHandler(
                        uint32_t file_collection_event,
                        void*    payload)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_sdal_MhchFileCollectionStatusHandler");

    payload = payload;

    MHSI_LOG_PARAMS(("file_collection_event 0x%X payload 0x%X file_coll_change_cb 0x%X",
               file_collection_event,
               payload,
               f_mhsi_cc_sdal_notify_cc_calbacks.file_collection_status_callback));

    if(f_mhsi_cc_sdal_notify_cc_calbacks.file_collection_status_callback)
    {
        f_mhsi_cc_sdal_notify_cc_calbacks.file_collection_status_callback(
                        file_collection_event,
                        payload);
    }
}


/*******************************************************************************
 *  Function Name : MHSI_CC_sdal_Reset
 ******************************************************************************/
 /*!
 *  \brief          Initialize all the internal structures and variable to
 *                  default
 *
 ******************************************************************************/
static void MHSI_CC_sdal_Reset(void)
{
    f_mhsi_cc_sdal_source_type = MHSI_INT_FILE_SOURCE_TYPE_START;
    f_mhsi_cc_sdal_notify_cc_calbacks.state_change_callback =
                               NULL;
    f_mhsi_cc_sdal_notify_cc_calbacks.file_collection_status_callback =
                               NULL;
}

/*******************************************************************************
 *  Function Name : MHSI_CC_SDAL_HandleEvents
 ******************************************************************************/
 /*!
 *  \brief          This function handles the events based upon the source type.
 *                    It chooses the appropriate low layer event handler.
 *
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED - Source is
 *                          currently not supported
 *
 *  \post           Calls respective lower layer to further handle the events
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_SDAL_HandleEvents(void *event_payload)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_SDAL_SOURCE_NOT_SUPPORTED;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SDAL_HandleEvents");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_sdal_source_type & MHSI_INT_FILE_SOURCE_TYPE_MHC)
    {
        status = MHSI_CC_MHCH_HandleEvents(event_payload);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

