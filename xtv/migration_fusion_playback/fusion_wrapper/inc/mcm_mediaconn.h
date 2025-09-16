/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/**
@if STANDALONE_ICD
@mainpage MCM_MEDIACONN ICD Main Page
@par Darwin Platform Components
- @ref MCM_MEDIACONN
@endif
*/

#ifndef MCM_MEDIACONN_H_
#define MCM_MEDIACONN_H_

#include <stdint.h>
#include "systemobject.h"
#include "systemlocator.h"
#include "system_exception.h"
#include "mcm_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @defgroup MCM_MEDIACONN  MCM_MEDIACONN : MCM Media Connection control interface functions
 *
 * @cond PRIVATE_API
 * @addtogroup MCM_MEDIACONN
 * @{
 *  @defgroup MCM_API MCM_API : General control interface for Media Connection Management component
 *  @ingroup MCM_MEDIACONN
 * @}
 * @endcond
 *
 * @ingroup MediaServices
 */

/** @cond PUBLIC_API */

/**
 * @addtogroup MCM_MEDIACONN
 * @{
 *
 * The Media Connection Management (MCM) component allows clients to control the playback of
 * live and recorded content and to perform recording of content and data through the
 * use of media connections. Different types of media connection allow content to be
 * streamed between different devices within the system.
 * The MCM component orchestrates the actions of other device management components within the
 * system in order to control the life cycle of a media connection and the flow of content
 * within the media connection. Additionally, the MCM component is responsible for routing
 * Media Status Objects and Media Selection Objects between clients of the MCM and the relevant
 * device management components within the system.
 *
 */

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
  *  changes in the state of Media Connections. The function is registered
  *  with the MCM via the MCM_MEDIACONN_RegisterStateListener() method. {ASYNC}
  *
  *  @param[in] h_media_connection Media Connection handle which has
  *                                undergone a state transition.
  *  @param[in] state The state that the Media Connection has transitioned
  *                   to, or in the case of an error, was trying to
  *                   transition to.
  *  @param[in] status State transition status.
  *
  *  @retval void
  *
  *  @sa MCM_MEDIACONN_RegisterStateListener()
  *  @sa MCM_MEDIACONN_UnRegisterStateListener()
  */
/*===========================================================================*/
typedef     void        (*MCM_MEDIACONN_LISTENER_STATE)    (MCM_MEDIACONN_HANDLE h_media_connection,
                                                            MCM_MEDIACONN_STATE state,
                                                            SYSTEM_EXCEPTION_Type status);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
  *  changes in the status of an activity on a Media Connection. The function is registered
  *  with the MCM via the #MCM_MEDIACONN_RegisterListenerMso() method.
  *  This listener will be called when MCM receives a Media Status Object from a
  *  Device Manager {ASYNC}.
  *
  *  @param[in] h_media_connection Media Connection handle on which the activity has
  *                                undergone a status change.
  *  @param[in] mso_type The type of media status object.
  *  @param[in] mso_status State transition status, usually
  *                        SYSTEMOBJECT_STATUS_OK indicating that the status has
  *                        changed, otherwise an error.
  *  @param[in] mso_handle The handle to the Media Status Object.
  *
  *  @retval void
  *
  *  @sa MCM_MEDIACONN_RegisterListenerMso()
  *  @sa MCM_MEDIACONN_UnRegisterListenerMso()
  */
/*===========================================================================*/
typedef     void        (*MCM_MSO_LISTENER)    (MCM_MEDIACONN_HANDLE h_media_connection,
                                                SYSTEMOBJECT_TYPE mso_type,
                                                SYSTEM_STATUS mso_status,
                                                SYSTEMOBJECT_HANDLE mso_handle);

/* @} */



/******************************************************************************/

/**
 * @addtogroup MCM_MEDIACONN
 * @{
 */

/*===========================================================================*/
/**  @brief Initialises the MCM_MEDIACONN Interface. All clients should call
  *         this before calling any other functions on the interface.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MCM_MEDIACONN Interface. All clients should call
  *         this after the interface is no longer needed.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Term(void);

/*===========================================================================*/
/**  @brief Allows clients to open a session with MCM.
  *
  *
  *  @param[out] session_handle The handle for this session with MCM.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre
  *  @post If successful MCM has created a session and handed back a session_handle
  *        to the calling client.
  *
  *  @sa #MCM_MEDIACONN_CloseSession
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_OpenSession(MCM_MEDIACONN_SESSION* session_handle);



/*===========================================================================*/
/**  @brief Allows clients to close an open session.
  *
  *
  *  @param[in] session_handle The handle for this session with MCM.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The specified session must be open, the client must un-register all
  *  listeners previously registered in this Session.
  *  @post If successful MCM has closed the specified session. All listeners
  *  registered with the session are no longer active in MCM.
  *
  *  @sa #MCM_MEDIACONN_OpenSession
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_CloseSession(MCM_MEDIACONN_SESSION session_handle);


/*===========================================================================*/
/**  @brief Instructs the MCM to create a Media Connection between
  *  the given source and destination locators.
  *  This call is synchronous.
  *
  *  @param[in] session_handle The MCM session on which this Media connection is to be created.
  *  @param[in] mc_type Media Connection type to create.
  *  @param[in] source_locator The Media Connection's source location.
  *  @param[in] destination_locator The Media Connection's destination location.
  *  @param[in] mdm_handle MDM device handle for this Media Connection.
  *  @param[out] *h_media_connection Media Connection handle that has been
  *                                  created for the new Media Connection.
  *                                  {SIZECONST(1)}
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The MDM has been queried via MDM_RESOURCE_QueryConcurrency() and
  *  this type of Media Connection is currently possible.
  *  @post If successful MCM has generated a MCM_MEDIACONN_HANDLE and returned it to the caller.
  *
  *  @sa #MCM_MEDIACONN_STATE_OPENED
  *  @sa MDM_RESOURCE_QueryConcurrency
  *  @sa #MCM_MEDIACONN_Destroy
  *  @sa #MCM_MEDIACONN_Prepare
  *
  *  @deprecated - This API has been deprecated and will be removed from the interface
  *                in a future revision.
  *                Please use  MCM_MEDIACONN_CreateEx
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Create(MCM_MEDIACONN_SESSION session_handle,
                                   MCM_MEDIACONN_TYPE mc_type,
                                   SYSTEMLOCATOR_Handle source_locator,
                                   SYSTEMLOCATOR_Handle destination_locator,
                                   uint32_t mdm_handle,
                                   MCM_MEDIACONN_HANDLE *h_media_connection);


/*===========================================================================*/
/**  @brief Instructs the MCM to create a Media Connection between
  *  the given source and destination locators.
  *  This call is synchronous.
  *
  *  @param[in] session_handle The MCM session on which this Media connection is to be created.
  *  @param[in] mc_type Media Connection type to create.
  *  @param[in] source_locator The Media Connection's source location.
  *  @param[in] destination_locator The Media Connection's destination location.
  *  @param[in] mdm_handle MDM device handle for this Media Connection.
  *  @param[out] *h_media_connection Media Connection handle that has been
  *                                  created for the new Media Connection.
  *                                  {SIZECONST(1)}
  *  @param[in] obj_handle systemobject to pass on to device managers when the mc gets created.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The MDM has been queried via MDM_RESOURCE_QueryConcurrency() and
  *  this type of Media Connection is currently possible.
  *  @post If successful MCM has generated a MCM_MEDIACONN_HANDLE and returned it to the caller.
  *
  *  @sa #MCM_MEDIACONN_STATE_OPENED
  *  @sa MDM_RESOURCE_QueryConcurrency
  *  @sa #MCM_MEDIACONN_Destroy
  *  @sa #MCM_MEDIACONN_Prepare
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_CreateEx(MCM_MEDIACONN_SESSION session_handle,
                                     MCM_MEDIACONN_TYPE mc_type,
                                     SYSTEMLOCATOR_Handle source_locator,
                                     SYSTEMLOCATOR_Handle destination_locator,
                                     uint32_t mdm_handle,
                                     MCM_MEDIACONN_HANDLE *h_media_connection,
                                     SYSTEMOBJECT_HANDLE obj_handle);


/*===========================================================================*/
/**  @brief Instructs the MCM to prepare the media connection before a Run Command.
 *
 * During the request to prepare the connection, the CDI devices are connected
 * and configured to form a device chain which will be used for streaming between
 * source and destination. When a device manager has completed all its actions in
 * preparation for running the Media Connection, it responds to MCM with
 * 'Prepared'.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MCM_MEDIACONN_STATUS_OK upon successful completion.
 *  @retval #MCM_MEDIACONN_STATUS_ERROR on any error.
 *
 *  @pre A call to #MCM_MEDIACONN_Create has been successfully completed for this
 *       Media Connection.
 *  @post If successful, the MCM logged the request to prepare it device managers.
 *        Preparation is an asynchronous operation, and when completed the MCM will
 *        notify it client(s) via the registered listener(s).
 *
 *  @sa #MCM_MEDIACONN_Free
 *  @sa #MCM_MEDIACONN_RegisterStateListener()
 *  @sa #MCM_MEDIACONN_LISTENER_STATE
 *  @sa #MCM_MEDIACONN_STATE_PREPARED
 */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Prepare(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief Instructs the MCM to run the specified Media Connection. The MCM
  *  will attempt to run the devices for the specified connection, via the
  *  respective device management components.
  *
  *  @param[in] h_media_connection Media Connection handle.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The specified Media Connection is currently in the prepared state.
  *  @post The MCM will notify the outcome of its attempt to run / start the
  *  Media Connection's associated devices to registered clients.
  *
  *  @sa #MCM_MEDIACONN_Stop
  *  @sa #MCM_MEDIACONN_RegisterStateListener
  *  @sa #MCM_MEDIACONN_LISTENER_STATE
  *  @sa #MCM_MEDIACONN_STATE_RUNNING
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Run(MCM_MEDIACONN_HANDLE h_media_connection);



/*===========================================================================*/
/**  @brief Instructs the MCM to stop the specified Media Connection. The MCM
  *  will attempt to stop the devices it has associated with the specified Media
  *  Connection, via the respective device management components.
  *
  *  @param[in] h_media_connection Media Connection handle.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The specified Media Connection is currently in the prepared, running,
  *  or suspended state.
  *  @post The MCM will notify the outcome of its attempt to stop the
  *  Media Connection's associated devices to registered clients.
  *
  *  @sa #MCM_MEDIACONN_Run
  *  @sa #MCM_MEDIACONN_Free
  *  @sa #MCM_MEDIACONN_RegisterStateListener
  *  @sa #MCM_MEDIACONN_LISTENER_STATE
  *  @sa #MCM_MEDIACONN_STATE_STOPPED
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Stop(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief Instructs the MCM to free the device chain on the specified Media
  *  Connection.
  *
  *  @param[in] h_media_connection Media Connection handle.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The specified Media Connection is currently in a valid state.
  *  @post The MCM will notify the outcome of its attempt to free the device chain
  *  on the specified Media Connection to its registered clients.
  *
  *  @sa #MCM_MEDIACONN_Stop
  *  @sa #MCM_MEDIACONN_Destroy
  *  @sa #MCM_MEDIACONN_RegisterStateListener()
  *  @sa #MCM_MEDIACONN_LISTENER_STATE
  *  @sa #MCM_MEDIACONN_STATE_FREED
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Free(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief Instructs the MCM to destroy the specified Media Connection. The
  *  MCM will un-assign all devices from the Media Connection, via the
  *  respective device management components and destroy its internal
  *  references to said Media Connection.
  *  This call is synchronous.
  *
  *  @param[in] h_media_connection Media Connection handle.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if request is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre The specified Media Connection is currently in the stopped state.
  *  @post The MCM will notify the outcome of its attempt to un-assign the
  *  Media Connection's devices and destroy its internal references to
  *  registered clients.
  *
  *  @sa #MCM_MEDIACONN_Create
  *  @sa #MCM_MEDIACONN_Stop
  *  @sa #MCM_MEDIACONN_RegisterStateListener
  *  @sa #MCM_MEDIACONN_LISTENER_STATE
  *  @sa #MCM_MEDIACONN_STATE_CLOSED
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_Destroy(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief Allows a client to register a listener with the MCM that is invoked
  *         when a Media Connection's state changes.
  *         The MCM will notify the listener when the state of one of its
  *         Media Connections changes. This will usually be as a result
  *         of a client making a state change request, but can also be because
  *         of external influences, i.e. signal lock is lost.
  *
  *  @param[in] session_handle The MCM session on which this listener is to be registered.
  *  @param[in] mc_state_listener Pointer to client-supplied listener function.
  *
  *  @retval  #MCM_MEDIACONN_STATUS_OK if registration of the listener function is successful.
  *  @retval  #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @pre
  *  @post The listener function has been successfully registered with the MCM.
  *
  *  @sa #MCM_MEDIACONN_LISTENER_STATE
  *  @sa #MCM_MEDIACONN_STATE
  *  @sa #MCM_MEDIACONN_Prepare
  *  @sa #MCM_MEDIACONN_Run
  *  @sa #MCM_MEDIACONN_Free
  *  @sa #MCM_MEDIACONN_Stop
  *  @sa #MCM_MEDIACONN_UnRegisterStateListener
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_RegisterStateListener(MCM_MEDIACONN_SESSION session_handle,
                                                  MCM_MEDIACONN_LISTENER_STATE mc_state_listener);



/*===========================================================================*/
/**  @brief Allows MCM clients to un-register a listener with the MCM for changes
  *  in state on media connections.
  *
  *  @param[in] session_handle The MCM session on which this listener is to be unregistered.
  *  @param[in] listener The listener to remove.
  *
  *  @retval #MCM_MEDIACONN_STATUS_OK upon successful completion.
  *  @retval #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @post If successful the MCM has unregistered the specified listener.
  *
  *  @sa #MCM_MEDIACONN_RegisterStateListener
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_UnRegisterStateListener(MCM_MEDIACONN_SESSION session_handle,
                                                    MCM_MEDIACONN_LISTENER_STATE listener);



/*===========================================================================*/
/**  @brief Allows MCM clients to register a listener with the MCM for notifications
  *  of Media Status objects.
  *  The MCM will notify the listener when it receives an updated Media Status Object.
  *
  *  @param[in] session_handle The MCM session on which this listener is to be registered.
  *  @param[in] listener    Listener for Media Status object within this session. The
  *                         registered listener will be notified on changes on MSOs for
  *                         media connections within this session.
  *
  *  @retval #MCM_MEDIACONN_STATUS_OK upon successful completion.
  *  @retval #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @post If successful the MCM has registered the specified listener in the specified MCM Session.
  *
  *  @sa MCM_MEDIACONN_OpenSession()
  *  @sa MCM_MEDIACONN_UnRegisterListenerMso()
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_RegisterListenerMso(MCM_MEDIACONN_SESSION session_handle,
                                                MCM_MSO_LISTENER listener);


/*===========================================================================*/
/**  @brief Allows MCM clients to un-register a listener with the MCM for status information
  *  of the specified Media Connection activity.
  *
  *  @param[in] session_handle The MCM session on which this listener is to be un-registered.
  *  @param[in] listener    The listener function to remove which was registered
  *                         in a previous call to #MCM_MEDIACONN_RegisterListenerMso().
  *
  *  @retval #MCM_MEDIACONN_STATUS_OK upon successful completion.
  *  @retval #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @post If successful the MCM has unregistered the specified listener.
  *
  *  *  @sa MCM_MEDIACONN_RegisterListenerMso()
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_UnRegisterListenerMso(MCM_MEDIACONN_SESSION session_handle,
                                                  MCM_MSO_LISTENER listener);




/*===========================================================================*/
/**  @brief Allows MCM clients to update the Media Selection Object for the specified
  *  Media Connection on a MCM session.
  *
  *  @param[in] h_media_connection  The media connection to which this Media
  *                                 Selection object relates.
  *  @param[in] mso_handle Handle to the media selection object.
  *
  *  @retval #MCM_MEDIACONN_STATUS_OK upon successful completion.
  *  @retval #MCM_MEDIACONN_STATUS_ERROR on any error.
  *
  *  @post If successful MSO has cached the MSO object either for its own use
  *  or to be routed onto another component or both.
  */
/*===========================================================================*/
SYSTEM_STATUS MCM_MEDIACONN_UpdateMediaSelectionObject(MCM_MEDIACONN_HANDLE h_media_connection,
                                                       SYSTEMOBJECT_HANDLE mso_handle);

/* @} */

/** @endcond */

#ifdef __cplusplus
}
#endif
#endif  /* MCM_MEDIACONN_H_ */



