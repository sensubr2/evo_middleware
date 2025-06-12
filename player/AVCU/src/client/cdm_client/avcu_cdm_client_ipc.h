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

#ifndef _AVCU_CDM_CLIENT_IPC_H_
#define _AVCU_CDM_CLIENT_IPC_H_

SYSTEM_STATUS AVCU_CDM_CLIENT_IPC_Init(SYSTEMUTIL_CTX_Context avcu_cdm_client_sysutil_context);
SYSTEM_STATUS AVCU_CDM_CLIENT_IPC_Term(void);
SYSTEM_STATUS AVCU_CDM_CLIENT_SendMsgToServer(AVCU_CDM_IPC_MESSAGE *session_msg, uint32_t msg_sz, AVCU_CDM_API_SESSION_CB_FUNC callbackFunc);
SYSTEM_STATUS AVCU_CDM_CLIENT_SendMsgToServerAsynch(AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_sz);

#endif /* _AVCU_CDM_CLIENT_IPC_H_ */
