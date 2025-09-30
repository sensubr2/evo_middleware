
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

#ifndef _API_ATM_H
#define _API_ATM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "system_common.h"

/*!
 *  \brief  This enumerates the run levels of ATM.
 */
typedef enum ATM_RUN_LEVEL
{
    ATM_RUN_LEVEL_START = 0,      /*!< Not to be used by client, It's only to
                                      validate the user input. */

    ATM_RUN_LEVEL_INITIALISE, /*!< 1. This run level initializes the
                                      internal data structures of the ATM component. */

    ATM_RUN_LEVEL_ACTIVE,     /*!< 2. Config Read's and Initialize the required MPL's interface*/

    ATM_RUN_LEVEL_PVR ,        /*!< 3. Initialize all the atmlib mpls that require PVR state */

    ATM_RUN_LEVEL_STANDBY,    /*!< 4. Not in use. Reserved for future. */

    ATM_RUN_LEVEL_SHUTDOWN,   /*!< 5. This will free all the resources created/held by ATM. */

    ATM_RUN_LEVEL_END = 0xffff    /*!< Not be used by client, It's only to
                                      validate the user input. */
} ATM_RUN_LEVEL;

/*!
 *  \brief  This enumerates the run level completes of ATM.
 */
typedef enum ATM_RUN_LEVEL_COMPLETE_STATE
{
    ATM_RUN_LEVEL_COMPLETE_STATE_NONE = 0,
    ATM_RUN_LEVEL_COMPLETE_STATE_INIT,
    ATM_RUN_LEVEL_COMPLETE_STATE_PREPARE,
    ATM_RUN_LEVEL_COMPLETE_STATE_ACTIVE,
    ATM_RUN_LEVEL_COMPLETE_STATE_PVR,
    ATM_RUN_LEVEL_COMPLETE_STATE_STANDBY,
    ATM_RUN_LEVEL_COMPLETE_STATE_SHUTDOWN,
    ATM_RUN_LEVEL_COMPLETE_STATE_LOWPOWER,
    ATM_RUN_LEVEL_COMPLETE_STATE_END = 0xffff
} ATM_RUN_LEVEL_COMPLETE_STATE;

/*!
 *  \brief  Register the ATM run level state callback
 */
typedef void (*ATM_RUN_LEVEL_STATUS_CALLBACK)(ATM_RUN_LEVEL_COMPLETE_STATE current_run_level_state);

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
void ATM_RunLevelRequest(ATM_RUN_LEVEL atm_run_level_request);

/*===========================================================================*/
/**  @brief Register the callback to get the run level completion status
*
*  @param[in] callback The callback function to get the run level notification
*
*  @retval returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK
*
*/
SYSTEM_STATUS ATM_RegisterRunLevelStateCallback(ATM_RUN_LEVEL_STATUS_CALLBACK callback);

/*===========================================================================*/
/**  @brief Unregister the callback of run level completion status
*
*  @param[in] None
*
*  @retval returns SYSINIT_STATUS_OK, SYSINIT_STATUS_NOT_OK
*
*/
SYSTEM_STATUS ATM_UnregisterRunLevelStateCallback(void);

/*===========================================================================*/
/**  @brief Get the run level completion status
*
*  @param[in] None
*
*  @retval returns ATM_RUN_LEVEL_COMPLETE_STATE
*
*/
ATM_RUN_LEVEL_COMPLETE_STATE ATM_GetRunLevelState(void);

#ifdef __cplusplus
}
#endif

#endif      /* _API_ATM_H */
