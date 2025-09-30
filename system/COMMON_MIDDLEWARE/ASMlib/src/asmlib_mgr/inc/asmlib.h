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

#ifndef _ASMLIB_H_
#define _ASMLIB_H_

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
#include "nds/xstd.h"

/* project include files */
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _ASMLIB_RunLevelState
{
    ASMLIB_RunLevelStateUndef = 0,
    ASMLIB_RunLevelStateInitialized,
    ASMLIB_RunLevelStatePrepared,    
    ASMLIB_RunLevelStateActive, 
    ASMLIB_RunLevelStatePVR,            
    ASMLIB_RunLevelStateLowPower,
    ASMLIB_RunLevelStateStandby,        
    ASMLIB_RunLevelStateShutdown,       

    ASMLIB_RunLevelStateLastValue
}ASMLIB_RunLevelState;

typedef void (*ASMLIB_COMPLETION_CALLBACK)(SYSTEM_STATUS nStatus, 
	ASMLIB_RunLevelState eNewState, uint32_t nTag);

typedef enum __ASMLIB_SUBSCRIPTION_STATUS
{
	E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN,

	E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED,
	E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED,

	E_ASMLIB_SUBSCRIPTION_STATUS_LAST

}ASMLIB_SUBSCRIPTION_STATUS;

/************************************************************************/
/*							ASMLIB APIs                                */
/************************************************************************/

/*===========================================================================*/
/**  @brief Returns component version string
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  *
  *  @param[out] pStaticVersionString null terminated version string {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
  *  @retval #ASM_COMMON_STATUS_OK if completed successfully.
  *  @retval #ASM_COMMON_STATUS_FAILURE if an error occurred.
  */
SYSTEM_STATUS ASMLIB_GetVersionString(char *pStaticVersionString);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Request the component to enter the specified run level.
  *
  *	 The function tries to change the component's run level to the requested one. 
  *  The run level is ASMLIB's state. Every run level permits ASMLIB to run a specified 
  *  range of tasks. The function must be called by SYSINIT only.
  *
  *  @param[in] newstate The run level state that the client should change to 
  *  @param[in] component_handle An identifier unique to the component being addressed
  *  @retval returns #ASM_COMMON_STATUS_OK if completed successfully, another status value if an error occurred
  */
SYSTEM_STATUS ASMLIB_RunLevelRequest(ASMLIB_RunLevelState eRequestedState, 
									 ASMLIB_COMPLETION_CALLBACK pCallback);
/*===========================================================================*/

/* @} */


/*===========================================================================*/
/**  @brief Terminates the component. Effectively destroys memory pool 
  *    used by the component and terminates DIAG interface.
  *
  *  @retval returns #ASM_COMMON_STATUS_OK if completed successfully, another status value if an error occurred
  */
SYSTEM_STATUS ASMLIB_Terminate(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets current Dynamic subscription status
*
*  @param[in] eStatus ASM current Dynamic subscription status.
*  @retval #ASM_COMMON_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS eStatus);
/*===========================================================================*/

#endif      /* _ASMLIB_H_ */

