/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module provides all the functions necessary for handling
    the SSM messages.


    Change History

    Date        Author      Description
    12/03/06    A. Bolt     Initial File
    03/05/06    Y. Pasquali Added the memory pool usage

*************************************************************************/

#ifndef SSM_MESSAGE_H
#define SSM_MESSAGE_H

#include <stdint.h>

/** @defgroup SSM_Message SSM Message Management
  * @ingroup SSM_PrivateDefinitions
  * This module contains definitions and interfaces private to the SSM message component
  */

#define SSM_MESSAGE_VERSION 1U

#define SSM_MESSAGE_TYPE_BYTE             0U
#define SSM_MESSAGE_VERSION_BYTE          1U
#define SSM_MESSAGE_LENGTH_MOST_SIG_BYTE  2U
#define SSM_MESSAGE_LENGTH_LEAST_SIG_BYTE 3U

/** @brief Assigns message buffer adding space for message header
    @param[in]  requiredPayloadLength Required length of message payload
    @param[in]  memoryPoolHandle memory pool where to alloc the memory
    @param[out] messageLength Total length of assigned message buffer
    @param[out] message Pointer to message buffer address pointer
    @param[out] messagePayload Pointer to payload of message
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK

    Allocates memory sufficient for message buffer including space for message header.
    Will allocate space for message header plus payload.
*/
SYSTEM_STATUS SSM_MESSAGE_AllocateMessageBuffer(MEMMAN_API_MemoryPoolHandle *memoryPoolHandle,
                                                            const uint16_t requiredPayloadLength,
                                                            uint16_t * messageLength,
                                                            uint8_t ** message,
                                                            uint8_t ** messagePayload);

/** @brief Free message buffer
    @param[in]  memoryPoolHandle memory pool where to free the memory
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK

    Frees message buffer, MUST be called after SSM_MESSAGE_AllocateMessageBuffer
*/
SYSTEM_STATUS SSM_MESSAGE_FreeMessageBuffer(MEMMAN_API_MemoryPoolHandle *memoryPoolHandle,
                                                        uint8_t * message);

/** @brief Assigns message type in message buffer
    @param[in, out] message Message buffer
    @param[in] messageType Message type
    @return SSM_STATUS_OK
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageType(uint8_t * message,
                                         const SSM_MESSAGE_TYPE messageType);

/** @brief Assigns message version in message buffer
    @param[in, out] message Message buffer
    @param[in] version Message version
    @return SSM_STATUS_OK
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageVersion(uint8_t * message,
                                            const uint8_t version);

/** @brief Assigns message length in message buffer
    @param[in, out] message Message buffer
    @param[in] messageLength Message length
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageLength(uint8_t * message,
                                           const uint16_t messageLength);

/** @brief Adds payload to message
    @param[in] message Message buffer
    @param[in] pData Message payload data
    @param[in] dataLength Length of payload data
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK

    Adds data to message payload
*/
SYSTEM_STATUS SSM_MESSAGE_AddMessagePayload(uint8_t * message,
                                         const uint8_t * pData,
                                         const uint16_t dataLength);

/** @brief Gets message type in message buffer
    @param[in] message Message buffer
    @param[out] messageType Message type
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageType(const uint8_t * message,
                                      SSM_MESSAGE_TYPE * messageType);

/** @brief Gets message version from message buffer
    @param[in] message Message buffer
    @param[out] version Message version
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageVersion(const uint8_t * message,
                                         uint8_t * version);

/** @brief Gets message length in message buffer
    @param[in] message Message buffer
    @param[out] messageLength Message length
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageLength(const uint8_t * message,
                                        uint16_t * messageLength);

/** @brief Get payload from message
    @param[in] message Message buffer
    @param[out] data pointer to message payload data address
    @return SSM_STATUS_OK or SSM_STATUS_NOT_OK

    Gets data from message
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessagePayload(uint8_t * message,
                                            uint8_t ** data);

/** @}
  * End of SSM group belonging
  */

#endif /* SSM_MESSAGE_H */
