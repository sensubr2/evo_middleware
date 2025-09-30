
/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose:
\*****************************************************************************/

#ifndef _API_ASM_H
#define _API_ASM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "system_common.h"

/*!
 *  \brief  This enumerates the run levels of ASM.
 */
typedef enum ASM_RUN_LEVEL
{
    ASM_RUN_LEVEL_START = 0,    /*!<Not to be used by client, It's only to validate the user input*/
    ASM_RUN_LEVEL_INITIALISE,   /*!<1.This run level initializes the internal data structures of the ASM component*/
    ASM_RUN_LEVEL_PREPARE,      /*!<2.Prepare the ASM component*/
    ASM_RUN_LEVEL_ACTIVE,       /*!<3.Config Read's and Initialize the required MPL's interface*/
    ASM_RUN_LEVEL_PVR,          /*!<4.Initialize all the ASMlib mpls that require PVR state*/
    ASM_RUN_LEVEL_STANDBY,      /*!<5.Not in use. Reserved for future*/
    ASM_RUN_LEVEL_SHUTDOWN,     /*!<6.This will free all the resources created/held by ASM*/
    ASM_RUN_LEVEL_END = 0xffff  /*!<Not be used by client, It's only to validate the user input*/
} ASM_RUN_LEVEL;

/*!
 *  \brief  This enumerates the run level completes of ASM.
 */
typedef enum ASM_RUN_LEVEL_COMPLETE_STATE
{
    ASM_RUN_LEVEL_COMPLETE_STATE_NONE = 0,
    ASM_RUN_LEVEL_COMPLETE_STATE_INITIALISE,
    ASM_RUN_LEVEL_COMPLETE_STATE_PREPARE,
    ASM_RUN_LEVEL_COMPLETE_STATE_ACTIVE,
    ASM_RUN_LEVEL_COMPLETE_STATE_PVR,
    ASM_RUN_LEVEL_COMPLETE_STATE_LOWPOWER,    
    ASM_RUN_LEVEL_COMPLETE_STATE_STANDBY,
    ASM_RUN_LEVEL_COMPLETE_STATE_SHUTDOWN,
    ASM_RUN_LEVEL_COMPLETE_STATE_END = 0xffff
} ASM_RUN_LEVEL_COMPLETE_STATE;

/*!
 *  \brief  Register the ASM run level state callback
 */
typedef void (*ASM_RUN_LEVEL_STATUS_CALLBACK)(ASM_RUN_LEVEL_COMPLETE_STATE current_run_level_state);

/*===========================================================================*/
/**  @brief Component Run Level Change call back
*
*  @param[in] newstate The run level state that the client should change to
*
*  Request the component to enter the specified run level.
*/
void ASM_RunLevelRequest(ASM_RUN_LEVEL asm_run_level_request);

/*===========================================================================*/
/**  @brief Register the callback to get the run level completion status
*
*  @param[in] callback The callback function to get the run level notification
*
*  @retval returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK
*
*/
SYSTEM_STATUS ASM_RegisterRunLevelStateCallback(ASM_RUN_LEVEL_STATUS_CALLBACK callback);

/*===========================================================================*/
/**  @brief Unregister the callback of run level completion status
*
*  @param[in] None
*
*  @retval returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK
*
*/
SYSTEM_STATUS ASM_UnregisterRunLevelStateCallback(void);

/*===========================================================================*/
/**  @brief Get the run level completion status
*
*  @param[in] None
*
*  @retval returns ASM_RUN_LEVEL_COMPLETE_STATE
*
*/
ASM_RUN_LEVEL_COMPLETE_STATE ASM_GetRunLevelState(void);

#ifdef __cplusplus
}
#endif

#endif      /* _API_ASM_H */
