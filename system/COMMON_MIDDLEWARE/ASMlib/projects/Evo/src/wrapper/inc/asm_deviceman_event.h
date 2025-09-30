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

#ifndef ASM_DEVICEMAN_EVENT_H
#define ASM_DEVICEMAN_EVENT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "memman_api.h"
#include "asm_event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_Init(void);
/*!<
  \Description: 
  \Parameters:
		\-
  \Returns:
*/  
/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_Term(void);
/*!<
  \Description: 
  \Parameters:
		\-
  \Returns:
  */ 
/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_HandleDeviceManEvent(const ASM_ITC_PL_MEDIACONN_DEVICEMAN_EVENT *pDevicemanData);
/*!<
  \Description: 
  \Parameters:
		\-
  \Returns:
  */ 
/*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
												 const uint32_t* pPayload, 
												 uint32_t nPayloadSize);
/*===========================================================================*/


#endif  /* ASM_DEVICEMAN_EVENT_H */
