/*****************************************************************************
 *  Copyright (c) 2020  : Synamedia Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EVO
 *  Task/Module Name    :  Clock Sync Device
 *  File Name           :  drvclocksync.h
 *  Author              :
 *  Originated          :  11/05/2020
 *
 *  Description         :  Headers of SHIM Clock Sync Device
 *
 ******************************************************************************
 *  Modification History
 *  ----------------------------------------------------------------
 *  Revision:   1.0  Author:                           Date:
 ******************************************************************************/

#ifndef __DRVCLOCKSYNC_H__
#define __DRVCLOCKSYNC_H__

/*************************** INCLUDES & MACROCS *******************************/


/********************************** ENUMS *************************************/


/******************************* STRUCTURES ***********************************/

/** @brief A tag used to identify an alarm request */
typedef uint32_t SHIM_CLOCKSYNC_STC_TAG;

/** @brief A client supplied user cookie */
typedef uintptr_t SHIM_CLOCKSYNC_STC_USER_COOKIE;

typedef void (*SHIM_CLOCKSYNC_STC_ALARM)(SHIM_CLOCKSYNC_STC_TAG tag,
                              ClockValue pts,
                              SHIM_CLOCKSYNC_STC_USER_COOKIE user_cookie);


/***************************** FUNCTION PROTOTYPES ****************************/

HDI_STATUS HDISHIM_ClockSyncSetAlarm (XCONNECTION xcon,
                                      ClockValue clock_value,
                                      SHIM_CLOCKSYNC_STC_ALARM p_alarm_callback,
                                      SHIM_CLOCKSYNC_STC_USER_COOKIE p_user_data,
                                      SHIM_CLOCKSYNC_STC_TAG *p_handle);

HDI_STATUS HDISHIM_ClockSyncCancelAlarm (SHIM_CLOCKSYNC_STC_TAG tag);

#endif /* !__DRVCLOCKSYNC_H__ */

