/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Provide portable time/date functions for use by various STB components

    CODE STANDARDS - for developer to do:
    1. Fill in function headers
  ===========================================================================
  VSS file:    $Workfile: tdate.h $    $Revision: 20 $
  VSS last change:    $Author: Snovogro $    $Date: 5/02/04 17:43 $    $Modtime: 5/02/04 12:30 $

\*****************************************************************************/

#ifndef _TDATE_H_
#define _TDATE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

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

/** @brief _TD_GREGORIAN_DATE */
typedef struct _TD_GREGORIAN_DATE  {
    XUSHORT year;   /*!< @brief 4 digit year (e.g 2002) */
    XUCHAR  month;  /*!< @brief 1(Jan)-12(Dec) */
    XUCHAR  day;    /*!< @brief 1-31 */
    XUCHAR  hours;  /*!< @brief 0-23 */
    XUCHAR  mins;   /*!< @brief 0-59 */
    XUCHAR  secs;   /*!< @brief 0-59 */
    XUCHAR  wkday;  /*!< @brief 0(Sun)-6(Sat) */
    XUSHORT milli;  /*!< @brief 0-999 */
} TDATE_GREGORIAN;

/** @brief _TD_MODIFIED_JULIAN_DATE */
typedef struct _TD_MODIFIED_JULIAN_DATE  {
    XUSHORT mjd; /*!< @brief mjd */
    XLONG   day_time; /*!< @brief day_time */
} TDATE_MODIFIED_JULIAN_DATE;


#ifdef XTYPE_H
/** @brief TDATE_TIME */
typedef XTIME   TDATE_TIME;
#else
/** @brief _TDATE_TIME */
typedef struct _TDATE_TIME {
	XULONG time;  /*!< ansi time (e.g. number of seconds from Jan 1 1970) */
	XULONG milli; /*!<  fractions of a second for better accuracy */
} TDATE_TIME;
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
XSTATUS TDATE_TimeArrived (void);
/*!<
  @brief TDATE time arrived, start TDATE_GetCurrent error correction mechanism.
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetCurrent( _out_ XTIME *pDate_time );
/*!<
  @brief Get the current GMT (UTC) time
  @param[out] pDate_time pDate_time
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetTimeZone( _out_ XLONG *pOffset );
/*!<
  @brief Get the current Time Zone diffrence 
  @param[out] pOffset pOffset
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XTIME TDATE_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration );
/*!<
  @brief Add an offset to a date time
  @param[in] date_time date_time
  @param[in] duration duration
  @return XTIME
*//*===========================================================================*/

/*===========================================================================*/
XLONG TDATE_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 );
/*!<
  @brief Compute the difference between 2 date times i.e. (date_time1-date_time2)
    maximum value returned is limited by TD_MAX_DURATION
  @param[in] date_time1 date_time1
  @param[in] date_time2 date_time2
  @return XLONG
*//*===========================================================================*/

/*===========================================================================*/
XLONG  TDATE_DiffInSeconds ( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 );
/*!<
  @brief Compute the difference between 2 date times i.e. (date_time1-date_time2)
  @param[in] date_time1 date_time1
  @param[in] date_time2 date_time2
  @return XLONG
*//*===========================================================================*/

/*===========================================================================*/
int TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 );
/*!<
  @brief Compare 2 times
  @param[in] date_time1 date_time1
  @param[in] date_time2 date_time2
  @return
        -1  time1 < time2
         0  time1 = time2
         1  time1 > time2
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time );
/*!<
  @brief Build a time-date given a Gregorian representation of 
  date (e.g. MM/DD/YYYY) and time(HH:MM:SS).
  @param[in] pGregorian :
  @param[out] pDate_time :
  @return XSTATUS 
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian );
/*!<
  @brief Build a Gregorian representation of date
  (e.g. MM/DD/YYYY) and time(HH:MM:SS) from a date-time.
  @param[in] date_time  :
  @param[out] pGregorian :
  @return XSTATUS 
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time );
/*!<
  @brief Build a time-date given a modified julian date value
  @param[in] pMjd :
  @param[out] pDate_time :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd );
/*!<
  @brief Build a modified julian date given a time-date
  @param[in] date_time :
  @param[out] pMjd :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetDST_Diff( _in_  XTIME date_time,
                           _out_ XLONG *pDST_Diff );
/*!<
  @brief DST diff between the current and the given time
  @param[in] date_time :
  @param[out] pDST_Diff :
  @return XSTATUS
*//*===========================================================================*/
/*===========================================================================*/

    XSTATUS TDATE_GetDST_DiffEx( _in_  XTIME from_future_utc_time,
                                 _in_  XTIME to_future_utc_time,
                                 _out_ XLONG *pDST_Diff,
                                 _out_ XBOOL *is_missing_hour);

/*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_GetDST( _in_  XTIME date_time,
                      _out_ XBOOL      *pIs_DST );
/*!<
  @brief Get DST of the given Date
  @param[in] date_time :
  @param[out] pIs_DST :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS TDATE_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time );
/*!<
  @brief Convert UTC time to local time (including DST offsets, if there are any).
  @param[in] utc_date_time : the UTC time to convert.
  @param[out] pLocal_date_time : the local time matching the UTC time.
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
XSTATUS IsMissingHour(_in_ XTIME utc_time, _in_ XTIME local_time,_in_ XBOOL is_future,_out_ XBOOL *is_missing_hour);
/*!<
  @brief Check if the utc_time is missing in local time, during a DST time change
  @param[in] utc_time : the UTC time
  @param[in] local_time : the local time corresponding to utc_time.
  @param[in] is_future : whether the time is in future or not.
  @param[OUT] is_missing_hour : XTRUE if the hour is missing, else XFALSE.
  @return XSTATUS
*//*===========================================================================*/

#endif /* _TDATE_H_ */
