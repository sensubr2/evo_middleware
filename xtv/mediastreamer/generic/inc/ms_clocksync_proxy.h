/*
   Copyright (c) Synamedia Ltd 2020
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Synamedia Ltd and may not be used except in accordance with the terms
   of the licence that you have entered into with Synamedia Ltd.
   Use of this material without an express licence from Synamedia Ltd
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**
 *
 * @file   ms_clocksync_proxy.h
 * @author
 * @date
 *
 * @brief  ms_clocksync_proxy will provide HDI SHIM interface for MS to use the clock sync device STC alarm functionality.
 *
 */

#ifndef MS_CLOCKSYNC_PROXY_H
#define MS_CLOCKSYNC_PROXY_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "ms_types.h"
#include "ioctl_debug.h"

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*===========================================================================*/
/**  @brief Function prototype for a clock sync alarm callback
  *
  *  @param[in] alarm_handle handle that was reacehd
  *  @param[in] pts PTS value that triggered the alarm
  *  @param[in] p_user_data Pointer to a user data which was given to the
  *                         proxy when the monitor was added
  *
  *  @pre  None
  *  @post None
  *  @sa   MS_CLOCKSYNC_PROXY_SetAlarm()
  */
/*===========================================================================*/
typedef void(*MS_CLOCKSYNC_PROXY_PTS_ALARM_CLBK)(uint32_t   alarm_handle,
                                                 ClockValue pts,
                                                 void*      p_user_data);

/*===========================================================================*/
/**  @brief Set Clock Sync alarm on a specific PTS value
  *
  *  @param[in] connection_handle the connection to register
  *  @param[in] clock_value the PTS value to register for alarm
  *  @param[in] p_alarm_callback a callback function to be called when alarm is raised
  *  @param[in] p_user_data user data
  *  @param[out] p_handle handle to alarm (for cancellation)
  *
  *  @return 0 on success, -1 on failure.
  */
/*===========================================================================*/
int MS_CLOCKSYNC_PROXY_SetAlarm(
                                         XCONNECTION                       connection_handle,
                                         ClockValue                        clock_value,
                                         MS_CLOCKSYNC_PROXY_PTS_ALARM_CLBK p_alarm_callback,
                                         const void                        *p_user_data,
                                         uint32_t                          *p_handle);

/*===========================================================================*/
/**  @brief Cancel Clock Sync alarm for given alarm handle
  *
  *  @param[in] alarm_handle alarm handle to cancel
  *
  *  @return 0 on success, -1 on failure.
  */
/*===========================================================================*/
int MS_CLOCKSYNC_PROXY_CancelAlarm(uint32_t alarm_handle);


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef MS_IOCTL_DEBUG
#define MS_CLOCKSYNC_PROXY_SetAlarm(connection_handle, clock_value, p_alarm_callback, p_user_data, p_handle) \
        PrintMS_CLOCKSYNC_PROXY_SetAlarm(connection_handle, clock_value, p_alarm_callback, p_user_data, p_handle, __FILE__,__LINE__)

#define MS_CLOCKSYNC_PROXY_CancelAlarm(alarm_handle) \
        PrintMS_CLOCKSYNC_PROXY_CancelAlarm(alarm_handle, __FILE__,__LINE__)
#else /* no MS_IOCTL_DEBUG */
#define MS_CLOCKSYNC_PROXY_SetAlarm(connection_handle, clock_value, p_alarm_callback, p_user_data, p_handle) \
        MS_CLOCKSYNC_PROXY_SetAlarm(connection_handle, clock_value, p_alarm_callback, p_user_data, p_handle)

#define MS_CLOCKSYNC_PROXY_CancelAlarm(alarm_handle) \
        MS_CLOCKSYNC_PROXY_CancelAlarm(alarm_handle)
#endif /* MS_IOCTL_DEBUG */

#endif /* MS_CLOCKSYNC_PROXY_H */

