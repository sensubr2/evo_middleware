/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Session file
*  File Name           : mhc_session.c
*  Author              : Deepa M
*  Originated          : 18/12/2008
*
*  Description         : All session interfaces are defined here
*
*
******************************************************************************/
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"

#define MHC_DIAG_ID             (g_mhc_logging_id)

/* MHC Internal buffer to hold all session info */
static MHC_INT_SESSION_INFO *   f_int_session_info;

static uint16_t                 f_mhc_max_session;

static uint16_t             f_mhc_session_unique_handle = MHC_UNIQUE_HANDLE_COUNT_MIN_VALUE;
/* static functions of session */
static MHC_API_STATUS MHC_SESSION_CreateSession (
                      MHC_API_HANDLE             *session_handle,
                      const MHC_API_SESSION_INFO *session_info,
                      MHC_INT_SESSION_INFO *     new_session_info,
                      uint8_t                    new_session_array_index,
                      MHC_API_HANDLE             client_handle);

static MHC_API_STATUS MHC_SESSION_CreateSessionEx (
                      MHC_API_HANDLE             *session_handle,
                      const MHC_API_SESSION_INFO *session_info,
                      MHC_INT_SESSION_INFO *     new_session_info,
                      uint8_t                    new_session_array_index,
                      MHC_API_HANDLE             client_handle);

static MHC_API_STATUS MHC_SESSION_AssignConnection (
                      MHC_INT_SESSION_INFO *    session_info,
                      MHC_API_MEDIA_CONNECTION  media_connection );

static MHC_API_STATUS MHC_SESSION_SetPid (
                      MHC_INT_SESSION_INFO *    session_info,
                      uint16_t                  new_pid );

static MHC_API_STATUS MHC_SESSION_ResumeSession (
                      MHC_INT_SESSION_INFO *    session_info );

static MHC_API_STATUS MHC_SESSION_ActionSuspendSession(
                        const MHC_PL_SESSION_SUSPEND_SESSION * payload );

static MHC_API_STATUS MHC_SESSION_ActionResumeSession(
                        const MHC_PL_SESSION_RESUME_SESSION * payload );

static MHC_API_STATUS MHC_SESSION_ActionDestroySession(
                        const MHC_PL_SESSION_DESTROY_SESSION* payload );

static MHC_API_STATUS MHC_SESSION_GetReturnStatus(
                            MHC_SESSION_STATE session_state);

static MHC_API_STATUS MHC_SESSION_ResetSession (
                            uint16_t session_array_index);

/*****************************************************************************
 *  Function Name : MHC_SESSION_MaxSessionSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief          Sets and Alloactes the memory for max session .
 *
 *  \param[in]  max_session - value read from config file
 *
 *  \return       MHC_API_STATUS_OK,
 *                   MHC_API_STATUS_NOT_OK
 *
 *  \pre          config file has read the value
 *
 *  \post        mhc intiliazes maximum module
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_MaxSessionSetAndAllocate (
                               uint16_t max_session)
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_OK;
    uint16_t            index_element;

    MHC_LOG_FN_ENTRY("MHC_SESSION_MaxSessionSetAndAllocate");

    MHC_LOG_PARAMS(("max_session: %u", max_session));

    return_status = MHC_MEM_POOL_AllocateMemory(
                        max_session * sizeof(MHC_INT_SESSION_INFO),
                        (void **)&f_int_session_info);

    if (MHC_API_STATUS_OK != return_status)
    {
        /* Reset the global value to default. */
        f_mhc_max_session = 0;
        f_int_session_info = NULL;
        return_status = MHC_API_STATUS_NOT_OK;
        MHC_LOG_FATAL(("allocation for session array failed NULL"));
    }
    else
    {
        /* Set the max session value */
        f_mhc_max_session = max_session;

        for( index_element = 0;
             index_element < max_session;
             index_element++)
        {
            MHC_SESSION_ResetSession(index_element);
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new session for the given
 *                  client handle. It would return session handle on
 *                  successful creation of the session. Once the session is
 *                  created it would be used to request required module.
 *                  Each session create request must provide session
 *                  information through session_info parameter.
 *
 *                  This is a synchronous call.
 *
 *                  To create TS-based session, "MHC_API_SESSION_FLAGS_TS_BASED"
 *                  flag must be set. In this case media connection and
 *                  application PID provided by the client is ignored by MHC.
 *
 *                  Notes:
 *
 *                  If the "MHC_API_SESSION_FLAG_ACQUIRE_AC" flag is set to true
 *                  in session_info parameter then MHC will start acquiring
 *                  application container after session creation. Once the
 *                  application container is acquired or timed out, MHC will post
 *                  MHC_API_EVENT_SESSION_AC_ACQUIRED or
 *                  MHC_API_EVENT_SESSION_AC_TIMED_OUT respective events to the
 *                  client via listener. Acquired application container will be
 *                  monitored for version change by MHC. If this flag is not set
 *                  then MHC does not acquired application container.
 *
 *                  If the "MHC_API_SESSION_FLAGS_TS_BASED" flag is set to true
 *                  in session_info, then MHC will assume this to be a TS-dependent
 *                  session. If this flag is not set then MHC assumes it to be
 *                  a service-based session.
 *
 *
 *  \param[in]      client_handle - Handle to a valid client on which the
 *                  session needs to be created.
 *  \param[out]     session_handle - MHC will return a valid session handle
 *                  on success. This shall be used for further interactions
 *                  related to the client.
 *  \param[in]      session_info - Pointer to a structure containing session
 *                  information.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MAX_SESSIONS_CREATED - Maximum number of
 *                          sessions supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client is created successfully.
 *                  3. Maximum number of sessions supported by MHC is
 *                     not created.
 *
 *  \post           New session with given details will be created in MHC.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_CreateSession (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_HANDLE *          session_handle,
                      MHC_API_SESSION_INFO *    session_info )
{
    MHC_API_STATUS         return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_CLIENT_INFO   *client_info = NULL;
    MHC_INT_SESSION_INFO  *new_session_info = NULL;
    uint16_t               new_session_array_index;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_CreateSession");

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameters are not NULL */
        if ( (NULL == session_handle) ||
             (NULL == session_info) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID PARAMETERS"));
            break;
        }

        MHC_LOG_PARAMS(("client_handle : 0x%08X application_id: %u  pid: %u flag: 0x%08X hMC=0x%08X max_open_files: %u",
                client_handle,
                session_info->app_id,
                session_info->app_pid,
                session_info->flags,
                session_info->media_connection,
                session_info->max_open_files));

        /* Check for media connection */
        if (session_info->media_connection == MHC_API_INVALID_MEDIA_CONNECTION)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID MEDIA CONNECTION"));
            break;
        }

        /* Search for empty session slot */
        for (   new_session_array_index = 0;
                new_session_array_index < f_mhc_max_session;
                new_session_array_index++ )
        {
            if (f_int_session_info[new_session_array_index].state == MHC_SESSION_STATE_IDLE)
            {
                new_session_info = &f_int_session_info[new_session_array_index];
                break;
            }
        }
        if (NULL == new_session_info)
        {
            return_status = MHC_API_STATUS_SESSION_MAX_SESSIONS_CREATED;
            MHC_LOG_ERROR(("MAXIMUM SESSIONS CREATED"));
            break;
        }

        /* Get client info from handle */
        client_info = MHC_CLIENT_GetClientInfo( client_handle,
                                                MHC_CLIENT_STATE_CREATED );
        if (NULL == client_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }


        /* Create new session */
        if (session_info->flags & (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER_ALL_AND_SECTIONS_PASS_THROUGH_TO_CLIENT)
        {
               return_status = MHC_SESSION_CreateSessionEx (
                                   session_handle,
                                   session_info,
                                   new_session_info,
                                   new_session_array_index,
                                   client_handle);
        }
        else
        {
               return_status = MHC_SESSION_CreateSession (
                                   session_handle,
                                   session_info,
                                   new_session_info,
                                   new_session_array_index,
                                   client_handle);
        }
         MHC_LOG_INFO(("Output: session_handle : 0x%08X", *session_handle));

    } while (false);

    MHC_IF_UNLOCK();


    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_AssignConnection
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to set a new
 *                  media connection for the given session. The session
 *                  should be in suspended state before calling this
 *                  interface.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  After the assignment of new media connection, session
 *                      should be resumed to start the acquisition of module
 *                      data on new media connection.
 *                  Session should be in SUSPENDED state.
 *
 *                  This interface should be used only for service-based sessions.
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[in]      media_connection - New media connection to be assigned.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client & session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4.  The given session is service-based.
 *
 *  \post           Media connection will be updated for given session and
 *                  session remains in the suspended state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_AssignConnection (
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_AssignConnection");

    MHC_LOG_PARAMS(("session_handle : 0x%08X hMC=0x%08X",
                    session_handle,
                    media_connection));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for media connection */
        if (MHC_API_INVALID_MEDIA_CONNECTION == media_connection)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID MEDIA CONNECTION"));
            break;
        }

        /* Check for handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Session should be suspended */
        if (MHC_SESSION_STATE_SUSPENDED != session_info->state)
        {
            return_status = MHC_SESSION_GetReturnStatus(session_info->state);
            MHC_LOG_ERROR(("Session not in suspended state to assign connection Current State: %u", session_info->state));
            break;
        }

        /* Update session connection */
        return_status = MHC_SESSION_AssignConnection ( session_info,
                                                       media_connection );

    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_SetPid
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to set a new
 *                  PID for the given session. The session should be in
 *                  suspended state before calling this interface.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  After the assignment of new PID, session
 *                  should be resumed to start the acquisition of module
 *                  data on new PID.
 *                  Session should be in SUSPENDED state.
 *
 *                  This interface should be used only for service-based sessions.
 *
 *  \param[in]      session_handle  - Valid session handle.
 *  \param[in]      new_pid         - New media connection to be assigned.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client & session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4. The given session is service-based.
 *
 *  \post           PID will be updated for given session and session remains
 *                  in the suspended state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SetPid (
                      MHC_API_HANDLE    session_handle,
                      uint16_t          new_pid )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_SetPid");

    MHC_LOG_PARAMS(("session_handle : 0x%08X new_pid: %u",
                    session_handle,
                    new_pid));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for PID */
        if (new_pid > MHC_API_VALID_PID_END)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID PID"));
            break;
        }

        /* Check for handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Session should be suspended */
        if (MHC_SESSION_STATE_SUSPENDED != session_info->state)
        {
            return_status = MHC_SESSION_GetReturnStatus(session_info->state);
            MHC_LOG_ERROR(("Session not in suspended state to assign connection Current State: %u", session_info->state));
            break;
        }

        /* Update session PID */
        return_status = MHC_SESSION_SetPid ( session_info, new_pid );

    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ: 888673 */
/******************************************************************************
 *  Function Name : MHC_API_SESSION_SetProperty
 *****************************************************************************/
 /*!
 *  \brief          This interface This interface will set one of the
 *                      properties of session.
 *                  This will set the session properties as per
 *                      MHC_API_SESSION_PROPERTY_TYPE. & related information
 *                      read it from MHC_API_SESSION_PROPERTY_INFO structure.
 *
 *                  Note:
 *                      If MHC_API_SESSION_PROPERTY_TYPE is,
 *                          1. MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION -
 *                              Client wants to change/assign the media connection
 *                              to the given session_handle
 *                          2. MHC_API_SESSION_PROPERTY_APP_PID -
 *                              Client wants to change/assign the application PID
 *                              to the given session_handle
 *                          3. MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG -
 *                              Client wants to Enable/Disable Open filter request
 *                              for the givne session_handle
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[in]      property_type - Property type which client wants to change for
 *                                  given session_handle
 *  \param[in]      property_info - Property information given by the client to
 *                                  set/change session property related to
 *                                  given session_handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter is
 *                                                          invalid.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4. The given session is service-based.
 *
 *  \post           Session's property will be updated..
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SetProperty (
             MHC_API_HANDLE                     session_handle,
            MHC_API_SESSION_PROPERTY_TYPE       property_type,
            MHC_API_SESSION_PROPERTY_INFO *     property_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_SetProperty");

    MHC_LOG_PARAMS(("Session handle: 0x%08X property_type : 0x%X",
                    session_handle,
                    property_type));

    do
    {
        property_info = property_info;

        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for session handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Get session info */
        session_info = MHC_SESSION_GetSessionInfo(
                            session_handle,
                            MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Invalid parameter session_handle: 0x%08X", session_handle));
            break;
        }

        /* Session should be suspended */
        if (MHC_SESSION_STATE_SUSPENDED != session_info->state)
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            MHC_LOG_ERROR(("session is not in suspended state to change the session properties. Current session state is : %u", session_info->state));
            break;
        }

        switch(property_type)
        {
            /* Sets Media Connnection value */
            case MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION:
            {
                if(MHC_API_INVALID_MEDIA_CONNECTION == property_info->media_connection)
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    MHC_LOG_ERROR(("Invalid parameter - hMC=0x%08X", property_info->media_connection));
                    break;
                }
                session_info->info.media_connection = property_info->media_connection;
            }
            break;

            /* Sets Application PID */
            case MHC_API_SESSION_PROPERTY_APP_PID:
            {
                if((0 == property_info->app_pid) &&
                    0 != ((property_info->app_pid) >> 13))
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    MHC_LOG_ERROR(("Invalid parameter app_pid: 0x%08X", property_info->app_pid));
                    break;
                }
                session_info->info.app_pid = property_info->app_pid;
            }
            break;

            /* Enables/Disables open filter property */
            case MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG:
            {
                if(property_info->open_filter_flag)
                 {
                    MHC_SET_FLAG(session_info->info.flags,
                                       (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER);
                 }
                 else
                 {
                    MHC_RESET_FLAG(session_info->info.flags,
                                       (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER);
                 }
            }
            break;

            case MHC_API_SESSION_PROPERTY_OPEN_MAX_FILES:
            {
                /* Assign the max open file value given by client to session */
                session_info->info.max_open_files = property_info->open_max_files;
            }
            break;

            /* Invalid Property */
            default:
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_ERROR(("Invalid property type"));
            break;
        }

    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_SuspendSession
 *****************************************************************************/
 /*!
 *  \brief          The interface to suspend an active/created session.
 *                  This call will remove all the section filter request and
 *                  suspend all its module acquisition in progress. It will
 *                  not delete any module associated with the session.
 *
 *                  This is an asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  No module request is deleted through this call.
 *                  Upon this call all the module acquisitions are suspended.
 *                  This call will not delete the partially collected module
 *                      data. Upon resume, if there is change in the module
 *                      version data, then it would flush the old data
 *                      otherwise continues its previous acquisition.
 *                  It would close all the files associated with the modules.
 *                  Session should be in CREATED state.
 *                  Session must a service-based.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in created state.
 *                  3. The given session is service-based.
 *
 *  \post           The session will be suspended.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SuspendSession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_SuspendSession");

    MHC_LOG_PARAMS(("session_handle: 0x%08X", session_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for session handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
             MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Update session connection */
        return_status = MHC_SESSION_SuspendSession(session_info, false, true);
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_ResumeSession
 *****************************************************************************/
 /*!
 *  \brief          This interface is to resume a suspend session. This call
 *                  will resume all the module requested before. It would
 *                  schedule section filter request for all its module using
 *                  current media connection associated with the session.
 *
 *                  This is an asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  If the current module version and partially collected
 *                      data version of the module does not match then it
 *                      would flush the old data and start the collection
 *                      a fresh, otherwise retains the old data.
 *                  Session should be in SUSPENDED state.
 *                  Session must a service-based.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *                  3. The given session is a service-based.
 *
 *  \post           The session will be resumed to active state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_ResumeSession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_ResumeSession");

    MHC_LOG_PARAMS(("session_handle: 0x%08X", session_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for session handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }
        /* Update session connection */
        return_status = MHC_SESSION_ResumeSession ( session_info );

    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_SESSION_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete all the modules requested on the
 *                  session. Any further data request on the session will be
 *                  ignored.
 *                  This is asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS" event along
 *                  with the status via listener.
 *
 *                  Note:
 *                  This would delete all the modules associated with the session.
 *                  There will no notification about the module deletion to the
 *                      client.
 *                  Module data stored in a memory will be freed by the MHC.
 *                  Module data stored in the files will be closed; it is the
 *                      responsibility of client to delete the files from HDD if
 *                      required.
 *                  File associated with the modules of this session must be
 *                      deleted by the client only after
 *                      "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"
 *                      notification from MHC.
 *                  After this call client should not access any module data
 *                      pointer provided by MHC for the modules associated with
 *                      the session.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *
 *  \post           The given session will be deleted along with the
 *                  associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_DestroySession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS         return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_API_SESSION_DestroySession");

    MHC_LOG_PARAMS(("session_handle: 0x%08X", session_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for session handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        return_status = MHC_SESSION_DestroySession(
                            session_handle,
                            (bool)false,
                            (bool)true);
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/******************************************************************************
 *  Function Name : MHC_SESSION_GetSessionInfo
 *****************************************************************************/
 /*!
 *  \brief          This function returns a pointer to a session structure.
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[in]      session_state - current state/MHC_SESSION_STATE_IDLE.
 *.
 *  \return         MHC_INT_SESSION_INFO - a pointer to a session structure
 *
 *****************************************************************************/
MHC_INT_SESSION_INFO * MHC_SESSION_GetSessionInfo (
                            MHC_API_HANDLE     session_handle,
                            MHC_SESSION_STATE  session_state )
{
    MHC_INT_SESSION_INFO *  return_session_info = NULL;
    uint8_t                 session_index;

    MHC_LOG_FN_ENTRY("MHC_SESSION_GetSessionInfo");

    do
    {
         /* Validate parameter */
         if (MHC_API_INVALID_HANDLE == session_handle)
         {
             MHC_LOG_ERROR(("Invalid parameter session_handle: 0x%08X", session_handle));
             break;
         }

        /* Get the session array index  from handle */
        session_index = MHC_SESSION_GET_ARRAY_INDEX(session_handle);

        /* Check if array index is out of bound */
        if (session_index >= f_mhc_max_session)
        {
            MHC_LOG_ERROR(("Invalid session array index: %u for session handle: 0x%08X",
                           session_index,
                           session_handle));
            break;
        }

        /* Check if handle value matches */
        if (f_int_session_info[session_index].handle != session_handle)
        {
            MHC_LOG_ERROR(("Invalid session array index: %u for session handle: 0x%08X Actual handle is: 0x%08X",
                           session_index,
                           session_handle,
                           f_int_session_info[session_index].handle));
            break;
        }

        /* Check of session state, if valid one is given */
        if ( (session_state != MHC_SESSION_STATE_INVALID) &&
             (f_int_session_info[session_index].state != session_state) )
        {
            MHC_LOG_WARN(("Session state mismatch for session handle: 0x%08X Requested state: %u Actual state: %u",
                          session_handle,
                          session_state,
                          f_int_session_info[session_index].state));
            break;
        }

        /* Everything is OK so copy info and array index */
        return_session_info = &f_int_session_info[session_index];
    } while (false);

    MHC_LOG_FN_EXITP(return_session_info);

    return (return_session_info);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_GetClientInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          This function get the pointer to client internal strucutre
 *                      for given session array index.
 *
 *  \param[in]      session_array_index - Array index, zero based.
 *
 *  \return         Pointer to session info.
 *
 *****************************************************************************/
MHC_INT_CLIENT_INFO * MHC_SESSION_GetClientInfoByIndex (
                            uint8_t session_array_index )
{
    MHC_INT_CLIENT_INFO * return_client_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_SESSION_GetClientInfoByIndex");

    MHC_LOG_PARAMS(("session_array_index: %u", session_array_index));

    do
    {
        /* Check if array index is out of bound */
        if (session_array_index >= f_mhc_max_session)
        {
            MHC_LOG_ERROR(("Invalid session array index: %u", session_array_index));
            break;
        }

        /* Check for session state */
        if ( (f_int_session_info[session_array_index].state ==
                    MHC_SESSION_STATE_INVALID) ||
             (f_int_session_info[session_array_index].state ==
                    MHC_SESSION_STATE_IDLE) )
        {
            MHC_LOG_WARN(("Session state invalid for session_array_index: %u Actual state: %u",
                          session_array_index,
                          f_int_session_info[session_array_index].state));
            break;
        }

        /* Get clint info now */
        return_client_info = MHC_CLIENT_GetClientInfoByIndex(
                                MHC_SESSION_GET_CLIENT_ARRAY_INDEX(
                                    f_int_session_info[session_array_index].handle));
    } while (false);

    MHC_LOG_FN_EXITP(return_client_info);
    return (return_client_info);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_DestroyAllSessions
 *****************************************************************************/
 /*!
 *  \brief          Delete all the sessions belonging to a client which is
 *                  getting destroyed
 *
 *  \param[in]      client_handle - of the client which is getting destroyed
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_DestroyAllSessions (
                      MHC_API_HANDLE    client_handle,
                      bool              notify_client )
{
    MHC_API_STATUS   return_status = MHC_API_STATUS_NOT_OK;
    uint16_t         session_index;
    uint16_t         client_array_index = MHC_CLIENT_GET_ARRAY_INDEX(client_handle);

    MHC_LOG_FN_ENTRY("MHC_SESSION_DestroyAllSessions");

    /* To Avoid PC Lint Warning */
    notify_client = notify_client;

    /* Loop through the session list and purge them */
    for (session_index = 0; session_index < f_mhc_max_session; session_index++)
    {
        if ( MHC_SESSION_GET_CLIENT_ARRAY_INDEX (
                f_int_session_info[session_index].handle) ==
             client_array_index )
        {
            if (MHC_API_INVALID_HANDLE != f_int_session_info[session_index].handle)
            {
                return_status = MHC_SESSION_DestroySession(
                                    f_int_session_info[session_index].handle,
                                    (bool)true,
                                    (bool)false);
                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_WARN(("MHC_SESSION_DestroySession() return not ok for session_handle: 0x%08X return_status: 0x%08X",
                                  f_int_session_info[session_index].handle,
                                  return_status));
                }
            }
        }
    }

    /* Finally ignore what ever error happens */
    return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*lint -e774*/ /* To avoid PC lint warning for extra_data NULL check */
/******************************************************************************
 *  Function Name : MHC_SESSION_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new session for the given
 *                  client handle. It would return session handle on
 *                  successful creation of the session.
 *                  Once the session is created it would be used to request
 *                  required module data. Each session create request must
 *                  provide session information through session_info parameter.
 *                  This is a synchronous call.
 *
 *  \param[out]     session_handle - MHC will return a valid session handle
 *                  on success. This shall be used for further interactions
 *                  related to the client.
 *  \param[in]      session_info - Pointer to a structure containing session
 *                  information through API.
 *  \param[in]      new_session_info - Pointer to the new MHC Internal session
 *                  structure which holds the information of the session to be
 *                  created.
 *  \param[in]      new_session_array_index - session index of new_session_info.
 *  \param[in]      client_handle - handle to client structure.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE,
 *                  MHC_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_CreateSession (
                          MHC_API_HANDLE *          session_handle,
                          const MHC_API_SESSION_INFO *    session_info,
                          MHC_INT_SESSION_INFO *    new_session_info,
                          uint8_t                   new_session_array_index,
                          MHC_API_HANDLE            client_handle )
{
    MHC_API_MODULE_INFO         module_info;
    MHC_API_APPLICATION_INFO    app_info;
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;
    MHC_API_HANDLE              module_handle = MHC_API_INVALID_HANDLE;
    uint16_t                    loop_info;
    uint8_t                     app_info_total = 0u;
    bool                        temp_flag = false;

    MHC_LOG_FN_ENTRY("MHC_SESSION_CreateSession");

    do
    {
        memset(&module_info, 0, sizeof(MHC_API_MODULE_INFO));
        memset(&app_info, 0, sizeof(MHC_API_APPLICATION_INFO));

        /* Copy the session details */
        new_session_info->info = *session_info;

        /* Check & update the app ID, PID & block size from ROOT, if invalid. */
        if ((!MHC_SESSION_IS_APP_ID_AND_PID_SET(new_session_info))
            || (0 == new_session_info->block_size))
        {
            MHC_LOG_INFO(("Invalid params - app_id: %u, app_pid: %u block size:%u",
                          new_session_info->info.app_id,
                          new_session_info->info.app_pid,
                          new_session_info->block_size));

            return_status = MHC_TRIGGER_GetApplicationInfo(client_handle,
                                                           0u,
                                                           &app_info,
                                                           1u,
                                                           &app_info_total,
                                                           false,
                                                           new_session_info->info.media_connection);
            if (app_info_total > 0u)
            {
                if (new_session_info->info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_ID_INVALID)
                {
                    new_session_info->info.app_id = app_info.app_id;
                }
                if (new_session_info->info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID)
                {
                    new_session_info->info.app_pid = app_info.app_pid;
                }
                if (new_session_info->block_size == 0)
                {
                    /* cache block size from root into session */
                    new_session_info->block_size = app_info.app_block_size;
                }
            }
        }

        /* Generate session handle from array index and unique number */
        new_session_info->handle = MHC_SESSION_CREATE_HANDLE(
                                        MHC_CLIENT_GET_ARRAY_INDEX(client_handle),
                                        new_session_array_index,
                                        f_mhc_session_unique_handle);

        /* Increment unique number to next level */
        MHC_GET_NEXT_UNIQUE_HANDLE(f_mhc_session_unique_handle);

        /* update the handle back to caller */
        *session_handle = new_session_info->handle;

        MHC_UPDATE_STATE (new_session_info->state,
            MHC_SESSION_STATE_CREATED,
            MHC_API_HANDLE_TYPE_SESSION,
            new_session_info->handle );

        /* acquire AC on request */
        if (MHC_IS_FLAG_SET(
                new_session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC ))
        {
            module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;
            module_info.size.lsb = 0;
            module_info.size.msb = 0;
            module_info.total_timeout_in_ms = MHC_API_DEFAULT_AC_TIMEOUT;
            module_info.section_timeout_in_ms = 0;
            module_info.module_id = 0;

            for (loop_info = 0; loop_info < new_session_info->info.extra_data_count;
                 loop_info++)
            {
                /* CQ 795499 */
                /* NULL check is added to avoid crash while extra_data_count given but
                extra_data info not present.THIS SHOULD NOT HAPPEN because this is
                Improper usage of MHC API by Client */
                if(NULL == &(new_session_info->info.extra_data[loop_info]))
                {
                    MHC_LOG_FATAL(("&new_session_info->info.extra_data[loop_info] is NULL loop_info: 0x%08X", loop_info));
                    temp_flag = true;
                    break;
                }
                switch(new_session_info->info.extra_data[loop_info].data_type)
                {
                    case MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT:
                        if(0 != new_session_info->info.extra_data[loop_info].data)
                        {
				#ifdef ENABLE_LP64_SUPPORT
                                module_info.total_timeout_in_ms =
                                (uintptr_t)new_session_info->info.extra_data[loop_info].data;
                                #else
                            	module_info.total_timeout_in_ms =
                                (uint32_t)new_session_info->info.extra_data[loop_info].data;
				#endif
                        }
                    break;
                    case MHC_API_SESSION_DATA_TYPE_APP_BLOCK_SIZE:
                        if (new_session_info->block_size == 0)
                        {            
                           new_session_info->block_size = (uint16_t) *((uint32_t *)new_session_info->info.extra_data[loop_info].data);
                        }
                    break;

                    default : break;
                }
            }
                 
            module_info.block_size = new_session_info->block_size;
            if(true == temp_flag)
            {
                MHC_LOG_FATAL(("SUSPICIOUS!!! Improper usage of MHC API by Client"));
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                break;
            }

            return_status = MHC_MODULE_OpenModule(
                                 *session_handle,
                                 &module_handle,
                                 &module_info,
                                 MHC_MODULE_FLAG_INTERNAL,
                                 MHC_MODULE_INVALID_AC_VERSION);

            /* Assign AC handle on success */
            if (MHC_API_STATUS_OK != return_status)
            {
                new_session_info->appln_container_handle = MHC_API_INVALID_HANDLE;
            }
            else
            {
                new_session_info->appln_container_handle = module_handle;
            }
        }

        if (!MHC_SESSION_IS_APP_ID_AND_PID_SET(new_session_info))
        {
            /* Suspend the session first */
            MHC_RESET_FLAG(f_int_session_info[new_session_array_index].flag, MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
            MHC_RESET_FLAG(f_int_session_info[new_session_array_index].flag, MHC_SESSION_FLAG_SUSPEND_XCON_INVALID);
            MHC_RESET_FLAG(f_int_session_info[new_session_array_index].flag, MHC_SESSION_FLAG_SUSPEND_XCONN_LOST);
            MHC_SET_FLAG(f_int_session_info[new_session_array_index].flag, MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID);

            return_status = MHC_SESSION_SuspendSession(
                                &f_int_session_info[new_session_array_index],
                                true,
                                false);
            if ((MHC_API_STATUS_OK != return_status )&&
                (MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE != return_status) &&
                (MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS != return_status) &&
                (MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS != return_status) )
            {
                MHC_LOG_ERROR(("Failed to suspend session handle: 0x%08X status:0x%08X",
                               f_int_session_info[new_session_array_index].handle,
                               return_status));
                break;
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}
/*lint +e774*/

/*lint -e774*/ /* To avoid PC lint warning for extra_data NULL check */
/******************************************************************************
 *  Function Name : MHC_SESSION_CreateSessionEx
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new session for the given
 *                  client handle. It would return session handle on
 *                  successful creation of the session.
 *                  Once the session is created, it would be used to request
 *                  all modules. Each session creation request must
 *                  provide session information through session_info parameter.
 *                  This is a synchronous call.
 *
 *  \param[out]     session_handle - MHC will return a valid session handle
 *                  on success. This shall be used for further interactions
 *                  related to the client.
 *  \param[in]      session_info - Pointer to a structure containing session
 *                  information through API.
 *  \param[in]      new_session_info - Pointer to the new MHC Internal session
 *                  structure which holds the information of the session to be
 *                  created.
 *  \param[in]      new_session_array_index - session index of new_session_info.
 *  \param[in]      client_handle - handle to client structure.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE,
 *                  MHC_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_CreateSessionEx (
                          MHC_API_HANDLE *          session_handle,
                          const MHC_API_SESSION_INFO *    session_info,
                          MHC_INT_SESSION_INFO *    new_session_info,
                          uint8_t                   new_session_array_index,
                          MHC_API_HANDLE            client_handle )

{
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_SESSION_CreateSessionEx");


    do
    {
        /* Copy the session details */
        new_session_info->info = *session_info;

        /* Generate session handle from array index and unique number */
        new_session_info->handle = MHC_SESSION_CREATE_HANDLE(
                                        MHC_CLIENT_GET_ARRAY_INDEX(client_handle),
                                        new_session_array_index,
                                        f_mhc_session_unique_handle);

        /* Increment unique number to next level */
        MHC_GET_NEXT_UNIQUE_HANDLE(f_mhc_session_unique_handle);

        /* update the handle back to caller */
        *session_handle = new_session_info->handle;

        MHC_UPDATE_STATE (new_session_info->state,
            MHC_SESSION_STATE_CREATED,
            MHC_API_HANDLE_TYPE_SESSION,
            new_session_info->handle );

        return_status = MHC_MODULE_OpenAllModules(*session_handle);

   }while(FALSE);

    MHC_LOG_FN_EXITX(return_status);


    return (return_status);

}
/*lint +e774*/

/******************************************************************************
 *  Function Name : MHC_SESSION_AssignConnection
 *****************************************************************************/
 /*!
 *  \brief          This updates the media connection associated with session.
 *
 *  \param[in]      session_info - Pointer to Internal session structure
 *                  which holds the information of the session to be
 *                  updated.
 *  \param[in]      media_connection - new media_connection to assign for the
 *                  session_info
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_AssignConnection (
                      MHC_INT_SESSION_INFO *    session_info,
                      MHC_API_MEDIA_CONNECTION  media_connection )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    /* Change media connection */
    session_info->info.media_connection = media_connection;

    return_status = MHC_API_STATUS_OK;

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_SetPid
 *****************************************************************************/
 /*!
 *  \brief          This updates the PID associated with session.
 *
 *  \param[in]      session_info - Pointer to Internal session structure
 *                  which holds the information of the session to be
 *                  updated.
 *  \param[in]      new_pid - new PID to assign for the session_info
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_SetPid (
                      MHC_INT_SESSION_INFO *    session_info,
                      uint16_t                  new_pid )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    /* Update PID of session */
    session_info->info.app_pid = new_pid;

    return_status = MHC_API_STATUS_OK;

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_HandleApplicationIDAndPidUpdated
 *****************************************************************************/
 /*!
 *  \brief          Handles appID or app PID changes. It does
 *                      1. Check if session flags are set to invalid app ID or PID.
 *                      2. Restarts those session where app ID or app PID is
 *                          changed.
 *
 *  \param[in]      client_handle - Client handle, if given as invalid then
 *                      suspends all session which matches with MC.
 *  \param[in]      media_connection - MC
 *  \param[in]      new_app_id - New app ID.
 *  \param[in]      new_app_pid - New app PID.
 *  \param[in]      app_block_size - Application block size.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_HandleApplicationIDAndPidUpdated(
                      MHC_API_HANDLE            client_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection,
                      uint8_t                   new_app_id,
                      uint16_t                  new_app_pid,
                      uint16_t                  app_block_size)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_API_HANDLE          appln_container_handle;
    MHC_INT_MODULE_INFO *   module_info = NULL;
    uint16_t                client_array_index = MHC_CLIENT_GET_ARRAY_INDEX(client_handle);
    uint8_t                 loop_index;
    bool                    restart_session;

    MHC_LOG_FN_ENTRY("MHC_SESSION_HandleApplicationIDAndPidUpdated");

    /* Check for session is required based on xconnection & mc */
    for(loop_index = 0; loop_index < f_mhc_max_session; loop_index++)
    {
        /* if the session belongs to this client.... */
        if ( ((MHC_API_INVALID_HANDLE == client_handle) ||
              (MHC_SESSION_GET_CLIENT_ARRAY_INDEX(f_int_session_info[loop_index].handle) == client_array_index)) &&
              (f_int_session_info[loop_index].info.media_connection == media_connection) )
        {
            restart_session = false;
            if ( (f_int_session_info[loop_index].info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_ID_INVALID) &&
                 (f_int_session_info[loop_index].info.app_id != new_app_id) )
            {
                f_int_session_info[loop_index].info.app_id = new_app_id;
                restart_session = true;
            }
            if ( (f_int_session_info[loop_index].info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID) &&
                 (f_int_session_info[loop_index].info.app_pid != new_app_pid) )
            {
                f_int_session_info[loop_index].info.app_pid = new_app_pid;
                restart_session = true;
            }

            if (restart_session)
            {
                /* reset the flag since PID & App ID available now for the session */
                MHC_RESET_FLAG(f_int_session_info[loop_index].flag, MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID);

                /* Update application block size */
                f_int_session_info[loop_index].block_size = app_block_size;

                /* Re-request the acquiring modules of the session */
                return_status = MHC_MODULE_ReRequestAllModules(&f_int_session_info[loop_index]);
                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_FATAL(("Failed to re-request session handle: 0x%08X status:0x%08X",
                                   f_int_session_info[loop_index].handle,
                                   return_status));
                    break;
                }
                appln_container_handle = f_int_session_info[loop_index].appln_container_handle;

                /* Validate module handle */
                module_info = MHC_MODULE_GetModuleInfo(appln_container_handle);
                if (module_info == NULL)
                {
                    MHC_LOG_ERROR(("MHC_MODULE_GetModuleInfo() for module_handle: 0x%08X", appln_container_handle));
                    break;
                }

                MHC_LOG_INFO(("module_handle: 0x%08X", appln_container_handle));
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_SuspendSession
 *****************************************************************************/
 /*!
 *  \brief          The interface to suspend an active/created session. This
 *                  call will remove all the section filter request and suspend
 *                  all its module request in progress. It will not cancel any
 *                  module acquire request associated with the session.
 *                  This is an asynchronous call that would inform client
 *                  about the status via listener.
 *
 *  \param[in]      session_info - Pointer to Internal session structure which
 *                  needs to be suspended
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_SuspendSession (
                      MHC_INT_SESSION_INFO * session_info,
                      bool                   is_sync,
                      bool		     notify_client)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_SESSION_SUSPEND_SESSION  event_payload;

    MHC_LOG_FN_ENTRY("MHC_SESSION_SuspendSession");

    do
    {
        switch(session_info->state)
        {
            case MHC_SESSION_STATE_CREATED:
                 MHC_UPDATE_STATE(session_info->state,
                                  MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS,
                                  MHC_API_HANDLE_TYPE_SESSION,
                                  session_info->handle);
                 break;
            case MHC_SESSION_STATE_RESUME_REQUEST_IN_PROGRESS:
                 MHC_UPDATE_STATE(session_info->state,
                                  MHC_SESSION_STATE_SUSPEND_ON_RESUME,
                                  MHC_API_HANDLE_TYPE_SESSION,
                                  session_info->handle );
                 break;
            case MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS:
            case MHC_SESSION_STATE_SUSPENDED:
                 break;

            case MHC_SESSION_STATE_DESTROY_REQUEST_IN_PROGRESS:
                MHC_LOG_WARN(("Session 0x%08X destroy requested by client during suspension", session_info->handle));
                break;
            default:
                 return_status = MHC_API_STATUS_NOT_OK;
                 break;
        }

        if (MHC_API_STATUS_OK != return_status)
        {
            return_status = MHC_SESSION_GetReturnStatus(session_info->state);
            MHC_LOG_ERROR(("Session 0x%08X not in created/suspend_on_resume state to suspend the session Current state :%u",
                           session_info->handle,
                           session_info->state));
            break;
         }

        event_payload.session_info = session_info;
        event_payload.notify_client  = notify_client;

        if (true == is_sync)
        {
            return_status = MHC_SESSION_ActionSuspendSession(&event_payload);
        }
        else
        {
            return_status = MHC_PostEventToMHC(
                                    MHC_INT_EV_SESSION_SUSPEND_SESSION,
                                    (void *)&event_payload,
                                    sizeof(event_payload));
        }
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Session suspend failed"));
            break;
        }
    }while(false);
    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_SuspendSessionsForClientAndMC
 *****************************************************************************/
 /*!
 *  \brief          Suspends all the session on given mc.
 *
 *  \param[in]      client_handle - Client handle, if given as invalid then
 *                      suspends all session which matches with MC.
 *  \param[in]      media_connection - MC
 *  \param[in]      suspend_reason - Reason for suspend.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_SuspendSessionsForClientAndMC (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection,
                      uint32_t                  suspend_reason )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    uint16_t                client_array_index = MHC_CLIENT_GET_ARRAY_INDEX(client_handle);
    uint8_t                 loop_index;

    MHC_LOG_FN_ENTRY("MHC_SESSION_SuspendSessionsForClientAndMC");

    MHC_LOG_PARAMS(("client_handle 0x%08X hMC=0x%08X suspend_reason: %u",
                    client_handle,
                    media_connection,
                    suspend_reason));

    do
    {
        /* Check for session suspension is required based on xconnection state */
        for(loop_index = 0; loop_index < f_mhc_max_session; loop_index++)
        {
            if ( ((MHC_API_INVALID_HANDLE == client_handle) ||
                  (MHC_SESSION_GET_CLIENT_ARRAY_INDEX(f_int_session_info[loop_index].handle) == client_array_index)) &&
                  (f_int_session_info[loop_index].info.media_connection == media_connection) )
            {
                /* Reset the flag before Suspend the session */
                MHC_RESET_FLAG(f_int_session_info[loop_index].flag, MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
                MHC_RESET_FLAG(f_int_session_info[loop_index].flag, MHC_SESSION_FLAG_SUSPEND_XCON_INVALID);
                MHC_RESET_FLAG(f_int_session_info[loop_index].flag, MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID);
                MHC_RESET_FLAG(f_int_session_info[loop_index].flag, MHC_SESSION_FLAG_SUSPEND_XCONN_LOST);

                MHC_SET_FLAG(f_int_session_info[loop_index].flag, suspend_reason);

                return_status = MHC_SESSION_SuspendSession(
                                    &f_int_session_info[loop_index],
                                    true,
                                    false);
                if ((MHC_API_STATUS_OK != return_status )&&
                    (MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE != return_status) &&
                    (MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS != return_status) &&
                    (MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS != return_status) )
                {
                    MHC_LOG_FATAL(("Failed to suspend session handle: 0x%08X status:0x%08X",
                                   f_int_session_info[loop_index].handle,
                                   return_status));
                    break;
                }

                /*
                 * session suspend activity is not applicable, if the session
                 * is not in valid states. So, we can ignore the relevant error codes
                 */
                if ((MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE == return_status) ||
                    (MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS == return_status) ||
                    (MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS == return_status) )
                {
                    return_status = MHC_API_STATUS_OK;
                }
            }
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_ResumeSession
 *****************************************************************************/
 /*!
 *  \brief          This interface is to resume a suspend session. This call
 *                  will resume all the module requested before. It would
 *                  schedule section filter request for all its module using
 *                  current media connection associated with the session.
 *                  This is an asynchronous call that would inform client
 *                  about the status via listener.
 *
 *  \param[in]      session_info - Pointer to Internal session structure which
 *                  needs to be resumed
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_ResumeSession (
                      MHC_INT_SESSION_INFO *    session_info )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_SESSION_RESUME_SESSION event_payload;

    MHC_LOG_FN_ENTRY("MHC_SESSION_ResumeSession");

    /* Check if invalid app ID or PID flag is set */
    if (session_info->flag & MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID)
    {
        return_status = MHC_API_STATUS_APP_ID_OR_PID_INVALID;
    }
    else if (MHC_SESSION_STATE_SUSPENDED == session_info->state)
    {
        /* First update the state to suspend */
        MHC_UPDATE_STATE (session_info->state,
            MHC_SESSION_STATE_RESUME_REQUEST_IN_PROGRESS,
            MHC_API_HANDLE_TYPE_SESSION,
            session_info->handle );

        event_payload.session_info = session_info;
        return_status = MHC_PostEventToMHC(
                            MHC_INT_EV_SESSION_RESUME_SESSION,
                            (void *)&event_payload,
                            sizeof(event_payload));
    }
    else
    {
        return_status = MHC_SESSION_GetReturnStatus(session_info->state);
    }
    MHC_LOG_FN_EXITX(return_status);

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete all the modules requested on the
 *                  session. Any further data request on the session will be
 *                  ignored.
 *                  This is asynchronous call that would inform client about
 *                  the status via listener.
 *
 *                  Note: After this call, client is expected not to access
 *                  any data pointer associated with the modules of this
 *                  session.
 *
 *  \param[in]      session_info - Pointer to Internal session structure which
 *                  needs to be destroyed
 *  \param[in]      session_state - DESTROY_REQUEST/PURGING_IN_PROGRESS
 *  \param[in]      is_sync - Synchronous or event post.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_DestroySession (
                          MHC_API_HANDLE    session_handle,
                          bool              is_sync,
                          bool              notify_client)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_SESSION_DESTROY_SESSION  event_payload;
    MHC_INT_SESSION_INFO *          session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_SESSION_DestroySession");

    do
    {
        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                   MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Invalid session state */
        if(MHC_SESSION_STATE_INVALID == session_info->state)
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            MHC_LOG_ERROR(("SESSION IN INVALID STATE"));
            break;
        }

        /* Destroy request is already in progress */
        if(MHC_SESSION_STATE_DESTROY_REQUEST_IN_PROGRESS == session_info->state)
        {
            return_status = MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS;
            MHC_LOG_ERROR(("SESSION DESTROY REQUEST IN PROGRESS"));
            break;
        }

        /* First update the state to destroy request */
        MHC_UPDATE_STATE (session_info->state,
                          MHC_SESSION_STATE_DESTROY_REQUEST_IN_PROGRESS,
                          MHC_API_HANDLE_TYPE_SESSION,
                          session_info->handle );

        event_payload.session_handle = session_info->handle;
        event_payload.notify_client = notify_client;

        if (true == is_sync)
        {
            return_status = MHC_SESSION_ActionDestroySession(&event_payload);
        }
        else
        {
            return_status = MHC_PostEventToMHC(
                                MHC_INT_EV_SESSION_DESTROY_SESSION,
                                (void *)&event_payload,
                                sizeof(event_payload));
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_GetReturnStatus
 *****************************************************************************/
 /*!
 *  \brief          Returns the MHC_API_STATUS based on internal session state
 *
 *  \param[in]      session_state - current session state
 *
 *  \return         MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_GetReturnStatus(
                            MHC_SESSION_STATE session_state)
{
    MHC_API_STATUS return_status;

    switch(session_state)
    {
        case MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS:
            return_status = MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS;
            break;

        case MHC_SESSION_STATE_SUSPENDED:
            return_status = MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE;
            break;

        case MHC_SESSION_STATE_RESUME_REQUEST_IN_PROGRESS:
            return_status = MHC_API_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS;
            break;

        case MHC_SESSION_STATE_DESTROY_REQUEST_IN_PROGRESS:
            return_status = MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS;
            break;

        default:
            return_status = MHC_API_STATUS_INVALID_STATE;
            break;
    }

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_ActionHandler
 *****************************************************************************/
 /*!
 *  \brief          Action handler for session related events.
 *
 *  \param[in]      event - event value.
 *  \param[in]      * event_payload - event payload.
 *
 *  \return         Returns the status of the operation.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_ActionHandler (
                    uint32_t    event,
                    const void *event_payload,
                    uint32_t    payload_size )
{
    MHC_API_STATUS   return_status = MHC_API_STATUS_NOT_OK;

    /* To Avoid PC Lint Warning */
    payload_size = payload_size;

    switch(event)
    {
        case MHC_INT_EV_SESSION_SUSPEND_SESSION:
        {
            return_status =
                 MHC_SESSION_ActionSuspendSession(
                    (MHC_PL_SESSION_SUSPEND_SESSION*) event_payload);
        }
        break;

        case MHC_INT_EV_SESSION_RESUME_SESSION:
        {
            return_status =
                 MHC_SESSION_ActionResumeSession(
                    (MHC_PL_SESSION_RESUME_SESSION*) event_payload);

        }
        break;
        case MHC_INT_EV_SESSION_DESTROY_SESSION:
        {
             return_status =
                 MHC_SESSION_ActionDestroySession(
                    (MHC_PL_SESSION_DESTROY_SESSION*) event_payload);

        }
        break;
        case MHC_INT_EV_SESSION_MEDIA_CONN_CHANGED:
        {
            return_status =
                MHC_TRIGGER_MediaConnectionUpdate(
                       (MHC_PL_SESSION_MEDIA_CONN_CHANGED*)event_payload);
        }
        break;

        case MHC_INT_EV_SESSION_SFM_DESTROY_SUCCESS:
        {
            return_status =
                    MHC_SFM_SessionDestroyedSuccess(
                           (MHC_PL_SESSION_SFM_DESTROYED*)event_payload);
        }
        break;

        default:
            MHCP_Assert(
                "MHC_SESSION_ActionHandler() -->Unexpected event [0x%X]",
                event);
            break;
    }

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_ActionSuspendSession
 *****************************************************************************/
 /*!
 *  \brief          Suspends all the modules belonging to session and then
 *                  suspend the session itself
 *
 *  \param[in]      payload - Payload containing session information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_ActionSuspendSession(
                        const MHC_PL_SESSION_SUSPEND_SESSION * payload )
{
    MHC_API_STATUS return_status  = MHC_API_STATUS_OK;
    MHC_API_STATUS suspend_status = MHC_API_STATUS_OK;
    MHC_API_EVENT  notify_event;
    /*
     * flag to control unnecessary notification for internal request
     * where really session is already in suspended state and no action takes place
     */
    bool           b_session_really_suspended = false;

    MHC_LOG_FN_ENTRY("MHC_SESSION_ActionSuspendSession");

    if(payload->session_info->state == MHC_SESSION_STATE_SUSPENDED)
    {
        notify_event = MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS;
        suspend_status = MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE;
    }
    else /* suspend the session */
    {
        if(MHC_IS_FLAG_SET(payload->session_info->info.flags,
                                       MHC_API_SESSION_FLAG_OPEN_FILTER_ALL_AND_SECTIONS_PASS_THROUGH_TO_CLIENT))
        {
            return_status = MHC_MODULE_SuspendModuleRequest(payload->session_info);
        }
        else
        {
            return_status = MHC_MODULE_SuspendAllModules (payload->session_info->handle);
        }
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_UPDATE_STATE(
                payload->session_info->state,
                MHC_SESSION_STATE_SUSPENDED,
                MHC_API_HANDLE_TYPE_SESSION,
                payload->session_info->handle );
            b_session_really_suspended = true;
        }
        else
        {
            MHC_LOG_ERROR(("Failed to suspend the modules for the given session"));
        }

        /* suspend reason mapping really required if suspend happens */
        if (MHC_IS_FLAG_SET(payload->session_info->flag,
                                       MHC_SESSION_FLAG_SUSPEND_XCON_INVALID))
        {
            notify_event = MHC_API_EVENT_SESSION_SUSPENDED;
            suspend_status = MHC_API_STATUS_MEDIA_CONNECTION_INVALID;
        }
        else if(MHC_IS_FLAG_SET(payload->session_info->flag,
                                       MHC_SESSION_FLAG_SUSPEND_XCONN_LOST))
        {
            notify_event = MHC_API_EVENT_SESSION_SUSPENDED;
            suspend_status = MHC_API_STATUS_MEDIA_CONNECTION_LOST;
        }
        else if(MHC_IS_FLAG_SET(payload->session_info->flag,
                                        MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND) )
        {
            notify_event = MHC_API_EVENT_SESSION_SUSPENDED;
            suspend_status = MHC_API_STATUS_APPLICATION_NOT_FOUND;
        }
        else if(MHC_IS_FLAG_SET(payload->session_info->flag,
                                        MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID) )
        {
            notify_event = MHC_API_EVENT_SESSION_SUSPENDED;
            suspend_status = MHC_API_STATUS_APP_ID_OR_PID_INVALID;
        }
        else /* reason might be user request! */
        {
            notify_event = MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS;
            suspend_status = MHC_API_STATUS_OK;
        }
    }

    /*
     * 1. For internal suspend request
     *         a. don't notify,if really no suspend happens
     *         b. notify, if suspend happens really
     * 2. For external suspend request notify always
     */
    if ((true == payload->notify_client)|| (true == b_session_really_suspended))
    {
        MHC_LOG_INFO(("suspended the modules for the given session handle: 0x%08X suspend_status: 0x%08X",
                      payload->session_info->handle,
                      suspend_status));

        MHC_CLIENT_NotifyListener (
                            MHC_API_HANDLE_TYPE_SESSION,
                            payload->session_info->handle,
                            notify_event,
                            (MHC_API_TAG) suspend_status);
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}
/******************************************************************************
 *  Function Name : MHC_SESSION_ActionResumeSession
 *****************************************************************************/
 /*!
 *  \brief          Resumes all the modules belonging to the session and then
 *                  resume the session itself
 *
 *  \param[in]      payload - Payload containing session information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_ActionResumeSession(
                        const MHC_PL_SESSION_RESUME_SESSION * payload )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    MHC_INT_SESSION_INFO* session_info  = NULL;
    MHC_PL_REQUEST_ALL_MODULES request_modules = {0};
    bool                  mc_valid;

    MHC_LOG_FN_ENTRY("MHC_SESSION_ActionResumeSession");

    session_info = payload->session_info;

    /* Check if media connection information is valid before resume */
    mc_valid = MHCP_IsMediaConnectionValid(session_info->info.media_connection);
    if (true == mc_valid)
    {
        /* reset all the suspend reasons first, while resuming the session */
        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_XCON_INVALID);
        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_XCONN_LOST);
        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID);

        /* update session state before resuming module acquisition */
        MHC_UPDATE_STATE (payload->session_info->state,
            MHC_SESSION_STATE_CREATED,
            MHC_API_HANDLE_TYPE_SESSION,
            session_info->handle );

        /* Resume all the modules of the session */
        if(MHC_IS_FLAG_SET(payload->session_info->info.flags,
                                       MHC_API_SESSION_FLAG_OPEN_FILTER_ALL_AND_SECTIONS_PASS_THROUGH_TO_CLIENT))
        {
            request_modules.session_handle = session_info->handle;
            return_status = MHC_MODULE_ActionOpenAllModules(&request_modules);
        }
        else
        {
            return_status = MHC_MODULE_ResumeAllModules (session_info->handle);
        }

        if (MHC_API_STATUS_OK != return_status)
        {
            /* Update session state back to suspended */
                    MHC_UPDATE_STATE(payload->session_info->state,
                                     MHC_SESSION_STATE_SUSPENDED,
                                     MHC_API_HANDLE_TYPE_SESSION,
                                     session_info->handle);
            MHC_LOG_ERROR(("Failed to resume the modules for the given session"));
        }
    }
    else
    {
        /* Update session state back to suspended */
        MHC_UPDATE_STATE(payload->session_info->state,
                         MHC_SESSION_STATE_SUSPENDED,
                         MHC_API_HANDLE_TYPE_SESSION,
                         session_info->handle);

        MHC_LOG_ERROR(("hMC=0x%08X for resuming the session [0x%08X] is invalid",
                       session_info->info.media_connection,
                       session_info->handle));
        return_status = MHC_API_STATUS_NOT_OK;
    }

    MHC_CLIENT_NotifyListener (
            MHC_API_HANDLE_TYPE_SESSION,
            session_info->handle,
            MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS,
            (MHC_API_TAG) return_status);

    MHC_LOG_FN_EXITX(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_ActionDestroySession
 *****************************************************************************/
 /*!
 *  \brief          Deatroy the session
 *
 *  \param[in]      payload - Payload containing session handle
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_ActionDestroySession(
                        const MHC_PL_SESSION_DESTROY_SESSION * payload )
{

    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_CLIENT_INFO *   client_info = NULL;
    uint16_t                session_array_index;
    MHC_API_HANDLE          temp_session_handle;

    MHC_LOG_FN_ENTRY("MHC_SESSION_ActionDestroySession");

    do
    {
        if (NULL == payload)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Null payload"));
            break;
        }

        /* Store the handle to notify after resetting the seession*/
        temp_session_handle = payload->session_handle;

        /* Get notification details before session is reseted */
        if (payload->notify_client)
        {
            client_info = MHC_SESSION_GetClientInfoByIndex(
                                MHC_SESSION_GET_ARRAY_INDEX(temp_session_handle));
            if (NULL == client_info)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                MHC_LOG_ERROR(("Failed to get client info for session handle: 0x%08X", temp_session_handle));
                break;
            }
        }

        /* Delete all the modules of the session before destroying the session  */
        return_status = MHC_MODULE_DeleteAllModules(
                                payload->session_handle,
                                (bool)true,
                                (bool)false);

        if (MHC_API_STATUS_OK != return_status )
        {
            MHC_LOG_ERROR(("Failed to purge the modules for the given session_handle:0x%08X", payload->session_handle));
            break;
        }

        /* Free the notification node allocated for monitoring
        the module by AC, if allocated */
        (void) MHC_MODULE_FreeModuleNotifySlot(
                                        payload->session_handle,
                                        NULL,
                                        true);

        session_array_index =
                    MHC_SESSION_GET_ARRAY_INDEX(payload->session_handle);
        return_status = MHC_SESSION_ResetSession(session_array_index);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Failed to reset session:session_handle: 0x%08X array_index: %u",
                           payload->session_handle,session_array_index));
            break;
        }

        if (payload->notify_client)
        {
            MHC_CLIENT_NotifyListenerEx(
                    client_info,
                    MHC_API_HANDLE_TYPE_SESSION,
                    temp_session_handle,
                    MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS,
                    (MHC_API_TAG)return_status);
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_ResetSession
 *****************************************************************************/
 /*!
 *  \brief          Resets the given session information.
 *
 *
 *  \param[in]      session_array_index - Array index.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SESSION_ResetSession(
                        uint16_t session_array_index)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_SESSION_ResetSession");

    if (f_mhc_max_session > session_array_index)
    {
        memset(
            &f_int_session_info[session_array_index],
            0,
            sizeof(MHC_INT_SESSION_INFO) );

        f_int_session_info[session_array_index].state =
            MHC_SESSION_STATE_IDLE;
        f_int_session_info[session_array_index].handle =
            MHC_API_INVALID_HANDLE;
        f_int_session_info[session_array_index].appln_container_handle =
            MHC_API_INVALID_HANDLE;

        return_status = MHC_API_STATUS_OK;
    }
    else
    {
        MHC_LOG_WARN(("Invalid session array index : %u", session_array_index));
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_GetSessionInfoFromModuleHandle
 *****************************************************************************/
 /*!
 *  \brief          Return session info for a given module handle.
 *
 *  \param[in]      module_handle -is the module handle
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *****************************************************************************/
MHC_INT_SESSION_INFO * MHC_SESSION_GetSessionInfoFromModuleHandle (
                                MHC_API_HANDLE module_handle)
{
    MHC_INT_SESSION_INFO * return_session_info = NULL;
    MHC_INT_MODULE_INFO *  module_info = NULL;
    uint16_t               session_array_index;

    MHC_LOG_FN_ENTRY("MHC_SESSION_GetSessionInfoFromModuleHandle");

    do
    {
        /* Validate module handle */
        module_info = MHC_MODULE_GetModuleInfo( module_handle );
        if (module_info == NULL)
        {
            MHC_LOG_ERROR(("MHC_MODULE_GetModuleInfo() failed for module_handle: 0x%08X", module_handle));
            break;
        }

        /* Get session array index */
        session_array_index =
                        MHC_MODULE_GET_SESSION_ARRAY_INDEX(module_handle);

        /* Validate session array index */
        if (session_array_index >= f_mhc_max_session)
        {
            MHC_LOG_ERROR(("Invalid session array index for module_handle: 0x%08X", module_handle));
            break;
        }

        /* Validate session state */
        if (f_int_session_info[session_array_index].state == MHC_SESSION_STATE_IDLE)
        {
            MHC_LOG_ERROR(("Invalid session state for module_handle: 0x%08X", module_handle));
            break;
        }

        /* Assign session info pointer and update status */
        return_session_info = &f_int_session_info[session_array_index];
    } while (false);

    MHC_LOG_FN_EXITP(return_session_info);
    return (return_session_info);
}

/******************************************************************************
 *  Function Name : MHC_SESSION_GetAppContainerModuleInfo
 *****************************************************************************/
 /*!
 *  \brief          This function gets module info of appl container.
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[out]     module_info - AC module info, this is valid only if return
 *                      status is MHC_API_STATUS_OK.
 *.
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SESSION_GetAppContainerModuleInfo (
                            MHC_API_HANDLE          session_handle,
                            MHC_INT_MODULE_INFO **  module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_SESSION_GetAppContainerModuleInfo");

    MHC_LOG_PARAMS(("Session handle: 0x%08X", session_handle));

    do
    {
        if (NULL == module_info)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
             MHC_LOG_ERROR(("Invalid parameter module_info NULL"));
             break;
        }

        /* Reset out params */
        *module_info = NULL;

        /* Get session info */
        session_info = MHC_SESSION_GetSessionInfo(
                            session_handle,
                            MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Invalid parameter session_handle NULL"));
            break;
        }

        /* Get module info */
        *module_info = MHC_MODULE_GetModuleInfo(
                            session_info->appln_container_handle );
        if (NULL == *module_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Failed to get AC module info"));
            break;
        }

        /* Check if application container is not found ie., timed out. */
        if((*module_info)->module_storage_ptr == NULL )
            {
                return_status = MHC_API_STATUS_AC_NOT_ACQUIRED;
                MHC_LOG_ERROR(("Application container is not acquired for Session 0x%08X", session_info->handle));
                break;
            }

        /* All is well */
        return_status = MHC_API_STATUS_OK;
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

