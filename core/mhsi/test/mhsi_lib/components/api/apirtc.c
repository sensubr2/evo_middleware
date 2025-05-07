/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iDTV - API 4
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         : Source file for timers miscellaneous section API
*                      :
*
******************************************************************************/

#include <stdint.h>
#include <stdio.h>

#include "type.h"
#include "stdbool.h"

#include "apitype.h"
#include "apirtc.h"
#include "locator.h"
#include "kapi.h"

/************************************************************************
* Structure Declaration
************************************************************************/

#define APIRTC_ALARM_OBJ_INVALID_HANDLE		( 0 )
#define APIRTC_ALARM_INVALID_INDEX			( 0xFF )

#define APIRTC_MAX_ALARM				( 10 )

/* Get the milliseconds per a ticks. 10 ms is equal to 1 ticks */
#define APIRTC_MS_PER_TICKS				( 10 )

/* Conver the milli-seconds to ticks.
 * Say example, 10 milliseconds is equal to 1 ticks
 * 3 ticks is equal to 30 milliseconds.
 */
#define APIRTC_CONVERT_MS_TO_TICKS(__MS__) ( ( __MS__ < APIRTC_MS_PER_TICKS) ? \
											( 1 ) : ( __MS__ / APIRTC_MS_PER_TICKS ) )

typedef struct t_AlarmTimerInfo
{
	cyg_alarm	stCygAlarmObj;

	cyg_handle_t	hdlToAlarmObj;
}AlarmTimerInfo;

/************************************************************************
* Global Variable
************************************************************************/

static AlarmTimerInfo gsstAlarmInfo[ APIRTC_MAX_ALARM ];

/************************************************************************
* FUNCTION PROTOTYPES
************************************************************************/

static ULONG ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime);

static STATUS APIResetAlarmHandle( ULONG hdlAlarm );

static uint8_t APIGetFreeAlarmSlot( void );

static void ConvertTimeStampToNdsTime(const ULONG time_stamp, NDS_TIME *p_ndsTime);

/*******************************************************************************
 *  Function Name : APIGetUtcNdsCurrentTime
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current UTC time and date in
 *                          anNDS time structure.
 *
 *  \param[out]             *nds_time           Pointer to where to store the
 *                                              current UTC time and date.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
	ULONG	utc_time_t;

	if ( NULL == nds_time )
	{
		return ( NOT_OK );
	}

	utc_time_t = MHSI_GetCurrentTime( );

	if ( OK != APIAnsiTimeTypeToNdsTime( &utc_time_t, nds_time ) )
	{
		return ( NOT_OK );
	}

	return ( OK );
}

/*******************************************************************************
 *  Function Name : APIGetUtcNdsCurrentTimeInMs
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current UTC date and time in milliseconds.
 *
 *  \param[out]             *date       - Pointer to Modified Julien Date.
 *                          *time_in_ms - Pointer to UTC in milliseconds.
 *
 *  \return                 STATUS      - OK or ERROR or ILLEGAL_PARAMETER
 *
 ********************************************************************************/
STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
	/*	Now its not require */

	return ( NOT_OK );
}

/*******************************************************************************
 *  Function Name : APIGetLocalNdsCurrentTime
 *******************************************************************************/
 /*!
 *  \brief                 This function gets the current local time and date in
 *                         an NDS time structure.
 *
 *  \param[out]            *nds_time            Pointer to where to store the
 *                                              current UTC time and date.
 *
 *  \return                STATUS               OK or ERROR
 *
 ********************************************************************************/
STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
	/*	Now its not require */

	return ( NOT_OK );
}

 /****************************************************************************
  *  Function Name       : APISetTimerCallback
  ****************************************************************************/
  /*!
  *  \brief                 This API is used to set a timer in milliseconds.
  *                         A callback must be registered to get the
  *                         notification when timer is elapsed using
  *                         API_TIMER_CALLBACK.
  *                         The user_data will be returned when timer elapses
  *                         User data is not examined.
  *                         A unique timer_id will be synchronously returned
  *                         to the caller which should be used to clear the
  *                         timer using APIClearTimerCallback.
  *
  *                         NOTE: APISetTimer is deprecated and this is
  *                               implemented as an enhancement for more
  *                               flexibility
  *
  *  \param[In]             delay     - Delay set in milli sec
  *                                    [the least resolution is 20ms & also the
  *                                     delay must be in multiple of 20ms]
  *  \param[In]             user_data - User data to be returned in the
  *                                     registered callback by client.
  *  \param[In]             callback  - Callback to be registered by client
  *                                     which will be fired when timer elapses
  *  \param[Out]            timer_id  - Timer id value returned during Set &
  *                                     same will be returned to client in
  *                                     callback when timer elapses
  *
  *  \return                 STATUS
  *                          OK - success,
  *                          API_TIMER_NOT_SET - max timers are used,
  *                          NOT_OK - unknown error,
  *                          ILLEGAL_PARAMETER - Invalid Parameter
  *                                     (If timer id or Callback is a NULL pointer)
  *
  ********************************************************************************/
STATUS APISetTimerCallback(ULONG delay,
                            TAG user_data,
                            API_TIMER_CALLBACK timer_callback,
                            ULONG *timer_id)
{
	 STATUS RetStatus = NOT_OK;

#if !BUILD_TEST_APPLICATION
	cyg_tick_count_t triggerTime;
	cyg_handle_t hCounter;
	uint8_t	uiSlotID;

	uiSlotID = APIGetFreeAlarmSlot( );

	do
	{
		if ( APIRTC_ALARM_INVALID_INDEX == uiSlotID )
		{
			break;
		}

		/* Get the real time clock handle */

		hCounter = cyg_real_time_clock();

		cyg_alarm_create( hCounter,
							( cyg_alarm_t *) timer_callback,
							(cyg_addrword_t) user_data,
							&(gsstAlarmInfo[ uiSlotID ] .hdlToAlarmObj),
							&(gsstAlarmInfo[ uiSlotID ] .stCygAlarmObj) );

		/* Validate the timer object */
		if ( NULL == gsstAlarmInfo[ uiSlotID ] .hdlToAlarmObj )
		{
			break;
		}

		/* Handle return to user */

		timer_id = gsstAlarmInfo[ uiSlotID ] .hdlToAlarmObj;

		/* Conver the delay to ticks from milliseconds */

		triggerTime = APIRTC_CONVERT_MS_TO_TICKS( delay ); /* It will return ticks */

		/* Add the current time to get actual timer expire time */

		triggerTime +=MHSI_GetSystemTime( );

		cyg_alarm_initialize( gsstAlarmInfo[ uiSlotID ] .hdlToAlarmObj, triggerTime, TRUE );

		RetStatus = OK;
	}while( FALSE );
#endif

	return ( RetStatus );
}
 /*******************************************************************************
 *  Function Name : APIClearTimerCallback
 ********************************************************************************/
 /*!
 *  \brief                  This API is used to clear a previously set timer using
 *                          APISetTimerCallback.
 *
 *  \param[in]              timer_id            The ID of the timer to be cleared
 *
 *  \return                 STATUS              OK, NOT_OK, TIMER_NOT_SET
 *
 ********************************************************************************/

STATUS APIClearTimerCallback(ULONG timer_id)
{
#if !BUILD_TEST_APPLICATION
	cyg_alarm_delete( timer_id );

	/* Reset the handle from the global timer info */

	APIResetAlarmHandle( timer_id );
#else
	return ( NOT_OK );
#endif
}
 /*******************************************************************************
 *  Function Name : APIConvertUtcTimeToLocalTime
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current local time and date in
 *                          an NDS time structure.
 *
 *  \param[in,out]          *nds_time           On input to the function, points
 *                                              to the UTC time and date to be
 *                                              converted.On output from the
 *                                              function, points to the converted
 *                                              local time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
	 /*  Now its not require */

	 return ( NOT_OK );
}
 /*******************************************************************************
 *  Function Name : APIConvertLocalTimeToUtcTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts the local time and date
 *                          specified in an NDS time structure to UTC time and
 *                          date in an NDS time structure.
 *
 *  \param[in,out]          *nds_time           On input to the function, points
 *                                              to the local time and date to be
 *                                              converted.On output from the function,
 *                                              points to the converted UTC time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
	/*	Now its not require */
	 return ( NOT_OK );
}
 /*******************************************************************************
 *  Function Name : APINdsTimeToAnsiTimeType
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified in an
 *                          NDS time structure to ANSI time(number of seconds
 *                          since 00:00:00 GMT January 1, 1970).
 *
 *  \param[in]              *nds_time           Pointer to the time and date to
 *                                              be converted.
 *  \param[out]             *ansi_time_t        Pointer to the converted ANSI time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
	 if((ansi_time_t != NULL) && (nds_time != NULL))
	 {
		 *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
		 return( OK );
	 }

	 return( ERROR );
}
 /*******************************************************************************
 *  Function Name : APIAnsiTimeTypeToNdsTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified as
 *                          ANSI time (number of seconds since 00:00:00 GMT
 *                          January 1, 1970) to an NDS time structure.
 *
 *  \param[in]              *ansi_time_t        Pointer to the time and date
 *                                              to be converted.
 *  \param[out]             *nds_time           Pointer to the converted time
 *                                              and date.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
	if((ansi_time_t != NULL) && (nds_time != NULL))
	{
		ConvertTimeStampToNdsTime(*ansi_time_t, nds_time);
		return(OK);
	}
	return(ERROR);
}

/*******************************************************************************
 *
 *  Function Name : APINdsTimeToAnsiTimeType
 *  Description   : This function will convert an NDS_TIME to an ANSI time
 *                : (seconds since 1/1/1970)
 *
 *  Parameters    : const NDS_TIME *nds_time
 *                : ULONG *ansi_time_t
 *
 *  Changes       : ansi_time_t
 *  Returns       : STATUS
 *
 ******************************************************************************/

static ULONG ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}

/*******************************************************************************
* ConvertTimeStampToNdsTime
*
* This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
* Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
* SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
*
* Inputs:		 time_stamp 	a 32-bit TIME_STAMP
*				 p_ndsTime		points to an NDS_TIME structure in which
*								the converted time is returned
* Returns:		 none
* Side effects:  none
******************************************************************************/

void ConvertTimeStampToNdsTime(const ULONG time_stamp, NDS_TIME *p_ndsTime)
{
	p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
	p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

/*******************************************************************************
*  Function Name : APIResetAlarmHandle
********************************************************************************/
/*!
*  \brief				   This API will reset the alarm object in Alarm info struct.
*
*
*  \param[in]			   hdlAlarm - Handle to reset.
*
*
*  \return				   STATUS			   OK or ERROR
*
********************************************************************************/

static STATUS APIResetAlarmHandle( ULONG hdlAlarm )
{
	STATUS RetStat = NOT_OK;
	ULONG uLoopInc;

	for ( uLoopInc = 0; uLoopInc < APIRTC_MAX_ALARM; uLoopInc++ )
	{
		if ( gsstAlarmInfo[ uLoopInc ] .hdlToAlarmObj == hdlAlarm )
		{
			gsstAlarmInfo[ uLoopInc ] .hdlToAlarmObj = APIRTC_ALARM_OBJ_INVALID_HANDLE;
			RetStat = OK;
			break;
		}
	}

	return ( RetStat );
}

/*******************************************************************************
*  Function Name : APIGetFreeAlarmSlot
********************************************************************************/
/*!
*  \brief				   This API will set/reset the alarm object.
*
*
*  \param[in]			   Nonn.
*
*
*  \return				   Return valid alarm slot if slot is there otherwise return
*							invalid slot.
*
********************************************************************************/

static uint8_t APIGetFreeAlarmSlot( void )
{
	uint8_t SlotToReturn = APIRTC_ALARM_INVALID_INDEX, uLoopInc;

	for ( uLoopInc = 0; uLoopInc < APIRTC_MAX_ALARM; uLoopInc++ )
	{
		/* Check the free slot */
		if ( gsstAlarmInfo[ uLoopInc ] .hdlToAlarmObj == APIRTC_ALARM_OBJ_INVALID_HANDLE )
		{
			/* Slot to return */
			SlotToReturn = uLoopInc;
			break;
		}
	}

	return ( SlotToReturn );
}

