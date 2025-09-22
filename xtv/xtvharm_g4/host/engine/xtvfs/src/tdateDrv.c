/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XCORE
*  Task/Module Name    :
*  File Name           :  tdate.c
*  Author              :  David Fink
*  Originated          :  01/03/00 08:37:12
*
*  Description         :  Provide portable time/date functions for use by
*					   :  various STB components
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:57p $
*
******************************************************************************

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

	NOTE!!!! This module has not been effectively tested.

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


*/

/***********************************
	includes					   *
************************************/

/* #include "ndstypes.h" */
#include "XtvTypes.h"
#include "tdate.h"
#include "tdate_p.h"
#if 0
/***********************************
	local variables				   *
************************************/

#define THIS_YEAR   1997                /* earlier than today for people who use old recorded streams */
#define MIN_JULIAN ((XUSHORT)40587) /* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN ((XUSHORT)65423) /* latest date supported by this module (December 31 2037) */
#define YEAR (365.25*24*60*60)		/* roughly the number of seconds in a year */

/* assume dates < THIS_YEAR or > THIS_YEAR+20 are wrong */
#define VALID_CURRENT(ansi)	(((ansi/YEAR)>(THIS_YEAR-1970)) && ((ansi/YEAR)<(THIS_YEAR+20-1970)))

#define LAST_SUPPORTED_YEAR 2038	/*there is a problem with this year-maybe last supported year in ANSI*/
/***********************************
	local function declarations	   *
************************************/
static XSTATUS	Mjd2Ymd(XUSHORT mjd, XUSHORT *year, XUSHORT *month, XUSHORT *day);
static XSTATUS	Ymd2Mjd(XUSHORT year, XUSHORT month, XUSHORT day, XUSHORT *mjd);
static XSTATUS	Mjd2Ansi(XUSHORT mjd, XULONG *ansi);
static XSTATUS  Ansi2Mjd(XULONG ansi, XUSHORT *mjd, XLONG *day_time);

/***********************************
	friend function declarations   *
************************************/

/***********************************
	local function implementations *
************************************/

static XSTATUS Ymd2Mjd(XUSHORT year, XUSHORT month, XUSHORT day, XUSHORT *mjd)
{
	XLONG   jul;

	if (!mjd)
		return (X_ERROR);

	if (year < 1970 || year > LAST_SUPPORTED_YEAR || month < 1 || month > 12 || day < 1 || day > 31) {
		*mjd = 0xFFFF;
 		return (X_ERROR);
	}

	if (month > 2) {
		month++;
	} else {
		--year;
		month+=13;
	}

	jul = (XLONG)(((XLONG)(365.25*year))+((XLONG)(30.6001*month))+day-679018.5);
	*mjd = (XUSHORT)jul;

	return (X_OK);
}

static XSTATUS Mjd2Ymd(XUSHORT mjd, XUSHORT *year, XUSHORT *month, XUSHORT *day)
{
	XUSHORT	y_tag, m_tag, k;
	double	y_tag_f, m_tag_f, mjd_f;

	if (mjd < MIN_JULIAN || mjd > MAX_JULIAN)
		return (X_ERROR);

	mjd_f = mjd;
	y_tag_f = ( mjd_f - 15078.2)/365.25;
	y_tag = (XUSHORT)y_tag_f;
	m_tag_f = (mjd_f - 14956.1 - (XUSHORT)(y_tag * 365.25))/30.6001;
	m_tag = (XUSHORT)m_tag_f;
	*day = (XUSHORT)(mjd - 14956 - (XUSHORT)(y_tag * 365.25) - (XUSHORT)(m_tag * 30.6001));
	k = (XUSHORT)(((m_tag == 14)||(m_tag == 15)) ? 1 : 0);
	*year = (XUSHORT)(y_tag + k + 1900);
	*month = (XUSHORT)(m_tag - 1 - (k * 12));

	return (X_OK);
}

static XSTATUS Mjd2Ansi(XUSHORT mjd, XULONG *ansi)
{
	if (!ansi)
		return (X_ERROR);

	if (mjd < MIN_JULIAN || mjd > MAX_JULIAN) {
		*ansi=0xffffffffUL;
		return (X_ERROR);
	}

	*ansi = (mjd - MIN_JULIAN)*24*60*60UL;

	return (X_OK);
}

static XSTATUS Ansi2Mjd(XULONG ansi, XUSHORT *mjd, XLONG *day_time)
{
	if (!mjd)
		return (X_ERROR);

	*day_time = ansi % (24*60*60UL);
	*mjd = (XUSHORT)(ansi/(24*60*60UL) + MIN_JULIAN);
	if (*mjd < MIN_JULIAN || *mjd > MAX_JULIAN)
		return (X_ERROR);

	return (X_OK);
}


/***********************************
	global function implementations*
************************************/

/*******************************************************
	Get the current GMT (UTC) time
********************************************************/
XSTATUS TDATE_GetCurrent(
	TDATE_TIME		*date_time
)
{
	TDATE_GREGORIAN		gtime;
	XUSHORT				mjd = 0;
    XSTATUS				status = 0;

	static XLONG		correction;
	static XLONG		diff;
	static TDATE_TIME	prev_time;
/*	static init			= 0;		  */

	/* This function is built to work with a variety of TimeDatePort 
		models. See Porting.h */

	/* if the port supplies an ANSI function, use it*/

	if (TDatePort.CORE_GET_CURRENT_DATE_ANSI)	{

		status = TDatePort.CORE_GET_CURRENT_DATE_ANSI(date_time);

		if (!(VALID_CURRENT(date_time->time)))
			status = X_ERROR;
	} 

	/* else if the port supplies a GREGORIAN function, use it*/

	else if (TDatePort.CORE_GET_CURRENT_DATE_GREGORIAN)	{

		status = TDatePort.CORE_GET_CURRENT_DATE_GREGORIAN(&gtime);

		/*
		// a backstop in case clock goes screwy
		/*/
		if (gtime.year < 2000 || gtime.year >= LAST_SUPPORTED_YEAR) {
			status = X_ERROR;
		}
	
		if (status == X_OK)
			status = Ymd2Mjd(gtime.year, gtime.month, gtime.day, &mjd);

		if (status == X_OK)
			status = Mjd2Ansi(mjd, &(date_time->time));

		if (status == X_OK) {
			date_time->time += gtime.hours*60*60 + gtime.mins*60 + gtime.secs;
			date_time->milli = gtime.milli;
		}	else {
			date_time->time = 0;
			date_time->milli = 0;
		}
	}

	return(status);
}

/*******************************************************
	Get the current GMT (UTC) time
********************************************************/
XSTATUS TDATE_GetTimeZone(
	XLONG *offset
)
{
	XSTATUS				status=X_OK;
	*offset=0;
	/* This function is built to work with a variety of TimeDatePort 
		models. See Porting.h */

	/* if the port supplies an ANSI function, use it*/

	if (TDatePort.CORE_GET_LOCAL_OFFSET)	{

		status = TDatePort.CORE_GET_LOCAL_OFFSET (offset);

	} 
	return(status);
}

/*******************************************************
	Add an offset to a date time
********************************************************/
TDATE_TIME TDATE_Add(
	TDATE_TIME		date_time, 
	XLONG				duration	 
)
{
	XLONG			ret_milli;
	XULONG			ret_time;
	TDATE_TIME	ret_tdate;
	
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

#endif
/*******************************************************
	Compute the difference between 2 date times
********************************************************/
XLONG TDATE_Diff(
	TDATE_TIME		date_time1, 
	TDATE_TIME		date_time2
)
{
	XSHORT	ret_milli;
	XLONG	ret_secs;
	XLONG	ret_duration;

    ret_secs = (XLONG)date_time1.time - (XLONG)date_time2.time;
	ret_milli = (short)(date_time1.milli - date_time2.milli);

	if (ret_secs > 0 && ret_milli < 0) {
		ret_secs --;
		ret_milli += 1000;
	}

	if (ret_secs < 0 && ret_milli > 0) {
		ret_secs ++;
		ret_milli -= 1000;
	}

    if (ret_secs > TD_MAX_DURATION)
    {
        ret_secs = TD_MAX_DURATION;
		ret_milli = 0;
    }

    if (ret_secs < -1*TD_MAX_DURATION)
    {
        ret_secs = -1*TD_MAX_DURATION;
		ret_milli = 0;
    }

    ret_duration = ret_secs * 1000;
	ret_duration += ret_milli;

	return (ret_duration);
}

#if 0
/*********************************************************
	Compare 2 times and return: 
		-1  time1 < time2
		 0	time1 = time2
		 1  time1 > time2
**********************************************************/
int TDATE_Compare(
	TDATE_TIME		date_time1, 
	TDATE_TIME		date_time2
)
{
	int retval;

	if (date_time1.time > date_time2.time) {
		retval = 1;
	} else
	if (date_time1.time < date_time2.time) {
		retval = -1;
	} else
	if (date_time1.milli > date_time2.milli) {
		retval = 1;
	} else
	if (date_time1.milli < date_time2.milli) {
		retval = -1;
	} else {
		retval = 0;
	}
	return (retval);

}
#endif 
/*********************************************************
	Build a time-date given a Gregorian breakdown of
	date (e.g. MM/DD/YYYY) and time(HH:MM:SS).
**********************************************************/
XSTATUS TDATE_FromGregorian(
	TDATE_GREGORIAN	*gregorian,
	TDATE_TIME		*date_time 
)
{
	XUSHORT mjd;
	XSTATUS status = 0;
/*
	status = Ymd2Mjd(
		gregorian->year, 
		gregorian->month, 
		gregorian->day, 
		&mjd);

	if (status==X_OK) 
		status = Mjd2Ansi(mjd, &(date_time->time));

	if (status==X_OK) {
		date_time->time +=  gregorian->hours*(60*60) +
							gregorian->mins*60 +
							gregorian->secs;

		date_time->milli = gregorian->milli;
	}
*/
	return (status);
}

/*********************************************************
	Build a Gregorian breakdown of date (e.g. MM/DD/YYYY) 
	and time(HH:MM:SS) from a date-time.
**********************************************************/
XSTATUS TDATE_ToGregorian(
	TDATE_TIME		date_time, 
	TDATE_GREGORIAN	*gregorian
)
{
	XSTATUS status = 0;
/*
	XLONG   day_time;
	XUSHORT mjd;
	XUSHORT year;
	XUSHORT month;
	XUSHORT day;
	status = Ansi2Mjd(date_time.time, &mjd, &day_time);

	if (status==X_OK) {
		Mjd2Ymd(mjd, &year, &month, &day);
		gregorian->year = year;
		gregorian->month = (char)month;
		gregorian->day = (char)day;
		gregorian->hours = (XUCHAR)(day_time/(60*60));
		day_time -= gregorian->hours*(60*60);
		gregorian->mins = (XUCHAR)(day_time/60);
		day_time -= gregorian->mins*60;
		gregorian->secs = (char)day_time;
		gregorian->milli = date_time.milli;
		gregorian->wkday = (XUCHAR)((mjd + 3) % 7);
	}
*/
	return (status);
}

#if 0
/*********************************************************
	Build a time-date given a modified julian date value
**********************************************************/
XSTATUS TDATE_FromMJD(
	TDATE_MODIFIED_JULIAN_DATE	*mjd,
	TDATE_TIME					*date_time 
)
{
	XSTATUS status;

	status=Mjd2Ansi(mjd->mjd, &(date_time->time));
	date_time->time += mjd->day_time;

	return (status);
}

/*********************************************************
	Build a modified julian date given a time-date 
**********************************************************/
XSTATUS TDATE_ToMJD(
	TDATE_TIME					date_time, 
	TDATE_MODIFIED_JULIAN_DATE	*mjd
)
{
	XSTATUS status;

	status=Ansi2Mjd(date_time.time,&(mjd->mjd),&(mjd->day_time));

	return (status);
}
#endif //0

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
