/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XTV Core
*  Task/Module Name    :    PST Time/Alarm interface
*  File Name           :    xtimer.c
*  Author              :    Karina Markarik
*  Originated          :
*
*  Description         :	Interface to give timer and alarms functionality
*                           to the PSC.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.11  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"
#include "apitype.h"
#include "apirtc.h"
#include "ucos.h"
#include "rtc.h"


/*********************************************************************/
/* Function: XMW_TIME_GetCurrent                                     */
/*                                                                   */
/* Description: Get the current system time.                         */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_NOT_AVAILABLE  unable to get time - wait for notify fn. */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME*         OUT     The current time.                        */
/*********************************************************************/
XSTATUS XMW_TIME_GetCurrent(XTIME *time_info)
{
    NDS_TIME nds_time;
    XSTATUS status = XSTATUS_NOT_AVAILABLE;

    if (time_info == NULL)
    {
        status = XSTATUS_PARAM_ERROR;
    }
    else
    {
        if (GetUtcNdsCurrentTime(&nds_time) == OK)
        {
            time_info->time = ConvertNdsTimeToTimeStamp(&nds_time); /* convert nds time to sec from 01/01/1970 */
            time_info->milli = 0;       /* not supported */
            status = XSTATUS_OK;
        }
        else /* TDT is not available yet - get the system time */
        {
            time_info->time = (OSTimeGet()/NUMBER_OF_OS_TICKS_PER_SECOND); /* gets number of seconds since power-up*/
            time_info->milli = 0;       /* not supported */
        }
    }
    return status;
}


/*********************************************************************/
/* Function: XMW_ALARM_Set                                           */
/*                                                                   */
/* Description: Set an alarm to go off at the specified time.        */
/*              NOTE: In most systems time is different on different */
/*              transponders, so its middleware responsibillity to   */
/*              make both alarm and GetCurrentTime functions work    */
/*              correctly.                                           */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME              IN  The time the alarm is required at.       */
/*   MW_ALARM_CALLBACK  IN  Callback function to be called at time   */
/*********************************************************************/
XSTATUS XMW_ALARM_Set (const XDURATION time_offset, MW_ALARM_CALLBACK *cb_function, MW_ALARM_TAG *alarm_tag)
{

	if ((cb_function == NULL) || (time_offset < 0) || (alarm_tag == NULL))
	{
		return(XSTATUS_PARAM_ERROR);
	}

	if (SetAlarmPscCallback((time_offset  / RTC_TIMER_UNITS_MS), cb_function, alarm_tag) == OK)
	{
		return(XSTATUS_OK);
	}
	else
	{
		return(XSTATUS_ERROR);
	}

}


/*********************************************************************/
/* Function: XMW_ALARM_Query                                         */
/*                                                                   */
/* Description: Query whether an alarm is already set to the given	 */
/*				time and a callback function.					     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME              IN  The time to query.				         */
/*   MW_ALARM_CALLBACK  IN  Callback function to query.			     */
/*   XBOOL				OUT Does an alarm is already set.		     */
/*********************************************************************/
XSTATUS XMW_ALARM_Query( MW_ALARM_TAG alarm_tag,
                         XDURATION *remaining_time,
			 MW_ALARM_CALLBACK **pCb_function)
{

	if ((pCb_function == NULL) || (remaining_time == NULL) || (!TIMER_TAG_VALID(alarm_tag)))
	{
		return(XSTATUS_PARAM_ERROR);
	}

	if(OK == CheckAlarmPsc(remaining_time, pCb_function, alarm_tag))
	{
	return(XSTATUS_OK);
	}
	else
	{
		return(XSTATUS_ERROR);
	}

}


/*********************************************************************/
/* Function: XMW_ALARM_Canel                                         */
/*                                                                   */
/* Description: Cancel an alarm which was previously set. The alarm	 */
/*				is identified by its time and callback function.	 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME              IN  The identifying time of the alarm.		 */
/*   MW_ALARM_CALLBACK  IN  The identifying Callback function.		 */
/*********************************************************************/
XSTATUS XMW_ALARM_Cancel(MW_ALARM_TAG alarm_tag)
{


	if (!TIMER_TAG_VALID(alarm_tag))
	{
		return(XSTATUS_PARAM_ERROR);
	}

	if (CancelAlarmPsc(alarm_tag) == OK)
	{
		return(XSTATUS_OK);
	}
	else
	{
		return(XSTATUS_ERROR);
	}

}

/*********************************************************************/
/* Function: XMW_TIME_ConvertToLocal                                 */
/*                                                                   */
/* Description: convert UTC time to local time                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_NOT_AVAILABLE  unable to get time - wait for notify fn. */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME          IN      the UTC time to be converted             */
/*   XTIME*         OUT     the UTC time converted to local time     */
/*********************************************************************/
XSTATUS XMW_TIME_ConvertToLocal(XTIME utc_time, XTIME *pLocal_time)
{
    NDS_TIME nds_time;

    if (pLocal_time == NULL)
    {
        return XSTATUS_PARAM_ERROR;
    }

    ConvertTimeStampToNdsTime(utc_time.time, &nds_time);
    if (ConvertUtcTimeToLocalTime(&nds_time) == OK)
    {
      pLocal_time->time = ConvertNdsTimeToTimeStamp(&nds_time);
      pLocal_time->milli = 0;       /* not supported */
    }
    else
    {
        return XSTATUS_NOT_AVAILABLE;
    }


    return XSTATUS_OK;
}

/*********************************************************************/
/* Function: XMW_TIME_ConvertToUTC                                   */
/*                                                                   */
/* Description: convert local time to UTC time                       */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_NOT_AVAILABLE  unable to get time - wait for notify fn. */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XTIME          IN      the local time to be converted           */
/*   XTIME*         OUT     the local time converted to UTC time     */
/*********************************************************************/
XSTATUS XMW_TIME_ConvertToUTC(XTIME local_time, XTIME *pUtc_time)
{
    NDS_TIME nds_time;

    if (pUtc_time == NULL)
    {
        return XSTATUS_PARAM_ERROR;
    }

    ConvertTimeStampToNdsTime(local_time.time, &nds_time);
    if (ConvertLocalTimeToUtcTime(&nds_time) == OK)
    {
      pUtc_time->time = ConvertNdsTimeToTimeStamp(&nds_time);
      pUtc_time->milli = 0;       /* not supported */
    }
    else
    {
        return XSTATUS_NOT_AVAILABLE;
    }

    return XSTATUS_OK;
}


