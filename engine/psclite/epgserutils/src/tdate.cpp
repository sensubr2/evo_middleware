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
*  File Name           :  tdate.c
*  Author              :  ibriskma
*  Originated          :  2005/04/07 10:17:32 GMT
*
******************************************************************************/

#include <stdio.h>

#include "tdate.h"
extern "C" {

#include <xt_t048.h>
}
/* some DDI streams from DirecTV contain events as old as 1996 so use 1990 to be on the safe side */
/* earlier than today for people who use old recorded streams */
#define THIS_YEAR   1990

/* earliest date supported by this module (January 1 1970) */
#define MIN_JULIAN ((XUSHORT)40587) 

/* latest date supported by this module (December 31 2037) */
#define MAX_JULIAN ((XUSHORT)65423) 

/* roughly the number of seconds in a year */
#define YEAR (365.25*24*60*60)

/* there is a problem with this year-maybe last supported year in ANSI */
#define LAST_SUPPORTED_YEAR 2038    
/* allow dates up to 2038 for DirecTV waiver #113 */
#define VALID_CURRENT(ansi) (((ansi/YEAR)>(THIS_YEAR-1970)) && ((ansi/YEAR)<(LAST_SUPPORTED_YEAR-1970)))

/*********************************************************************/
/* Function: Mjd2Ansi                                                */
/*                                                                   */
/* Description:	Converts ANSI date to MJD format                     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK       All API calls succeeded                        */
/*   XSTATUS_ERROR    Otherwise                                      */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG ansi      IN     ansi date format                        */
/*   XUSHORT* pMjd    OUT    MJD format                              */
/*   XLONG* pDay_time OUT                                            */
/*********************************************************************/
PRVFUNC XSTATUS Mjd2Ansi(_in_ XUSHORT mjd,
                        _out_ XULONG *pAnsi)
{
  if (!pAnsi)
     return (XSTATUS_ERROR);

  if (mjd < MIN_JULIAN || mjd > MAX_JULIAN) {
      *pAnsi = 0xffffffffUL;
      return (XSTATUS_ERROR);
  }

  *pAnsi = (mjd - MIN_JULIAN) * 24 * 60 * 60UL;

  return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: Ansi2Mjd                                                */
/*                                                                   */
/* Description:	Converts ANSI date to MJD format                     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK       All API calls succeeded                        */
/*   XSTATUS_ERROR    Otherwise                                      */
/*                                                                   */
/* Parameters:                                                       */
/*   XULONG ansi      IN     ansi date format                        */
/*   XUSHORT* pMjd    OUT    MJD format                              */
/*   XLONG* pDay_time OUT                                            */
/*********************************************************************/
PRVFUNC XSTATUS Ansi2Mjd(_in_  XULONG  ansi,
                         _out_ XUSHORT *pMjd,
                         _out_ XLONG   *pDay_time)
{

  if (!pMjd)
        return (XSTATUS_ERROR);

    *pDay_time = ansi % (24 * 60 * 60UL);
    *pMjd = (XUSHORT)(ansi / (24 * 60 * 60UL) + MIN_JULIAN);
    if (*pMjd < MIN_JULIAN || *pMjd > MAX_JULIAN)
        return (XSTATUS_ERROR);

    return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: Mjd2Ymd                                                 */
/*                                                                   */
/* Description:	Converts MJD format to year, month, day              */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK       All API calls succeeded                        */
/*   XSTATUS_ERROR    Otherwise                                      */ 
/*                                                                   */
/* Parameters:                                                       */
/*   XUSHORT  mjd    IN  mjd format                                  */   
/*   XUSHORT* pYear  OUT year                                        */
/*   XUSHORT* pMonth OUT month                                       */
/*   XUSHORT* pDay   OUT day                                         */
/*********************************************************************/
PRVFUNC XSTATUS Mjd2Ymd(_in_  XUSHORT mjd,
                       _out_ XUSHORT *pYear,
                       _out_ XUSHORT *pMonth,
                       _out_ XUSHORT *pDay)
{
/*
  XUSHORT y_tag, m_tag, k;
  double  y_tag_f, m_tag_f, mjd_f;

  if (mjd < MIN_JULIAN || mjd > MAX_JULIAN)
      return (XSTATUS_ERROR);

  mjd_f = mjd;
  y_tag_f = ( mjd_f - 15078.2) / 365.25;
  y_tag = (XUSHORT)y_tag_f;
  m_tag_f = (mjd_f - 14956.1 - (XUSHORT)(y_tag * 365.25)) / 30.6001;
  m_tag = (XUSHORT)m_tag_f;
  *pDay = mjd - 14956 - (XUSHORT)(y_tag * 365.25) - (XUSHORT)(m_tag * 30.6001);
  k = ((m_tag == 14) || (m_tag == 15)) ? 1 : 0;
  *pYear = y_tag + k + 1900;
  *pMonth = m_tag - 1 - (k * 12);
*/
  /*due to some compiler bug - casting from double to XUSHORT is broken - pathc below*/
  int y_tag, m_tag, k;
  double  y_tag_f, m_tag_f, mjd_f;

  if (mjd < MIN_JULIAN || mjd > MAX_JULIAN)
      return (XSTATUS_ERROR);

  mjd_f = mjd;
  y_tag_f = ( mjd_f - 15078.2) / 365.25;
  y_tag = (int)y_tag_f;
  m_tag_f = (mjd_f - 14956.1 - (int)(y_tag * 365.25)) / 30.6001;
  m_tag = (int)m_tag_f;
  *pDay = (XUSHORT)(mjd - 14956 - (int)(y_tag * 365.25) - (int)(m_tag * 30.6001));
  k = ((m_tag == 14) || (m_tag == 15)) ? 1 : 0;
  *pYear = (XUSHORT)(y_tag + k + 1900);
  *pMonth = (XUSHORT)(m_tag - 1 - (k * 12));

  return (XSTATUS_OK);
}



/*********************************************************************/
/* Function: Ymd2Mjd                                                 */
/*                                                                   */
/* Description:	Converts MJD format to year, month, day              */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK       All API calls succeeded                        */
/*   XSTATUS_ERROR    Otherwise                                      */ 
/*                                                                   */
/* Parameters:                                                       */
/*   XUSHORT  mjd    IN  mjd format                                  */   
/*   XUSHORT* pYear  OUT year                                        */
/*   XUSHORT* pMonth OUT month                                       */
/*   XUSHORT* pDay   OUT day                                         */
/*********************************************************************/
static XSTATUS Ymd2Mjd(_in_  XUSHORT year,
                       _in_  XUSHORT month,
                       _in_  XUSHORT day,
                       _out_ XUSHORT *pMjd)
{
  XLONG jul;

  if (!pMjd)
      return (XSTATUS_ERROR);

  if (year < 1970 || year > LAST_SUPPORTED_YEAR || month < 1 || month > 12 || day < 1 || day > 31) {
      *pMjd = 0xFFFF;
      return (XSTATUS_ERROR);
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

  return (XSTATUS_OK);
}

/*********************************************************************/
/* Function: TDATE_FromMJD                                           */
/*                                                                   */
/* Description: Build a time-date given a modified julian date value */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    TDATE_MODIFIED_JULIAN_DATE*   IN  Time to convert              */
/*    XTIME*               :        OUT  Formatted time              */
/*********************************************************************/
XSTATUS TDATE_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time )
{
  XSTATUS status;

  status = Mjd2Ansi(pMjd->mjd, &pDate_time->time);
  pDate_time->time += pMjd->day_time;

  return (status);
}


/*********************************************************************/
/* Function: TDATE_ToMJD                                             */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                  */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd )
{
  XSTATUS status;

  status = Ansi2Mjd(date_time.time, &pMjd->mjd, &pMjd->day_time);

  return (status);
}

/*********************************************************************/
/* Function: TDATE_GetDST_Diff                                       */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_GetDST_Diff( _in_  XTIME future_utc_time,
                           _out_ XLONG *pDST_Diff )
{
  XSTATUS  status;
  XTIME    current_local_time;
  XTIME    current_utc_time;
  XTIME    future_local_time;

  status = TDATE_GetCurrent(&current_utc_time);

  if (status == XSTATUS_OK)
      status = XMW_TIME_ConvertToLocal (current_utc_time, &current_local_time);

  if (status == XSTATUS_OK)
      status = XMW_TIME_ConvertToLocal (future_utc_time, &future_local_time);

  /* To understand:
     future_local_time  = future_utc_time  + TimeZone + DSTnext
     current_local_time = current_utc_time + TimeZone + DSTcurrent
     DeltaDST = DSTfuture - DSTcurrent
              = future_local_time - future_utc_time - current_local_time + current_utc_time */

  if (status == XSTATUS_OK) {
      *pDST_Diff  = TDATE_Diff(future_local_time, future_utc_time);
      *pDST_Diff -= TDATE_Diff(current_local_time, current_utc_time);
  } else {
      status = XSTATUS_OK;
      *pDST_Diff = 0;
  }

  return (status);
}


/*********************************************************************/
/* Function: TDATE_GetDST                                            */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_GetDST( _in_  XTIME      future_utc_time,
                      _out_ XBOOL      *pIs_dst )
{
  XSTATUS    status;
  XLONG      dst_diff;

  status = TDATE_GetDST_Diff(future_utc_time, &dst_diff);

  if (status == XSTATUS_OK) {
      if (dst_diff != 0)
          *pIs_dst = XTRUE;
      else
          *pIs_dst = XFALSE;
  } else {
      status = XSTATUS_OK;
      *pIs_dst = XFALSE;
  }

  return (status);
}


/*********************************************************************/
/* Function: TDATE_ConvertToLocal                                    */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_ConvertToLocal(_in_ XTIME utc_date_time
                            ,_out_ XTIME *pLocal_date_time)
{
  XSTATUS    status = XSTATUS_OK;

	/* call MW function */
    status = XMW_TIME_ConvertToLocal (utc_date_time, pLocal_date_time);

    if (status != XSTATUS_OK) {
        status = XSTATUS_OK;
        *pLocal_date_time = utc_date_time;
    }

    return (status);
}

/*********************************************************************/
/* Function: TDATE_Diff                                              */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XLONG TDATE_Diff( _in_ XTIME date_time1, _in_ XTIME date_time2 )
{
  long          ret_milli;
  unsigned long sec_dif = 0;
  long          milli_dif = 0;
  int           sign = 1;

  milli_dif = (long)date_time1.milli - (long)date_time2.milli;

  if (date_time1.time >= date_time2.time)
  {
    sec_dif = date_time1.time - date_time2.time;
  }
  else
  {
    sec_dif = date_time2.time - date_time1.time;
    sign = -1;
  }

  if (sec_dif > TD_MAX_DURATION)
    sec_dif = TD_MAX_DURATION;

  ret_milli = ((long)sec_dif * 1000 + milli_dif * sign) * sign;
  return ret_milli;
}


/*********************************************************************/
/* Function: TDATE_Compare                                          */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                  */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
int TDATE_Compare( _in_ XTIME  date_time1,
                   _in_ XTIME  date_time2 )
{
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


/*********************************************************************/
/* Function: TDATE_FromGregorian                                     */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian
                           ,_out_ XTIME      *pDate_time )
{
    XUSHORT mjd;
    XSTATUS status;

    status = Ymd2Mjd(
                 pGregorian->year,
                 pGregorian->month,
                 pGregorian->day,
                 &mjd);

    if (status == XSTATUS_OK)
        status = Mjd2Ansi(mjd, &pDate_time->time);

    if (status == XSTATUS_OK) {
        pDate_time->time += pGregorian->hours * (60 * 60) +
                            pGregorian->mins * 60 +
                            pGregorian->secs;

        pDate_time->milli = pGregorian->milli;
    }

    return (status);
}


/*********************************************************************/
/* Function: TDATE_Add                                               */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XTIME TDATE_Add( _in_ XTIME date_time
                ,_in_ XLONG      duration)
{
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


/*********************************************************************/
/* Function: TDATE_GetCurrent                                        */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_GetCurrent( _out_ XTIME *pUTC_time )
{
    XSTATUS status = XSTATUS_OK;

    status = XMW_TIME_GetCurrent(pUTC_time);

    if ((!(VALID_CURRENT(pUTC_time->time))) && (status!=XSTATUS_NOT_AVAILABLE))
        status = XSTATUS_ERROR;

    return (status);
}


/*********************************************************************/
/* Function: TDATE_GetTimeZone                                       */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
XSTATUS TDATE_GetTimeZone( _out_ XLONG *pOffset )
{
  XTIME   local_time;
  XTIME   utc_time;
  XSTATUS status = XSTATUS_OK;

  /* This function is built to work with a variety of TimeDatePort models. See porting.h */
  *pOffset = 0;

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

  return (status);
}


/*********************************************************************/
/* Function: TDATE_ToGregorian                                       */
/*                                                                   */
/* Description: Set current date to gregorian format                 */
/*                                                                   */
/* Parameters:                                                       */
/*   TDATE_TIME       date_time  IN XTIME time format                */   
/*   TDATE_GREGORIAN *pGregorian OUT converted date_time             */
/*********************************************************************/
PKGFUNC XSTATUS TDATE_ToGregorian( _in_ XTIME      date_time
                                 ,_out_ TDATE_GREGORIAN *pGregorian )
{
  XLONG day_time;
  XUSHORT mjd;
  XUSHORT year;
  XUSHORT month;
  XUSHORT day;
  XSTATUS xstatus;

  xstatus = Ansi2Mjd(date_time.time, &mjd, &day_time);

  if (xstatus == XSTATUS_OK) {
      Mjd2Ymd(mjd, &year, &month, &day);
      pGregorian->year = year;
      pGregorian->month = (XUCHAR)month;
      pGregorian->day = (XUCHAR)day;
      pGregorian->hours = (XUCHAR)(day_time / (60 * 60));
      day_time -= (XLONG)pGregorian->hours * (60 * 60);
      pGregorian->mins = (XUCHAR)(day_time / 60);
      day_time -= (XLONG)(pGregorian->mins * 60);
      pGregorian->secs = (XUCHAR)day_time;
      pGregorian->milli = (XUSHORT)date_time.milli;
      pGregorian->wkday = (XUCHAR)(((mjd + 3) % 7));
  }
  return (xstatus);
}

/*******************************************************************/
/* Function: FormatTime                                              */
/*                                                                   */
/* Description: Converts XULONG time to human readable format        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                  */
/* Parameters:                                                       */
/*    XULONG              : IN  Time to convert                      */
/*    char*               : OUT  Formatted time                      */
/*********************************************************************/
PKGFUNC void FormatTime(_in_ XULONG time, _out_ char* psc_buf)
{
    XTIME s_time = {0, 0};
    TDATE_GREGORIAN gregorian_time; 
#ifdef ENABLE_LP64_SUPPORT   // enum text should be const Code vulnerability warning
   const char* week_day[]= {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "7", "8", "9"};
   const char* month[]= {"0", "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec", "13", "14", "15"};
#else
  char* week_day[]= {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "7", "8", "9"};
  char* month[]= {"0", "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec", "13", "14", "15"};
#endif
    s_time.time = time;

    TDATE_ToGregorian(s_time, &gregorian_time);    
    if ((gregorian_time.wkday > 9))
      gregorian_time.wkday = 7;
    if (gregorian_time.month > 15)
       gregorian_time.month = 0;
    sprintf(psc_buf
           ,"%02d:%02d:%02d %s, %s %d, %02d  "
           ,gregorian_time.hours
           ,gregorian_time.mins
           ,gregorian_time.secs
           ,week_day[gregorian_time.wkday]
           ,month[gregorian_time.month]
           ,gregorian_time.day
           ,gregorian_time.year);
}


