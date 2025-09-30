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

#ifndef _ASM_H_
#define _ASM_H_

/**
@mainpage ASM - ASM ICD Main Page
*/

/** 
* @defgroup ASM ASM Interface
* @addtogroup ASM  
*		  This provides the ASM Component Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "system_common.h"
#include "sysinit_common.h"

/* project include files */
#include "asm_common.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/************************************************************************/
/*							ASM APIs                                */
/************************************************************************/

/*===========================================================================*/
/**  @brief Returns component version string
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  *
  *  @param[out] pStaticVersionString null terminated version string {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
  *  @retval SYSINIT_STATUS_OK if completed successfully.
  *  @retval #ASM_COMMON_STATUS_FAILURE if an error occurred.
  */

SYSTEM_STATUS ASM_GetVersionString(char *pStaticVersionString);

/*===========================================================================*/
/**  @brief Request the component to enter the specified run level.
  *
  *	 The function tries to change the component's run level to the requested one. 
  *  The run level is ASM's state. Every run level permits ASM to run a specified 
  *  range of tasks. The function must be called by SYSINIT only.
  *
  *  @param[in] newstate The run level state that the client should change to 
  *  @param[in] handle An identifier unique to the component being addressed
  *  @retval returns SYSINIT_STATUS_OK if completed successfully, another status value if an error occurred
  *
  *  @see SYSINIT::SYSINIT_RequestRunLevelChange
  *  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
  *  @see SYSINIT::SYSINIT_StartComponents
  */
  
SYSTEM_STATUS ASM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, 
								  SYSINIT_ComponentHandle handle);

/* @} */

#endif      /* _ASM_H_ */



/*
(*Update)(session, item, prev_or_next, trans_point, private_data)

(*Cancel)(session, item, status, private_data)
*/

