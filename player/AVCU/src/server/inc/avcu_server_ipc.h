/*
  Copyright (c) NDS Limited 2015

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_SEVER_IPC_H_
#define _AVCU_SEVER_IPC_H_

#include "avcu_ipc_common.h"
#include <ipc_common.h>


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU Server side IPC
 *
 * This function initialized AVCU server side IPC module.
 *
 *   @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_SVR_IPC_Init(void);


/*===========================================================================*/
/** @brief    Terminate AVCU server side IPC	
 *
 * This function terminates the AVCU server side IPC module. 
 *
 * @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_SVR_IPC_Term(void);

#endif /*_AVCU_SVR_IPC_H_*/

