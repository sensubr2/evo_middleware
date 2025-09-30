/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  NDS IPC Util message
*  Task/Module Name    :
*  File Name           :  ipcutil_msg.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdio.h>
#include <stdbool.h>
#include <arpa/inet.h> /* htonl, ntohl */
#include "nds/xstd.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "memman.h"
#include "ipcutil.h"
#include "ipcutil_priv.h"
#include "ipcutil_memman.h"
/************************************************************************/
/* Definitions                                                          */
/************************************************************************/

/*****************************************************************************
 External Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
extern DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/************************************************************************/
/* Variables                                                            */
/************************************************************************/

/************************************************************************/
/* Private Functions prototype                                          */
/************************************************************************/
static uint8_t *BUF_SerializeUint8(uint8_t *ptr, uint8_t value);
static uint8_t *BUF_SerializeUint16(uint8_t *ptr, uint16_t value);
static uint8_t *BUF_SerializeUint32(uint8_t *ptr, uint32_t value);
static uint8_t *BUF_SerializeInt32(uint8_t *ptr, int32_t value);

static uint8_t * BUF_SerializeUintptr_t(uint8_t *ptr, uintptr_t value);
static uint8_t * BUF_SerializeIntptr_t(uint8_t *ptr, intptr_t value);

/************************************************************************/
/* Private Functions Implementation                                     */
/************************************************************************/
static uint8_t *BUF_SerializeUint8(uint8_t *ptr, uint8_t value)
{
    *ptr = value;

    return ptr + sizeof(uint8_t);
}

/** @brief Serilizes unsigned 16 bit integer in little endian notation */
static uint8_t * BUF_SerializeUint16(uint8_t *ptr, uint16_t value)
{
    uint16_t temp;

    temp = htons(value);
    memcpy(ptr, &temp, sizeof(uint16_t));

    return (ptr+sizeof(uint16_t));
}

/** @brief Serilizes unsigned 32bit integer in little endian notation */
static uint8_t * BUF_SerializeUint32(uint8_t *ptr, uint32_t value)
{
    uint32_t temp;

    temp = htonl(value);
    memcpy(ptr, &temp, sizeof(uint32_t));

    return (ptr+sizeof(uint32_t));
}

/** @brief Serilizes signed 32bit to network byte order */
static uint8_t * BUF_SerializeInt32(uint8_t *ptr, int32_t value)
{
    int32_t temp;

    temp = htonl((int32_t)value);
    memcpy(ptr, &temp, sizeof(int32_t));

    return (ptr+sizeof(int32_t));
}

/************************************************************************/
/* Public Functions Implementation                                     */
/************************************************************************/

/* Allocation and deallocation of IPCUtil_Message objects */

SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *message, uint32_t in_size, uint32_t out_size)
{
    uint8_t *ptr;
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;

    IPC_UTIL_DBG_DECLARE("IPCUtil_AllocateMessage");

    IPC_UTIL_DBG_INFO(("(in size: %u) (out size: %u)",
        in_size, out_size));

    if (!msg)
    {
        status = MEMMAN_API_STATUS_NULL_POINTER;
        goto Exit;
    }

    memset((void *)msg, 0, sizeof(IPCUtil_Message));

    /* We need to allocate a few extra bytes of memory.
     * in_size          for input parameters
     * out_size         for output parameters
     * sizeof(uint32_t) for msg_id
     * sizeof(uint32_t) for client version
     * sizeof(uint8_t)  for sender's context
     */
    ptr = (uint8_t *)MEMMAN_API_AllocStaticP((MEMMAN_API_MemoryPoolHandle *)IPCUtil_MEMMAN_GetMemoryPoolHandle(),
        EXTRA_MSG_SIZE + in_size + out_size);
    if (ptr != NULL)
    {
        msg->msg_id = (uint32_t *)ptr;

        msg->max_size = in_size;
        if (in_size)
            msg->in_buff = (uint8_t *)(ptr + EXTRA_MSG_SIZE);

        msg->out_size = out_size;
        if (out_size)
            msg->out_buff = (uint8_t *)(ptr + EXTRA_MSG_SIZE + in_size);
    }
    else
    {
        status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
    }

    /* when allocated, the size always starts out at 0 */
    msg->filled_byte = 0u;

Exit:
    return status;
}

SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *message)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;

    IPC_UTIL_DBG_DECLARE("IPCUtil_FreeMessage");

    if (!msg)
        return MEMMAN_API_STATUS_NULL_POINTER;

    if (msg->msg_id)
    {
        status = MEMMAN_API_FreeStaticP((MEMMAN_API_MemoryPoolHandle *)IPCUtil_MEMMAN_GetMemoryPoolHandle(),
            (void*)msg->msg_id);
    }

    IPC_UTIL_DBG_INFO(("Freed dynamic message object"));
    return status;
}

const uint8_t *IPCUtil_GetOutBuffer(IPCUtil_Message* message)
{
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;

    return !msg ? NULL : msg->out_buff;
}

uint32_t IPCUtil_GetOutBufferSize(IPCUtil_Message *message)
{
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;

    return !msg ? 0 : msg->out_size;
}


/* uint8_t */

SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *message, uint8_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
    const uint8_t *end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

    if(msg->max_size >= (sizeof(uint8_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeUint8(start_pos, value);
        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}

/** @brief De-serilizes unsigned 8bit integer in little endian notation */
const uint8_t *IPCUtil_DeserializeUint8(const uint8_t *ptr, uint8_t *value)
{
    *value = *ptr;
    return (ptr+sizeof(uint8_t));
}

/* uint16_t */
SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *message, uint16_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
    const uint8_t * end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

    if(msg->max_size >= (sizeof(uint16_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeUint16(start_pos, value);

        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}

/** @brief De-serializes unsigned 16 bit integer from network order */
const uint8_t * IPCUtil_DeserializeUint16(const uint8_t *ptr, uint16_t *value)
{
    uint16_t tmp;

    memcpy(&tmp, ptr, sizeof(uint16_t));
    *value = ntohs(tmp);

    return (ptr+sizeof(uint16_t));
}

/* uint32_t */
SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *message, uint32_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
    const uint8_t * end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

    if(msg->max_size >= (sizeof(uint32_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeUint32(start_pos, value);

        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}

/** @brief De-serilizes unsigned 32bit integer from netwrok order */
const uint8_t * IPCUtil_DeserializeUint32(const uint8_t *ptr, uint32_t *value)
{
    uint32_t tmp;

    memcpy(&tmp, ptr, sizeof(uint32_t));
    *value = ntohl(tmp);

    return (ptr+sizeof(uint32_t));
}


/* int32_t */
SYSTEM_STATUS IPCUtil_SerializeInt32(IPCUtil_Message *message, int32_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
    const uint8_t * end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

    if(msg->max_size >= (sizeof(int32_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeInt32(start_pos, value);

        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}

/** @brief De-serilizes signed 32bit integer from network byte order */
const uint8_t * IPCUtil_DeserializeInt32(const uint8_t *ptr, int32_t *value)
{
    uint32_t tmp;

    memcpy(&tmp, ptr, sizeof(int32_t));
    *value = (int32_t)ntohl(tmp);

    return (ptr+sizeof(int32_t));
}

/* int (enums are int) */
SYSTEM_STATUS IPCUtil_SerializeInt(IPCUtil_Message *message, int value)
{
    /* int will be serialized as int32_t */
    return IPCUtil_SerializeInt32(message, (int32_t)value);
}

/** @brief De-serializes int. assuming it was serialized as int32_t */
const uint8_t * IPCUtil_DeserializeInt(const uint8_t *ptr, int *value)
{
    int32_t    int32_value;

    ptr = IPCUtil_DeserializeInt32(ptr, &int32_value);
    *value = (int)int32_value;

    return ptr;
}

SYSTEM_STATUS IPCUtil_SerializeString(IPCUtil_Message *message, uint8_t *value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte;
    uint16_t str_len = strlen((char *)value) + 1; /* Include null terminator */

    if (msg->max_size >= (str_len + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        memcpy(start_pos, value, str_len);
        msg->filled_byte += str_len;
    }
    return status;
}

const uint8_t *IPCUtil_DeSerializeString(const uint8_t *ptr, uint8_t *value)
{
    uint16_t str_len = strlen((char *)ptr) + 1; /* Include null terminator */

    memcpy(value, ptr, str_len);
    return (ptr+str_len);
}

SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *message, uint8_t *value, uint16_t len)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte;

    if (msg->max_size >= (len + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        memcpy(start_pos, value, len);
        msg->filled_byte += len;
    }
    return status;
}

const uint8_t *IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, uint16_t len)
{
    memcpy(value, ptr, len);
    return (ptr+len);
}


SYSTEM_STATUS IPCUtil_SerializeUintptr_t(IPCUtil_Message *message, uintptr_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
    const uint8_t * end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

    if(msg->max_size >= (sizeof(uintptr_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeUintptr_t(start_pos, value);

        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}


/** @brief De-serilizes uintptr_t from netwrok order */
const uint8_t * IPCUtil_DeserializeUintptr_t(const uint8_t *ptr, uintptr_t *value)
{
    uintptr_t tmp;

    memcpy(&tmp, ptr, sizeof(uintptr_t));
    *value = ntohl(tmp);

    return (ptr+sizeof(uintptr_t));
}

SYSTEM_STATUS IPCUtil_SerializeIntptr_t(IPCUtil_Message *message, intptr_t value)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)message;
    uint8_t * const start_pos = msg->in_buff + msg->filled_byte; /* start_pos doesn't move, but we write to it */
   const uint8_t * end_pos = msg->in_buff;                /* we don't write to end_pos, but it moves */

   if(msg->max_size >= (sizeof(intptr_t) + msg->filled_byte))
    {
        status = SERIALIZE_OK;

        end_pos = BUF_SerializeIntptr_t(start_pos, value);

        msg->filled_byte += (end_pos - start_pos);
    }
    return status;
}

const uint8_t * IPCUtil_Deserializeintptr_t(const uint8_t *ptr, intptr_t *value)
{
    intptr_t tmp;

    memcpy(&tmp, ptr, sizeof(intptr_t));
    *value = (intptr_t)ntohl(tmp);

    return (ptr+sizeof(intptr_t));
}


static uint8_t * BUF_SerializeUintptr_t(uint8_t *ptr, uintptr_t value)
{
    uintptr_t temp;

    temp = htonl(value);
    memcpy(ptr, &temp, sizeof(uintptr_t));

    return (ptr+sizeof(uintptr_t));
}

static uint8_t * BUF_SerializeIntptr_t(uint8_t *ptr, intptr_t value)
{
    intptr_t temp;

    temp = htonl(value);
    memcpy(ptr, &temp, sizeof(intptr_t));

    return (ptr+sizeof(intptr_t));
}

/*****************************************************************************\
\END OF FILE
\*****************************************************************************/


