/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#ifndef IPC_WRAPPER_H
#define IPC_WRAPPER_H

#include "stdbool.h"
#include "memman_api.h"
#include "ipc_server.h"
#include "ipc_client.h"

/**
 * @brief Initialise IPC wrapper return status
 */
#define IPC_WRAPPER_STATUS_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_WRAPPER_ID, SEVERITY_NONE,   0)) /*!< @brief Success status for IPC_WRAPPER. */

#define IPC_WRAPPER_STATUS_ERROR \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPC_WRAPPER_ID, SEVERITY_SEVERE, 1)) /*!< @brief Generic failure status for IPC_WRAPPER. */

/**
 * @brief Initialise IPC wrapper.
 * @param[in] is_server To know if it is from client / server
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Can be called either by IPC client / server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_Init(bool is_server);

/**
 * @brief Create IPC wrapper server instance.
 * @param[in] componentName Component name
 * @param[in] version Version information
 * @param[in] callback Control listener
 * @param[in] address IPC Server address
 * @param[out] serverHandle Server handle
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCreate(uint8_t const *componentName,
                                       IPC_ComponentVersion version,
                                       IPC_SERVER_ControlListener callback,
                                       uint32_t server_comp_name_index,
                                       IPC_SERVER_Address *address,
                                       IPC_SERVER_Handle *serverHandle);

/**
 * @brief Add IPC wrapper server interface
 * @param[in] serverHandle Server handle
 * @param[in] interfaceName The server interface name
 * @param[in] callback The IPC server interface callback
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerAddInterface(IPC_SERVER_Handle serverHandle,
                                             const uint8_t *interfaceName,
                                             IPC_SERVER_InterfaceListener callback);

/**
 * @brief IPC wrapper send message
 * @param[in] conHandle Connection handle sent by the client
 * @param[in] msgId message Id.
 * @param[in] message The message itself
 * @param[in] bytesLength Length of message to send
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerSend(IPC_ConnectionHandle conHandle,
                                     IPC_MessageId msgId,
                                     const uint8_t *message,
                                     uint16_t bytesLength);

/**
 * @brief IPC wrapper client open
 * @param[in] ipcAddress Server IPC address to get connected to
 * @param[in] interfaceName Server interface name that we are interested to connect to
 * @param[in] clientVersion Client version
 * @param[in] callback Client interface callback
 * @param[out] handle Connection handle
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC client interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ClientOpen(uint8_t *ipcAddress,
                                     uint8_t *interfaceName,
                                     uint8_t *connthreadinfoname,
                                     IPC_ClientVersion clientVersion,
                                     IPC_CLIENT_Listener callback,
                                     IPC_ConnectionHandle *handle,
                                     IPC_ComponentVersion *componentVersion);

/**
 * @brief IPC wrapper send message from client to server
 * @param[in] conHandle Connection handle sent by the client
 * @param[in] msgId message Id.
 * @param[in] message The message itself
 * @param[in] messageLen Length of message to send
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC client interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ClientSend(IPC_ConnectionHandle handle,
                                     IPC_MessageId msgId,
                                     uint8_t *message,
                                     uint16_t messageLen);

/**
 * @brief IPC wrapper close client instance
 * @param[in] conHandle Connection handle sent by the client
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC client interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ClientClose(IPC_ConnectionHandle handle);

/**
 * @brief IPC wrapper terminate function
 * @param[in] is_server Tells if this is a server / client
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called either by IPC client / server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_Term(bool is_server);

/**
 * @brief IPC wrapper terminate server
 * @param[in] serverHandle Server handle
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 *
 * Will be called by IPC server interface.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerTerminate(IPC_SERVER_Handle serverHandle);

/**
 * IPC Server close connected client connection
 * @param conHandle - client connection handle
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCloseClientConnection(IPC_ConnectionHandle conHandle);

#endif


