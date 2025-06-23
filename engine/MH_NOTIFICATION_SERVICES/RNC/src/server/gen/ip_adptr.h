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
#ifndef IP_ADPTR_H_
#define IP_ADPTR_H_

#include <stdbool.h>
#include "system_common.h"
#include "src_adpt_common.h"
#include "msg_src.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef UPDATE_PANORAMA_SERVERS_PORT
/*===========================================================================*/
/**  @brief This API does actions required upon the port change request for XMPP server
  *
  *  @param[in] None
  *
  *  @retval	None
  */
/*===========================================================================*/
void RNC_HandleXmppPortChange();
#endif

/*===========================================================================*/
/**  @brief Initialize the IP_ADPTR module.
  *
  *  @param[in] context - The MSG_SRC context.
  *  @param[in] prv_data - caller client private data to be sent back via the callback function.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_IP_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data);

#ifdef __cplusplus
};
#endif

#endif /*IP_ADPTR_H_*/

