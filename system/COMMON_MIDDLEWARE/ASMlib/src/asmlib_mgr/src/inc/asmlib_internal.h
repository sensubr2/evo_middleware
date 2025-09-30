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

#ifndef _ASMLIB_INTERNAL_H_
#define _ASMLIB_INTERNAL_H_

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
#include "systemutil_ctx.h"

/* project include files */
#include "asm_common.h"
#include "asmlib.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ASMLIB_MSG_TYPE_MAIN_RANGE_START		1
#define ASMLIB_MSG_TYPE_MAIN_RANGE_END			100

#define ASMLIB_MSG_TYPE_SESSION_RANGE_START		101
#define ASMLIB_MSG_TYPE_SESSION_RANGE_END		200

#define ASMLIB_MSG_TYPE_PLAYLIST_RANGE_START	201
#define ASMLIB_MSG_TYPE_PLAYLIST_RANGE_END		300

typedef enum _ASMLIB_SUBCOMPONENTS
{
	ASMLIB_SUBCOMPONENTS_UNDEF,
	ASMLIB_SUBCOMPONENTS_ASMLIB,
	ASMLIB_SUBCOMPONENTS_DSD,

	ASMLIB_SUBCOMPONENTS_LAST
}ASMLIB_SUBCOMPONENTS;

typedef enum _ASMLIB_MSG_TYPE_MAIN
{
	E_ASMLIB_MSG_TYPE_MAIN_UNDEF = ASMLIB_MSG_TYPE_MAIN_RANGE_START,
	E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST,
	E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST_COMPLETED,
	E_ASMLIB_MSG_TYPE_MAIN_SHUTDOWN_REQUESTED,

	E_ASMLIB_MSG_TYPE_MAIN_LAST

}ASMLIB_MSG_TYPE_MAIN;

typedef struct _ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT
{
	ASMLIB_SUBCOMPONENTS m_eSubComp;
	SYSTEM_STATUS m_nStatus;
	ASMLIB_RunLevelState m_eRunLevelState;

}ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
	
SYSTEM_STATUS ASMLIB_PostMessage(uint32_t event, 
							  const void *payload, 
							  uint32_t payloadsize);

SYSTEM_STATUS  ASMLIB_GetContext(SYSTEMUTIL_CTX_Context* pContext);

#endif      /* _ASMLIB_INTERNAL_H_ */


