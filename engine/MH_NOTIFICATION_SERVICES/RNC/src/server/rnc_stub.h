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

#ifndef RNC_STUB_H_
#define RNC_STUB_H_
#include "rnc_msg.h"

/** @cond PRIVATE_API */


#define RNC_IPC_SERVER_VERSION (1u)
/*===========================================================================*/
/**  @brief Initialize the IPC server.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_IPC_SERVER_Init(void);

/*===========================================================================*/
/**  @brief Terminate the IPC server.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_IPC_SERVER_Term(void);

#endif /*RNC_STUB_H_*/
