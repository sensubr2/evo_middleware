/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef GMS_TIME_H
#define GMS_TIME_H

/* Definitions for the new xdebug - necessary to support XERR_GO */
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef void (GMS_TIME_ALARM_CALLBACK) (_in_ XULONG alarm_tag);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief init the GMS time model
    @return none.
*/
PUBFUNC void GMS_TIME_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get the current time
    @param[in] pTime	The current time
    @return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PUBFUNC XSTATUS GMS_TIME_GetCurrent(XTIME *pTime);
/*===========================================================================*/

/*===========================================================================*/
/** @brief return the difference in seconds beteen local time to system time.
    @return The Time Zone difference in seconds
*/
PUBFUNC XULONG GMS_TIME_GetTimeZoneInfo(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets an alarm to go off at the specified time offset relative to the current time.
    @param[in] time_offset		The time at which the alarm is required, relative to the current time (milliseconds)
    @param[in] pCb_function		The callback function to be called at the alarm time
    @param[out] pAlarm_tag		The tag identifying the alarm request
    @return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PUBFUNC XSTATUS GMS_TIME_SetAlarm(_in_  const XDURATION			time_offset,
								  _in_  GMS_TIME_ALARM_CALLBACK	*pCb_function,
								  _out_ XULONG					*pAlarm_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Query the details of the alarm identified by the given tag.
    @param[in] alarm_tag		The identifying tag of the alarm.
    @param[out] remaining_time	The time remaining from the current time until the alarm time (milliseconds).
    @param[out] ppCb_function	Pointer to the callback function which will be called at the alarm time.
	@return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PUBFUNC XSTATUS GMS_TIME_QueryAlarm(_in_  XULONG					alarm_tag,
									_out_ XDURATION					*remaining_time,
									_out_ GMS_TIME_ALARM_CALLBACK	**ppCb_function);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Cancels an alarm which was previously set. The alarm	is identified by its tag.
    @param[in] alarm_tag	The identifying tag of the alarm.
    @return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PUBFUNC void GMS_TIME_CancelAlarm(_in_ XULONG	alarm_tag);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Cancels all the alarms previously set.
    @return XSTATUS_OK for success, or XSTATUS_ERROR otherwise.
*/
PUBFUNC void GMS_TIME_CancelAllAlarms(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change the GMS time mode.
    @param[in] time_mode  the new time mode
				GMS_TIME_MODE_SYS_TIME			Time set by system time (real time) 
				GMS_TIME_MODE_USER_TIME_FIX		Time set onlt by user - time dos not progress 
				GMS_TIME_MODE_USER_TIME_PROGRESSIVE	Time progress by system time but can also be change by user
    @return XSTATUS_OK if ok, 
			XSTATUS_GMS_TIME_MODE_NOT_SUPPORTED - the new time mode not supported by GMS  
*/
PUBFUNC XSTATUS GMS_TIME_SetTimeMode(_in_ int time_mode);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the new time the clock. 
	@param[in] sec		
	@param[in] milli  
    @return void 
	@note Work in GMS_TIME_MODE_USER_TIME_FIX, and GMS_TIME_MODE_USER_TIME_PROGRESSIVE modes
*/
PUBFUNC void GMS_TIME_TimeJumpForward(_in_ int sec, _in_ int milli);
/*===========================================================================*/



#endif /* GMS_TIME_H */

