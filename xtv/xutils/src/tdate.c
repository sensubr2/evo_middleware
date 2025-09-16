/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

Notes:
------

1)	There are three  date representations:
	a)	MJD (modified Julian Day) corresponds to the number of
		days since November 17, 1858, midnight, Greenwich Mean
		Time (GMT).
		An example from the DVB spec.
		93/10/13 12:45:00 is coded as "0xC079124500".
	b)	Gregorian (standard YYYY/MM/DD) format (e.g. 1999/01/01=
		Jan 1, 1999)
	c)	Ansi Time

2)  For consistency, NDS components dealing with dates
	(e.g. XSI) should represent these using MJD if possible. When neccesary,
	this library supports Gregorian to MJD conversion and vice-versa.

3)	Times are represented internally as seconds from midnight
	Greenwich Mean Time (GMT). Regional Daylight Savings Time and other
	time-zone corrections should only be applied when displaying times
	to a viewer. This approach greatly simplifies time-zone issues.

4)  We may wish to return a warning instead of an error if the clock is >0 && <1 year
	to allow use of a clock that has not been set by the satellite

   Porting Notes:
--------------
This module needs to be able to retrieve the current date & time from
the middleware. All middlewares presumably
support this ability with the following variations:

Known Variants:
---------------
1) Supports only Gregorian representation
2) Supports both Gregorian and Julian
3) Ansi Time (Seconds from Jan 1, 1970)
4) Maximum resolution of clock may vary
5) Better resolution may be available from a GetTicks() type function
6) Some systems may not provide an error code for invalid clock.

Assumptions:
------------
1) Time must never move backwards

Known Gotchas
-------------

Caution: Note some common variations of date and time.
1) Gregorian data structures often represent Jan 1 as 0/0 instead of 1/1
2) Julian Date is NOT the same as MJD. There is a constant offset (mjd = jd-2400000.5)
3) Formats such as 2000:001 representing 1 day into the year 2000 are
   NOT proper Julian dates.

  ===========================================================================
  VSS file:    $Workfile: tdate.c $    $Revision: 24 $
  VSS last change:    $Author: Dkharito $    $Date: 2/26/04 7:11p $    $Modtime: 2/26/04 7:11p $

    CODE STANDARDS - for developer to do:
    1. Fill in function headers

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h>
#include <limits.h>

/* project include files */
#include "xutils_common.h"
#include "xt_t048.h"
#include "tdate.h"
#include "alarm.h"
#include "xutils_low.h"

#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xdebug_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("TDATE", XUTL)

#define THIS_YEAR   (1990)                /* earlier than today for people who use old recorded streams */
#define MIN_JULIAN ((XUSHORT)40587) /* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN ((XUSHORT)65423) /* latest date supported by this module (December 31 2037) */
#define YEAR (365.25*24*60*60)      /* roughly the number of seconds in a year */

#define LAST_SUPPORTED_YEAR (2038)    /* there is a problem with this year-maybe last supported year in ANSI */

/* assume dates < THIS_YEAR or > THIS_YEAR+20 are wrong */
#define VALID_CURRENT(ansi) (((ansi/YEAR)>(THIS_YEAR-1970)) && ((ansi/YEAR)<=(LAST_SUPPORTED_YEAR-1970)))

#define TDATE_TRUNCATE_2_XDURATION_MAX(a) {(a) = ((a) > XDURATION_MAX ? XDURATION_MAX : (a));}

/* Maximum permitted deviation in ms, while calling function 'get current time' */
#define MAX_UTC_ERROR_MS            (1000*60*60*1.1) /* 1.1 Hours */

#define MAX_UTC_CANDIDATE_ERROR_MS  30000

#define MAX_CANDIDATE_COUNTER       6

/* Set alarm timer time */
#define TDATE_SYSTEM_ALARM          240000

#define UNUSED_ARG(a) {if (&a) {};}

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Stored Time */
typedef struct  
{
    /*  Last valid time retrieved from the MiddleWare. */
    XTIME         LastUpdateTime_UTC;

    /*  Last number of ticks read from the STB. */
    XULONG        LastUpdateTicksNo;

    /* Number of ticks per second */
    XULONG        tickPerSecond;

    /* Candidate time */
    XTIME         CandidateTime;

    /* Candidate last ticks Number */
    XULONG        CandidateLastTicksNo;

    /* Candidate Counter */
    int           CandidateCounter;

    void          *pStoreSemaphore;

}TDateStoredTime_T;

static TDateStoredTime_T    TDateStoredTime;

/* Is DTate protection time already initialized */
static  int         IsStoredTimeActive = 0;

/* Alarm rel */
#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__)

static  ALARM_REL   Alarm_rel;  
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XSTATUS Mjd2Ymd(_in_  XUSHORT mjd,
                       _out_ XUSHORT *pYear,
                       _out_ XUSHORT *pMonth,
                       _out_ XUSHORT *pDay);

static XSTATUS Ymd2Mjd(_in_  XUSHORT year,
                       _in_  XUSHORT month,
                       _in_  XUSHORT day,
                       _out_ XUSHORT *pMjd);

static XSTATUS Mjd2Ansi(_in_ XUSHORT mjd,
                        _out_ XULONG *pAnsi);

static XSTATUS Ansi2Mjd(_in_  XULONG  ansi,
                        _out_ XUSHORT *pMjd,
                        _out_ XLONG   *pDay_time);


PUBFUNC  XSTATUS  TDATE_CurrentTimeHandler(ALARM_REL *alarm);
PRVFUNC  XSTATUS  GetCurrentCorrectedTime(XTIME*  pLastUpdateTime);
PRVFUNC  XSTATUS  IsCurrentTimeValid(XTIME* pUTC_time, XBOOL* TimeIsValid);
PRVFUNC  XSTATUS  GetTicksTimeDiff(XULONG  CurrentNoOfTicks, XULONG LastReadTicksNo, XULONG*  duration);
extern	 XSTATUS ALARM_SetRELByTicks(_in_out_ ALARM_REL *pTimer);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

XSTATUS  TDATE_TimeArrived()
{
    XDEBUG_DEFINE_FUNC(TDATE_TimeArrived)

    XSTATUS    status = XSTATUS_OK;

#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */

    /* Initialize the 'last update time' structure */
	XDEBUG_EXTBEFORE_0(0u, "XMW_TIME_GetCurrent.");

    XMW_TIME_GetCurrent(&TDateStoredTime.LastUpdateTime_UTC);

	XDEBUG_EXTAFTER_2(0u, "XMW_TIME_GetCurrent. time:%u, milli:%u", 
		TDateStoredTime.LastUpdateTime_UTC.time, TDateStoredTime.LastUpdateTime_UTC.milli);

    TDateStoredTime.LastUpdateTicksNo = X_NDS_OS_Get_Time_In_Ticks();

    /* Initialize the number of ticks per second */
    TDateStoredTime.tickPerSecond = X_NDS_OS_Time_Tick_Per_Sec();

    /* Set the alarm relative structure */
    Alarm_rel.milli      = TDATE_SYSTEM_ALARM;
    Alarm_rel.timer_proc = TDATE_CurrentTimeHandler;
    Alarm_rel.repeat     = XTRUE;
    Alarm_rel.userdata   = (void*)0;

    /*  Set the relative alarm */ 
    status = ALARM_SetRELByTicks(&Alarm_rel);

    XDEBUG_LOW_REPORT_1(0u, "TDATE_TimeArrived call ALARM_SetRELByTicks stat=%d \n", status );

    if(status != XSTATUS_OK)
    {
        XDEBUG_WARNING_0(0u, "ALARM_SetREL failed, TDate protection suspended\n");
        return status;
    }
    status = X_NDS_OS_CreateSemaphore (&TDateStoredTime.pStoreSemaphore, 1 );

#endif

    return status;
}


/* Infinite System Alarm mechanism. - Callback.
   This function will be called by the system alarm every TDATE_SYSTEM_ALARM milli seconds.
   At each function call, if the current time retreived from the MW is valid, 
   the following parameters will be set:
    1)  Last update time.
    2)  Last nubber of ticks read from the STB. */
/*===========================================================================*/
XSTATUS  TDATE_CurrentTimeHandler(ALARM_REL *alarm)
{ 
    XDEBUG_DEFINE_FUNC(TDATE_CurrentTimeHandler)

    XTIME       UTC_time, StoredTime, CandidateTime;
    XLONG       Time_Diff = 0;
    XULONG      duration  = 0;
    XLONG       iUpdateStoredTime = 0;
    XSTATUS     status = XSTATUS_OK;
    XULONG      CurrentNoOfTicks = X_NDS_OS_Get_Time_In_Ticks();

	UNUSED_ARG(*alarm)

    XDEBUG_LOW_REPORT_0(0u, "Recieved TDATE_CurrentTimeHandler\n");

	XDEBUG_EXTBEFORE_0(0u, "XMW_TIME_GetCurrent.");

    status = XMW_TIME_GetCurrent(&UTC_time);

	XDEBUG_EXTAFTER_3(0u, "XMW_TIME_GetCurrent. time:%u, milli:%u, status:%d", 
		UTC_time.time, UTC_time.milli, status);

    if(status != XSTATUS_OK)
    {
        XDEBUG_WARNING_0(0u, "SetLastUpdateTime XMW_TIME_GetCurrent failed");
        return  status;
    }

    if(IsStoredTimeActive > 0)
    {
        GetTicksTimeDiff(CurrentNoOfTicks, TDateStoredTime.LastUpdateTicksNo, &duration);
        StoredTime = TDATE_Add(TDateStoredTime.LastUpdateTime_UTC, duration);

        Time_Diff  = TDATE_Diff(UTC_time, StoredTime);
    }

    if((IsStoredTimeActive == 0) || (labs(Time_Diff) > MAX_UTC_ERROR_MS))
    {
        XDEBUG_LOW_REPORT_1(0u, "SetLastUpdateTime Time_Diff= '%d'\n", Time_Diff );

        if(TDateStoredTime.CandidateCounter == 0)    
        {
            TDateStoredTime.CandidateCounter = 1;
        }
        else
        {
            GetTicksTimeDiff(CurrentNoOfTicks, TDateStoredTime.CandidateLastTicksNo, &duration);

            CandidateTime = TDATE_Add(TDateStoredTime.CandidateTime, duration);
            Time_Diff     = TDATE_Diff(UTC_time, CandidateTime);
            if(labs(Time_Diff) < MAX_UTC_CANDIDATE_ERROR_MS)
            {
                if((++TDateStoredTime.CandidateCounter) == MAX_CANDIDATE_COUNTER)
                {
                     iUpdateStoredTime = 1;
                     IsStoredTimeActive = 1;
                }
            }
            else
            {
                 TDateStoredTime.CandidateCounter = 0;
            }

            XDEBUG_LOW_REPORT_1(0u, "Candidate Counter = %d\n", TDateStoredTime.CandidateCounter );
        }

        TDateStoredTime.CandidateTime = UTC_time;
        TDateStoredTime.CandidateLastTicksNo = X_NDS_OS_Get_Time_In_Ticks();
    }
    else
    {
        iUpdateStoredTime = 1;
    }

    if(iUpdateStoredTime == 1)
    {
        X_NDS_OS_RequestSemaphore(TDateStoredTime.pStoreSemaphore);
        
        TDateStoredTime.LastUpdateTime_UTC = UTC_time;
        TDateStoredTime.LastUpdateTicksNo  = X_NDS_OS_Get_Time_In_Ticks();
        
        X_NDS_OS_ReleaseSemaphore(TDateStoredTime.pStoreSemaphore);
        
        TDateStoredTime.CandidateCounter   = 0;
        XDEBUG_LOW_REPORT_1(0u, "LastUpdateTime_UTC updated , time= %d\n", UTC_time.time );
    }

    return  XSTATUS_OK;
}

  
 /* This function retrieved the current time based on:
    1) Last UTC update time.
    2) Number of ticks elpased since the last update time.
    This function will be called by TDATE_GetCurrent function
    if the current time retrieve from the MW is invalid. */
/*===========================================================================*/
PRVFUNC  XSTATUS  GetCurrentCorrectedTime(XTIME*  pLastUpdateTime)
{
    XDEBUG_DEFINE_FUNC(GetCurrentCorrectedTime)

    XULONG      duration;
    static int  i = 0;
    XULONG  CurrentNoOfTicks = X_NDS_OS_Get_Time_In_Ticks();

    X_NDS_OS_RequestSemaphore(TDateStoredTime.pStoreSemaphore);

    GetTicksTimeDiff(CurrentNoOfTicks, TDateStoredTime.LastUpdateTicksNo, &duration);
    (*pLastUpdateTime) = TDATE_Add(TDateStoredTime.LastUpdateTime_UTC, duration);

    X_NDS_OS_ReleaseSemaphore(TDateStoredTime.pStoreSemaphore);

    if(((i++) %20) == 0) {
		XDEBUG_WARNING_2(0u, "Get correct time , Time.time= '%d' Time.milli = %d \n", (*pLastUpdateTime).time ,(*pLastUpdateTime).milli);
	}

    return  XSTATUS_OK;
}

/* Is the current time retrieve from the MW is valid. 
   This function calculate the time diffrences in ms between:
    a) UTC current time retreive from the MW.
    b) Last valid update time plus number of ticks pass from the last update time.
   if the time diffrence is less than MAX_UTC_ERROR_MS the function retrievd true,
   else the function retrievd false */
/*===========================================================================*/
PRVFUNC  XSTATUS  IsCurrentTimeValid(XTIME* pUTC_time, XBOOL* TimeIsValid)
{
    XDEBUG_DEFINE_FUNC(IsCurrentTimeValid)

    XTIME       StoredTime;
    XLONG       Time_Diff;
    XULONG       duration; 
    XULONG      ticks_duration = 0;
    XSTATUS     status = XSTATUS_OK;
    XULONG      CurrentNoOfTicks = X_NDS_OS_Get_Time_In_Ticks();

    (*TimeIsValid) = XTRUE;

    GetTicksTimeDiff(CurrentNoOfTicks, TDateStoredTime.LastUpdateTicksNo, &ticks_duration);
    if(ticks_duration <= LONG_MAX)
    {
        duration = (XLONG)ticks_duration;
        StoredTime = TDATE_Add(TDateStoredTime.LastUpdateTime_UTC, duration );
        Time_Diff = TDATE_Diff(*pUTC_time, StoredTime);

        if(labs(Time_Diff) > MAX_UTC_ERROR_MS)
            (*TimeIsValid) = XFALSE;
    }
    else
    {
        (*TimeIsValid) = XFALSE;
    }

    return  status;
}

/* 
Calculate time diffrence in ms between:
a) Current number of ticks read from the STB.
b) Last number of ticks read from the STB. */
/*===========================================================================*/
PRVFUNC  XSTATUS  GetTicksTimeDiff(XULONG  CurrentNoOfTicks, XULONG LastReadTicksNo, XULONG*  duration)
{
    XDEBUG_DEFINE_FUNC(GetTicksTimeDiff)

    XULONG      TicksElapsed;

    /* If the Current ticks time reset, ignore the last read ticks number. */
    if(CurrentNoOfTicks < LastReadTicksNo)
    {
        TicksElapsed = CurrentNoOfTicks; /* 0xFFFFFFFF ?*/
    }
    else
    {
        TicksElapsed = CurrentNoOfTicks - LastReadTicksNo;
    }

    /* Avoid overflow - divided first */
    (*duration) = (TicksElapsed/ TDateStoredTime.tickPerSecond) * 1000;

    return  XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS TDATE_GetCurrent( _out_ XTIME *pUTC_time )
{
    XDEBUG_DEFINE_FUNC(TDATE_GetCurrent)

	static  int  i = 0;
          
    XSTATUS   status      = XSTATUS_OK;
    XBOOL    TimeIsValid = XTRUE;
    XBOOL    is_init=XFALSE;

    XUTIL_IsTimeAvailable(&is_init);

    if(is_init!=XFALSE)
    {    

   	 status = XMW_TIME_GetCurrent(pUTC_time);
    

   	 if(status == XSTATUS_OK && IsStoredTimeActive)
    	{
        	status = IsCurrentTimeValid(pUTC_time, &TimeIsValid);
	
        	if((status == XSTATUS_OK) && (TimeIsValid == XFALSE))
        	{
			if(((i++)%20) == 0){
		        XDEBUG_WARNING_2(0u, "Time is invalid. pUTC_time.time=%d, LastUpdTime=%d\n", pUTC_time->time, TDateStoredTime.LastUpdateTime_UTC.time);
			}

			status = GetCurrentCorrectedTime(pUTC_time);
        	}
    	}

    	if ((!(VALID_CURRENT(pUTC_time->time))) && (status!=XSTATUS_NOT_AVAILABLE)) {
        	status = XSTATUS_ERROR;
    	}
    }

    return status;
}


/*===========================================================================*/
XSTATUS TDATE_GetTimeZone( _out_ XLONG *pOffset )
{
    XDEBUG_DEFINE_FUNC(TDATE_GetTimeZone)

    XTIME   local_time;
    XTIME   utc_time;
    XSTATUS status = XSTATUS_OK;
    XBOOL is_init;

    /* This function is built to work with a variety of TimeDatePort models. See porting.h */
    *pOffset = 0;

    XUTIL_IsTimeAvailable(&is_init);

    if(is_init!=XFALSE)
    {    
    	status = TDATE_GetCurrent(&utc_time);

   	 if (status == XSTATUS_OK)
        	status = XMW_TIME_ConvertToLocal (utc_time, &local_time);

	    if (status == XSTATUS_OK) {
        	/* *pOffset = TimeZone + DST */
       		 *pOffset = TDATE_Diff(local_time, utc_time);
    	} else {
        	status = XSTATUS_OK;
       		 *pOffset = 0;
    		}
    }
    else
    {
      status = XSTATUS_TIME_NOT_AVAILABLE ;
      /*CQ965825 - Add error code XSTATUS_TIME_NOT_AVAILABLE in API TDATE_GetTimeZone
          incase invoked for time unavailable */
    }

    return (status);
}

/*===========================================================================*/
XTIME TDATE_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration )
{
    XDEBUG_DEFINE_FUNC(TDATE_Add)

    XLONG       ret_milli;
    XULONG      ret_time;
    XTIME  ret_tdate;

    ret_milli = date_time.milli + duration % 1000;
    ret_time  = date_time.time + duration / 1000;

    ret_time += ret_milli / 1000;
    ret_milli = ret_milli % 1000;

    if (ret_milli < 0) {
        ret_milli += 1000;
        ret_time--;
    }

    ret_tdate.milli = (XUSHORT)ret_milli;
    ret_tdate.time = ret_time;

    return (ret_tdate);
}


/*===========================================================================*/
XLONG TDATE_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 )
{
    XDEBUG_DEFINE_FUNC(TDATE_Diff)

    XSHORT  ret_milli;
    XLONG   ret_secs;
    XLONG   ret_duration;

	/* make sure this function doesn't get garbage. we assume times above max duration
	are invalid since we won't have them before the year 2038 */
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time1.time);
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time2.time);
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time1.milli);
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time2.milli);

    ret_secs = (XLONG)date_time1.time - (XLONG)date_time2.time;
    ret_milli = date_time1.milli - date_time2.milli;

    if (ret_secs > 0 && ret_milli < 0) {
        ret_secs --;
        ret_milli += 1000;
    }

    if (ret_secs < 0 && ret_milli > 0) {
        ret_secs ++;
        ret_milli -= 1000;
    }

    if (ret_secs > TD_MAX_DURATION) {
        ret_secs = TD_MAX_DURATION;
        ret_milli = 0;
    }

    if (ret_secs < -1*TD_MAX_DURATION) {
        ret_secs = -1 * TD_MAX_DURATION;
        ret_milli = 0;
    }

    ret_duration = ret_secs * 1000;
    ret_duration += ret_milli;

    return (ret_duration);
}


/*===========================================================================*/
int TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 )
{
    XDEBUG_DEFINE_FUNC(TDATE_Compare)

    int retval;

    if (date_time1.time > date_time2.time) {
        retval = 1;
    }
    else
        if (date_time1.time < date_time2.time) {
            retval = -1;
        }
        else
            if (date_time1.milli > date_time2.milli) {
                retval = 1;
            }
            else
                if (date_time1.milli < date_time2.milli) {
                    retval = -1;
                }
                else {
                    retval = 0;
                }
    return (retval);
}


/*===========================================================================*/
XSTATUS TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time )
{
    XDEBUG_DEFINE_FUNC(TDATE_FromGregorian)

    XUSHORT mjd;
    XSTATUS status;

    status = Ymd2Mjd(
                 pGregorian->year,
                 pGregorian->month,
                 pGregorian->day,
                 &mjd);

    if (status == XSTATUS_OK)
        status = Mjd2Ansi(mjd, &pDate_time->time);

    if (status == X_OK) {
        pDate_time->time += pGregorian->hours * (60 * 60) +
                            pGregorian->mins * 60 +
                            pGregorian->secs;

        pDate_time->milli = pGregorian->milli;
    }

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian )
{
    XDEBUG_DEFINE_FUNC(TDATE_ToGregorian)

    XLONG day_time;
    XUSHORT mjd;
    XUSHORT year=0;
    XUSHORT month=0;
    XUSHORT day=0;
    XSTATUS status;

    status = Ansi2Mjd(date_time.time, &mjd, &day_time);

    if (status == X_OK) {
        Mjd2Ymd(mjd, &year, &month, &day);
        pGregorian->year = year;
        pGregorian->month = (char)month;
        pGregorian->day = (char)day;
        pGregorian->hours = day_time / (60 * 60);
        day_time -= pGregorian->hours * (60 * 60);
        pGregorian->mins = day_time / 60;
        day_time -= pGregorian->mins * 60;
        pGregorian->secs = (char)day_time;
        pGregorian->milli = date_time.milli;
        pGregorian->wkday = ((mjd + 3) % 7);
    }

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time )
{
    XDEBUG_DEFINE_FUNC(TDATE_FromMJD)

    XSTATUS status;

    pDate_time->milli=0;
    status = Mjd2Ansi(pMjd->mjd, &pDate_time->time);
    pDate_time->time += pMjd->day_time;

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd )
{
    XDEBUG_DEFINE_FUNC(TDATE_ToMJD)

    XSTATUS status;

    status = Ansi2Mjd(date_time.time, &pMjd->mjd, &pMjd->day_time);

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_GetDST_Diff( _in_  XTIME future_utc_time,
                           _out_ XLONG *pDST_Diff )
{
    XDEBUG_DEFINE_FUNC(TDATE_GetDST_Diff)

    XSTATUS  status;
    XTIME    current_local_time;
    XTIME    current_utc_time;
    XTIME    future_local_time;

    status = TDATE_GetCurrent(&current_utc_time);

	if (status == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			current_utc_time.time, current_utc_time.milli);

        status = XMW_TIME_ConvertToLocal (current_utc_time, &current_local_time);

		XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			current_local_time.time, current_local_time.milli, status);
	}

	if (status == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			future_utc_time.time, future_utc_time.milli);

        status = XMW_TIME_ConvertToLocal (future_utc_time, &future_local_time);

        XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			future_local_time.time, future_local_time.milli, status);
	}

    /* To understand:
       future_local_time  = future_utc_time  + TimeZone + DSTnext
       current_local_time = current_utc_time + TimeZone + DSTcurrent
       DeltaDST = DSTcurrent - DSTfuture
                = current_local_time - current_utc_time - (future_local_time - future_utc_time) */

    if (status == X_OK) {
        *pDST_Diff = TDATE_Diff(current_local_time, current_utc_time);
        *pDST_Diff -= TDATE_Diff(future_local_time, future_utc_time);
    } else {
        status = X_OK;
        *pDST_Diff = 0;
    }

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_GetDST_DiffEx( _in_  XTIME from_future_utc_time,
						     _in_  XTIME to_future_utc_time,
                             _out_ XLONG *pDST_Diff,
							 _out_ XBOOL *is_missing_hour)
{
	XDEBUG_DEFINE_FUNC(TDATE_GetDST_DiffEx)

    XSTATUS  status = X_OK;
    XTIME    from_future_local_time;
    XTIME    to_future_local_time;
	XLONG	 utc_diff;
	XBOOL	 is_future;
	
	*is_missing_hour = XFALSE;

	if (status == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			from_future_utc_time.time, from_future_utc_time.milli);

        status = XMW_TIME_ConvertToLocal (from_future_utc_time, &from_future_local_time);

		XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			from_future_local_time.time, from_future_local_time.milli, status);
	}

	if (status == X_OK) {
		XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			to_future_utc_time.time, to_future_utc_time.milli);

        status = XMW_TIME_ConvertToLocal (to_future_utc_time, &to_future_local_time);

		XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			to_future_local_time.time, to_future_local_time.milli, status);
	}

	if (status == X_OK)
	{
		/* we support getting DST difference for both directions (scheduling ahead and 
		 * going backward). If */
		utc_diff = TDATE_Diff (to_future_utc_time,from_future_utc_time);
		if (utc_diff != 0)
		{
			is_future = (utc_diff > 0)? XTRUE : XFALSE;
			/* check if we are missing the required local hour. This can happen when 
			 * moving to DST and to_future_local_time is set between 02:00 and 03:00 */
			status = IsMissingHour(to_future_utc_time,to_future_local_time,is_future,is_missing_hour);
		}
	}

	/* To understand:
       future_local_time2  = future_utc_time2  + TimeZone + DSTnext
       future_local_time1 = future_utc_time1 + TimeZone + DSTcurrent
       DeltaDST = DSTfuture2 - DSTfuture1
                = future_local_time2 - future_utc_time2 - future_local_time1 + future_utc_time1 */
	if (status == X_OK)
	{
		*pDST_Diff  = TDATE_Diff(to_future_local_time, to_future_utc_time);
		*pDST_Diff -= TDATE_Diff(from_future_local_time, from_future_utc_time);
	} 
	else 
	{
	 	status = X_OK;
	 	*pDST_Diff = 0;
	}
	
    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_GetDST( _in_  XTIME      future_utc_time,
                      _out_ XBOOL      *pIs_dst )
{
	XDEBUG_DEFINE_FUNC(TDATE_GetDST)

	XSTATUS    status;
    XLONG      dst_diff;

    status = TDATE_GetDST_Diff(future_utc_time, &dst_diff);

    if (status == X_OK) {
        if (dst_diff != 0)
            *pIs_dst = XTRUE;
        else
            *pIs_dst = XFALSE;
    } else {
        status = X_OK;
        *pIs_dst = XFALSE;
    }

    return (status);
}

/*===========================================================================*/
XSTATUS TDATE_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time )
{
    XDEBUG_DEFINE_FUNC(TDATE_ConvertToLocal)

    XSTATUS    status = X_OK;

    /* call MW function */
	XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			utc_date_time.time, utc_date_time.milli);

    status = XMW_TIME_ConvertToLocal (utc_date_time, pLocal_date_time);

	XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			pLocal_date_time->time, pLocal_date_time->milli, status);

    if (status != X_OK) {
        status = X_OK;
        *pLocal_date_time = utc_date_time;
    }

    return (status);
}

/*===========================================================================*/

/*

  DVB Annex C

	The conversion between MJD + UTC and the "local" MJD + local time is simply a matter of adding or subtracting the
	local offset. This process may, of course, involve a "carry" or "borrow" from the UTC affecting the MJD.
	The other five conversion routes shown on the diagram are detailed in the formulas below:

Symbols used:
	MJD Modified Julian Date
	UTC Universal Time, Co-ordinated
	Y Year from 1900 (e.g. for 2003, Y = 103)
	M Month from January (= 1) to December (= 12)
	D Day of month from 1 to 31
	WY "Week number" Year from 1900
	MN Week number according to ISO 2015
	WD Day of week from Monday (= 1) to Sunday (= 7)
	K, L ,M' , W, Y' Intermediate variables
	x Multiplication
	int Integer part, ignoring remainder
	mod 7 Remainder (0-6) after dividing integer by 7

  a) To find Y, M, D from MJD
	Y' = int [ (MJD - 15,078,2) / 365,25 ]
	M' = int { [ MJD - 14,956,1 - int (Y' * 365,25) ] / 30,6001 }
	D = MJD - 14,956 - int (Y' * 365,25) - int (M' * 30,6001 )
	If M' = 14 or M' = 15, then K = 1; else K = 0
	Y = Y' + K
	M = M' - 1 - K ´ 12

  b) To find MJD from Y, M, D
	If M = 1 or M = 2, then L = 1; else L = 0
	MJD = 14,956 + D + int [ (Y - L) * 365,25] + int [ (M + 1 + L * 12) * 30,6001 ]

  c) To find WD from MJD
	WD = [ (MJD + 2) mod 7 ] + 1

  d) To find MJD from WY, WN, WD
	MJD = 15 012 + WD + 7 * { WN + int [ (WY * 1,461 / 28) + 0,41] }

  e) To find WY, WN from MJD
	W = int [ (MJD / 7) - 2 144,64 ]
	WY = int [ (W * 28 / 1,461) - 0,0079]
	WN = W - int [ (WY * 1,461 / 28) + 0,41]

  EXAMPLE: MJD = 45 218 W = 4 315
	Y = (19)82 WY = (19)82
	M = 9 (September) WN = 36
	D = 6 WD = 1 (Monday)

	NOTE: These formulas are applicable between the inclusive dates 1900 March 1 to 2100 February 28.
*/

/*---------------------------------------------------------------------------*/
static XSTATUS Ymd2Mjd(_in_  XUSHORT year,
                       _in_  XUSHORT month,
                       _in_  XUSHORT day,
                       _out_ XUSHORT *pMjd)
/*!<
  \Description:
  \Parameters:
      \- year :
      \- month :
      \- day :
      \- pMjd :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(Ymd2Mjd)

    XLONG jul;

    if (!pMjd)
        return (X_ERROR);

    if (year < 1970 || year > LAST_SUPPORTED_YEAR || month < 1 || month > 12 || day < 1 || day > 31) {
        *pMjd = 0xFFFF;
        return (X_ERROR);
    }

    if (month > 2) {
        month++;
    }
    else {
        --year;
        month += 13;
    }

    jul = (XLONG)(((XLONG)(365.25 * year)) + ((XLONG)(30.6001 * month)) + day - 679018.5);
    *pMjd = (XUSHORT)jul;

    return (X_OK);
}

/*---------------------------------------------------------------------------*/
static XSTATUS Mjd2Ymd(_in_  XUSHORT mjd,
                       _out_ XUSHORT *pYear,
                       _out_ XUSHORT *pMonth,
                       _out_ XUSHORT *pDay)
/*!<
  \Description:
  \Parameters:
      \- mjd :
      \- pYear :
      \- pMonth :
      \- pDay :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(Mjd2Ymd)

    XUSHORT y_tag, m_tag, k;
    double  y_tag_f, m_tag_f, mjd_f;

    if (mjd < MIN_JULIAN || mjd > MAX_JULIAN)
        return (X_ERROR);

    mjd_f = mjd;
    y_tag_f = ( mjd_f - 15078.2) / 365.25;
    y_tag = (XUSHORT)y_tag_f;
    m_tag_f = (mjd_f - 14956.1 - (XUSHORT)(y_tag * 365.25)) / 30.6001;
    m_tag = (XUSHORT)m_tag_f;
    *pDay = mjd - 14956 - (XUSHORT)(y_tag * 365.25) - (XUSHORT)(m_tag * 30.6001);
    k = ((m_tag == 14) || (m_tag == 15)) ? 1 : 0;
    *pYear = y_tag + k + 1900;
    *pMonth = m_tag - 1 - (k * 12);

    return (X_OK);
}

/*---------------------------------------------------------------------------*/
static XSTATUS Mjd2Ansi(_in_ XUSHORT mjd,
                        _out_ XULONG *pAnsi)
/*!<
  \Description:
  \Parameters:
      \- mjd :
      \- pAnsi :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(Mjd2Ansi)

    if (!pAnsi)
        return (X_ERROR);

    if (mjd < MIN_JULIAN || mjd > MAX_JULIAN) {
        *pAnsi = 0xffffffffUL;
        return (X_ERROR);
    }

    *pAnsi = (mjd - MIN_JULIAN) * 24 * 60 * 60UL;

    return (X_OK);
}

/*---------------------------------------------------------------------------*/
static XSTATUS Ansi2Mjd(_in_  XULONG  ansi,
                        _out_ XUSHORT *pMjd,
                        _out_ XLONG   *pDay_time)
/*!<
  \Description:
  \Parameters:
      \- ansi :
      \- pMjd :
      \- pDay_time :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(Ansi2Mjd)

    if (!pMjd)
        return (X_ERROR);

    *pDay_time = ansi % (24 * 60 * 60UL);
    *pMjd = (XUSHORT)(ansi / (24 * 60 * 60UL) + MIN_JULIAN);
    if (*pMjd < MIN_JULIAN || *pMjd > MAX_JULIAN)
        return (X_ERROR);

    return (X_OK);
}
/*---------------------------------------------------------------------------*/
XSTATUS IsMissingHour(_in_ XTIME utc_time, _in_ XTIME local_time,_in_ XBOOL is_future, _out_ XBOOL *is_missing_hour)
/*!<
  \Description: check if the utc_time is missing in local time
  \Parameters:
 	  \- utc_time :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsMissingHour)

	XSTATUS  status = X_OK;
	XTIME	 temp_utc_time;
	XTIME    temp_local_time;
	XLONG    temp_dst_diff;

	*is_missing_hour = XFALSE;

	/* To Understand: subtract an hour from utc_time and convert it to local. If there is 
	 * a 2 hours difference, instead of an hour difference, that means we the utc_time
	 * is missing in local and the conversion to local is incorrect */
	if (is_future == XTRUE)
	{
        temp_utc_time = TDATE_Add(utc_time,-(60*60*1000));
	}
	else
	{
        temp_utc_time = TDATE_Add(utc_time,(60*60*1000));
	}
		
	XDEBUG_EXTBEFORE_2(0u, "XMW_TIME_ConvertToLocal. utc_time:%u, utc_milli:%u",
			temp_utc_time.time, temp_utc_time.milli);

	status = XMW_TIME_ConvertToLocal (temp_utc_time, &temp_local_time);

	XDEBUG_EXTAFTER_3(0u, "XMW_TIME_ConvertToLocal. local_time:%u, local_milli:%u, status:%d",
			temp_local_time.time, temp_local_time.milli, status);
	
	if (status == X_OK)
	{
		temp_dst_diff = TDATE_Diff(local_time,temp_local_time);
		if (is_future == XTRUE)
		{
			if (temp_dst_diff == (2*60*60*1000))
			{
				*is_missing_hour = XTRUE;
			}
		}
		else
		{
			if (temp_dst_diff == -(2*60*60*1000))
			{
				*is_missing_hour = XTRUE;
			}
		}
	} /* (status == X_OK)*/

	return status;
}

XLONG TDATE_DiffInSeconds( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 )
{
    XDEBUG_DEFINE_FUNC(TDATE_DiffInSeconds)

    XLONG   ret_secs;

	/* make sure this function doesn't get garbage. we assume times above max duration
	are invalid since we won't have them before the year 2038 */
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time1.time);
	TDATE_TRUNCATE_2_XDURATION_MAX(date_time2.time);

    ret_secs = (XLONG)date_time1.time - (XLONG)date_time2.time;

    return (ret_secs);
}


