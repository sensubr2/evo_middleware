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

#ifndef _ASM_TYPES_H_
#define _ASM_TYPES_H_

/** 
* @defgroup ASMTYPES ASM Fusion specific interface
* @addtogroup ASMTYPES  
*		  This provides the ASM Fusion specific datatypes not available in other middlewares
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef uint32_t ASM_TYPES_SESSION_PBAG_HANDLE;

#define ASM_TYPES_SESSION_PBAG_HANDLE_INVALID		(0xFFFFFFFF)

typedef enum ASM_TYPES_SESSION_TYPE_TAG
{
	E_ASM_TYPES_SESSION_TYPE_UNDEF = 0,	/*!< @brief The enum undefined value. */
	E_ASM_TYPES_SESSION_TYPE_LIVE,				/*!< @brief Live session */
	E_ASM_TYPES_SESSION_TYPE_PLAYBACK,		/*!< @brief Playback session */
	E_ASM_TYPES_SESSION_TYPE_RECORD,			/*!< @brief Record session */
	E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK,		/*!< @brief RB playback session */
	E_ASM_TYPES_SESSION_TYPE_LAST				/*!< @brief enum last value */
} ASM_TYPES_SESSION_TYPE;

/* @} */

#endif      /* _ASM_TYPES_H_ */

