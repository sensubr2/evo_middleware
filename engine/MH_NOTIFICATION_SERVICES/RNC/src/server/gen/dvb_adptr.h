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
#ifndef DVB_ADPTR_H_
#define DVB_ADPTR_H_

#include <stdbool.h>
#include "src_adpt_common.h"
#include "rnc_msg.h"

#ifdef USE_DVB_ADAPTOR
#include "ldai_tms.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif
/*===========================================================================*/
/**  @brief Initialize the DVB_ADPTR module.
  *
  *  @param[in] context - The MSG_SRC context.
  *  @param[in] cb - callback function for receiving an TMC message .
  *  @param[in] prv_data - caller client private data to be sent back via the callback function.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_DVB_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data);

#ifdef __cplusplus
};
#endif

#endif /*DVB_ADPTR_H_*/

