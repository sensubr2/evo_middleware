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

/* project include files */
#include "xutils_common.h"
#include "xt_t048.h"
#include "tdate.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_XUTILS_TDATE_FILE_ID, "TDATE");

#define THIS_YEAR   (1990)                /* earlier than today for people who use old recorded streams */
#define MIN_JULIAN ((XUSHORT)40587) /* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN ((XUSHORT)65423) /* latest date supported by this module (December 31 2037) */
#define YEAR (365.25*24*60*60)		/* roughly the number of seconds in a year */

#define LAST_SUPPORTED_YEAR (2038)    /* there is a problem with this year-maybe last supported year in ANSI */

/* assume dates < THIS_YEAR or > THIS_YEAR+20 are wrong */
#define VALID_CURRENT(ansi) (((ansi/YEAR)>(THIS_YEAR-1970)) && ((ansi/YEAR)<=(LAST_SUPPORTED_YEAR-1970)))


/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define SEC_PER_MIN     60

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XULONG system_current_time_in_sec;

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



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
//XSTATUS SIM_TDATE_GetCurrent( _out_ XTIME *pUTC_time )
XSTATUS TDATE_GetCurrent( _out_ XTIME *pUTC_time )
{
	pUTC_time->time = system_current_time_in_sec;
	pUTC_time->milli = 0;
    return X_OK;
}

/*===========================================================================*/
XSTATUS SIM_TDATE_GetTimeZone( _out_ XLONG *pOffset )
{
    *pOffset = 0;
    return X_OK;
}

/*===========================================================================*/
XTIME SIM_TDATE_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_Add");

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
XLONG SIM_TDATE_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_Diff");

	XSHORT  ret_milli;
    XLONG   ret_secs;
    XLONG   ret_duration;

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
int SIM_TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_Compare");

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
XSTATUS SIM_TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_FromGregorian");

	XUSHORT mjd;
    XSTATUS status;

    status = Ymd2Mjd(
                 pGregorian->year,
                 pGregorian->month,
                 pGregorian->day,
                 &mjd);

    if (status == X_OK)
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
XSTATUS SIM_TDATE_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_ToGregorian");

	XLONG day_time;
    XUSHORT mjd;
    XUSHORT year;
    XUSHORT month;
    XUSHORT day;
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
XSTATUS SIM_TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_FromMJD");

	XSTATUS status;

	pDate_time->milli=0;
    status = Mjd2Ansi(pMjd->mjd, &pDate_time->time);
    pDate_time->time += pMjd->day_time;
	
    return (status);
}

/*===========================================================================*/
XSTATUS SIM_TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd )
{
	XDEBUG_DEFINE_FUNC_INFO("TDATE_ToMJD");

	XSTATUS status;

    status = Ansi2Mjd(date_time.time, &pMjd->mjd, &pMjd->day_time);

    return (status);
}

/*===========================================================================*/
XSTATUS SIM_TDATE_GetDST_Diff( _in_  XTIME future_utc_time,
                           _out_ XLONG *pDST_Diff )
{
    *pDST_Diff = 0;
    return X_OK;
}

/*===========================================================================*/
XSTATUS SIM_TDATE_GetDST( _in_  XTIME      future_utc_time,
                      _out_ XBOOL      *pIs_dst )
{
    *pIs_dst = XFALSE;
    return X_OK;
}

/*===========================================================================*/
XSTATUS SIM_TDATE_GetDST_DiffEx( _in_  XTIME from_future_utc_time,
						     _in_  XTIME to_future_utc_time,
                             _out_ XLONG *pDST_Diff,
						     _out_ XBOOL *is_missing_hour)
{
	*pDST_Diff = 0;
	*is_missing_hour = XFALSE;
	return X_OK;
}

/*===========================================================================*/
XSTATUS SIM_TDATE_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time )
{
    *pLocal_date_time = utc_date_time;
    return X_OK;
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
	XDEBUG_DEFINE_FUNC_INFO("Ymd2Mjd");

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
	XDEBUG_DEFINE_FUNC_INFO("Mjd2Ymd");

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
	XDEBUG_DEFINE_FUNC_INFO("Mjd2Ansi");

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
	XDEBUG_DEFINE_FUNC_INFO("Ansi2Mjd");

	if (!pMjd)
        return (X_ERROR);

    *pDay_time = ansi % (24 * 60 * 60UL);
    *pMjd = (XUSHORT)(ansi / (24 * 60 * 60UL) + MIN_JULIAN);
    if (*pMjd < MIN_JULIAN || *pMjd > MAX_JULIAN)
        return (X_ERROR);

    return (X_OK);
}
