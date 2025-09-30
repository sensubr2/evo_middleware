/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  MPF
*  Task/Module Name    :  IPC Util
*  File Name           :  ipcutil_msg.h
*  Author              :  Selvakumar V
*  Originated          :  04/02/2013
*
*  Description         :  Header file for the API functions related to
*                      :  Messages (payloads) used for IPC.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _IPCUTIL_MSG_H_
#define _IPCUTIL_MSG_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************
INCLUDE FILES
*****************************************************************************/
#include "string.h"
#include "stdlib.h"
#include "nds/xstd.h"


#include "stdint.h"

/*****************************************************************************
DEFINITIONS
*****************************************************************************/

#define SERIALIZE_OK                    ((SYSTEM_STATUS)0)  /*!<@brief Serialization successfully done. */
#define SERIALIZE_FAILURE               ((SYSTEM_STATUS)-1) /*!<@brief Serialization failed. */

#define RESERVED_FOR_INERNAL_USE_SIZE   5*sizeof(uintptr_t)

#define IPCUtil_SizeofUint8()           sizeof(uint8_t)
#define IPCUtil_SizeofUint16()          sizeof(uint16_t)
#define IPCUtil_SizeofUint32()          sizeof(uint32_t)
#define IPCUtil_SizeofInt32()           sizeof(int32_t)
#define IPCUtil_SizeofInt()             sizeof(int32_t)
#define IPCUtil_SizeofUintptr_t()       sizeof(uintptr_t)
#define IPCUtil_SizeofIntptr_t()        sizeof(intptr_t)



/** @brief IPCUtil_Message.
  * Structure defining the IPC Payload used for IPC message passing across Client and Server.
  */
typedef struct IPCUtil_Message_t
{
    uint32_t *msg_id;                                                 /*!<@brief Message ID. */
    uint8_t  reserved_for_internal_use[RESERVED_FOR_INERNAL_USE_SIZE];/*!<@brief Payload associated with message id. */
} IPCUtil_Message;

/*****************************************************************************\
\GENERAL FUNCTIONS PROTOTYPES
\*****************************************************************************/

/** @brief Allocate memory for IPC Message.
  * Allocate memory for IPC Message based on in and out payload size.
  * @param[in] msg IPC Message payload container.
  * @param[in] in_size Size of the payload needs to be passed as in parameter.
  * @param[in] out_size Size of the payload expencting as out parameter.
  * @retval #MEMMAN_API_STATUS_OK
  * @retval #MEMMAN_API_STATUS_NULL_POINTER
  * @retval #MEMMAN_API_STATUS_NO_MORE_MEMORY
  * @note null terminator should also be added while calculating length on string.
  */
SYSTEM_STATUS IPCUtil_AllocateMessage(IPCUtil_Message *msg, uint32_t in_size, uint32_t out_size);

/** @brief Free the allocated memory for IPC Message.
  * Free the allocated memory for IPC Message.
  * @param[in] msg IPC Message payload container.
  * @retval #MEMMAN_API_STATUS_OK
  * @retval #MEMMAN_API_STATUS_NULL_POINTER
  */
SYSTEM_STATUS IPCUtil_FreeMessage(IPCUtil_Message *msg);


/** @brief Get out-parameter buffer.
  * Get out-parameter buffer populated by other component
  * @param[in] msg IPC Message payload container.
  * @retval NULL In case of null msg container or no out parameter available
  * @retval Out buffer pointer otherwise
  * @note This pointer will be valid till IPCUtil_FreeMessage() not called.
  */
const uint8_t *IPCUtil_GetOutBuffer(IPCUtil_Message *msg);


/** @brief Get out-parameter buffer size.
  * Get out-parameter buffer size populated by other component
  * @param[in] msg IPC Message payload container.
  * @retval 0 In case of null msg container or no out parameter available
  * @retval Out buffer size otherwise
  */
uint32_t IPCUtil_GetOutBufferSize(IPCUtil_Message *msg);


/** @brief Serialize uint8_t
  * Serialize uint8_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeUint8(IPCUtil_Message *msg, uint8_t value);


/** @brief De-Serialize uint8_t
  * De-Serialize uint8_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeUint8(const uint8_t *ptr, uint8_t *value);


/** @brief Serialize uint16_t
  * Serialize uint16_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeUint16(IPCUtil_Message *msg, uint16_t value);


/** @brief De-Serialize uint16_t
  * De-Serialize uint16_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeUint16(const uint8_t *ptr, uint16_t *value);


/** @brief Serialize uint32_t
  * Serialize uint32_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeUint32(IPCUtil_Message *msg, uint32_t value);


/** @brief De-Serialize uint32_t
  * De-Serialize uint32_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeUint32(const uint8_t *ptr, uint32_t *value);


/** @brief Serialize int32_t
  * Serialize int32_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeInt32(IPCUtil_Message *msg, int32_t value);


/** @brief De-Serialize int32_t
  * De-Serialize int32_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeInt32(const uint8_t *ptr, int32_t *value);


/** @brief Serialize int
  * Serialize int to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeInt(IPCUtil_Message *msg, int value);


/** @brief De-Serialize int
  * De-Serialize int from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeInt(const uint8_t *ptr, int *value);


/** @brief Serialize string
  * Serialize string to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeString(IPCUtil_Message *msg, uint8_t *value);


/** @brief De-Serialize string
  * De-Serialize string from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeSerializeString(const uint8_t *ptr, uint8_t *value);


/** @brief Serialize raw data
  * Serialize raw data to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @param[in] len length of the raw data needs to serialize.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeData(IPCUtil_Message *msg, uint8_t *value, uint16_t len);


/** @brief De-Serialize raw data
  * De-Serialize raw data of specified length from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @param[in] len length of the raw data needs to de-serialize.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeSerializeData(const uint8_t *ptr, uint8_t *value, uint16_t len);


/** @brief Serialize uintptr_t
  * Serialize uintptr_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container.
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeUintptr_t(IPCUtil_Message *message, uintptr_t value);

/** @brief De-Serialize uintptr_t
  * De-Serialize uintptr_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_DeserializeUintptr_t(const uint8_t *ptr, uintptr_t *value);

/** @brief Serialize intptr_t
  * Serialize intptr_t to in-buffer of message payload.
  * @param[in] msg IPC Message payload container
  * @param[in] value value needs to be serialized.
  * @retval #SERIALIZE_OK
  * @retval #SERIALIZE_FAILURE
  */
SYSTEM_STATUS IPCUtil_SerializeIntptr_t(IPCUtil_Message *message, intptr_t value);

/** @brief De-Serialize intptr_t
  * De-Serialize intptr_t from out-buffer of message payload.
  * @param[in] ptr out buffer populated by other component.
  * @param[in] value pointer where value needs to be de-serialized.
  * @retval Pointer of the out parameter after removing de-serialized data
  */
const uint8_t * IPCUtil_Deserializeintptr_t(const uint8_t *ptr, intptr_t *value);

#ifdef __cplusplus
}
#endif

#endif /* _IPCUTIL_MSG_H_ */


