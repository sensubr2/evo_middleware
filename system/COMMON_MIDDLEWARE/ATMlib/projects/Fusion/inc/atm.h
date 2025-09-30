/*
Copyright (c) NDS Limited 2005-2008

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _ATM_H_
#define _ATM_H_
	

/** 
* @addtogroup  ATM
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/

#include "sysinit_common.h"

/*****************************************************************************\
Definitions
\*****************************************************************************/



/*****************************************************************************\
Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
/**  @brief Returns component version string
*
*  @param[out] pStaticVersionString null terminated version string {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
*
*  @retval #ATMLIB_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  Retrieves the standard component's version string, whose length cannot 
*  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
*/
SYSTEM_STATUS ATM_GetVersionString(char *pStaticVersionString);

/*===========================================================================*/
/**  @brief Component Run Level Change call back
*
*  @param[in] newstate The run level state that the client should change to 
*  @param[in] handle An identifier unique to the component being addressed
*
*  @retval returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK or 	SYSINIT_STATUS_IPC_PROBLEM
*
*  @see SYSINIT::SYSINIT_RequestRunLevelChange
*  @see SYSINIT::SYSINIT_ComponentRunLevelStruct
*  @see SYSINIT::SYSINIT_StartComponents
*
*  Request the component to enter the specified run level.
*/
SYSINIT_STATUS ATM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);
/*===========================================================================*/

/* @} */

#endif /* _ATM_H_ */


