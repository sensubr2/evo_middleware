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
#ifndef PLUGIN_MNGR_H_
#define PLUGIN_MNGR_H_

#include <stdbool.h>
#include "system_common.h"
#include "src_adpt_common.h"
#include "msg_src.h"

#ifdef __cplusplus
extern "C"
{
#endif
/*===========================================================================*/
/**  @brief Initialize the PLUGIN_MNGR module.
  *
  *  @param[in] this - The MSG_SRC context.
  *  @param[in] cb - callback function for receiving an TMC message.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ADPTR_MNGR_Init(MSGSRC_CONTEXT *this);

/*===========================================================================*/
/**  @brief Terminate the PLUGIN_MNGR module.
  *
  *  @param[in] this - The MSG_SRC context.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_ADPTR_MNGR_Term(MSGSRC_CONTEXT *this);

/*===========================================================================*/
/**  @brief Notify the PLUGIN_MNGR module.
  *
  *  @param[in] this - The MSG_SRC context.
  *  @param[in] nfy - The notification.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
void RNC_ADPTR_MNGR_Notify(MSGSRC_CONTEXT *this, RNC_ADPTR_NFY nfy);

#ifdef __cplusplus
};
#endif

#endif /*PLUGIN_MNGR_H_*/

