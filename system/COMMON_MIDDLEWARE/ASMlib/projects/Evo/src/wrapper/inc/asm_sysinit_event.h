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

#ifndef ASM_SYSINIT_EVENT_H
#define ASM_SYSINIT_EVENT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS ASM_SYSINIT_EVENT_HandleRunLevelChange(const ASM_SYSINIT_CB_PARAMS *pCbData);
/*!<
  \Description: 
  \Parameters:
		\-
  \Returns:
  */ 
/*===========================================================================*/
SYSTEM_STATUS ASM_SYSINIT_EVENT_HandleRunLevelComplete(const ASM_SYSINIT_COMPLETION_PARAMS *pCbData);
/*!<
  \Description: 
  \Parameters:
		\-
  \Returns:
  */ 
/*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASM_SYSINIT_HandleSubscriptionChange(ASMLIB_SUBSCRIPTION_STATUS eNewSubscriptionStatus);
/*===========================================================================*/

#endif  /* ASM_SYSINIT_EVENT_H */
