/*
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 */

#ifndef	_ATMLIB_MPL_CAROUSEL_H_
#define	_ATMLIB_MPL_CAROUSEL_H_

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/

#include "apimhc.h"
#ifdef __cplusplus
extern          "C" {
#endif

/******************************************************************************
###############################################################################
#                                 Defines of MHC.                             #
###############################################################################
******************************************************************************/

/*!
 *  \brief  Maximum length of the application name including NULL. The
 *          application name is given by the client during create call and
 *          also this is the name extracted from root container by the MHC.
 */
#define ATMLIB_MPL_CAR_MAX_APPLICATION_NAME_LENGTH	 MHC_API_MAX_APPLICATION_NAME_LENGTH  

/*!
 *  \brief  Maximum length of the file path. This is provided by the client in
 *          open module call.
 */
#define ATMLIB_MPL_CAR_MAX_FILE_PATH_LENGTH			MHC_API_MAX_FILE_PATH_LENGTH          

/*!
 *  \brief  Invalid component tag value as per ETSI EN 300 468 v1.6.1 (2004-11).
 */
#define ATMLIB_MPL_CAR_INVALID_COMPONENT_TAG         MHC_API_INVALID_COMPONENT_TAG

/*!
 *  \brief  Invalid media connection.
 */
#define ATMLIB_MPL_CAR_INVALID_MEDIA_CONNECTION     MHC_API_INVALID_MEDIA_CONNECTION

/*!
 *  \brief  Invalid PID value.
 */
#define ATMLIB_MPL_CAR_INVALID_PID                   MHC_API_INVALID_PID

/*!
 *  \brief  Invalid handle value.
 */
#define ATMLIB_MPL_CAR_INVALID_HANDLE                 MHC_API_INVALID_HANDLE

/*!
 *  \brief  Maximum string length.
 */
#define ATMLIB_MPL_CAR_MAX_STRING_LENGTH              MHC_API_MAX_STRING_LENGTH

/*!
 *  \brief  Maximum receiver byte mask length for named module.
 */
#define ATMLIB_MPL_CAR_MAX_RECV_MASK_LENGTH           MHC_API_MAX_RECV_MASK_LENGTH

/*!
 *  \brief  Default timeout value for application container in milliseconds.
 */
#define ATMLIB_MPL_CAR_DEFAULT_AC_TIMEOUT             MHC_API_DEFAULT_AC_TIMEOUT

/*!
 *  \brief  Default module timeout value in milliseconds.
 */
#define ATMLIB_MPL_CAR_DEFAULT_MODULE_TIMEOUT         MHC_API_DEFAULT_MODULE_TIMEOUT

/*!
 * \brief   Maximum number of application found in application container(8bits)
 */
#define ATMLIB_MPL_CAR_MAX_NUM_APPLICATIONS_IN_AC          MHC_MAX_NUM_APPLICATIONS_IN_AC

/*!
 *  \brief  Invalid user context.
 */
#define ATMLIB_MPL_CAR_INVALID_USER_CONTEXT            MHC_API_INVALID_USER_CONTEXT

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup fdm_apimhc_enums
 * @{
 */

/*!
 *  \brief  This enumeration lists different flags of session. It will be used
 *          by the client while creating a new session. This flags are bit wise
 *          values that can be ORed to set all the desired property of the session.
 */
typedef enum ATMLIB_MPL_CAR_SESSION_FLAG_
{
    ATMLIB_MPL_CAR_SESSION_FLAG_START = MHC_API_SESSION_FLAG_START,     /*!< 0. Not be used by client, It's
                                              only to validate the user input.*/
    ATMLIB_MPL_CAR_SESSION_FLAG_ACQUIRE_AC = MHC_API_SESSION_FLAG_ACQUIRE_AC,/*!< 1. This flag indicates that MHC
                                             shall acquired application container
                                             on session creation.Default behavior
                                             is not to acquire application
                                             container.
                                             Note: If this flag is set then
                                             application container timeout should
                                             be specified in the request*/
    ATMLIB_MPL_CAR_SESSION_FLAG_TS_BASED = MHC_API_SESSION_FLAG_TS_BASED,  /*< 2.  This flag indicates that client
                                             wants to create a TS-dependent
                                             session.Default behavior is to
                                             create service-dependent session.*/

    ATMLIB_MPL_CAR_SESSION_FLAG_END = MHC_API_SESSION_FLAG_END     /*!< 3. Not be used by client, It's
                                              only to validate the user input. */
} ATMLIB_MPL_CAR_SESSION_FLAG;


/*!
 *  \brief  This enumeration lists different types of sub-container of
 *          MH.Carousel.The type of SC is based on MHC specification reference[1].
 */
typedef enum ATMLIB_MPL_CAR_SC_TYPE_

{
    ATMLIB_MPL_CAR_SC_TYPE_START = MHC_API_SC_TYPE_START,               /*!< 0. Not be used by client, It's
                                            only to validate the user input.  */
    ATMLIB_MPL_CAR_SC_TYPE_APPLICATION_LIST = MHC_API_SC_TYPE_APPLICATION_LIST,  /*!< 1.Application list sub-container. */
    ATMLIB_MPL_CAR_SC_TYPE_VERSION_DELTA_LIST = MHC_API_SC_TYPE_VERSION_DELTA_LIST,/*!< 2.Version delta list sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_BD_ASSET_SET_LIST = MHC_API_SC_TYPE_BD_ASSET_SET_LIST, /*!< 3.BDL asset set list sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_NAMED_MODULES = MHC_API_SC_TYPE_NAMED_MODULES,     /*!< 4.Named modules sub-container.  */
    ATMLIB_MPL_CAR_SC_TYPE_MEDIA_LIST = MHC_API_SC_TYPE_MEDIA_LIST,        /*!< 5.Media list sub-container.  */
    ATMLIB_MPL_CAR_SC_TYPE_DELETED_MEDIA = MHC_API_SC_TYPE_DELETED_MEDIA,     /*!< 6.Deleted media sub-container. */
    ATMLIB_MPL_CAR_SC_TYPE_ENTITY_REPOSITORY = MHC_API_SC_TYPE_ENTITY_REPOSITORY, /*!< 7.Entity repository sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_DELETED_ENTITIES = MHC_API_SC_TYPE_DELETED_ENTITIES,  /*!< 8.Deleted entities sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_SCHEMAS = MHC_API_SC_TYPE_SCHEMAS,           /*!< 9.Schemas sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_DELETED_SCHEMAS = MHC_API_SC_TYPE_DELETED_SCHEMAS,   /*!< 10.Deleted schemas sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_BINARY_REPOSITORY = MHC_API_SC_TYPE_BINARY_REPOSITORY, /*!< 11.Binary repository sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_MODULES = MHC_API_SC_TYPE_MODULES,           /*!< 12.Modules sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_OFFERS = MHC_API_SC_TYPE_OFFERS,            /*!< 13.Offers sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_INVALID = MHC_API_SC_TYPE_INVALID,          /*!< 14.Invalid sub-container.
                                               This can be used to get the count
                                               or information about all
                                               sub-container.*/
    ATMLIB_MPL_CAR_SC_TYPE_END = MHC_API_SC_TYPE_END             /*!<  Not be used by client, It's
                                              only to validate the user input.*/
}ATMLIB_MPL_CAR_SC_TYPE;

/*!
 *  \brief  This enumeration lists different types of signal status
 */
typedef enum _ATMLIB_MPL_CAR_SIGNAL_STATUS_
{
    ATMLIB_MPL_SIGNAL_STATUS_START         = 0x00000000,			/*!< Not be used by client, It's
                                            							 only to validate the user input.  */
    ATMLIB_MPL_SIGNAL_STATUS_LOCKED        = 0x00000001,            /*!< signal is locked. */
    ATMLIB_MPL_SIGNAL_STATUS_NOT_LOCKED    = 0x00000002,            /*!< signal is lost. */
    ATMLIB_MPL_SIGNAL_STATUS_END           = 0xFFFFFFFF             /*!< Not be used by client, It's
                                            							 only to validate the user input.  */
}ATMLIB_MPL_SIGNAL_STATUS;

/*!
 *  \brief  Function pointer to the signal status listener. It receives signal status events an posts them to client task.
 *   Parameter description:
 *       xconn -         signal status event is generated for this xconn
 *       signal_status - Signal status Event, possible value are defined with enum ATMLIB_MPL_SIGNAL_STATUS.
 */
typedef void (*ATMLIB_MPL_CAR_SIGNAL_STATUS_LISTENER)(uint32_t xconn, ATMLIB_MPL_SIGNAL_STATUS signal_status);

/*!
 *  \brief  Function pointer to the common xconn listener. It receives signal status events an posts them to client task.
 *   Parameter description:
 *       xconn -         common xconnection. Value XCONNECTION_INVALID indicates that common xconn is closed.
 *                       non XCONNECTION_INVALID value indicates valid common xconn
 */
typedef void (*ATMLIB_MPL_CAR_CONNECTION_CHANGE_LISTENER)(uint32_t xconn);

/*! @} */

/*****************************************************************************/
/*** D E F I N I T I O N S ***************************************************/
/*****************************************************************************/

/**
 * @brief Return status of the MHC requests.
 */
#define ATMLIB_MPL_CAR_STATUS			MHC_API_STATUS

/**
 * @brief The structure to hold the client information. This information will
 *        be provided by the client during CreateClient() call. 
 */
#define ATMLIB_MPL_CAR_CLIENT_INFO		MHC_API_CLIENT_INFO

/**
 * @brief Unique handle to the client / session / module. This will be
 *          returned to the client on success. All the further interaction of
 *          client / session / module should be done using this handle.
 */
#define ATMLIB_MPL_CAR_HANDLE			MHC_API_HANDLE

/**
 * @brief Function pointer to the client listener.
 */
#define ATMLIB_MPL_CAR_CLIENT_LISTENER	MHC_API_CLIENT_LISTENER

/**
 * @brief This enumeration lists different types of handles.
 */
#define ATMLIB_MPL_CAR_HANDLE_TYPE		MHC_API_HANDLE_TYPE

/**
 * @brief Event values posted by MHC to the client via listener.
 */
#define ATMLIB_MPL_CAR_EVENT			MHC_API_EVENT

/**
 * @brief General tag used for all unknown data.
 */
#define ATMLIB_MPL_CAR_TAG				MHC_API_TAG

/******************************************************************************
###############################################################################
#     MHC Status codes either return as interface call or posted to client    #
###############################################################################
******************************************************************************/
#define ATMLIB_MPL_CAR_STATUS_OK                               MHC_API_STATUS_OK 
#define ATMLIB_MPL_CAR_STATUS_NOT_OK                           MHC_API_STATUS_NOT_OK
#define ATMLIB_MPL_CAR_STATUS_INVALID_PARAMETER                MHC_API_STATUS_INVALID_PARAMETER
#define ATMLIB_MPL_CAR_STATUS_INVALID_HANDLE                   MHC_API_STATUS_INVALID_HANDLE
#define ATMLIB_MPL_CAR_STATUS_INVALID_STATE                    MHC_API_STATUS_INVALID_STATE
#define ATMLIB_MPL_CAR_STATUS_MHC_ALREADY_INITIALIZED          MHC_API_STATUS_MHC_ALREADY_INITIALIZED
#define ATMLIB_MPL_CAR_STATUS_RESOURCE_CREATION_FAILED         MHC_API_STATUS_RESOURCE_CREATION_FAILED
#define ATMLIB_MPL_CAR_STATUS_MHC_NOT_INITIALIZED              MHC_API_STATUS_MHC_NOT_INITIALIZED
#define ATMLIB_MPL_CAR_STATUS_MEDIA_CONNECTION_LOST            MHC_API_STATUS_MEDIA_CONNECTION_LOST
#define ATMLIB_MPL_CAR_STATUS_MEDIA_CONNECTION_GAIN            MHC_API_STATUS_MEDIA_CONNECTION_GAIN
#define	ATMLIB_MPL_CAR_STATUS_BUFFER_INSUFFICIENT              MHC_API_STATUS_BUFFER_INSUFFICIENT
#define ATMLIB_MPL_CAR_STATUS_CLIENT_INVALID_APPLICATION_NAME  MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME
#define ATMLIB_MPL_CAR_STATUS_CLIENT_ALREADY_CREATED           MHC_API_STATUS_CLIENT_ALREADY_CREATED
#define ATMLIB_MPL_CAR_STATUS_CLIENT_MAX_CLIENTS_CREATED       MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED
#define ATMLIB_MPL_CAR_STATUS_SESSION_MAX_SESSIONS_CREATED     MHC_API_STATUS_SESSION_MAX_SESSIONS_CREATED
#define ATMLIB_MPL_CAR_STATUS_SESSION_INVALID_MEDIA_CONNECTION MHC_API_STATUS_SESSION_INVALID_MEDIA_CONNECTION
#define ATMLIB_MPL_CAR_STATUS_SESSION_IN_SUSPENDED_STATE       MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE
#define ATMLIB_MPL_CAR_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_SESSION_PURGING_IN_PROGRESS      MHC_API_STATUS_SESSION_PURGING_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_SESSION_NOT_IN_SUSPENDED_STATE   MHC_API_STATUS_SESSION_NOT_IN_SUSPENDED_STATE
#define ATMLIB_MPL_CAR_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS MHC_API_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_MODULE_MAX_MODULES_CREATED       MHC_API_STATUS_MODULE_MAX_MODULES_CREATED
#define ATMLIB_MPL_CAR_STATUS_MODULE_OPEN_REQUEST_IN_PROGRESS  MHC_API_STATUS_MODULE_OPEN_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_MODULE_ALREADY_MONITORED         MHC_API_STATUS_MODULE_ALREADY_MONITORED
#define ATMLIB_MPL_CAR_STATUS_MODULE_IN_SCHEDULED_STATE        MHC_API_STATUS_MODULE_IN_SCHEDULED_STATE
#define ATMLIB_MPL_CAR_STATUS_MODULE_IN_SUSPENDED_STATE        MHC_API_STATUS_MODULE_IN_SUSPENDED_STATE
#define ATMLIB_MPL_CAR_STATUS_MODULE_IN_UPDATING_STATE         MHC_API_STATUS_MODULE_IN_UPDATING_STATE
#define ATMLIB_MPL_CAR_STATUS_MODULE_CLOSE_REQUEST_IN_PROGRESS MHC_API_STATUS_MODULE_CLOSE_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_MODULE_PURGING_IN_PROGRESS       MHC_API_STATUS_MODULE_PURGING_IN_PROGRESS
#define ATMLIB_MPL_CAR_STATUS_MODULE_IN_CLOSED_STATE           MHC_API_STATUS_MODULE_IN_CLOSED_STATE
#define ATMLIB_MPL_CAR_STATUS_MODULE_IN_OPENED_STATE           MHC_API_STATUS_MODULE_IN_OPENED_STATE
#define ATMLIB_MPL_CAR_STATUS_MODULE_SIZE_INVALID              MHC_API_STATUS_MODULE_SIZE_INVALID
#define ATMLIB_MPL_CAR_STATUS_MODULE_BLOCK_SIZE_INVALID        MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID
#define ATMLIB_MPL_CAR_STATUS_AC_NOT_FOUND                     MHC_API_STATUS_AC_NOT_FOUND
#define ATMLIB_MPL_CAR_STATUS_AC_NOT_ACQUIRED                  MHC_API_STATUS_AC_NOT_ACQUIRED
#define ATMLIB_MPL_CAR_STATUS_SC_NOT_FOUND                     MHC_API_STATUS_SC_NOT_FOUND

/******************************************************************************
###############################################################################
#       MHC Defines for Events Posted to the Client Via Listener.             #
###############################################################################
******************************************************************************/

#define ATMLIB_MPL_CAR_EVENT_BASE                              ((MHC_API_EVENT)(MHC_API_EVENT_BASE))
#define ATMLIB_MPL_CAR_EVENT_MASK                              ((MHC_API_EVENT)(MHC_API_EVENT_MASK))
#define ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_FOUND          ((MHC_API_EVENT)(MHC_API_EVENT_CLIENT_APPLICATION_FOUND))
#define ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_NOT_FOUND      ((MHC_API_EVENT)(MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND))
#define ATMLIB_MPL_CAR_EVENT_CLIENT_DESTROY_REQUEST_STATUS     ((MHC_API_EVENT)(MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_SESSION_DESTROY_REQUEST_STATUS    ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_SESSION_SUSPEND_REQUEST_STATUS    ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_SESSION_RESUME_REQUEST_STATUS     ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_SESSION_AC_ACQUIRED               ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_AC_ACQUIRED))
#define ATMLIB_MPL_CAR_EVENT_SESSION_AC_TIMED_OUT              ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_AC_TIMED_OUT))
#define ATMLIB_MPL_CAR_EVENT_SESSION_AC_VERSION_CHANGED        ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_AC_VERSION_CHANGED))
#define ATMLIB_MPL_CAR_EVENT_SESSION_SUSPENDED                 ((MHC_API_EVENT)(MHC_API_EVENT_SESSION_SUSPENDED))
#define ATMLIB_MPL_CAR_EVENT_MODULE_OPENED                     ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_OPENED))
#define ATMLIB_MPL_CAR_EVENT_MODULE_TIMED_OUT                  ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_TIMED_OUT))
#define ATMLIB_MPL_CAR_EVENT_MODULE_CLOSE_REQUEST_STATUS       ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_MODULE_ACQUISITION_FAILED         ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_ACQUISITION_FAILED))
#define ATMLIB_MPL_CAR_EVENT_MODULE_DELETE_REQUEST_STATUS      ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS))
#define ATMLIB_MPL_CAR_EVENT_MODULE_VERSION_CHANGED            ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_VERSION_CHANGED))
#define ATMLIB_MPL_CAR_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS))
#define ATMLIB_MPL_CAR_EVENT_MODULE_UPDATE_IN_PROGRESS		   ((MHC_API_EVENT)MHC_API_EVENT_MODULE_UPDATE_IN_PROGRESS) 
#define ATMLIB_MPL_CAR_EVENT_SESSION_MODULE_VERSION_CHANGED_IN_AC ((MHC_API_EVENT)MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC) 
#define ATMLIB_MPL_CAR_EVENT_SESSION_MONITOR_MODULE_NOTIFY_STATUS ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS)) 
#define ATMLIB_MPL_CAR_EVENT_SESSION_CLIENT_MEMORY_INADEQUATE_STATUS    ((MHC_API_EVENT)(MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS)) 
																					


/*****************************************************************************/
/*** P U B L I C  A P I ******************************************************/
/*****************************************************************************/

/*****************************************************************************/
/*                     MH CAROUSEL GENERIC INTERFACES                        */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_GetVersionString
 *****************************************************************************/
 /*!
 *  \brief          This interface returns the current version of the MH
 *                  carousel as a NULL terminated string pointed to by
 *                  version_string parameter.
 *
 *                  Notes:
 *                  The string pointed to by version_string shall be used
 *                      as READ only. Client should take care not to modify
 *                      this value directly or indirectly.
 *
 *  \param[out]     version_string - Pointer to the version string.
 *                  Shall be used as read only.
 *
 *  \return         MHC_API_STATUS_OK - Request executed successfully.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_GetVersionString MHC_GetVersionString

/*****************************************************************************/
/*                     MH CAROUSEL GENERAL INTERFACES                        */
/*****************************************************************************/

/*****************************************************************************
 *  Function Name : FDM_API_MHC_Init
 ****************************************************************************/
 /*!
 *  \brief          Once the MHC enters active state (run level active) it is
 *                  ready for usage. At this point client/caller has to
 *                  initialize the interface using this interface. This
 *                  interface will enable all other interface that can be
 *                  used by client/caller to access MHC functionality.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_ALREADY_INITIALIZED - MHC is already
 *                          initialized.
 *
 *  \pre            MH carousel was at active run level.
 *
 *  \post           MH carousel interface ready for use.
 *
 *****************************************************************************/
typedef MHC_API_STATUS FDM_MHC_API_STATUS;
typedef MHC_API_TAG FDM_MHC_API_TAG;

SYSTEM_STATUS ATMLIB_MPL_CAR_Init(void *data);

/******************************************************************************
 *  Function Name : MHC_API_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the MH carousel interface.
 *                  It would destroy all the clients, sessions and module data.
 *                  MHC would release all the dynamically requested memory to
 *                  store module data.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *
 *  \pre            MH carousel was initialized and ready.
 *
 *  \post           MH carousel interface will be terminated.
 *
 *****************************************************************************/
SYSTEM_STATUS ATMLIB_MPL_CAR_Term(void *data);


/*****************************************************************************/
/*                              CLIENT INTERFACES                            */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : FDM_API_MHC_CLIENT_CreateClient
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new client with MH carousel
 *                  that can create session and request for modules.
 *                  Application name shall be provided for every client.
 *                  This is NULL terminated string not more than
 *                  "MHC_API_MAX_APPLICATION_NAME_LENGTH" (including NULL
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
 *                  client. Upon this event the client can a create session and
 *                  a request for the module.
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
MHC_API_STATUS ATMLIB_MPL_CAR_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle );

/******************************************************************************
 *  Function Name : FDM_API_MHC_CLIENT_AssignListener
 *****************************************************************************/
 /*!
 *  \brief          This interface will used to assign a new listener for the
 *                  given client. It can be used to register and unregister
 *                  the listener for the client. If the listener is 'NULL'
 *                  then MHC would remove the listener and it would not
 *                  notify client about any state change or error status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  If listener is set to NULL, MHC will stop all the event
 *                      notification. It is client responsibility to use this
 *                      value carefully.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      client_listener - New listener for the client. If NULL
 *                      then MHC will unregister the listener.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client listener will be updated.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_CLIENT_AssignListener MHC_API_CLIENT_AssignListener

/******************************************************************************
 *  Function Name : FDM_API_MHC_CLIENT_DestroyClient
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
 *                  "FDM_MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS" event.
 *
 *  \param[in]      client_handle - Valid client handle.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_CLIENT_DestroyClient MHC_API_CLIENT_DestroyClient


/******************************************************************************
 *  Function Name : FDM_API_MHC_CLIENT_GetApplicationInformation
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the total
 *                  number of application instances found in various active media
 *                  connections. This interface will provide the details of the
 *                  application including id, block_size, PID, root PID and root
 *                  timeout for each media connection.
 *
 *                  Caller shall provide enough memory (pointed by app_info)
 *                  to store app_info_count number of application details. The
 *                  total_app_info parameter will be updated by MHC to provide
 *                  the total number of application instances found by the MHC.
 *
 *                  If the caller does not provide sufficient memory to hold the
 *                  requested number of application details then MHC would set
 *                  the total_app_info to the total number of application instance
 *                  (found by MHC) and it will return
 *                  "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT" as status.
 *
 *                  To get the total number of application instances, client can
 *                  set app_info to null and app_info_count to '0' (zero), MHC
 *                  will set total_app_info to the total number of application
 *                  instances (found by MHC) and it will return
 *                  "FDM_MHC_API_STATUS_OK" as status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  Caller shall allocate the required memory to store the
 *                  application information.
 *
 *  \param[in]      client_handle - Valid client handle.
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
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid  handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - Once of the given
 *                          parameter is not valid.
 *                      FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT - Buffer is not
 *                          sufficient to store the requested number of
 *                          application information's.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_CLIENT_GetApplicationInformation MHC_API_CLIENT_GetApplicationInformation

/*****************************************************************************/
/*                              SESSION INTERFACES                           */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : FDM_API_MHC_SESSION_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new session for the given
 *                  client handle. It will return a session handle on
 *                  successful creation of the session. Once the session is
 *                  created it will be used to request required modules.
 *                  Each session create request must provide session
 *                  information through session_info parameter.
 *
 *                  This is a synchronous call.
 *
 *                  To create TS-based session, "FDM_MHC_API_SESSION_FLAG_TS_BASED"
 *                  flag must be set. In this case media connection and
 *                  application PID provided by the client is ignored by MHC.
 *
 *                  Notes:
 *
 *                  If the "FDM_MHC_API_SESSION_FLAG_ACQUIRE_AC" flag is set to TRUE
 *                  in session_info parameter then MHC will start acquiring
 *                  application container after session creation. Once the
 *                  application container is acquired or timed out, MHC will post
 *                  FDM_MHC_API_EVENT_SESSION_AC_ACQUIRED or
 *                  FDM_MHC_API_EVENT_SESSION_AC_TIMED_OUT respective events to the
 *                  client via listener. Acquired application container will be
 *                  monitored for version change by MHC. If this flag is not set
 *                  then MHC does not acquired application container.
 *
 *                  If the "FDM_MHC_API_SESSION_FLAG_TS_BASED" flag is set to TRUE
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
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_MAX_SESSIONS_CREATED - Maximum number of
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
#define ATMLIB_MPL_CAR_SESSION_CreateSession MHC_API_SESSION_CreateSession 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SESSION_AssignConnection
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
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid state.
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
#define ATMLIB_MPL_CAR_SESSION_AssignConnection MHC_API_SESSION_AssignConnection 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SESSION_SuspendSession
 *****************************************************************************/
 /*!
 *  \brief          The interface to suspend an active/created session.
 *                  This call will remove all the section filter request and
 *                  suspend all its module acquisition in progress. It will
 *                  not delete any module associated with the session.
 *
 *                  This is an asynchronous call that would post
 *                  "FDM_MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  No module request is deleted through this call.
 *                  Upon this call all the module acquisitions are suspended.
 *                  This call will not delete the partially collected module
 *                      data. Upon resume, if there is change in the module
 *                      version data, then it will flush the old data
 *                      otherwise continues its previous acquisition.
 *                  It will close all the files associated with the modules.
 *                  Session should be in CREATED state.
 *                  Session must be service-based.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in created state.
 *                  3. The given session is service-based.
 *
 *  \post           The session will be suspended.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SESSION_SuspendSession MHC_API_SESSION_SuspendSession 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SESSION_ResumeSession
 *****************************************************************************/
 /*!
 *  \brief          This interface is to resume a suspend session. This call
 *                  will resume all the module requested before. It will
 *                  schedule section filter request for all its module using
 *                  current media connection associated with the session.
 *
 *                  This is an asynchronous call that will post
 *                  "FDM_MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  If the current module version and partially collected
 *                      data version of the module does not match then it
 *                      will flush the old data and start the collection
 *                      a fresh, otherwise retains the old data.
 *                  Session should be in SUSPENDED state.
 *                  Session must a service-based.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *                  3. The given session is a service-based.
 *
 *  \post           The session will be resumed to active state.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SESSION_ResumeSession MHC_API_SESSION_ResumeSession 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SESSION_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete all the modules requested on the
 *                  session. Any further data request on the session will be
 *                  ignored.
 *                  This is asynchronous call that would post
 *                  "FDM_MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS" event along
 *                  with the status via listener.
 *
 *                  Note:
 *                  This will delete all the modules associated with the session.
 *                  There will no notification about the module deletion to the
 *                      client.
 *                  Module data stored in a memory will be freed by the MHC.
 *                  Module data stored in the files will be closed; it is the
 *                      responsibility of client to delete the files from HDD if
 *                      required.
 *                  File associated with the modules of this session must be
 *                      deleted by the client only after
 *                      "FDM_MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"
 *                      notification from MHC.
 *                  After this call client should not access any module data
 *                      pointer provided by MHC for the modules associated with
 *                      the session.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *
 *  \post           The given session will be deleted along with the
 *                  associated data.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SESSION_DestroySession MHC_API_SESSION_DestroySession 

/*****************************************************************************/
/*                             MODULE INTERFACES                          */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : FDM_API_MHC_MODULE_OpenModule
 *****************************************************************************/
 /*!
 *  \brief          This interface shall be used to acquire a new module or
 *                  open an existing module.
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and all other information set as per
 *                  module details. Upon success, MHC shall set module handle to
 *                  a valid value and places a request to acquire module data
 *                  from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC will post an event
 *                  with current module data.
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  will post an event with current module data.
 *
 *                  This is asynchronous call.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to
 *                  client via listener.
 *
 *                  It will post
 *                  "FDM_MHC_API_EVENT_MODULE_OPENED" or
 *                  "FDM_MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "FDM_MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "FDM_MHC_API_EVENT_MODULE_OPENED" event from MHC,
 *                  it can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "FDM_MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  If module to file was requested then client shall read the
 *                      file only after receiving
 *                      "FDM_MHC_API_EVENT_MODULE_OPENED" events.
 *                  If module to file was requested then upon
 *                      "FDM_MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, MHC will only close it.
 *                  Even on STB reset, it is the responsibility of client
 *                      to delete all the previously collected file (partially
 *                      /fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can
 *                      be null.
 *
 *  \param[in]      session_handle - Handle to a session on which
 *                  module is required.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it
 *                  is a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_info - Pointer to the module information.
 *                  This information will be used by the MHC to acquire
 *                  the section data belonging to the module.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is created successfully.
 *                  3. If the session is service-dependent then it must be in
 *                      created state.
 *                  4. If the session is TS-dependent then it must in created
 *                     or suspended state.
 *                  5. Maximum number of modules supported by MHC is not created.
 *
 *  \post           New / an existing module request will be added.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_MODULE_OpenModule MHC_API_MODULE_OpenModule 

/******************************************************************************
 *  Function Name : FDM_API_MHC_MODULE_CloseModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will close the opened module. The module
 *                  shall be closed by the client once the module data is
 *                  read by client as soon as possible.
 *
 *                  On close request, MHC will change the state of the module
 *                  to CLOSED.
 *
 *                  If the module was enabled for monitoring, then MHC will
 *                  schedule the module to get the new version data of the
 *                  module.
 *
 *                  This is an asynchronous call and will post
 *                  "FDM_MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Every open module request must be followed by close
 *                      request.
 *                  Module monitoring will be suspended till the module is
 *                      in opened state. On close request only module
 *                      monitoring will be enabled.
 *                  Close request will not delete module from MHC.
 *              	Modules which are opened successfully can only be closed.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested / opened successfully.
 *
 *  \post           Module moves to close state.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_MODULE_CloseModule MHC_API_MODULE_CloseModule 


/******************************************************************************
 *  Function Name : FDM_API_MHC_MODULE_MonitorModuleVersion
 *****************************************************************************/
 /*!
 *  \brief          MHC provides the option to monitor as specified in
 *                  FDM_MHC_API_MODULE_MONITOR_MODE enumeration.
 *
 *                  FDM_MHC_API_MODULE_MONITOR_MODE_ACQUIRE option is to be enabled
 *                  when monitoring and acquiring of version changes are required
 *                  for  more than once i.e on each version change MHC will notify
 *                  the client with FDM_MHC_API_EVENT_MODULE_VERSION_CHANGED  event
 *                  and MHC will continue to  monitor again for the next version
 *                  change. Monitoring is continued until monitor disable is performed.
 *
 *                  FDM_MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE option would monitor
 *                  and acquire only for one version change.
 *
 *                  FDM_MHC_API_MODULE_MONITOR_MODE_DISABLE is to disable the monitoring.
 *                  For any of the monitoring option, once monitoring is done
 *                  client should call disable explicitly.
 *
 *                  FDM_MHC_API_MODULE_MONITOR_MODE_NOTIFY option would monitor and
 *                  notify for version changes.
 *
 *                  To know if the monitor enable and disable request succeeded,
 *                  two different asynchronous events are posted to the client
 *                  via listener.
 *
 *                  On enabling monitoring MHC will process the request and return
 *                  the status of monitoring request. It would post an event based
 *                  on the request type, FDM_MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS
 *                  or FDM_MHC_API_EVENT_MODULE_MONITOR_MODE_ONCE_ACQUIRE_STATUS or
 *                  FDM_MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS to know whether the
 *                  request to monitor the module was successful or not.  The
 *                  payload of this event would give further information on the
 *                  exact status and for notify mode monitoring alone the payload
 *                  will be MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO. If monitoring
 *                  request is successful the return status in payload would contain
 *                  FDM_MHC_API_STATUS_OK and in unsuccessful case the return status
 *                  would be status other than FDM_MHC_API_STATUS_OK.
 *
 *                  On disabling non-notify mode monitoring MHC will process the
 *                  request and return the status of disable monitoring request.
 *                  It would post an event. FDM_MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS
 *                  or  which would state whether disable was successful or not.
 *                  The payload of this event would give further information on
 *                  the exact status. If disabling request is successful, the
 *                  return status in the payload would contain FDM_MHC_API_STATUS_OK
 *                  and if disable request fails, the return status in payload
 *                  will contain status other than FDM_MHC_API_STATUS_OK.
 *
 *                  On disabling notify mode monitoring MHC will process the request
 *                  and return the status of disable monitoring request. It would
 *                  post an event FDM_MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS
 *                  which would state whether disable was successful or not. The
 *                  payload of this event MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO
 *                  would give further information on the exact status and module
 *                  name for which monitoring was disabled. If disabling request
 *                  is successful, the return status in the payload would contain
 *                  FDM_MHC_API_STATUS_OK and if disable request fails, the return
 *                  status in payload will contain status other than FDM_MHC_API_STATUS_OK.
 *
 *                  Notes:
 *                  If module monitoring acquisition is enabled and MHC is
 *                      updating the new version data then client cannot open the
 *                      module during this period.
 *                  If Monitoring requested with option
 *                      FDM_MHC_API_MODULE_MONITOR_MODE_ACQUIRE, will continue till
 *                      client explicitly disables it.
 *                  For permanent (FDM_MHC_API_MODULE_MONITOR_MODE_ACQUIRE) monitoring
 *                      acquisition option, monitoring will be suspended once the
 *                      module is opened. It will resume on close module request
 *                      (automatically).  For (FDM_MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE)
 *                      one time monitoring, only if the next new version is yet
 *                      not acquired, monitoring will be suspended on open and
 *                      will resume on close module request automatically.
 *                  Client shall not open or read file (monitor_storage_location)
 *                      provided in monitoring call (in the case of module to
 *                      file request) until notified by MHC.
 *                  Upon event FDM_MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC client
 *                      can try acquiring the module through open module call if
 *                      that is an unopened module yet or through monitoring calls
 *                      if that is an opened module.
 *
 *  \param[in]      session_handle - Handle to a valid session.
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_mode - Monitor_mode as defined by
 *                      "FDM_MHC_API_MODULE_MONITOR_MODE" enumeration.
 *                      values are
 *                      FDM_MHC_API_MODULE_MONITOR_MODE_ACQUIRE - Enables monitoring
 *                              and acquire version changes until monitor disable
 *                              is called
 *                      FDM_MHC_API_MODULE_MONITOR_MODE_DISABLE -  This option is to
 *                              disable the monitoring
 *                      FDM_MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE -  Enables
 *                              monitoring and acquire only one version update.
 *                              The first version change alone will be acquired
 *                              and then monitoring will be disabled automatically
 *                      FDM_MHC_API_MODULE_MONITOR_MODE_NOTIFY - Enables monitoring
 *                              and notifies (acquisition will not be done here)
 *                              the version changes until monitor disable is called
 *                              but this will not acquire the version changes
 *
 *  \param[in]      using_AppContainer - To decide monitoring should happen using
 *                      application container or directly monitoring the module
 *                      itself by using a dedicated filter
 *
 *  \param[in]      monitor_storage_location - Pointer to the null-terminated
 *                      string pointing to the file path, if storage type of the
 *                      module is file (HDD / BFS / POSIX) or pointer to a client
 *                      memory (RAM memory). This storage location shall be used
 *                      to store the updated module data by MHC. This parameter
 *                      is valid only if the module is stored in the file
 *                      (HDD / BFS/ POSIX) or in client memory. Length of this
 *                      string (if it is file path) cannot be greater than
 *                      "FDM_MHC_API_MAX_FILE_PATH_LENGTH" including null character.
 *                      MHC will take a copy of this string hence client shall
 *                      free this memory after this function returns.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *                      FDM_MHC_API_STATUS_MODULE_ALREADY_MONITORED - If module is
 *                          already being monitored.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_MODULE_MonitorModuleVersion MHC_API_MODULE_MonitorModuleVersion


/******************************************************************************
 *  Function Name : FDM_API_MHC_MODULE_MonitorModule
 *****************************************************************************/
 /*!
 *  \brief          An interface to start and stop module monitoring. This
 *                  call will monitor module for version change(if enabled).
 *
 *                  Once there is new version information found, MHC will
 *                  post "FDM_MHC_API_EVENT_MODULE_VERSION_CHANGED" event to the
 *                  client along with new version number via listener.
 *
 *                  Upon the receipt of this event client can open the
 *                  module to read the new version data from MHC.
 *
 *                  If the module is stored in RAM (memory) then the MHC will
 *                  allocate memory for new data and stores the new module
 *                  data. In this case update_file_path parameter is not used
 *                  by MHC.
 *
 *                  If the module is stored in file (HDD/BFS) then client shall
 *                  provide another file (specified by update_file_path) which
 *                  shall be used by the MHC to store the updated module data.
 *                  It is assumed that client shall not opened or read this
 *                  file data till MHC notifies the client about version change
 *                  through an event.

 *                  Notes:
 *                  If module monitoring is enabled and MHC is updating the
 *                      new version data then client cannot open the module
 *                      during this period.
 *                  Monitoring request once will continue till client
 *                      explicitly disables it.
 *                  Monitoring will be suspended once the module is opened.
 *                      It will resume on close module request.
 *                  Client shall not open or read file provided in monitoring
 *                      call (update_file_path) in the case of module to file
 *                      request.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_module - TRUE/FALSE flag to enable and
 *                  disable module monitoring.
 *  \param[in]      update_file_path - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "FDM_MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_MODULE_MonitorModule MHC_API_MODULE_MonitorModule

/******************************************************************************
 *  Function Name : FDM_API_MHC_FDM_MODULE_DeleteModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete the module. This request will
 *                  free all the memory allocated to the module and close all
 *                  the opened files associated with the module.
 *
 *                  After this request module handle is no longer be valid
 *                  and should not be used by the client. The data pointer
 *                  given to the client for this module should not be
 *                  accessed after this call.
 *
 *                  This is an asynchronous call and will post
 *                  "FDM_MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Delete will only free the memory allocated by MHC for
 *                      the module and its data storage.
 *                  This call will only close the opened file for module; it
 *                      is the responsibility of client to delete the file
 *                      from HDD (if required).
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested successfully
 *
 *  \post           Module information will be deleted from MHC.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_FDM_MODULE_DeleteModule  MHC_API_MODULE_DeleteModule 


/*****************************************************************************/
/*                            ADVANCED INTERFACES                            */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : FDM_API_MHC_SC_GetCount
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to enquire about the
 *                  number of sub-container present in the application
 *                  container. This interface will provide the result based
 *                  on the session as each session will have it own application
 *                  container.
 *
 *                  This interface will return the number of sub-containers
 *                  present in an application container of the given session
 *                  (application container) based on the sub-container type.
 *                  This can be used by the client to allocate appropriate
 *                  memory to get sub-container details.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as FDM_MHC_API_SC_TYPE_INVALID (0xFF).
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "FDM_MHC_API_SC_TYPE "
 *                  enumeration.
 *  \param[out]     sc_count - Number of sub-container found as per user
 *                  request.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      FDM_MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SC_GetCount MHC_API_SC_GetCount 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SC_GetInfo
 *****************************************************************************/
 /*!
 *  \brief          This interface will try to return the requested number of
 *                  sub-containers information to the client based on the
 *                  sub-container type. This will return details of the
 *                  sub-container like id, type, length for each sub-container.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as FDM_MHC_API_SC_TYPE_INVALID.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory pointed by sc_info parameter must be assigned by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "FDM_MHC_API_SC_TYPE"
 *                  enumeration.
 *  \param[in]      sc_info_count - This is the number of sub-containers
 *                  requested by the client. This is also tells MHC the number
 *                  of sc_info structures pointed by *sc_info parameter
 *                  (memory assigned to *sc_info).
 *  \param[out]     sc_info - This points to the memory allocated by caller
 *                  (client) to store sub-container info. It will have enough
 *                  memory to hold sc_info_count number sub-container info.
 *                  Each sub-container has details like id, type, length which
 *                  will be copied from MHC to memory pointed by this parameter.
 *                  The actual number of sc info copied onto this memory is equal
 *                  to the minimum of sc_info_count and total_sc_info.
 *  \param[out]     total_sc_info  - After parsing the application container,
 *                  MHC will update this parameter to specify the total number
 *                  of sub-containers found in the application container.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      FDM_MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SC_GetInfo MHC_API_SC_GetInfo 

/******************************************************************************
 *  Function Name : FDM_API_MHC_SC_GetDataById
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container id. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container id.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container id.
 *                  Sub-container id is unique per container.
 *
 *                  The memory allocated to sc_buffer must a sufficient to hold
 *                  the complete sub-container data.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory to sc_buffer must be allocated by the client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_id - Sub-container id defined in the container.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT".  Once MHC has copied
 *                  the sub-container data, it will update this parameter to
 *                  the actual number of bytes copied (actual sub-container
 *                  length).
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *
 *  \param[out]     actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      FDM_MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SC_GetDataById MHC_API_SC_GetDataById 


/******************************************************************************
 *  Function Name : FDM_API_MHC_SC_GetDataByType
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container type. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container type.
 *
 *                  The memory pointed by sc_buffer shall be assigned by the
 *                  client.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container type.
 *                  Sub-container type cannot be FDM_MHC_API_SC_TYPE_INVALID for
 *                  this request.
 *
 *                  If there are multiple instances of sub-container of same
 *                  type then this interface will return the first occurrence
 *                  of it. Client must use MHC_API_SC_GetDataByID() interface
 *                  to get the required instance.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If there are multiple instances of sub-container of same
 *                      type then MHC will return always first occurrence of
 *                      this instances. Client should use
 *                      MHC_API_SC_GetDataByID() interface to get the
 *                      particular instance of sub-container.
 *                  Memory pointed by sc_buffer shall be assigned by client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type defined by MH Carousel
 *                  specification.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT".
 * \param[out]      actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      FDM_MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      FDM_MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_SC_GetDataByType MHC_API_SC_GetDataByType

/******************************************************************************
 *  Function Name : FDM_API_MHC_ACBR_GetObjectLength
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  length of the binary object present in the binary
 *                  repository sub-container. This can be used by client to
 *                  allocate appropriate memory to store binary objects.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the length of binary object. The
 *                  terminating condition for the object depends on the type of
 *                  the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                  container only after the acquired or update notification is
 *                  received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[out]     object_length - Length of the requested object type.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACBR_GetObjectLength MHC_API_ACBR_GetObjectLength 

/******************************************************************************
 *  Function Name : FDM_API_MHC_ACBR_GetObjectData
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  binary object data present in the binary repository
 *                  sub-container.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the binary data object. The
 *                  terminating condition for the object depends on the type
 *                  of the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If the given buffer is not sufficient to hold the complete
 *                      object then MHC will return the partial binary data
 *                      without any error status. Client must check the actual
 *                      object length parameter to check if only partial object
 *                      data was copied.
 *                  Binary repository sub-container present in application
 *                      container can only be parsed by MHC.
 *                  Memory pointed by buffer parameter shall be allocated by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[in]      buffer_length - Length of the buffer pointed to by the buffer
 *                  parameter.
 *  \param[out]     buffer - Pointer to store the binary object data. MHC will
 *                  search and copy the requested binary object on to the
 *                  memory pointed by this parameter. MHC will copy till the
 *                  end of the object or buffer_length number of bytes which
 *                  ever comes first.
 *  \param[out]     actual_object_length - MHC will update this parameter to
 *                  return the actual length of the object. This value can be
 *                  different from buffer_length.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACBR_GetObjectData MHC_API_ACBR_GetObjectData 

/******************************************************************************
 *  Function Name : FDM_API_MHC_ACNM_GetModuleCount
 *****************************************************************************/
 /*!
 *  \brief          This interface will provide the number of named modules
 *                  present in the named module list sub-container of the
 *                  application container. This shall be used by client to
 *                  allocate appropriate memory to store module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the number of modules found in
 *                  the named module list sub-container of the application
 *                  container.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[out]     module_count - This parameter will be filled by MHC to the
 *                  number of modules found in the named modules list
 *                  sub-container.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACNM_GetModuleCount MHC_API_ACNM_GetModuleCount 

/******************************************************************************
 *  Function Name : FDM_API_MHC_ACNM_GetModuleInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          The client can get the required module information from
 *                  named module list sub-container based on the module index
 *                  and count. Module index is zero based value with in named
 *                  module list sub-container. Client shall allocate sufficient
 *                  memory to store the requested number of module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the module information for the
 *                  given module index.  MHC will try to get module_count
 *                  number of modules starting from module_start_index. Module
 *                  index is the zero based value.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Client shall allocate sufficient memory to store the
 *                      requested number of module information
 *
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      module_start_index - Start index of the module.
 *  \param[in]      module_info_count - This is the maximum number of modules
 *                  requested by the caller (client). Caller should make sure
 *                  that enough memory is allocated to store module_count number
 *                  of module information.
 *  \param[out]     module_info - This should be the pointer to memory
 *                  allocated by client to store the module information. It
 *                  shall have enough memory to hold module_count number of
 *                  module information's.
 *  \param[out]     total_module_info - This will set to the total number of
 *                  module information's available in the named module
 *                  sub-container.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACNM_GetModuleInfoByIndex MHC_API_ACNM_GetModuleInfoByIndex 


/******************************************************************************
 *  Function Name : FDM_API_MHC_ACNM_OpenModuleByName
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module name. This is asynchronous call that will
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details including
 *                  module name, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC will post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  will post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "FDM_MHC_API_EVENT_MODULE_OPENED" or
 *                  "FDM_MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "FDM_MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "FDM_MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "FDM_MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module name should be a null terminating ASCII string.
 *                  Module name should match with module name provided in the
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "FDM_MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "FDM_MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_name - Name of the module in named module list
 *                  sub-container.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This tag value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACNM_OpenModuleByName MHC_API_ACNM_OpenModuleByName 

/******************************************************************************
 *  Function Name : FDM_API_MHC_ACNM_OpenModuleByIndex
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module index. This is asynchronous call that will
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details including
 *                  module index, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC will post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  will post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "FDM_MHC_API_EVENT_MODULE_OPENED" or
 *                  "FDM_MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "FDM_MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "FDM_MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "FDM_MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module index is zero based index of the module with in
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "FDM_MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "FDM_MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_index - Module index of the module in named module
 *                  list sub-container. This is a zero based value.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This tag value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *  \return         Returns the status of the request as FDM_MHC_API_STATUS.
 *                  Possible values are:
 *                      FDM_MHC_API_STATUS_OK - Request executed successfully.
 *                      FDM_MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      FDM_MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      FDM_MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      FDM_MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      FDM_MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      FDM_MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      FDM_MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
#define ATMLIB_MPL_CAR_ACNM_OpenModuleByIndex MHC_API_ACNM_OpenModuleByIndex 

/******************************************************************************
 *  Function Name : ATMLIB_MPL_CAR_RegisterSignalStatusCallback
 *****************************************************************************/
 /*!
 *  \brief          This interface will registers a callback for signal status events.
 *                  It can be used to register and unregister
 *                  the listener for the client. If the listener is 'NULL'
 *                  then CORE would remove the listener and it would not
 *                  notify client about any state change or error status.
 *
 *  \param[in]      state_cb_fn - New listener for the client. If NULL
 *                      then CORE would unregister the listener.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  Possible values are
 *                      ATMLIB_MPL_CAR_STATUS_OK - Request executed successfully.
 *                      ATMLIB_MPL_CAR_STATUS_ERROR - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterSignalStatusCallback(ATMLIB_MPL_CAR_SIGNAL_STATUS_LISTENER state_cb_fn);

/******************************************************************************
 *  Function Name : ATMLIB_MPL_CAR_RegisterXConnCallback
 *****************************************************************************/
 /*!
 *  \brief          This interface will registers a callback for common xconnection events.
 *                  It can be used to register and unregister
 *                  the listener for the client. If the listener is 'NULL'
 *                  then CORE would remove the listener and it would not
 *                  notify client about any state change or error status.
 *
 *  \param[in]      state_cb_fn - New listener for the client. If NULL
 *                      then CORE would unregister the listener.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  Possible values are
 *                      ATMLIB_MPL_CAR_STATUS_OK - Request executed successfully.
 *                      ATMLIB_MPL_CAR_STATUS_ERROR - Unknown error occurred.
 *
 *****************************************************************************/
SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterXConnCallback(ATMLIB_MPL_CAR_CONNECTION_CHANGE_LISTENER connection_cb_fn);

#ifdef __cplusplus
}
#endif

#endif /*_ATMLIB_MPL_CAROUSEL_H_  */
