/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

#ifndef SD_INPOINT_DELAYER_H
#define SD_INPOINT_DELAYER_H

/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~ */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_shared_session_list.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************\
  \Package functions definitions
\*****************************************************************************/
SYSTEM_STATUS SD_INPOINT_DELAYER_Init(void);

SYSTEM_STATUS SD_INPOINT_DELAYER_Term(void);

SYSTEM_STATUS SD_INPOINT_DELAYER_Delay(ASMLIB_SD_EVENT *p_event,
										 SD_SHARED_SESSION *p_session,
										 uint32_t delay);

SYSTEM_STATUS SD_INPOINT_DELAYER_Cancel(const SD_SHARED_SESSION *p_session);

bool SD_INPOINT_DELAYER_IsPending(const SD_SHARED_SESSION *p_session);

SYSTEM_STATUS SD_INPOINT_DELAYER_TriggerPendingDelay(const SD_SHARED_SESSION *p_session) ;

/*============================================================================*/

#endif /* #define SD_INPOINT_DELAYER_H */
