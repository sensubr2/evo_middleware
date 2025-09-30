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
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_DAILY_CAP_MONITOR_H_
#define _CAMPMAN_DAILY_CAP_MONITOR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "system_common.h"
#include "systemtime.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Start monitoring for midnight events to reset daily caps
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DAILY_CAP_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stop monitoring for midnight events to reset daily caps
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DAILY_CAP_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets daily_cap reset alarm to the nearest midnight
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DAILY_CAP_ResetAlarm(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Is called when gets notif. from disk_man about change in disk state
	@param is_disk_active_new_state true if disk is in active state now,false otherwise
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
void CAMPMAN_DAILY_CAP_SetDiskState(bool is_disk_active_new_state);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Is called when gets notif. from disk_man about change in disk state
	@param disk_state true new disk state
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DAILY_CAP_DiskStateChange(ATMLIB_MPL_DISK_MAN_STATE disk_state);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Handles daily cap timeout
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DAILY_CAP_HandleDailyCapTimeout(void);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns the daily cap reset hour
*/
void CAMPMAN_DAILY_CAP_GetDailyCapResetHour(uint32_t *daily_cap_reset_hour);

/*===========================================================================*/

#endif /*_CAMPMAN_DAILY_CAP_MONITOR_H_*/

