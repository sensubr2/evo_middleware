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

#ifndef _ASMLIB_SESSION_INTERNAL_H_
#define _ASMLIB_SESSION_INTERNAL_H_

/**
@mainpage ASMLIB - ASMLIB ICD Main Page
*/

/** 
* @defgroup ASMLIB Interface
* @addtogroup ASMLIB  
*		  This provides the ASMLIB Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_common.h"
#include "asmlib.h"
#include "asmlib_internal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _ASMLIB_MSG_TYPE_SESSION
{
	E_ASMLIB_MSG_TYPE_SESSION_UNDEF = ASMLIB_MSG_TYPE_SESSION_RANGE_START,

	E_ASMLIB_MSG_TYPE_SESSION_SIGNALLING_RECEIVED,
	E_ASMLIB_MSG_TYPE_SESSION_PLAYLIST_DESTROYED,
	E_ASMLIB_MSG_TYPE_SESSION_SO_DESTROYED,
	E_ASMLIB_MSG_TYPE_SESSION_FETCH_CANCELED,
	E_ASMLIB_MSG_TYPE_SESSION_LOOK_AHEAD_STOPPED,

	E_ASMLIB_MSG_TYPE_SESSION_LAST,

}ASMLIB_MSG_TYPE_SESSION;

SYSTEM_STATUS ASMLIB_Session_ReceiveMessage(ASMLIB_MSG_TYPE_SESSION eEvent, 
											const void *pPayload, 
											uint32_t nPayloadSize);

/*===========================================================================*/
/**  @brief Sets current Dynamic subscription status
*
*  @param[in] eStatus ASM current Dynamic subscription status.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_SetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS eStatus);
/*===========================================================================*/


#endif      /* _ASMLIB_SESSION_INTERNAL_H_ */

