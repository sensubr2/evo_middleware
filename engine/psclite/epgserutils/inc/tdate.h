/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  tdate.h
*  Author              :  ibriskma
*  Originated          :  2005/04/07 10:17:43 GMT
*
******************************************************************************/

#ifndef PSCLITE_UTILS_TDATE_H
#define PSCLITE_UTILS_TDATE_H


#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C" 
{
#include <xtvtypes.h>
}

#endif
/*in and out parameters*/
#define _in_
#define _out_
#define _in_out_

/*public, package and private functions*/
#define PUBFUNC
#define PKGFUNC
#define PRVFUNC static

#define TD_MINUTE   (60L)
#define TD_HOUR     (60*TD_MINUTE)
#define TD_DAY      (24*TD_HOUR)

#define TD_MAX_DURATION (15*TD_DAY)

typedef struct _TD_GREGORIAN_DATE  {
    XUSHORT year;   /* 4 digit year (e.g 2002) */
    XUCHAR  month;  /* 1(Jan)-12(Dec) */
    XUCHAR  day;    /* 1-31 */
    XUCHAR  hours;  /* 0-23 */
    XUCHAR  mins;   /* 0-59 */
    XUCHAR  secs;   /* 0-59 */
    XUCHAR  wkday;  /* 0(Sun)-6(Sat) */
    XUSHORT milli;  /* 0-999 */
} TDATE_GREGORIAN;

typedef struct _TD_MODIFIED_JULIAN_DATE  {
    XUSHORT mjd;
    XLONG   day_time;
} TDATE_MODIFIED_JULIAN_DATE;


#ifdef XTYPE_H
typedef XTIME   TDATE_TIME;
#else
typedef struct _TDATE_TIME {
	XULONG time;  /*  ansi time (e.g. number of seconds from Jan 1 1970) */
	XULONG milli; /*  fractions of a second for better accuracy */
} TDATE_TIME;
#endif


#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C"
{
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS TDATE_GetCurrent( _out_ XTIME *pDate_time );
/*!<
  \Description: Get the current GMT (UTC) time
  \Parameters:
      \- pDate_time :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetTimeZone( _out_ XLONG *pOffset );
/*!<
  \Description: Get the current Time Zone diffrence
  \Parameters:
      \- pOffset :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XTIME TDATE_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration );
/*!<
  \Description: Add an offset to a date time
  \Parameters:
      \- date_time :
      \- duration :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XLONG TDATE_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 );
/*!<
  \Description:
    Compute the difference between 2 date times i.e. (date_time1-date_time2)
    maximum value returned is limited by TD_MAX_DURATION
  \Parameters:
      \- date_time1 :
      \- date_time2 :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
int TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 );
/*!<
  \Description: Compare 2 times
  \Parameters:
      \- date_time1 :
      \- date_time2 :
  \Returns:
        -1  time1 < time2
         0  time1 = time2
         1  time1 > time2
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time );
/*!<
  \Description: Build a time-date given a Gregorian representation of
                date (e.g. MM/DD/YYYY) and time(HH:MM:SS).
  \Parameters:
      \- pGregorian :
      \- pDate_time :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian );
/*!<
  \Description: Build a Gregorian representation of date
                (e.g. MM/DD/YYYY) and time(HH:MM:SS) from a date-time.
  \Parameters:
      \- date_time :
      \- pGregorian :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time );
/*!<
  \Description: Build a time-date given a modified julian date value
  \Parameters:
      \- pMjd :
      \- pDate_time :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd );
/*!<
  \Description: Build a modified julian date given a time-date
  \Parameters:
      \- date_time :
      \- pMjd :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetDST_Diff( _in_  XTIME date_time,
                           _out_ XLONG *pDST_Diff );
/*!<
  \Description: DST diff between the current and the given time
  \Parameters:
      \- date_time :
      \- pDST_Diff :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetDST( _in_  XTIME date_time,
                      _out_ XBOOL      *pIs_DST );
/*!<
  \Description: Get DST of the given Date
  \Parameters:
      \- date_time :
      \- pIs_DST :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time );
/*!<
  \Description: Convert UTC time to local time (including DST offsets, if there are any).
  \Parameters:
      \- utc_date_time : the UTC time to convert.
      \- pLocal_date_time : the local time matching the UTC time.
  \Returns:
\*===========================================================================*/

/*********************************************************************/
/* Function: FormatTime                                              */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
PKGFUNC void FormatTime(_in_ XULONG time, _out_ char* psc_buf);

}

#endif

#endif
