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

#include <stdlib.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>

#include "ssm_api.h"
#include "ssm_CommonPrivateHeader.h"
#include "ssm_api_componentrecord.h"
#include "ssm_api_searchcriteria.h"
#include "ssm_api_search.h"
#include "memman_api.h"
#include "ssm_message.h"
#include "diag_log.h"
#include "ssm_debug.h"

#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif


/* Klokwork is unhappy or'ing ints and we have no control over these system vals */
#ifdef SSM_COMPONENT_TEST
/* defined in tes/common/ssm_test_klocwork.c */
extern const uint32_t SSM_S_IRUSR;
extern const uint32_t SSM_S_IWUSR;
extern const uint32_t SSM_S_IRGRP;
extern const uint32_t SSM_S_IWGRP;
extern const uint32_t SSM_O_RDWR;
extern const uint32_t SSM_O_CREAT;
extern const uint32_t SSM_PROT_READ;
extern const uint32_t SSM_PROT_WRITE;
extern const int SSM_SEEK_END;
#else
#define  SSM_S_IRUSR      ((uint32_t)S_IRUSR)
#define  SSM_S_IWUSR      ((uint32_t)S_IWUSR)
#define  SSM_S_IRGRP      ((uint32_t)S_IRGRP)
#define  SSM_S_IWGRP      ((uint32_t)S_IWGRP)
#define  SSM_O_RDWR       ((uint32_t)O_RDWR)
#define  SSM_O_CREAT      ((uint32_t)O_CREAT)
#define  SSM_PROT_READ    ((uint32_t)PROT_READ)
#define  SSM_PROT_WRITE   ((uint32_t)PROT_WRITE)
#define  SSM_SEEK_END     SEEK_END
#endif

#ifdef STBS
static size_t strnlen(const char *s, size_t maxlen);
static size_t strnlen(const char *s, size_t maxlen)
{
    uint32_t i;
    for (i = 0; (i < maxlen) && (s[i] != '\0'); i++)
    {
        /* Do Nothing */
    }
   return i;
}
#endif

/* ######################################## PRIVATE FUNCTIONS ######################## */

/** @brief Assigns message buffer adding space for message header
    @param[in]  requiredPayloadLength Required length of message payload
    @param[out] messageLength Total length of assigned message buffer
    @param[out] message Pointer to message buffer address pointer
    @param[out] messagePayload Pointer to payload of message
    @return SSM_STATUS_OK or SSM_STATUS_ERROR

    Allocates memory sufficient for message buffer including space for message header.
    Will allocate space for message header plus payload.
*/
SYSTEM_STATUS SSM_MESSAGE_AllocateMessageBuffer(MEMMAN_API_MemoryPoolHandle *memoryPoolHandle,
                                                            const uint16_t requiredPayloadLength,
                                                            uint16_t * messageLength,
                                                            uint8_t ** message,
                                                            uint8_t ** messagePayload)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_AllocateMessageBuffer"));

    *messageLength = SSM_MESSAGE_HEADER_LENGTH + requiredPayloadLength;

    if ((*message = MEMMAN_API_CallocStaticP(memoryPoolHandle, 1U, SSM_MESSAGE_HEADER_LENGTH + (uint32_t)requiredPayloadLength)) != NULL)
    {
        SSM_COMMON_DBG_INFO(("Success, ptr = 0x%X", *message));
        memset(*message, 0x00, (size_t)*messageLength);
        *messagePayload = *message + SSM_MESSAGE_HEADER_LENGTH;
        status = SSM_STATUS_OK;
    }
    else
    {
        SSM_COMMON_DBG_INFO(("Failed, ptr = 0x%X", *message));
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

/** @brief Free message buffer
    @param[in, out] message Message buffer
    @param[in] messageLength Message length
    @return SSM_STATUS_OK or SSM_STATUS_ERROR

    Frees message buffer, MUST be called after SSM_MESSAGE_AllocateMessageBuffer
*/
SYSTEM_STATUS SSM_MESSAGE_FreeMessageBuffer(MEMMAN_API_MemoryPoolHandle *memoryPoolHandle, uint8_t * message)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_FreeMessageBuffer"));

    /* free message buffer */
    if (message != NULL)
    {
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(memoryPoolHandle, message))
        {
            SSM_COMMON_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
            status = SSM_STATUS_FATAL_MALLOC_FAILURE;
        }
        else
        {
            status = SSM_STATUS_OK;
        }
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

/** @brief Assigns message type in message buffer
    @param[in, out] message Message buffer
    @param[in] messageType Message type
    @return SSM_STATUS_OK
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageType(uint8_t * message,
                                         const SSM_MESSAGE_TYPE messageType)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_AssignMessageType"));

    if (message != NULL)
    {
        message[SSM_MESSAGE_TYPE_BYTE] = (uint8_t)messageType;
        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

/** @brief Assigns message version in message buffer
    @param[in, out] message Message buffer
    @param[in] version Message version
    @return SSM_STATUS_OK
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageVersion(uint8_t * message,
                                            const uint8_t version)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_AssignMessageVersion"));

    if (message != NULL)
    {
        message[SSM_MESSAGE_VERSION_BYTE] = (uint8_t)version;
        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

/** @brief Assigns message length in message buffer
    @param[in, out] message Message buffer
    @param[in] messageLength Message length
    @return SSM_STATUS_OK or SSM_STATUS_ERROR
*/
SYSTEM_STATUS SSM_MESSAGE_AssignMessageLength(uint8_t * message,
                                           const uint16_t messageLength)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_AssignMessageLength"));

    if (message != NULL)
    {
        message[SSM_MESSAGE_LENGTH_MOST_SIG_BYTE] = (uint8_t)(messageLength >> 8);
        message[SSM_MESSAGE_LENGTH_LEAST_SIG_BYTE] = (uint8_t)messageLength;

        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}
#if 0
/** @brief Adds payload to message
    @param[in] message Message buffer
    @param[in] pData Message payload data
    @param[in] dataLength Length of payload data
    @return SSM_STATUS_OK or SSM_STATUS_ERROR

    Adds data to message payload
*/
SYSTEM_STATUS SSM_MESSAGE_AddMessagePayload(uint8_t * message,
                                         const uint8_t * pData,
                                         const uint16_t dataLength)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_AddMessagePayload"));

    if (message != NULL)
    {
        memcpy(&message[SSM_MESSAGE_HEADER_LENGTH], pData, (size_t)dataLength);
        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}
#endif
/** @brief Gets message type in message buffer
    @param[in] message Message buffer
    @param[out] messageType Message type
    @return SSM_STATUS_OK or SSM_STATUS_ERROR
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageType(const uint8_t * message,
                                      SSM_MESSAGE_TYPE * messageType)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;
    SSM_MESSAGE_TYPE nMessageType;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_GetMessageType"));

    *messageType = SSM_ILLEGAL_MESSAGE_TYPE;

    if (message != NULL)
    {
        nMessageType = (SSM_MESSAGE_TYPE) message[SSM_MESSAGE_TYPE_BYTE];

        if (nMessageType < SSM_MAX_MESSAGE_TYPES)
        {
            *messageType = (SSM_MESSAGE_TYPE)nMessageType;
            status = SSM_STATUS_OK;
        }
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}
#if 0

/** @brief Gets message version from message buffer
    @param[in] message Message buffer
    @param[out] version Message version
    @return SSM_STATUS_OK or SSM_STATUS_ERROR
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageVersion(const uint8_t * message,
                                         uint8_t * version)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_GetMessageVersion"));

    if (message != NULL)
    {
        *version = message[SSM_MESSAGE_VERSION_BYTE];
        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}
#endif

/** @brief Gets message length in message buffer
    @param[in] message Message buffer
    @param[out] messageLength Message length
    @return SSM_STATUS_OK or SSM_STATUS_ERROR
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessageLength(const uint8_t * message,
                                        uint16_t * messageLength)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_GetMessageLength"));

    if (message != NULL)
    {
        *messageLength = (uint16_t)((uint16_t)message[SSM_MESSAGE_LENGTH_MOST_SIG_BYTE] << 8) +
                          (uint16_t)message[SSM_MESSAGE_LENGTH_LEAST_SIG_BYTE];

        status = SSM_STATUS_OK;
    }
    else
    {
        *messageLength = 0U;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

/** @brief Get payload from message
    @param[in] message Message buffer
    @param[out] ppData pointer to message payload data address
    @return SSM_STATUS_OK or SSM_STATUS_ERROR

    Gets payload location in message
*/
SYSTEM_STATUS SSM_MESSAGE_GetMessagePayload(uint8_t * message,
                                            uint8_t ** data)
{
    SYSTEM_STATUS status = SSM_STATUS_ERROR;

    SSM_COMMON_DBG_FN_ENTRY(("SSM_MESSAGE_GetMessagePayload"));

    if (message != NULL)
    {
        *data = &message[SSM_MESSAGE_HEADER_LENGTH];
        status = SSM_STATUS_OK;
    }

    SSM_COMMON_DBG_FN_EXIT(status);

    return status;
}

