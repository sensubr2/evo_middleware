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
*  Task/Module Name    : MHC Client file
*  File Name           : mhc_client.c
*  Author              : Deepa M
*  Originated          : 18/12/2008
*
*  Description         : All client interfaces are defined here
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
#include "systemitc_common.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_utils.h"
#include "mhc_free_list.h"


/* MHC Internal buffer to hold all client info */
static MHC_INT_CLIENT_INFO *    f_int_client_info;
static MHC_FREE_LIST            f_notification_free_list = { NULL, 0 };
static uint16_t                 f_mhc_max_client;

/* Static functions of the client */
static MHC_API_STATUS MHC_CLIENT_CreateClient (
                            MHC_API_CLIENT_INFO * client_info,
                            MHC_API_HANDLE *      client_handle );

static MHC_API_STATUS MHC_CLIENT_DestroyClient (
                            MHC_API_HANDLE  client_handle,
                            bool            is_synch,
                            bool            notify_client );

static MHC_API_STATUS MHC_CLIENT_ActionDestroyAllClient(void);

static MHC_API_STATUS MHC_CLIENT_ActionDestroyClient(
                            MHC_PL_CLIENT_DESTROY_CLIENT * payload );

static MHC_API_STATUS MHC_CLIENT_ExtractSubContainerHeader (
                            uint8_t *                   section,
                            uint16_t *                  bits_processed,
                            MHC_SUBCONTAINER_HEADER *   subcontainer_header );

static MHC_API_STATUS MHC_CLIENT_ResetClient (uint16_t client_array_index);

/*****************************************************************************
 *  Function Name : MHC_CLIENT_MaxClientSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief          Sets and Allocates the memory for max client .
 *
 *  \param[in]      max_client - value read from config file
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK
 *
 *  \pre            config file has read the value
 *
 *  \post           mhc intiliazes maximum module
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_MaxClientSetAndAllocate (uint8_t max_client)
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_OK;
    uint8_t             index_element;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_MaxClientSetAndAllocate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("max_client: %d", max_client));

    return_status = MHC_MEM_POOL_AllocateMemory(
                        max_client * sizeof(MHC_INT_CLIENT_INFO),
                        (void **)&f_int_client_info);

    if (MHC_API_STATUS_OK != return_status)
    {
        /* Reset the global value to default. */
        f_mhc_max_client = 0;
        f_int_client_info = NULL;
        return_status = MHC_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(MHC_TRACE_INFO,("allocation for client array failed NULL"));
    }
    else
    {
        /* Set the max client value */
        f_mhc_max_client = max_client;

        for( index_element = 0;
             index_element < max_client;
             index_element++)
        {
            MHC_CLIENT_ResetClient(index_element);
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ClientNotificationMaxSetAndAllocate
 *****************************************************************************/
 /*!
 *  \brief        : It does:
 *                      1. Allocates memory and locks based on max value.
 *                      2. Builds the free list with this locked memory.
 *                  The memory locked by this function is never unlocked or
 *                  freed.
 *
 *  \param[in]    : max_notification - Max notification slot to be supported.
 *                      This value is manipulated by reading client and media
 *                      connection values from mhc config file.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_ClientNotificationMaxSetAndAllocate (
                        uint32_t max_notification )
{
    MHC_CLIENT_NOTIFICATION_INFO *  notification_info = NULL;
    void *                          memman_ptr = NULL;
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    uint32_t                        index_loop = 0;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_ClientNotificationMaxSetAndAllocate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO, ("Max notifications: 0x%X", max_notification));

        if (max_notification == 0)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("Invalid notification value: 0x%X", max_notification));
            break;
        }

        return_status = MHC_MEM_POOL_AllocateMemory(
                            max_notification * sizeof(MHC_CLIENT_NOTIFICATION_INFO),
                            (void **)&memman_ptr);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("MHC_MEM_POOL_AllocateMemory() failed for size : 0x%X",
                max_notification * sizeof(MHC_CLIENT_NOTIFICATION_INFO)));
            break;
        }

        notification_info = (MHC_CLIENT_NOTIFICATION_INFO *)memman_ptr;
        if (NULL == notification_info)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("notification_info is NULL"));
            break;
        }

        for( index_loop = 0; index_loop < max_notification; index_loop++)
        {
            MHC_FREE_LIST_Push(
                &f_notification_free_list,
                (void *)&notification_info[index_loop],
                sizeof(MHC_CLIENT_NOTIFICATION_INFO));
        }

        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}


/******************************************************************************
 *  Function Name : MHC_API_CLIENT_CreateClient
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new client with MH carousel
 *                  that can create session and request for modules.
 *                  Application name shall be provided for every client.
 *                  This is NULL terminated string not more than
 *                  "MHC_API_APPLICATION_NAME_LENGTH" (including NULL
 *                  character).
 *
 *                  This call is a synchronous call.
 *
 *                  The application name is same as the name present in
 *                  application_list_sc of ROOT container. This name will
 *                  be used by MHC to notify the client if the application
 *                  data is found in the currently acquired root.
 *
 *                  Once the application registered by the client is found
 *                  in the ROOT container, MHC will post
 *                  "MHC_API_EVENT_CLIENT_APPLICATION_FOUND" event to the
 *                  client. Upon this event client can create session and
 *                  request for the module.
 *
 *                  If the registered application is not found in the current
 *                  ROOT container, MHC will post
 *                  "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND" event to the
 *                  client via listener.
 *
 *                  Upon creation of new client, MHC will check for all existing
 *                  ROOT's (already acquired root data) and notifies the results
 *                  (application found or not found) to the client.
 *
 *                 Notes:
 *                  Application name shall be unique for each client.
 *                  Upon "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND" event,
 *                  if client has created sessions then it will be suspended
 *                  by MHC and it is notified to the client. If client needs to
 *                  delete sessions on this event then client can explicitly
 *                  make request to delete sessions.
 *
 *  \param[in]      client_info - Structure with all the required data to
 *                      a client with MHC.
 *  \param[out]     client_handle - Returns a valid client handle to the
 *                      caller. This shall be used for all further
 *                      interaction with MHC.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_APPLICATION_NAME - Application
 *                          name does not end with null character or it is null.
 *                      MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED - Maximum number
 *                          of clients supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. No client is created with given application name.
 *                  3. Maximum number of clients supported by MHC is not
 *                      created.
 *
 *  \post           Client with the given information will be created/
 *                  registered.
 *
 *****************************************************************************/
 MHC_API_STATUS MHC_API_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle )
{
    MHC_API_STATUS             return_status = MHC_API_STATUS_NOT_OK;
    uint8_t                    loop_index;

    DIAG_DECLARE_FUNCTION("MHC_API_CLIENT_CreateClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check if parameters are not NULL */
        if ( (NULL == client_handle) ||
             (NULL == client_info) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,( "INVALID PARAMETERS"));
            break;
        }

        DIAG_LOG_PARAMS(MHC_TRACE_INFO,(
            "Input Params: listener:0x%08X App Name: %s",
            client_info->listener, client_info->app_name));

        /* Check if application name is not NULL */
        if ('\0' == client_info->app_name[0])
        {
            return_status = MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("INVALID APPLICATION NAME"));
            break;
        }

        /* Check if the application is null terminating */
        for (   loop_index = 0;
                loop_index < MHC_API_MAX_APPLICATION_NAME_LENGTH;
                loop_index++)
        {
            if ('\0' == client_info->app_name[loop_index])
            {
                break;
            }
        }
        if (MHC_API_MAX_APPLICATION_NAME_LENGTH == loop_index)
        {
            return_status = MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("INVALID APPLICATION NAME - Not NULL terminated"));
            break;
        }

        /* Create new client */
        return_status = MHC_CLIENT_CreateClient(client_info, client_handle);
    } while (false);

    MHC_IF_UNLOCK();

    if (NULL != client_handle)
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO,("Output: client_handle: 0x%08X", *client_handle));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_CLIENT_AssignListener
 *****************************************************************************/
 /*!
 *  \brief          This interface will used to assign new listener for the
 *                  given client. It can be used to register and unregister
 *                  the listener for the client. If the listener is 'NULL'
 *                  then MHC would remove the listener and it would not
 *                  notify client about any state change or error status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  If listener is set to NULL, MHC would stop all the event
 *                      notification. It is client responsibility to use this
 *                      value carefully.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      client_listener - New listener for the client. If NULL
 *                      then MHC would unregister the listener.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client listener will be updated.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_AssignListener (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_CLIENT_LISTENER   client_listener)
{
    MHC_API_STATUS        return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_CLIENT_INFO * client_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_API_CLIENT_AssignListener");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("client_handle: 0x%08X client_listener: 0x%08X",
        client_handle, client_listener));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Client handle is valid? */
        client_info = MHC_CLIENT_GetClientInfo( client_handle,
                                                MHC_CLIENT_STATE_CREATED );
        if (NULL == client_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("CLIENT HANDLE IS INVALID"));
            break;
        }

        /* Update the listener for the client */
        client_info->info.listener = client_listener;
        return_status = MHC_API_STATUS_OK;
    } while (false);

    MHC_IF_UNLOCK();

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_CLIENT_DestroyClient
 *****************************************************************************/
 /*!
 *  \brief          This interface deletes the given client. All further
 *                  requests for this client will be ignored. MHC will
 *                  destroy all the sessions and modules associated with
 *                  the given client.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  There will be no notification from MHC about the client
 *                      / session / module destroy through this call.
 *                  MHC shall free all the memory allocated to the modules.
 *                  MHC would only close all the opened files associated with
 *                      the modules; it is the responsibility of the client
 *                      to delete them from HDD.
 *                  Client must delete the files associated with modules of the
 *                  client only after receiving
 *                  "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS" event.
 *
 *  \param[in]      client_handle - Valid client handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_DestroyClient (
                      MHC_API_HANDLE client_handle )
{
    MHC_API_STATUS        return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_API_CLIENT_DestroyClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("client_handle: 0x%X", client_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Destroy the client */
        return_status = MHC_CLIENT_DestroyClient(
                            client_handle,
                            (bool)false,
                            (bool)true);
    } while (false);

    MHC_IF_UNLOCK();

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}
/******************************************************************************
 *  Function Name : MHC_API_CLIENT_GetApplicationInformation
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the total
 *                  number of application instances found in various active media
 *                  connections.This interface will provide the details of the
 *                  application like id, block_size, PID, root PID and root
 *                  timeout for each media connection.
 *
 *                  Caller shall provide enough memory (pointed by app_info)
 *                  to store app_info_count number of application details. The
 *                  total_app_info parameter will be updated by MHC to provide
 *                  the total number of application instances found by the MHC.
 *
 *                  If the caller does not provide sufficient buffer to hold the
 *                  requested number of application details then MHC would set
 *                  the total_app_info to the total number of application instance
 *                  (found by MHC) and it would return
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT" as status.
 *
 *                  To get the total number of application instances, client can
 *                  set app_info to null and app_info_count to '0' (zero), MHC
 *                  will set total_app_info to the total number of application
 *                  instances (found by MHC) and it would return
 *                  "MHC_API_STATUS_OK" as status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  Caller shall allocate the required memory to store the
 *                  application information.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      index_offset - from index offset to the app_info_count the
 *                  application is scanned for each of the media connection.
 *  \param[in]      app_info_count - This parameter will specify the number of
 *                  application information structure memory assigned by the
 *                  caller to the app_info parameter. This is the number of
 *                  application information requested by the client.
 * \param[out]      app_info - Pointer to the list of application information
 *                  structure found for the given client application. There will
 *                  be one instance of this structure per media connection.
 *                  Caller needs to provide enough buffer to hold the application
 *                  information details per media connection.
 * \param[out]      total_app_info - MHC will update this parameter with the
 *                  total number of application information's found for the given
 *                  client.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid  handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - Once of the given
 *                          parameter is not valid.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Buffer is not
 *                          sufficient to store the requested number of
 *                          application information's.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_GetApplicationInformation (
                    MHC_API_HANDLE              client_handle,
                    uint16_t                    index_offset,
                    uint8_t                     app_info_count,
                    MHC_API_APPLICATION_INFO *  app_info,
                    uint8_t *                   total_app_info )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_API_CLIENT_GetApplicationInformation");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("client_handle: 0x%08X num_of_app_info: 0x%08X",
        client_handle, app_info_count));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC IS NOT INITIALIZED"));
            break;
        }
        if (MHC_API_INVALID_HANDLE == client_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("INVALID CLIENT HANDLE"));
            break;
        }
        if (NULL == total_app_info)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("INVALID PARAMETER"));
            break;
        }
        if ( (app_info == NULL) && (app_info_count != 0) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("INVALID PARAMETER"));
            break;
        }

        /* Get the available media connections */
        return_status = MHC_TRIGGER_GetApplicationInfo (
                                    client_handle,
                                    index_offset,
                                    app_info,
                                    app_info_count,
                                    total_app_info,
                                    (bool)false );
    } while (false);

    MHC_IF_UNLOCK();

    if (NULL != total_app_info)
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO, ("Output num_of_media_conn: %d", *total_app_info));
    }
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_GetClientInfo
 *****************************************************************************/
 /*!
 *  \brief          This function get the pointer to client internal strucutre
 *                      for given client handle.
 *
 *  \param[in]      client_handle - Client handle.
 *  \param[in]      client_state - State of the client, if it is invalid then
 *                      this parameter is ignored.
 *
 *  \return         Pointer to client info.
 *
 *****************************************************************************/
MHC_INT_CLIENT_INFO * MHC_CLIENT_GetClientInfo (
                            MHC_API_HANDLE    client_handle,
                            MHC_CLIENT_STATE  client_state )
{
    MHC_INT_CLIENT_INFO *   return_client_info = NULL;
    uint8_t                 client_index;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_GetClientInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Validate parameter */
        if (MHC_API_INVALID_HANDLE == client_handle)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Invalid parameter "
                "client_handle: 0x%08X",
                client_handle));
            break;
        }

        /* Get the client array index  from handle */
        client_index = MHC_SESSION_GET_ARRAY_INDEX(client_handle);

        /* Check if array index is out of bound */
        if (client_index >= f_mhc_max_client)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Invalid client array index: %d "
                "for client handle: 0x%08X",
                client_index, client_handle));
            break;
        }

        /* Check if handle value matches */
        if (f_int_client_info[client_index].handle != client_handle)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Invalid client array index: %d "
                "for client handle: 0x%08X Actual handle is: 0x%08X",
                client_index, client_handle,
                f_int_client_info[client_index].handle));
            break;
        }

        /* Check of client state, if valid one is given */
        if ( (client_state != MHC_CLIENT_STATE_INVALID) &&
             (f_int_client_info[client_index].state != client_state) )
        {
            DIAG_LOG_WARN(MHC_TRACE_INFO, ("Client state mismatch "
                "for client handle: 0x%08X Requested state: 0x%X "
                "Actual state: 0x%X",
                client_handle, client_state,
                f_int_client_info[client_index].state));
            break;
        }

        /* Everything is OK, so copy pointer and array index. */
        return_client_info = &f_int_client_info[client_index];
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,(return_client_info == NULL)?
        MHC_API_STATUS_NOT_OK : MHC_API_STATUS_OK);
    return (return_client_info);
}


/******************************************************************************
 *  Function Name : MHC_CLIENT_GetClientInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          This function get the pointer to client internal strucutre
 *                      for given client array index.
 *
 *  \param[in]      client_array_index - Array index, zero based.
 *
 *  \return         Pointer to client info.
 *
 *****************************************************************************/
MHC_INT_CLIENT_INFO * MHC_CLIENT_GetClientInfoByIndex (
                            uint8_t client_array_index )
{
    MHC_INT_CLIENT_INFO * return_client_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_GetClientInfoByIndex");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("client_array_index: 0x%08X",
        client_array_index));

    do
    {
        /* Check if array index is out of bound */
        if (client_array_index >= f_mhc_max_client)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Invalid client array index: %d",
                client_array_index));
            break;
        }

        /* Check for client state */
        if ( (f_int_client_info[client_array_index].state ==
                    MHC_CLIENT_STATE_INVALID) ||
             (f_int_client_info[client_array_index].state ==
                    MHC_CLIENT_STATE_IDLE) )
        {
            DIAG_LOG_WARN(MHC_TRACE_INFO, ("Client state invalid "
                "for client_array_index: %d Actual state: 0x%08X",
                client_array_index,
                f_int_client_info[client_array_index].state));
            break;
        }

        /* Everything is OK, so copy pointer and array index. */
        return_client_info = &f_int_client_info[client_array_index];
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,(return_client_info == NULL)?
        MHC_API_STATUS_NOT_OK : MHC_API_STATUS_OK);
    return (return_client_info);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_CreateClient
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new client with MH carousel
 *                  that can create session and request for containers and
 *                  modules. Application name shall be provied for every
 *                  client. This is NULL terminated string not more
 *                  than "MHC_API_APPLICATION_NAME_LENGTH" (including NULL
 *                  character).
 *                  The application name is same has the name present in
 *                  application_list_sc of ROOT container.
 *                  This name will be used by MHC to notify the client
 *                  if the application data is found in the currently
 *                  acquired root.
 *
 *  \param[in]      client_info - Structure with all the required data to
 *                      a client with MHC.
 *  \param[out]     client_handle - Returns a valid client handle to the
 *                      caller. This shall be used for all further
 *                      interaction with MHC.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_PARAMETER,
 *                  MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_CreateClient (
                          MHC_API_CLIENT_INFO * client_info,
                          MHC_API_HANDLE *      client_handle )
{
    static uint16_t         mhc_client_unique_handle = MHC_UNIQUE_HANDLE_COUNT_MIN_VALUE;
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_CLIENT_INFO *   new_client_info = NULL;
    uint8_t                 total_app_info;
    uint8_t                 new_array_index;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_CreateClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Parameter check */
        if (NULL == client_info || NULL == client_handle)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Null parameter(s) client Info: "
                "0x%08X Handle: 0x%08X",
                client_info, client_handle));
            break;
        }

        /* Search for empty client slot */
        for (   new_array_index = 0;
                new_array_index < f_mhc_max_client;
                new_array_index++ )
        {
            if (f_int_client_info[new_array_index].state == MHC_CLIENT_STATE_IDLE)
            {
                new_client_info = &f_int_client_info[new_array_index];
                break;
            }
        }
        if (NULL == new_client_info)
        {
            return_status = MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MAXIMUM CLIENTS CREATED"));
            break;
        }

        new_client_info->info = *client_info;

        /* Generate client handle from array index and unique number */
        new_client_info->handle = MHC_CLIENT_CREATE_HANDLE(
                                        new_array_index,
                                        mhc_client_unique_handle);
        /* Increment unique number to next level */
        MHC_GET_NEXT_UNIQUE_HANDLE (mhc_client_unique_handle);

        *client_handle = new_client_info->handle;
        DIAG_LOG_INFO(MHC_TRACE_INFO,
            ("MHC client_handle: 0x%08X created Lstnr: 0x%08X",
            *client_handle,
            new_client_info->info.listener));

        /* update the client state */
        MHC_UPDATE_STATE (
                new_client_info->state,
                MHC_CLIENT_STATE_CREATED,
                MHC_API_HANDLE_TYPE_CLIENT,
                *client_handle);

        /* Check and inform client about application found / not found */
        return_status = MHC_TRIGGER_GetApplicationInfo(
                            *client_handle,
                            0,
                            NULL,
                            MHC_MAX_NUM_APPLICATIONS_IN_AC,
                            &total_app_info,
                            true);

        /* Reset if its client is not created succesfully*/
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_CLIENT_ResetClient(new_array_index);
            *client_handle = MHC_API_INVALID_HANDLE;
        }
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_DestroyClient
 *****************************************************************************/
 /*!
 *  \brief          This interface deletes the given client. All further
 *                  requests for this client will be ignored. MHC will
 *                  destroy all the sessions and modules associated with
 *                  the given client.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  There will be no notification from MHC about the client
 *                      / session / module destroy through this call.
 *                  MHC shall free all the memory allocated to the modules.
 *                  MHC would only close all the opened files associated with
 *                      the modules; it is the responsibility of the client
 *                      to delete them from HDD.
 *
 *  \param[in]      client_handle - Valid client handle.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_DestroyClient (
                        MHC_API_HANDLE  client_handle,
                        bool            is_synch,
                        bool            notify_client )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_CLIENT_DESTROY_CLIENT    event_payload;
    MHC_INT_CLIENT_INFO *           client_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_DestroyClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Client handle is valid? */
        client_info = MHC_CLIENT_GetClientInfo( client_handle,
                                                MHC_CLIENT_STATE_CREATED );
        if (NULL == client_info )
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("CLIENT HANDLE IS INVALID"));
            break;
        }

        /* Check for invalid state */
        if (MHC_CLIENT_STATE_INVALID == client_info->state)
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("CLIENT STATE IS INVALID"));
            break;
        }

        /* Already in deleting state ?? */
        if (MHC_CLIENT_STATE_DELETE_REQUEST_IN_PROGRESS == client_info->state)
        {
            return_status = MHC_API_STATUS_CLIENT_DELETE_REQUEST_IN_PROGRESS;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("CLIENT DELETE REQUEST IN PROGRESS"));
            break;
        }

        /* Change the client state */
        MHC_UPDATE_STATE (client_info->state,
            MHC_CLIENT_STATE_DELETE_REQUEST_IN_PROGRESS,
            MHC_API_HANDLE_TYPE_CLIENT,
            client_info->handle);

        event_payload.client_handle = client_info->handle;
        event_payload.notify_client = notify_client;

        /* CQ: 886207 */
        /* Remove notification node while client destroy */
        (void)MHC_CLIENT_RemoveClientNotificationInfo(
                            MHC_API_INVALID_MEDIA_CONNECTION,
                            client_info);

        if (is_synch)
        {
            return_status = MHC_CLIENT_ActionDestroyClient(&event_payload);
        }
        else
        {
            return_status = MHC_PostEventToMHC (
                                    MHC_INT_EV_CLIENT_DESTROY_CLIENT,
                                    (void *)&event_payload,
                                    sizeof(event_payload));
        }
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_NotifyListenerEx
 *****************************************************************************/
 /*!
 *  \brief          Notify the client about any state change or error status
 *                  If the client_info/listener is 'NULL'it will not
 *                  notify client about any state change or error status.
 *
 *  \param[in]      client_info - Client info object
 *  \param[in]      handle_type:
 *                     MHC_API_HANDLE_TYPE_MODULE
 *                     MHC_API_HANDLE_TYPE_SESSION
 *                     MHC_API_HANDLE_TYPE_CLIENT
 *
 *  \param[in]      handle: module/session/client handle
 *
 *  \param[in]      event: Event values posted by MHC to the client via listener.
 *                  MHC_API_EVENT_XXX
 *
 *  \param[in]      payload :it has to be type caste to required pointer
 *                  or value based on the event
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *
 *****************************************************************************/

MHC_API_STATUS MHC_CLIENT_NotifyListenerEx (
                    MHC_INT_CLIENT_INFO *client_info,
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_NotifyListenerEx");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if ( (NULL != client_info) && (NULL != client_info->info.listener))
    {
        /* log the event always before notifying any clients */
        DIAG_LOG_INFO(MHC_TRACE_INFO,
                ("event: 0x%08X handle: 0x%08X handle_type: 0x%08X payload: 0x%08X",
                event, handle, handle_type, payload));

        client_info->info.listener(
            client_info->info.user_context,
            handle_type,
            handle,
            event,
            payload);
        return_status = MHC_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_NotifyListener
 *****************************************************************************/
 /*!
 *  \brief          Notify the client about any state change or error status
 *                  If the listener is 'NULL'it will not
 *                  notify client about any state change or error status.
 *
 *  \param[in]      handle_type:
 *                     MHC_API_HANDLE_TYPE_MODULE
 *                     MHC_API_HANDLE_TYPE_SESSION
 *                     MHC_API_HANDLE_TYPE_CLIENT
 *
 *  \param[in]      handle: module/session/client handle
 *
 *  \param[in]      event: Event values posted by MHC to the client via listener.
 *                  MHC_API_EVENT_XXX
 *
 *  \param[in]      payload :it has to be type caste to required pointer
 *                  or value based on the event
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_NotifyListener (
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_HANDLE              session_handle = MHC_API_INVALID_HANDLE;
    MHC_INT_CLIENT_INFO *       client_info = NULL;
    MHC_INT_SESSION_INFO *      session_info = NULL;
    uint8_t                     client_array_index;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_NotifyListener");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if(MHC_API_HANDLE_TYPE_MODULE == handle_type)
        {
            /* Get session info using module handle*/
            session_info  = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                                handle);
            if (NULL == session_info)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Failed to get session handle for module handle: 0x%X",
                        handle));
                break;
            }
            session_handle = session_info->handle;
        }

        if(MHC_API_HANDLE_TYPE_SESSION == handle_type)
        {
            session_handle = handle;
            session_info = MHC_SESSION_GetSessionInfo(
                            handle,
                            MHC_SESSION_STATE_INVALID );
            if (NULL == session_info )
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,("Session info is NULL"));
                break;
            }
        }

        if(MHC_API_HANDLE_TYPE_CLIENT == handle_type)
        {
            /* Find client_array_index to extract Client Info */
            client_array_index = MHC_CLIENT_GET_ARRAY_INDEX(handle);

        }
        else
        {
            client_array_index = MHC_SESSION_GET_CLIENT_ARRAY_INDEX (
                                    session_handle );
        }

        client_info = MHC_CLIENT_GetClientInfo(
                            f_int_client_info[client_array_index].handle,
                            MHC_CLIENT_STATE_INVALID);
        if(NULL == client_info)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Failed to get client info"));
            break;
        }

        MHC_CLIENT_NotifyListenerEx(
            client_info,
            handle_type,
            handle,
            event,
            payload);

        /* ALL IS WELL */
        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_NotifyAppFoundNotFound
 *****************************************************************************/
 /*!
 *  \brief          Notify the client about application foudn/not found on the
 *                  given MC
 *
 *  \param[in]      handle_type:
 *                     MHC_API_HANDLE_TYPE_CLIENT
 *
 *  \param[in]      client_info: client info of the Client handle
 *
 *  \param[in]      event: Event values posted by MHC to the client via listener.
 *                      MHC_CLIENT_NOTIFICATION_STATE_XXX
 *
 *  \param[in]      app_info : it has mc, etc., and it's payload to be sent
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_NotifyAppFoundNotFound (
                    MHC_API_HANDLE_TYPE             handle_type,
                    uint16_t                        client_index,
                    MHC_CLIENT_NOTIFICATION_STATE   event,
                    MHC_API_APPLICATION_INFO *      app_info,
                    bool                            valid_handle,
                    bool                            app_not_found)
{
    MHC_INT_CLIENT_INFO *           client_info         = NULL;
    MHC_CLIENT_NOTIFICATION_INFO *  notification_info   = NULL;
    MHC_API_STATUS                  return_status       = MHC_API_STATUS_OK;
    MHC_API_EVENT                   api_event;
    bool                            app_found           = false;
    bool                            send_event          = false;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_NotifyAppFoundNotFound");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* To Avoid PC Lint Warning */
    valid_handle = valid_handle;

    do
    {
        /* CQ 858298 */
        /* Before notifying to client, need to check whether handle is valid */
        client_info = &f_int_client_info[client_index];
        if (client_info->handle == MHC_API_INVALID_HANDLE)
        {
            break;
        }

        notification_info = client_info->client_notification_info;

        while (notification_info)
        {
            if (app_info->media_connection == notification_info->mc)
            {
                break;
            }

            notification_info = notification_info->next;
        }

        if (notification_info == NULL)
        {
            notification_info = (MHC_CLIENT_NOTIFICATION_INFO *)MHC_FREE_LIST_Pop(&f_notification_free_list);
            if (notification_info == NULL)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Failed to get notification node: client handle[0x%X] and mc[0X%x]",
                    client_info->handle, app_info->media_connection));
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }

            notification_info->next = client_info->client_notification_info;
            client_info->client_notification_info = notification_info;
            notification_info->mc = app_info->media_connection;
            notification_info->state = MHC_CLIENT_NOTIFICATION_STATE_INVALID;
        }

        if (notification_info->state == MHC_CLIENT_NOTIFICATION_STATE_INVALID)
        {
            send_event = true;
            notification_info->state = event;
        }
        else if ((notification_info->state == MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND)
                   && (event == MHC_CLIENT_NOTIFICATION_STATE_FOUND))
        {
            send_event = true;
            notification_info->state = event;
        }
        else if ((notification_info->state == MHC_CLIENT_NOTIFICATION_STATE_FOUND)
                   && (event == MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND))
        {
            if(false == app_not_found)
            {
                /* Browse through entire list */
                MHC_TRIGGER_FindApplication(client_info, app_info->media_connection, &app_found);
            }
            else
            {
                app_found = false;
            }

            if (app_found == false)
            {
                /* CQ: 893603 */
                notification_info->state = event;
                send_event = true;
            }
        }
        else
        {
            /* Misra warning compliance */
            /* Don't send event as it repeats */
        }

        if (send_event == true)
        {
            if (event == MHC_CLIENT_NOTIFICATION_STATE_FOUND)
            {
                api_event = MHC_API_EVENT_CLIENT_APPLICATION_FOUND;
            }
            else
            {
                api_event = MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND;
            }

            return_status = MHC_CLIENT_NotifyListener (
                                handle_type,
                                client_info->handle,
                                api_event,
                                (MHC_API_TAG) app_info);
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_NotifyAppFoundNotFoundForAllClients
 *****************************************************************************/
 /*!
 *  \brief          Notify all clients about application foudn/not found on the
 *                  given MC
 *
 *  \param[in]      handle_type:
 *                     MHC_API_HANDLE_TYPE_CLIENT
 *
 *  \param[in]      client_info: client info of the Client handle
 *
 *  \param[in]      event: Event values posted by MHC to the client via listener.
 *                      MHC_CLIENT_NOTIFICATION_STATE_XXX
 *
 *  \param[in]      app_info : it has mc, etc., and it's payload to be sent
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_INVALID_HANDLE.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_NotifyAppFoundNotFoundForAllClients (
                            MHC_API_HANDLE_TYPE             handle_type,
                            MHC_CLIENT_NOTIFICATION_STATE   event,
                            MHC_API_APPLICATION_INFO *      app_info,
                            bool                            valid_handle)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    uint16_t        client_index = 0;
    bool            app_not_found = false;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_NotifyAppFoundNotFoundForAllClients");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    for (client_index = 0; client_index < f_mhc_max_client; client_index++)
    {
        (void) MHC_CLIENT_NotifyAppFoundNotFound(
                                        handle_type,
                                        client_index,
                                        event,
                                        app_info,
                                        valid_handle,
                                        app_not_found);
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_RemoveClientNotificationInfo
 *****************************************************************************/
 /*!
 *  \brief          Removes and frees the notification node of a client
 *
 *  \param[in]      media_connection - remove matching notification nodes of all
 *                      client handles
 *
 *  \param[in]      rem_client_info - this is valid if media_connection is set
 *                      to MHC_API_INVALID_MEDIA_CONNECTION. Remove all
 *                      notification nodes under this client handle
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_INVALID_PARAMETER
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_RemoveClientNotificationInfo(
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_INT_CLIENT_INFO *       rem_client_info)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_INT_CLIENT_INFO *           client_info = NULL;
    MHC_CLIENT_NOTIFICATION_INFO *  client_notification = NULL;
    MHC_CLIENT_NOTIFICATION_INFO *  client_notification_tmp = NULL;
    MHC_CLIENT_NOTIFICATION_INFO *  pre_client_notification = NULL;
    uint16_t                        client_index = 0;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_RemNfnInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (media_connection == MHC_API_INVALID_MEDIA_CONNECTION)
    {
        if (rem_client_info == NULL)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid parameters"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            client_notification = rem_client_info->client_notification_info;
            rem_client_info->client_notification_info = NULL;
            while (client_notification)
            {
                client_notification_tmp = client_notification;
                client_notification = client_notification->next;
                MHC_FREE_LIST_Push(&f_notification_free_list,
                    (void *)client_notification_tmp,
                    sizeof(MHC_CLIENT_NOTIFICATION_INFO));
            }
        }
    }
    else
    {
        for (client_index = 0; client_index < f_mhc_max_client; client_index++)
        {
            client_info = &f_int_client_info[client_index];
            /* Before notifying to client, need to check whether handle is valid */
            if (client_info->handle == MHC_API_INVALID_HANDLE)
            {
                continue;
            }

            pre_client_notification = NULL;
            client_notification = client_info->client_notification_info;
            while (client_notification)
            {
                if (client_notification->mc == media_connection)
                {
                    if (pre_client_notification == NULL)
                    {
                        client_info->client_notification_info = client_notification->next;
                    }
                    else
                    {
                        pre_client_notification->next = client_notification->next;
                    }
                    break;
                }
                pre_client_notification = client_notification;
                client_notification = client_notification->next;
            }

            if (client_notification != NULL)
            {
                MHC_FREE_LIST_Push(&f_notification_free_list,
                    (void *)client_notification,
                    sizeof(MHC_CLIENT_NOTIFICATION_INFO));
            }
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return return_status;
}

/*CQ: 893603 */
/******************************************************************************
 *  Function Name : MHC_Client_NotifyNotFoundAndSuspendSession
 *****************************************************************************/
 /*!
 *  \brief          If Root PID getting removed from the sevice list,
 *                  this function suspend session for the clients which
 *                  was present on that Root PID's Root Container, & notify them
 *                  app_not_found on that same Media connection.
 *
 *  \param[in]      media_connection - Media connection from which Root PID got
 *                                     removed.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
MHC_API_STATUS MHC_Client_NotifyNotFoundAndSuspendSession(
                            MHC_API_MEDIA_CONNECTION    media_connection)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_INT_CLIENT_INFO *           client_info = NULL;
    MHC_API_APPLICATION_INFO        app_info = {0};
    uint8_t                         root_client_name[MHC_API_MAX_APPLICATION_NAME_LENGTH] = {0};
    uint16_t                        client_index = 0;
    bool                            app_found = false;
    bool                            app_not_found = false;


    DIAG_DECLARE_FUNCTION("MHC_Client_NotifyNotFoundAndSuspendSession");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("media_connection: 0x%X", media_connection));


    MHC_TRIGGER_GetRootClientName (root_client_name);

    app_info.media_connection = media_connection;

    for (client_index = 0; client_index < f_mhc_max_client; client_index++)
    {
        client_info = &f_int_client_info[client_index];
        /* Before notifying to client, need to check whether handle is valid
        Also, don't suspend the session for ROOT*/
        if ((client_info->handle == MHC_API_INVALID_HANDLE) ||
            (strcmp((const char*)client_info->info.app_name,(const char*)root_client_name) == 0))
        {
            continue;
        }

        /* Browse through entire service list (on given MC)to check application is present*/
        MHC_TRIGGER_FindApplication(client_info, media_connection, &app_found);
        if(false == app_found)
        {
            app_not_found = true;

            /* Suspend the sessions created under perticular client */
            return_status = MHC_SESSION_SuspendSessionsForClientAndMC(
                                    f_int_client_info[client_index].handle,
                                    media_connection,
                                    MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
            if (MHC_API_STATUS_OK != return_status)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("failed to suspend sessions for client handle: 0x%X",
                    client_info->handle));
                break;
            }

            /* Notify client regarding app_not_found */
            return_status = MHC_CLIENT_NotifyAppFoundNotFound (
                            MHC_API_HANDLE_TYPE_CLIENT,
                            client_index,
                            MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND,
                            &app_info,
                            (bool)true,
                            app_not_found);
            if (MHC_API_STATUS_OK != return_status)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Uabled to notify client for Client handle: 0x%X",
                    client_info->handle));
                break;
            }

        }
        else
        {
            /* Again Reset the flag to false */
            app_found = false;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ActionHandler
 *****************************************************************************/
 /*!
 *  \brief          Action handler for client related events.
 *
 *  \param[in]      event - event value.
 *  \param[in]      * event_payload - event payload.
 *
 *  \return         Returns the status of the operation.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_ActionHandler (
                    uint32_t    event,
                    void *      event_payload,
                    uint32_t    payload_size )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_ActionHandler");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("Received event: 0x%X (%d)\n", event, event));

    /* To Avoid PC Lint Warning */
    payload_size = payload_size;

    switch(event)
    {
        case MHC_INT_EV_CLIENT_DESTROY_ALL_CLIENT:
        {
            return_status = MHC_CLIENT_ActionDestroyAllClient();
        }
        break;

        case MHC_INT_EV_CLIENT_DESTROY_CLIENT:
        {
            return_status = MHC_CLIENT_ActionDestroyClient(
                            (MHC_PL_CLIENT_DESTROY_CLIENT*)event_payload);
        }
        break;

        case MHC_INT_EV_CLIENT_PMT_UPDATE:
        {
            return_status = MHC_TRIGGER_PmtUpdate((MHC_PL_CLIENT_PMT_UPDATE*)event_payload);
        }
        break;

        default:
        {
            MHCP_Assert(
                "MHC_CLIENT_ActionHandler() --> Unexpected event: [0x%X]",
                event);
        }
        break;
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ActionDestroyAllClient
 *****************************************************************************/
 /*!
 *  \brief          Deatroy all the clients
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_ActionDestroyAllClient(void)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_STATUS                  temp_return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_CLIENT_DESTROY_CLIENT    payload;
    uint16_t                        loop_index;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_ActionDestroyAllClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    for (loop_index = 0; loop_index < f_mhc_max_client; loop_index++)
    {
        if (MHC_API_INVALID_HANDLE != f_int_client_info[loop_index].handle)
        {
            payload.client_handle = f_int_client_info[loop_index].handle;
            payload.notify_client = (bool)false;

            temp_return_status = MHC_CLIENT_ActionDestroyClient(&payload);
            if (MHC_API_STATUS_OK != temp_return_status)
            {
                return_status = temp_return_status;
                DIAG_LOG_WARN(MHC_TRACE_INFO, ("MHC_CLIENT_ActionDestroyClient() failed for "
                    "Client handle: 0x%08X Index: 0x%08X",
                    f_int_client_info[loop_index].handle, loop_index));
            }
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ActionDestroyClient
 *****************************************************************************/
 /*!
 *  \brief          Deatroy the client
 *
 *  \param[in]      payload - Payload containing client handle
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_ActionDestroyClient(
                        MHC_PL_CLIENT_DESTROY_CLIENT * payload )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_API_HANDLE          client_handle;
    MHC_INT_CLIENT_INFO *   client_info = NULL;
    MHC_INT_CLIENT_INFO     temp_client_info = {0}; /* reset value */

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_ActionDestroyClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (NULL == payload)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Null payload"));
            break;
        }

        /* Store the handle to send the notification after resetting the client*/
        client_handle = payload->client_handle;

        if (payload->notify_client)
        {
            /* Take a copy of listener and user context for callback */
            client_info = MHC_CLIENT_GetClientInfo(
                                client_handle,
                                MHC_CLIENT_STATE_INVALID);
            if (NULL == client_info)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Failed to get client info for client handle: 0x%08X",
                    client_handle));
                break;
            }
            /* keep it for notification purpose */
            temp_client_info.info.listener     = client_info->info.listener;
            temp_client_info.info.user_context = client_info->info.user_context;

            DIAG_LOG_INFO(MHC_TRACE_INFO,
                ("Client handle: 0x%08X Lstnr: 0x%08X Notfy: 0x%08X",
                client_handle, client_info->info.listener,
                payload->notify_client));
        }

        /* Destroy all the sessions before client destroy */
        return_status = MHC_SESSION_DestroyAllSessions(
                            client_handle,
                            payload->notify_client);

        return_status = MHC_CLIENT_ResetClient(
                            MHC_CLIENT_GET_ARRAY_INDEX(client_handle));

        DIAG_LOG_INFO(MHC_TRACE_INFO,
            ("Client handle: 0x%08X Lstnr: 0x%08X Notfy: 0x%08X",
            client_handle, temp_client_info.info.listener, payload->notify_client));

        MHC_CLIENT_NotifyListenerEx(
                &temp_client_info,
                MHC_API_HANDLE_TYPE_CLIENT,
                client_handle,
                MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS,
                (MHC_API_TAG)return_status);
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_RootContainerAcquired
 *****************************************************************************/
 /*!
 *  \brief          Function notifies all the MHC client based on the number of
 *                  application found in the newly acquired root container.
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS_NOT_OK or MHC_API_STATUS_OK
 *
 *****************************************************************************/
MHC_API_STATUS MHC_CLIENT_RootContainerAcquired (
                            MHC_INT_MODULE_INFO *   module_info,
                            MHC_INT_SESSION_INFO *  session_info)
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_SUBCONTAINER_HEADER     app_sc_header = {0};
    MHC_SUBCONTAINER_HEADER     bin_repository_sc_header = {0};
    MHC_API_APPLICATION_INFO    app_info = {0};
    uint8_t                     root_client_name[MHC_API_MAX_APPLICATION_NAME_LENGTH] = {0};
    MHC_SERVICE_INFO *          service_info = NULL;
    uint8_t *                   root_container_data;
    uint16_t                    bits_processed = 0;
    uint16_t                    sc_index;
    uint16_t                    app_index;
    uint16_t                    app_name_offset;
    uint16_t                    client_index;
    uint8_t                     container_syntax;
    uint8_t                     subcontainer_type;
    uint8_t                     num_apps;
    uint8_t                     component_tag_encoded;
    uint8_t                     num_subcontainers;
    uint8_t                     component_tag = MHC_API_INVALID_COMPONENT_TAG;
    bool                        app_found = false;
    bool                        app_not_found = false;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_RootContainerAcquired");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if ((NULL == module_info) || (NULL == session_info))
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("NULL Parameter module_info: 0x%08X "
                "session_info: 0x%08X",
                module_info, session_info));
            break;
        }

        /* Store the root data pointer */
        root_container_data = (uint8_t *)(module_info->module_storage_ptr);

        /* First byte container syntaxt */
        container_syntax = MHC_RetrieveByteFromData(
                            root_container_data,
                            &bits_processed);
        if(0x00 != container_syntax)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid container_syntax: 0x%X", container_syntax));
            break;
        }

        /* Second byte is number of subcontainers */
        num_subcontainers = MHC_RetrieveByteFromData (
                                root_container_data,
                                &bits_processed );

        if (0 == num_subcontainers )
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid num_subcontainers: 0x%X", num_subcontainers));
            break;
        }

        /* Loop through the sub-container */
        for(sc_index = 0; sc_index < num_subcontainers; sc_index++)
        {
            subcontainer_type = MHC_RetrieveByteFromData (
                                    root_container_data,
                                    &bits_processed );

            if (MHC_API_SC_TYPE_APPLICATION_LIST == (MHC_API_SC_TYPE)subcontainer_type)
            {
                if (MHC_API_STATUS_OK == MHC_CLIENT_ExtractSubContainerHeader(
                                            root_container_data,
                                            &bits_processed,
                                            &app_sc_header) )
                {
                    app_sc_header.subcontainer_type = subcontainer_type;
                }
            }
            else if(MHC_API_SC_TYPE_BINARY_REPOSITORY  == (MHC_API_SC_TYPE)subcontainer_type)
            {
                if (MHC_API_STATUS_OK == MHC_CLIENT_ExtractSubContainerHeader(
                                            root_container_data,
                                            &bits_processed,
                                            &bin_repository_sc_header) )
                {
                    bin_repository_sc_header.subcontainer_type = subcontainer_type;
                }
            }
            else
            {
                bits_processed += ( MHC_BITS_SUBCONTAINER_ID +
                                    MHC_BITS_SUBCONTAINER_OFFSET +
                                    MHC_BITS_SUBCONTAINER_LENGTH );

                DIAG_LOG_INFO(MHC_TRACE_INFO,(
                    "Ignored subcontainer_type: 0x%X", subcontainer_type));
            }
        }

         /* Check if we got application sub-container */
        if (MHC_API_SC_TYPE_APPLICATION_LIST != (MHC_API_SC_TYPE)app_sc_header.subcontainer_type)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                "Invalid sub-container App_SC %d.%d.%d.%d ",
                app_sc_header.subcontainer_type,
                app_sc_header.subcontainer_id,
                app_sc_header.subcontainer_offset,
                app_sc_header.subcontainer_length));
            break;
        }

        bits_processed = (uint16_t)(app_sc_header.subcontainer_offset * MHC_BITS_IN_BYTE);
        num_apps = MHC_RetrieveByteFromData(
                         root_container_data,
                         &bits_processed);
        if (0 == num_apps)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("Invalid num_apps: 0x%X", num_apps));
        }

        /* Check if we got binary sub-container */
        else if(MHC_API_SC_TYPE_BINARY_REPOSITORY != (MHC_API_SC_TYPE)bin_repository_sc_header.subcontainer_type)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid sub-container App_SC %d.%d.%d.%d Bin_SC %d.%d.%d.%d",
                app_sc_header.subcontainer_type,
                app_sc_header.subcontainer_id,
                app_sc_header.subcontainer_offset,
                app_sc_header.subcontainer_length,
                bin_repository_sc_header.subcontainer_type,
                bin_repository_sc_header.subcontainer_id,
                bin_repository_sc_header.subcontainer_offset,
                bin_repository_sc_header.subcontainer_length));
            break;
        }
        DIAG_LOG_INFO(MHC_TRACE_INFO,
            ("Sub-container App_SC %d.%d.%d.%d Bin_SC %d.%d.%d.%d NumApps %d",
            app_sc_header.subcontainer_type,
            app_sc_header.subcontainer_id,
            app_sc_header.subcontainer_offset,
            app_sc_header.subcontainer_length,
            bin_repository_sc_header.subcontainer_type,
            bin_repository_sc_header.subcontainer_id,
            bin_repository_sc_header.subcontainer_offset,
            bin_repository_sc_header.subcontainer_length,
            num_apps));

        MHC_TRIGGER_GetRootClientName(root_client_name);

        /* Loop through all the client to notify them */
        for(client_index = 0; client_index < f_mhc_max_client; client_index++)
        {
            /* Move to the start of the application sub-container */
            bits_processed = (uint16_t)(app_sc_header.subcontainer_offset * MHC_BITS_IN_BYTE) +
                             MHC_BITS_NUM_APPLICATIONS;

            /* for a valid client */
            if ((MHC_API_INVALID_HANDLE !=
                    f_int_client_info[client_index].handle) &&
                 (MHC_CLIENT_STATE_IDLE !=
                    f_int_client_info[client_index].state ) )
            {
                for(app_index = 0; app_index < num_apps; app_index++)
                {
                    app_name_offset = MHC_RetrieveShortFromData (
                                        root_container_data,
                                        &bits_processed );
                    DIAG_LOG_INFO(MHC_TRACE_INFO,
                        ("Applications Present in Root [%s] ",
                        (const int8_t*)(  root_container_data + app_name_offset +
                        bin_repository_sc_header.subcontainer_offset) ));

                    /* identify Apps ONLY by name */
                    if(strcmp((const char*)(  root_container_data +
                                        app_name_offset +
                                        bin_repository_sc_header.subcontainer_offset),
                        (const char*)f_int_client_info[client_index].info.app_name) == 0)
                    {
                        /* Copy the application name in payload strucutre */
                        strcpy(
                            (char *)app_info.app_name,
                            (const char *)f_int_client_info[client_index].info.app_name);

                        app_info.app_id =
                                    MHC_RetrieveByteFromData (
                                        root_container_data,
                                        &bits_processed);

                        bits_processed += MHC_BITS_RESERVED_3;

                        component_tag_encoded = MHC_RetrieveByteBitsFromData(
                                                    root_container_data,
                                                    &bits_processed,
                                                    MHC_BITS_COMPONENT_TAG_BIT);

                        app_info.app_block_size = MHC_RetrieveThreeNibblesFromData(
                                                    root_container_data,
                                                    &bits_processed);
                        if(component_tag_encoded)
                        {
                           component_tag = MHC_RetrieveByteFromData(
                                                root_container_data,
                                                &bits_processed);
                        }
                        else
                        {
                            component_tag = MHC_API_INVALID_COMPONENT_TAG;
                            bits_processed += MHC_BITS_RESERVED_8;
                        }
                        break;
                    }
                }

                /* Get media connection, pid from session */
                session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                    module_info->handle);
                if (NULL == session_info)
                {
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Failed to get media connection for module handle: 0x%X",
                        module_info->handle));
                    break;
                }
                else
                {
                    return_status = MHC_API_STATUS_OK;
                }
                app_info.media_connection = session_info->info.media_connection;
                app_info.root_pid = session_info->info.app_pid;

                if(MHC_API_INVALID_COMPONENT_TAG == component_tag)
                {
                    app_info.app_pid = app_info.root_pid;
                }
                else
                {
                    return_status = MHC_TRIGGER_ServiceGetInfoByModuleHandle (
                                                app_info.media_connection,
                                                module_info->handle,
                                                &service_info);
                    if (MHC_API_STATUS_OK == return_status)
                    {
                        /* Parse the PMT to get app pid */
                        return_status = MHC_TRIGGER_FindAppPID(
                                            component_tag,
                                            service_info,
                                            &app_info.app_pid);
                        if (MHC_API_STATUS_OK  != return_status)
                        {
                            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                                ("Failed to get App pid for module handle: 0x%X",
                                module_info->handle));
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(MHC_TRACE_INFO,
                            ("Failed to get service_info for module handle: 0x%X",
                            module_info->handle));
                    }
                    }

                if(MHC_API_STATUS_OK == return_status)
                {
                /* Check if the application block is > 0, then it is found */
                if (app_info.app_block_size > 0)
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,(
                        "Application Found [%s] -> %d.%d.%d.%d.%d.%d",
                        app_info.app_name,
                        app_info.media_connection,
                        app_info.root_pid,
                        app_info.root_timeout_in_ms,
                        app_info.app_id,
                        app_info.app_block_size,
                        app_info.app_pid));

                    if (session_info->info.app_id == app_info.app_id)
                    {
                        /* if session dont has valid block size then update it */
                        if ( 0 == session_info->block_size )
                        {
                            session_info->block_size = app_info.app_block_size;
                        }
                        else /* when session has valid block size, just compare RC */
                        {
                            if (session_info->block_size != app_info.app_block_size)
                            {
                                /*
                                 * WATCHOUT - For same Application, block size
                                 * SHOULD NOT change across version update.
                                 * we suspend the session here since new sections
                                 * can't be stored properly in existing buffer.
                                 */
                                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                        ("App block size change found in new RC."
                                    "This should never happen"
                                    "App id:0x%X BlkSize old:0x%X new:0x%X",
                                        session_info->info.app_id,
                                        session_info->block_size,
                                        app_info.app_block_size));

                                MHC_SESSION_SuspendSession(session_info, true, false);

                                /* this new block size can be used on resume */
                                session_info->block_size = app_info.app_block_size;
                            }
                        }
                    }

                    return_status = MHC_SESSION_HandleApplicationIDAndPidUpdated(
                                        f_int_client_info[client_index].handle,
                                        app_info.media_connection,
                                        app_info.app_id,
                                        app_info.app_pid,
                                        app_info.app_block_size);

                    return_status = MHC_CLIENT_NotifyAppFoundNotFound (
                                        MHC_API_HANDLE_TYPE_CLIENT,
                                        client_index,
                                        MHC_CLIENT_NOTIFICATION_STATE_FOUND,
                                        &app_info,
                                        (bool)true,
                                        app_not_found);
                }
                else /* Application not found */
                {
                        /* check & skip for root client */
                    if(strcmp((const char*)root_client_name,
                        (const char*)f_int_client_info[client_index].info.app_name) != 0)
                    {
                        DIAG_LOG_INFO(MHC_TRACE_INFO,
                            ("Application Not Found [%s]",
                            f_int_client_info[client_index].info.app_name));

                        /* If application already present in same MC, client session
                         should not be get suspended */
                        MHC_TRIGGER_FindApplication(
                                    &f_int_client_info[client_index],
                                    app_info.media_connection, &app_found);
                        if(false == app_found)
                        {
                            app_not_found = true;

                            /* If application is not found then suspend the session .
                             * This can happen either due to root has got updated or
                             * pmt new version has been triggered etc */
                            return_status = MHC_SESSION_SuspendSessionsForClientAndMC(
                                                    f_int_client_info[client_index].handle,
                                                    app_info.media_connection,
                                                    MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
                            if (MHC_API_STATUS_OK != return_status)
                            {
                                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                    ("failed to suspend sessions for client handle: 0x%X",
                                    f_int_client_info[client_index].handle));
                            }

                            return_status = MHC_CLIENT_NotifyAppFoundNotFound (
                                                MHC_API_HANDLE_TYPE_CLIENT,
                                                client_index,
                                                MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND,
                                                &app_info,
                                                (bool)true,
                                                app_not_found);
                            }
                        }
                    }
                }
                app_info.app_block_size = 0;
            }
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ExtractSubContainerHeader
 *****************************************************************************/
 /*!
 *  \brief          Extracts the sub-container details from section data. It
 *                  also increments the bit_processed.
 *
 *  \param[in]      section - pointer to the section data.
 *  \param[in/out]  bits_processed - offset with in section data to start.
 *  \param[out]     subcontainer_header - subcontainer header data filled by
 *                      this call.
 *
 *  \return         MHC_API_STATUS_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_ExtractSubContainerHeader (
                            uint8_t *                   section,
                            uint16_t *                  bits_processed,
                            MHC_SUBCONTAINER_HEADER *   subcontainer_header )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    subcontainer_header->subcontainer_id = MHC_RetrieveShortFromData(
                                                section,
                                                bits_processed );

    subcontainer_header->subcontainer_offset =  MHC_RetrieveShortFromData (
                                                    section,
                                                    bits_processed );

    subcontainer_header->subcontainer_length = MHC_RetrieveShortFromData (
                                                    section,
                                                    bits_processed );

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_CLIENT_ResetClient
 *****************************************************************************/
 /*!
 *  \brief          Resets the given client information.
 *
 *  \param[in]      client_array_index - Array index.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_CLIENT_ResetClient (uint16_t client_array_index)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_CLIENT_ResetClient");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (f_mhc_max_client > client_array_index)
    {
        memset(
            &f_int_client_info[client_array_index],
            0, sizeof(MHC_INT_CLIENT_INFO) );

        f_int_client_info[client_array_index].state =
                                                MHC_CLIENT_STATE_IDLE;

        f_int_client_info[client_array_index].handle =
                                                  MHC_API_INVALID_HANDLE;

        return_status = MHC_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,
            ("Invalid client array index: %d f_mhc_max_client: %d",
            client_array_index, f_mhc_max_client));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*
*   BELOW CODE WILL ONLY BE USED IN COMPONENT UNIT TEST
*
*******************************************************************************/


#ifdef MHC_MOCK_ENABLED
/******************************************************************************
 *    Function Name : MHC_TEST_ResetClientNotificationNode
 *****************************************************************************/
 /*!
 *    \brief      This function will reset the particular client notification node
 *                such that MHC will simply post its event to client. Its done
 *                here to validate how MHC behaves in Cunit test.
 *
 *    \param[in]  client_handle - for which the notification node need reset
 *    \param[in]  media_connection - to find the specific node of that client
 *
 *    \return
 *****************************************************************************/

void MHC_TEST_ResetClientNotificationNode(
                uint32_t client_handle,
                uint32_t media_connection)
{
    MHC_INT_CLIENT_INFO *           client_info         = NULL;
    MHC_CLIENT_NOTIFICATION_INFO *  notification_info   = NULL;

    do
    {
        client_info = MHC_CLIENT_GetClientInfo(client_handle, MHC_CLIENT_STATE_INVALID);

        notification_info = client_info->client_notification_info;

        /* identify the correct node matching mediaconnection */
        while (notification_info)
        {
            if (media_connection == ((uint32_t)notification_info->mc))
            {
                break;
            }
            /* traverse to next node */
            notification_info = notification_info->next;
        }

        if (NULL != notification_info)
        {
            /* force this value as first time */
            notification_info->state = MHC_CLIENT_NOTIFICATION_STATE_INVALID;
        }

    } while (false);

    return ;
}
#endif

