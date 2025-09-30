/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASM_MPL_INTERNAL_H_
#define _ASM_MPL_INTERNAL_H_
/**
@mainpage ASM - ASM MPL INTERNAL ICD Main Page
*/

/** 
* @defgroup ASM_MPL_Internal Interface
* @addtogroup ASM_MPL_Internal
*		  This provides the ASM Middleware Porting Layer Internal Interface.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "asm_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/************************************************************************/
/*							ASM MPL INTERNAL APIs                       */
/************************************************************************/

/*===========================================================================*/
/**  @brief Locks MPL semaphore
*
*  @param[out] pbLocked - true if the semaphore was succesfully locked
*  @retval #ASM_MPL_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Lock(bool *pbLocked);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Unlocks MPL semaphore
*
*  @param[in/out] pbLocked - true if the semaphore is locked (should be 
*							value returned by ASM_MPL_Lock),returns current 
*							semaphore state
*  @param[in/out] pStatus - if supplied status is OK, then it can be changed 
*				to an error status if any error occurs in the middle of unlocking.
*  @retval #ASM_MPL_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);
/*===========================================================================*/

/* @} */

#endif      /* _ASM_MPL_INTERNAL_H_ */

