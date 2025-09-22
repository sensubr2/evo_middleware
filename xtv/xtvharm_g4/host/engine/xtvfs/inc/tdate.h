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
*  File Name           :  tdate.h
*  Author              :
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
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:56p $
*
*****************************************************************************/


#ifndef _TDATE_HEADER_FILE
#define _TDATE_HEADER_FILE

#define TD_MINUTE		(60L)
#define TD_HOUR			(60*TD_MINUTE)
#define TD_DAY			(24*TD_HOUR)

#define TD_MAX_DURATION	(15*TD_DAY)

typedef struct _TD_GREGORIAN_DATE  {
	XUSHORT	year;		/* 4 digit year (e.g 2002) */
    XUCHAR  month;      /* 1(Jan)-12(Dec) */
	XUCHAR	day;		/* 1-31 */
	XUCHAR	hours;		/* 0-23 */
	XUCHAR	mins;		/* 0-59 */
	XUCHAR	secs;		/* 0-59 */
	XUCHAR	wkday;		/* 0(Sun)-6(Sat) */
	XUSHORT	milli;		/* 0-999 */
} TDATE_GREGORIAN;

typedef struct _TD_MODIFIED_JULIAN_DATE  {
	XUSHORT	mjd;
	XLONG	day_time;
} TDATE_MODIFIED_JULIAN_DATE;

typedef struct _TDATE_TIME
{
    XULONG				time;  /*  ansi time (e.g. number of seconds from Jan 1 1970) */
	XUSHORT				milli; /*  fractions of a second for better accuracy */
} TDATE_TIME;


/*******************************************************
	Get the current GMT (UTC) time
********************************************************/
XSTATUS TDATE_GetCurrent(
	TDATE_TIME		*date_time
);

/*******************************************************
	Get the current Time Zone diffrence
********************************************************/
XSTATUS TDATE_GetTimeZone(
	XLONG		*mili
);
/*******************************************************
	Add an offset to a date time
********************************************************/
TDATE_TIME TDATE_Add(
	TDATE_TIME		date_time, 
	XLONG			milli	 
);

/*******************************************************
	Compute the difference between 2 date times
	i.e. (date_time1-date_time2) 
	maximum value returned is limited by TD_MAX_DURATION
********************************************************/
XLONG TDATE_Diff(
	TDATE_TIME		date_time1, 
	TDATE_TIME		date_time2
);

/*********************************************************
	Compare 2 times and return: 
		-1  time1 < time2
		 0	time1 = time2
		 1  time1 > time2
**********************************************************/
int TDATE_Compare(
	TDATE_TIME		date_time1, 
	TDATE_TIME		date_time2
);

/*********************************************************
	Build a time-date given a Gregorian representation of
	date (e.g. MM/DD/YYYY) and time(HH:MM:SS).
**********************************************************/
XSTATUS TDATE_FromGregorian(
	TDATE_GREGORIAN	*gregorian,
	TDATE_TIME		*date_time 
);

/*********************************************************
	Build a Gregorian representation of date 
	(e.g. MM/DD/YYYY) and time(HH:MM:SS) from a date-time.
**********************************************************/
XSTATUS TDATE_ToGregorian(
	TDATE_TIME		date_time, 
	TDATE_GREGORIAN	*gregorian
);

/*********************************************************
	Build a time-date given a modified julian date value
**********************************************************/
XSTATUS TDATE_FromMJD(
	TDATE_MODIFIED_JULIAN_DATE	*mjd,
	TDATE_TIME					*date_time 
);

/*********************************************************
	Build a modified julian date given a time-date 
**********************************************************/
XSTATUS TDATE_ToMJD(
	TDATE_TIME					date_time, 
	TDATE_MODIFIED_JULIAN_DATE	*mjd
);

#endif






             
