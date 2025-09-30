/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef IPC_CLIENT_H
#define IPC_CLIENT_H

#include "system_common.h"
#include "ipc_common.h"
#include "systemutil_ctx.h"

/** @cond PUBLIC_API */

/**
@if STANDALONE_ICD
@mainpage IPC_CLIENT ICD Main Page
@par Darwin System Libraries Components
- @ref IPC_CLIENT
@endif
*/


/** @defgroup IPC_CLIENT IPC Client API
  * The IPC client API shall be used by client libraries to communicate, cross-process, with component instance(s).
  * A client library shall start communication with a component instance by first discovering that component instance through
  * the System Service Manager (SSM). Once the client library has decided which instance(s) of a component it wishes to contact
  * (in a networked environment there may be many instances of a specific component available) it shall obtain from SSM an
  * address to the control node on that component instance.
  *
  * The client library shall pass the control node address to IPC_CLIENT_Open() along with a statement of which interface
  * it wishes to contact on the component instance. Each connection on a specific interface between a component instance
  * and a client library shall be identified by an instance of IPC_ConnectionHandle. This handle shall be used when
  * sending messages to a component on a connection and when closing
  * the connection. The client library shall also pass a listener function to IPC_CLIENT_Open(). This listener function shall be used by IPC
  * to pass incoming messages on the connection to the client library.
  *
  * Each component should have an associated version number. This version number shall be returned by IPC_CLIENT_Open(). Each
  * client library should also have an associated version number. This version number shall be passed to IPC_CLIENT_Open() and in
  * turn shall be passed on to the component to which this client is making a connection. It is up to the client library and component
  * authors to determine what actions to take upon a version mismatch.
  */

/** @addtogroup IPC_CLIENT
  * @{
  */

#define IPC_CLIENT_STATUS_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_CLIENT_ID, SEVERITY_NONE,   0)) /*!< @brief Success status for IPC_CLIENT */

#define IPC_CLIENT_STATUS_ERROR \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_CLIENT_ID, SEVERITY_SEVERE, 1)) /*!< @brief Generic failure status for IPC_CLIENT */

#define IPC_CLIENT_STATUS_MESSAGE_TOO_LARGE \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_CLIENT_ID, SEVERITY_SEVERE, 2)) /*!< @brief The message to be sent was too large*/


/** @brief Client listener prototype {ASYNC}.
  * Prototype for the function called by IPC_CLIENT_Open() to transfer an
  * incoming message's contents.
  * @param[in] msgId A number, unique to this interface, which identifies this message.
  * @param[in] message The incoming message {SIZEPARAM(messageLen) SIZECONST(#IPC_MAX_MESSAGE_LENGTH)}.
  * @param[in] messageLen The length of the incoming message.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  * @note The message data shall only valid for the life of this listener function. The listener function should not block.
  */
typedef SYSTEM_STATUS (* IPC_CLIENT_Listener)(IPC_MessageId msgId,
                                              uint8_t *message,
                                              uint16_t messageLen,
                                              SYSTEMUTIL_CTX_Context ctx);

/** @brief Initialize IPC client interface.
  * Initializes the IPC component's client interface.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  */
SYSTEM_STATUS IPC_CLIENT_Init(void);

/** @brief Terminate the IPC client interface.
  * Terminates the IPC component's client interface.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  */
SYSTEM_STATUS IPC_CLIENT_Term(void);


/** @brief Creates a connection to an IPC connection.
  * This function shall create an IPC connection for a specific interface
  * between a client library and a component instance.
  * @param[in] ipcAddress Address for the component to connect to, as returned by SSM. Null terminated string {SIZENULL SIZECONST(UNDEFINED)}.
  * @param[in] interfaceName Name of the interface to connect to. Null terminated string {SIZENULL SIZECONST(UNDEFINED)}.
  * @param[in] clientVersion Version number of this client library.
  * @param[in] callback Function to be called with incoming message contents.
  * @param[out] handle A handle used to uniquely identify this connection to a component interface.
  * @param[out] componentVersion The version of the component instance to which this function is connecting.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  */
SYSTEM_STATUS IPC_CLIENT_Open(uint8_t *ipcAddress,
                                  uint8_t *interfaceName,
                                  uint8_t *connthreadinfoname,
                                  IPC_ClientVersion clientVersion,
                                  IPC_CLIENT_Listener callback,
                                  IPC_ConnectionHandle *handle,
                                  IPC_ComponentVersion *componentVersion);

/** @brief Sends an IPC message.
  * This function shall send an IPC message over a specific IPC connection. The message shall be uniquely
  * identified within an interface by a message id.
  * @param[in] handle The handle uniquely identifying this connection.
  * @param[in] msgId A number, unique to this interface, which identifies this message.
  * @param[in] message The message to be sent {SIZEPARAM(messageLen) SIZECONST(#IPC_MAX_MESSAGE_LENGTH)}.
  * @param[in] messageLen The message length.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  * @retval #IPC_CLIENT_STATUS_MESSAGE_TOO_LARGE
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time.
  */
SYSTEM_STATUS IPC_CLIENT_Send(IPC_ConnectionHandle handle,
                                  IPC_MessageId msgId,
                                  uint8_t *message,
                                  uint16_t messageLen);

/** @brief Closes a connection.
  * This function shall terminate an IPC connection and unregister the associated
  * listener function.
  * @param[in] handle The handle uniquely identifying this connection.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  */
SYSTEM_STATUS IPC_CLIENT_Close(IPC_ConnectionHandle handle);


/* @}*/

/** @endcond PUBLIC_API */

#endif
