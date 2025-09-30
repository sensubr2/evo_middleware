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

#ifndef _PANORAMA_AGENT_H_
#define _PANORAMA_AGENT_H_


/** 
* @addtogroup  PANORAM_AGENT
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
Definitions
\*****************************************************************************/

#define PANORAMA_AGENT_IF	(1) /*!< @brief  File ID for PANORAMA_AGENT for creating specific statuses */

/** @brief PANORAMA_AGENT component return status values */
#define PANORAMA_AGENT_MAKE_STATUS(severity, status)		(SYSTEM_MAKE_COMPONENT_STATUS(PANORAMA_AGENT_COMP_ID, PANORAMA_AGENT_IF, (severity), (status))) /*!< @brief  Failure status for COMP */
#define PANORAMA_AGENT_STATUS_OK				(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_NONE,   0))			/*!< @brief  Success status for PANORAMA_AGENT */
#define PANORAMA_AGENT_STATUS_FAILURE				(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 1))			/*!< @brief  FAILURE */
#define PANORAMA_AGENT_STATUS_NOT_ENOUGH_MEMORY			(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 2))			/*!< @brief  Not enough memory to return all the rows by select action */
#define PANORAMA_AGENT_STATUS_NOT_SUPPORTED_API			(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 3))			/*!< @brief  API not supported for the project */
#define PANORAMA_AGENT_STATUS_INVALID_PARAMETERS		(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 4))			/*!< @brief  invalid parameters */
#define PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA		(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 5))			/*!< @brief  failed to retrieve data from the MW */
#define PANORAMA_AGENT_STATUS_MAX_LISTENERS			(PANORAMA_AGENT_MAKE_STATUS(SEVERITY_SEVERE, 6))			/*!< @brief  maximal number of listeners already registered */


/*****************************************************************************\
Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
/**  @brief Returns component version string
*
*  @param[out] pStaticVersionString null terminated version string {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
*
*  @retval #PANORAMA_AGENT_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  Retrieves the standard component's version string, whose length cannot 
*  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
*/
SYSTEM_STATUS PANORAMA_AGENT_GetVersionString(char *pStaticVersionString);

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
SYSINIT_STATUS PANORAMA_AGENT_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);

/* @} */

#endif /* _PANORAMA_AGENT_H_ */
