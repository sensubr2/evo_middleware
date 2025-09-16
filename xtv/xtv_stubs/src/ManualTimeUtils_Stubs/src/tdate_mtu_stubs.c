/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "tdate_mtu_stubs.h"
#include "alarm_mtu_stubs.h"
#include "xtv_stubs.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, STUB)

#define THIS_YEAR   (1990)                /* earlier than today for people who use old recorded streams */
#define MIN_JULIAN ((XUSHORT)40587) /* earliest date supported by this module (January 1 1970) */
#define MAX_JULIAN ((XUSHORT)65423) /* latest date supported by this module (December 31 2037) */
#define YEAR (365.25*24*60*60)		/* roughly the number of seconds in a year */

#define LAST_SUPPORTED_YEAR (2038)    /* there is a problem with this year-maybe last supported year in ANSI */

/* assume dates < THIS_YEAR or > THIS_YEAR+20 are wrong */
#define VALID_CURRENT(ansi) (((ansi/YEAR)>(THIS_YEAR-1970)) && ((ansi/YEAR)<=(LAST_SUPPORTED_YEAR-1970)))
#define SEC_PER_MIN     60

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* defined in alarm_mtu_stubs.c */
extern XULONG system_current_time_in_sec;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS Ymd2Mjd(_in_  XUSHORT year,
                       _in_  XUSHORT month,
                       _in_  XUSHORT day,
                       _out_ XUSHORT *pMjd);

PRVFUNC XSTATUS Mjd2Ymd(_in_  XUSHORT mjd,
                       _out_ XUSHORT *pYear,
                       _out_ XUSHORT *pMonth,
                       _out_ XUSHORT *pDay);

PRVFUNC XSTATUS Mjd2Ansi(_in_ XUSHORT mjd,
                        _out_ XULONG *pAnsi);

PRVFUNC XSTATUS Ansi2Mjd(_in_  XULONG  ansi,
                        _out_ XUSHORT *pMjd,
                        _out_ XLONG   *pDay_time);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/************************************************************************/
/* TDATE functionality simulators                                       */
/************************************************************************/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetCurrent( _out_ XTIME *pDate_time )
{
	pDate_time->time = system_current_time_in_sec;
	pDate_time->milli = 0;
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetTimeZone( _out_ XLONG *pOffset )
{
    *pOffset = 0;
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XTIME TDATE_MTU_STUB_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_Add)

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
PUBFUNC XLONG TDATE_MTU_STUB_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_Diff)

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
PUBFUNC int TDATE_MTU_STUB_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_Compare)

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
PUBFUNC XSTATUS TDATE_MTU_STUB_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_FromGregorian)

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
PUBFUNC XSTATUS TDATE_MTU_STUB_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_ToGregorian)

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
PUBFUNC XSTATUS TDATE_MTU_STUB_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_FromMJD)

	XSTATUS status;

	pDate_time->milli=0;
    status = Mjd2Ansi(pMjd->mjd, &pDate_time->time);
    pDate_time->time += pMjd->day_time;
	
    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd )
{
	XDEBUG_DEFINE_FUNC(TDATE_MTU_STUB_ToMJD)

	XSTATUS status;

    status = Ansi2Mjd(date_time.time, &pMjd->mjd, &pMjd->day_time);

    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetDST_Diff( _in_  XTIME future_utc_time,
                           _out_ XLONG *pDST_Diff )
{
    *pDST_Diff = 0;
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetDST( _in_  XTIME      future_utc_time,
                      _out_ XBOOL      *pIs_dst )
{
    *pIs_dst = XFALSE;
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetDST_DiffEx( _in_  XTIME from_future_utc_time,
						     _in_  XTIME to_future_utc_time,
                             _out_ XLONG *pDST_Diff,
						     _out_ XBOOL *is_missing_hour)
{
	*pDST_Diff = 0;
	*is_missing_hour = XFALSE;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time )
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
PRVFUNC XSTATUS Ymd2Mjd(_in_  XUSHORT year,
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
PRVFUNC XSTATUS Mjd2Ymd(_in_  XUSHORT mjd,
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
PRVFUNC XSTATUS Mjd2Ansi(_in_ XUSHORT mjd,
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
PRVFUNC XSTATUS Ansi2Mjd(_in_  XULONG  ansi,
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


/************************************************************************/
/* Time functionality simulators                                        */
/************************************************************************/

PUBFUNC XSTATUS TIME_MTU_SetClock(XULONG current_time_in_sec)
{
	XDEBUG_DEFINE_FUNC(TIME_MTU_SetClock)
	
	XDEBUG_LOW_REPORT_1(0u, "Time in seconds %d", current_time_in_sec);

	XCATALOG_Lock(100);
	system_current_time_in_sec = current_time_in_sec;
	ALARM_MTU_TriggerAlarms();

	XCATALOG_Unlock(100);

	return X_OK;
}

PUBFUNC XSTATUS TIME_MTU_AddMinute(void)
{
	XCATALOG_Lock(100);
	system_current_time_in_sec += 60;
	ALARM_MTU_TriggerAlarms();
	XCATALOG_Unlock(100);
	return X_OK;
}

PUBFUNC XSTATUS TIME_MTU_AddHour(void)
{
	XCATALOG_Lock(100);
	system_current_time_in_sec += 60*60;
	ALARM_MTU_TriggerAlarms();
	XCATALOG_Unlock(100);
	return X_OK;
}


