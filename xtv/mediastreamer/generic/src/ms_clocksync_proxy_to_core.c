/*
   Copyright (c) Synamedia Ltd 2020
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Synamedia Ltd and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from Synamedia Ltd
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**
 *
 * @file   ms_clocksync_proxy_to_core.c
 * @author
 * @date
 *
 * @brief  ms_clocksync_proxy_to_core is provides interface for clock sync driver STC alarm functionality through HDI layer.
 * MS uses this interface to set the STC alarm for given PTS and cancel the alarm when its needed
 *
 */

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

#include "ms_clocksync_proxy.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "type.h"
#include "hditype.h"
#include "drvclocksync.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CLOCKSYNC_PROXY_FILE_ID, "MS_CLOCKSYNC_PROXY_TO_CORE");

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
int MS_CLOCKSYNC_PROXY_SetAlarm(
                                         XCONNECTION                       connection_handle,
                                         ClockValue                        clock_value,
                                         MS_CLOCKSYNC_PROXY_PTS_ALARM_CLBK p_alarm_callback,
                                         const void                        *p_user_data,
                                         uint32_t                          *p_handle)
{
    XDEBUG_ERR1_0("MS_CLOCKSYNC_PROXY_SetAlarm NOT IMPLEMENTED YET");

    return -1;
}

/*===========================================================================*/
int MS_CLOCKSYNC_PROXY_CancelAlarm(uint32_t alarm_handle)
{
    XDEBUG_ERR1_0("MS_CLOCKSYNC_PROXY_CancelAlarm NOT IMPLEMENTED YET");

    return -1;
}

/* EOF */
