/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_SERVER_IPC_H_
#define _AVCU_CDM_SERVER_IPC_H_

#include "avcu_cdm_ipc_common.h"
#include <ipc_common.h>


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU CDM Server side IPC
 *
 * This function initialized AVCU server side IPC module.
 *
 *   @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_SVR_IPC_Init(void);


/*===========================================================================*/
/** @brief    Terminate AVCU CDM server side IPC
 *
 * This function terminates the AVCU CDM server side IPC module.
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_SVR_IPC_Term(void);

/*===========================================================================*/
/** @brief    Send the message to the CDM client.
 *
 * [in]clientId - Reference client handle to send the message
 * [in]msg_type - type of message to send to the client
 * [in]reply_msg - message with the response for the request from the client
 *
 * @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_SVR_SendMsgToClient(IPC_ConnectionHandle clientId, AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type, AVCU_CDM_IPC_MESSAGE *reply_msg, uint32_t reply_msg_sz);

/*===========================================================================*/
/** @brief Send the notification to the CDM client.
 *
 * [in]instanceHandle - CDM instance handle.
 * [in]msg_type - type of message to send to the client
 * [in]msg      - message to send
 * [in]msg_size - size of the message
 *
 * @return AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_SVR_SendInstanceNotification(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle, AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type, AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_size);

SYSTEMUTIL_CTX_Context AVCU_CDM_SVR_GetContext(void);

SYSTEM_STATUS AVCU_CDM_SVR_MEM_Free(void *ptr);

void *AVCU_CDM_SVR_MEM_Malloc(uint32_t size);

void *AVCU_CDM_SVR_MEM_Calloc(uint32_t num_elements, uint32_t size_each_element);

#endif /*_AVCU_CDM_SERVER_IPC_H_*/

