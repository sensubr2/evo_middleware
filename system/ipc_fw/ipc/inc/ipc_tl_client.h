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

#ifndef IPCTL_CLIENT_H
#define IPCTL_CLIENT_H

#include "systemutil_ctx.h"
#include "ipc_common.h"
#include "ipc_tl_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise IPC_TL client interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_CLIENT_Init(void);

/**
 * @brief Terminate IPC_TL client interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_CLIENT_Term(void);

/**
  * @brief Connect a client to a server
  * @param[in] componentName The unique name of the server to connect to
  * @param[out] clientHandle A handle to use to identify this component in
  * subsequent calls
  * @param[in] clientContext A SYSTEMUTIL context to be used for memory
  * allocation and free operations for this client.
  * @param[out] fd Unused in current implementation - reserved for future use.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Open(uint8_t const *componentName,
                                 IPC_TL_Handle *clientHandle,
                                 SYSTEMUTIL_CTX_Context clientContext,
                                 int * fd);

/**
  * @brief Receives a message from a server. This is a synchronous call.
  * @param[in] clientHandle The handle of the client to receive the message
  * @param[in] timeout The length of time in milliseconds to wait before timing
  * out. Use #IPC_TL_WAIT_FOREVER to wait indefinitely.
  * @param[out] message Will be populated with the incoming message. The memory
  * for the message is allocated using the SYSTEMUTIL context provided to
  * IPC_TL_CLIENT_Open and must be freed by the client.
  * @param[out] msg_size Size of the message received.
  * @param[out] eventId A unique identifier for this message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  * @retval #IPC_TL_STATUS_TIMEOUT on timeout.
  */ 
SYSTEM_STATUS IPC_TL_CLIENT_Receive(IPC_TL_Handle clientHandle,
                                    uint32_t timeout,
                                    uint8_t **message,
                                    uint16_t *msg_size,
                                    uint32_t *eventId);

/** @brief Sends a message to the server. This is a synchronous call.
  * @param[in] clientHandle The client from which to send the message.
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send
  * @param[in] messageLen The length of the message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Send(IPC_TL_Handle clientHandle,
                                 uint32_t eventId,
                                 uint8_t *message,
                                 uint16_t messageLen);

/** @brief Sends a message back to this client. This is a synchronous call.
  * @param[in] clientHandle The client from which to send (and too which to send) the message
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send.
  * @param[in] messageLen The length of the message.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_SendToSelf(IPC_TL_Handle clientHandle,
                                       uint32_t eventId,
                                       uint8_t *message,
                                       uint16_t messageLen);

/** @brief Close a client connection.
  * @param[in] clientHandle The handle of the client to close
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Close(IPC_TL_Handle clientHandle);

#ifdef __cplusplus
}
#endif

#endif
