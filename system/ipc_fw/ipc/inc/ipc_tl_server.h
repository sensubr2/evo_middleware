/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef IPC_TL_SERVER_H_
#define IPC_TL_SERVER_H_

#include "systemutil_ctx.h"
#include "ipc_common.h"
#include "ipc_tl_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise IPC_TL server interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_SERVER_Init(void);

/**
 * @brief Terminate the IPC_TL server interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_SERVER_Term(void);

/**
  * @brief Create a server instance
  * @param[in] componentName A unique name to identify this server instance.
  * Note that within the STB there can only ever be one server instance with
  * this name.
  * @param[out] serverHandle A handle to identify this server in all subsequent
  * operations.
  * @param[in] serverContext A SYSTEMUTIL context to be used for memory allocation
  * and free operations for this server.
  * @param[in] componentConfig The name of the configuration file that
  * contains "IPC_TL_SERVER_BUF_SIZE" property used to configure the server.
  * @param[out] fd Unused in current implementation - reserved for future use.
  *
  * @retval IPC_TL_STATUS_OK on success.
  * @retval IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Create(uint8_t const *componentName,
                                   IPC_TL_Handle *serverHandle,
                                   SYSTEMUTIL_CTX_Context serverContext,
                                   uint8_t const *componentConfig,
                                   int * fd);

/**
  * @brief Receives a message from a client. This is a synchronous call.
  * @param[in] serverHandle The handle of the server for which to receive a message
  * @param[in] timeout The length of time in milliseconds to wait before timing
  * out. Use #IPC_TL_WAIT_FOREVER to wait indefinitely.
  * @param[out] clientNumber A unique number that can be used to identify the
  * client from which this message was received (a value of 0xFF indicates a
  * 'sendToSelf' message from this server).
  * @param[out] message Will be populated with the incoming message. The memory
  * for the message is allocated using the SYSTEMUTIL context provided to
  * IPC_TL_SERVER_Create and must be freed by the client.
  * @param[out] msg_size Size of the message received
  * @param[out] eventId A unique identified for this message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Receive(IPC_TL_Handle serverHandle,
                                    uint32_t timeout,
                                    uint8_t *clientNumber,
                                    uint8_t **message,
                                    uint16_t *msg_size,
                                    uint32_t *eventId);

/**
  * @brief Sends a message to a client. This is a synchronous call.
  * @param[in] serverHandle The server from which to send the message.
  * @param[in] clientNumber The client to which to send the message.
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send.
  * @param[in] messageLen The length of the message.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Send(IPC_TL_Handle serverHandle,
                                 uint8_t clientNumber,
                                 uint32_t eventId,
                                 uint8_t *message,
                                 uint16_t messageLen);

/**
 * @brief Sends a message back to this servers own queue. This is a synchronous call.
 * @param serverHandle The server from which to send this message (and to which
 * to send it).
 * @param[in] eventId A unique identifier for this message.
 * @param[in] message The message to send.
 * @param[in] messageLen The length of the message.
 * @return
 */
SYSTEM_STATUS IPC_TL_SERVER_SendToSelf(IPC_TL_Handle serverHandle,
                                       uint32_t eventId,
                                       uint8_t *message,
                                       uint16_t messageLen);

/** @brief Terminate a server instance.
  *
  * @param[in] serverHandle The handle of the server to terminate.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Terminate(IPC_TL_Handle serverHandle);

/** @brief Flush the given client message from the input and output queue
  *
  * @param[in] serverHandle The handle of the server to terminate.
  * @param[in] clientNumber This client message to be read and discard it
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Flush( IPC_TL_Handle serverHandle,
                                   uint8_t  clientNumber);

SYSTEMUTIL_CTX_Context IPC_TL_getContext(void);

#ifdef __cplusplus
}
#endif

#endif /* IPC_TL_SERVER_H_ */
