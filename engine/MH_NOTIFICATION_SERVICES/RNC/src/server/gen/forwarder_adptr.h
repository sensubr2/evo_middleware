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
#ifndef FORWARDER_H_
#define FORWARDER_H_

#include <stdbool.h>
#include "system_common.h"
#include "src_adpt_common.h"
#include "msg_src.h"

#ifdef __cplusplus
extern "C"
{
#endif
/*===========================================================================*/
/**  @brief Initialize the IP_ADPTR module.
  *
  *  @param[in] context - The MSG_SRC context.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_FORWARDER_ADPTR_Init(MSGSRC_CONTEXT *context);

#ifdef __cplusplus
};
#endif

#endif /*FORWARDER_H_*/


