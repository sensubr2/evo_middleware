/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _ASM_MPL_VGV_H_
#define _ASM_MPL_VGV_H_

#include "nds/xstd.h"

#include "asmlib_common.h"
#include "asm_event.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/


/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/*===========================================================================*/

/*===========================================================================*
 * @brief Initializes MPL work with VGV
 * 
 * @retval  #ASM_COMMON_STATUS_OK					ASM if succesful
 *
*/
SYSTEM_STATUS ASM_MPL_VGV_Init(void);
/*===========================================================================*/

/*===========================================================================*
 * @brief Terminates MPL work with VGV
 * 
 * @retval  #ASM_COMMON_STATUS_OK					ASM if successful
 *
*/
SYSTEM_STATUS ASM_MPL_VGV_Term(void);
/*===========================================================================*/

/*===========================================================================*
 * @brief Receives message
 * 
 * @retval  #ASM_COMMON_STATUS_OK					ASM if successful
 *
*/
SYSTEM_STATUS ASM_MPL_VGV_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
										 const uint32_t* payload, 
										 uint32_t payload_size);
/*===========================================================================*/

/*===========================================================================*
 * @brief This function will be notified when ASM session is initialised.
 *        If Session is Ready - update the subscription status.
 *
 * @retval  #ASM_COMMON_STATUS_OK if ASM is successful
 *
*/
SYSTEM_STATUS ASM_MPL_VGV_NotifySessionIsReady(void);
/*===========================================================================*/

#endif  /* _ASM_MPL_VGV_H_ */

