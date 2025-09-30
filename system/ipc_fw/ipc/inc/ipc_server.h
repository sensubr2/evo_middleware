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

#ifndef IPC_SERVER_H
#define IPC_SERVER_H

#include "system_common.h"
#include "ipc_common.h"
#include "systemutil_ctx.h"

/** @cond PUBLIC_API */

/**
@if STANDALONE_ICD
@mainpage IPC_SERVER ICD Main Page
@par Darwin System Libraries Components
- @ref IPC_SERVER
@endif
*/

/** @defgroup IPC_SERVER IPC Server API
  * The IPC server API shall be used by components to communicate, cross-process, with their client libraries.
  * There shall be one IPC server instance per component instance that uses IPC. There may be multiple interfaces per
  * component. Each server can create one or more connections to one or more instances of IPC client.
  *
  * Upon creation or destruction of an IPC connection on a specific IPC Server instance, a control event listener function
  * shall be called. A component may use this listener function to maintain a record of the connections it currently has open.
  * Upon receipt of a message on an IPC connection an interface listener function shall be called, there shall be one such listener
  * per interface. The component shall extract the message and process it, or copy it within this listener function.
  * The buffer containing the message shall become invalid upon exit from the listener function.
  *
  * A component may send a message to a client library using the function IPC_SERVER_Send(). This message shall be
  * sent on a specific IPC connection.
  *
  * Each component shall have an associated version number, which shall be passed to IPC_SERVER_Create(). Each client library
  * shall also have an associated version number. The components version number shall be passed on to the client library, and
  * the client library's version number shall be passed back to the component. It is down to the client library and component
  * author to determine what action should be taken in the event of a version mismatch.
  *
  */

/** @addtogroup IPC_SERVER
  * @{
  */

#define IPC_SERVER_STATUS_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_SERVER_ID, SEVERITY_NONE,   0)) /*!< @brief Success status for IPC_SERVER. */

#define IPC_SERVER_STATUS_ERROR \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_SERVER_ID, SEVERITY_SEVERE, 1)) /*!< @brief Generic failure status for IPC_SERVER. */

#define IPC_SERVER_STATUS_MESSAGE_TOO_LARGE \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_SERVER_ID, SEVERITY_SEVERE, 2)) /*!< @brief The message to be sent was too large. */


/** @brief IPC_SERVER_AddressTag.
  * Structure defining the IPC control interface addresses for this component.
  */
typedef struct IPC_SERVER_AddressTag
{
    uint8_t *localAddress; /*!<@brief Address (NULL terminated string) used by client library on the same STB {SIZENULL SIZECONST(UNDEFINED)}. */
    uint8_t *remoteAddress; /*!<@brief Address (NULL terminated string) used by client library on remote STB {SIZENULL SIZECONST(UNDEFINED)}. */
} IPC_SERVER_Address;

/** @brief IPC_SERVER_Handle.
  * Handle to uniquely identify an IPC server instance. There should be one instance per component using IPC.
  */
typedef uint32_t IPC_SERVER_Handle;

/** @brief Event types that can be received on an IPC control interface. */
typedef enum IPC_SERVER_ControlEventTag
{
    IPC_SERVER_ControlEventUNDEF=0, /* Undefined values. */
    IPC_SERVER_ControlEventConnectionCreated, /*!<@brief An IPC connection has been created by a client library. */
    IPC_SERVER_ControlEventConnectionDestroyed, /*!<@brief An IPC connection has been terminated by a client library. */
    IPC_SERVER_ControlEventLastValue /* Last Value. */
} IPC_SERVER_ControlEvent;

/** @brief Listener function for IPC control events {ASYNC}.
  * Prototype for a function to be called upon receipt of an IPC control event.
  * @param[in] event An enum identifying the type of control event.
  * @param[in] interfaceName A string identifying the interface to which this event relates. Null terminated string {SIZENULL SIZECONST(UNDEFINED)}.
  * @param[in] clientVersion The version number of the client library from which this control message originated.
  * @param[in] conHandle The connection handle associated with this control event.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @note The interfaceName data shall only be valid for the life of this listener function.The listener function
  * should not block.
  */
typedef SYSTEM_STATUS (* IPC_SERVER_ControlListener)(IPC_SERVER_ControlEvent event,
                                                         uint8_t *interfaceName,
                                                         uint8_t *conntThreadInfoName,
                                                         IPC_ClientVersion clientVersion,
                                                         IPC_ConnectionHandle connectionHandle);

/** @brief Listener function for incoming IPC messages {ASYNC}.
  * Prototype for a function to be called upon receipt of an incoming IPC message on a specific interface.
  * @param[in] conHandle A handle uniquely identifying the connection between this component and the client library
  * instance that sent this message.
  * @param[in] msgId A number uniquely identifying this message within this interface.
  * @param[in] message The message data {SIZEPARAM(messageLen) SIZECONST(#IPC_MAX_MESSAGE_LENGTH)}.
  * @param[in] messageLen The length of the message data.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @note The message data shall only valid for the life of this listener function. The listener function should not block.
  */
typedef SYSTEM_STATUS (* IPC_SERVER_InterfaceListener)(IPC_ConnectionHandle connectionHandle,
                                                       IPC_MessageId msgId,
                                                       uint8_t *message,
                                                       uint16_t messageLen,
                                                       SYSTEMUTIL_CTX_Context ctx);

/** @brief Initialise the IPC server interface.
  * Initialises the IPC component's server interface.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPC_SERVER_Init(void);

/** @brief Terminate the IPC server interface.
  * Terminates the IPC component's server interface.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPC_SERVER_Term(void);


/** @brief Create an instance of IPC Server.
  * This function shall create an instance of IPC server.
  * @param[in] componentName Name of the server component. Null terminated string {SIZENULL SIZECONST(UNDEFINED)}.
  * @param[in] version Version number of the server component.
  * @param[in] callback Listener function to be called upon reception of incoming IPC connection events.
  * @param[out] address A structure identifying the control node(s) of this components IPC server, this MUST be passed on to SSM.
  * @param[out] serverHandle An identifier uniquely identifying this IPC server instance.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @note There should only ever be one active IPC server per component in a given process.
  */
SYSTEM_STATUS IPC_SERVER_Create(uint8_t const *componentName,
                                    IPC_ComponentVersion version,
                                    IPC_SERVER_ControlListener callback,
                                    uint32_t server_comp_name_index,
                                    IPC_SERVER_Address *address,
                                    IPC_SERVER_Handle *serverHandle);

/** @brief Exposes an interface on this component.
  * Add an interface to this IPC Server. IPC connections are a logical link between a client library instance
  * and an interface on a component.
  * @param[in] serverHandle Unique identifier of this IPC server instance.
  * @param[in] interfaceName The name of this interface. Null terminated string {SIZENULL SIZECONST(UNDEFINED)}.
  * @param[in] callback Function to be called on reception of incoming messages on this interface.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPC_SERVER_AddInterface(IPC_SERVER_Handle serverHandle,
                                        const uint8_t *interfaceName,
                                        IPC_SERVER_InterfaceListener callback);

/** @brief Send a message on a specific IPC connection.
  * @param[in] conHandle A handle uniquely identify an IPC connection.
  * @param[in] msgId A number uniquely identifying this message within this interface.
  * @param[in] message The message data to be sent {SIZEPARAM(bytesLength) SIZECONST(#IPC_MAX_MESSAGE_LENGTH)}.
  * @param[in] bytesLength The message length.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @retval #IPC_SERVER_STATUS_MESSAGE_TOO_LARGE
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time.
  */
SYSTEM_STATUS IPC_SERVER_Send(IPC_ConnectionHandle conHandle,
                                    IPC_MessageId msgId,
                                    const uint8_t *message,
                                    uint16_t bytesLength);

/** @brief Terminate an IPC server.
  * This will destroy all interfaces connected with the server.
  * @param[in] serverHandle A unique identifier of this IPC server instance.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPC_SERVER_Terminate(IPC_SERVER_Handle serverHandle);

/** @brief Close the client resource in server side by self.
  * This will destroy the client connection for the given connection handle
  * @param[in] Client connection handle
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPC_SERVER_CloseClientConnection(IPC_ConnectionHandle conHandle);

/** @}*/

/** @endcond PUBLIC_API */

#endif

