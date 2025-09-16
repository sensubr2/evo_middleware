/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : tdate_mtu_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some TDATE functions and some TIME simulators - based on the simulation developed in RCM for labrat-testing.
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _TDATE_MTU_STUBS_H_
#define _TDATE_MTU_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtvser_common.h"
#include "tdate.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS TDATE_MTU_STUB_GetCurrent( _out_ XTIME *pDate_time );

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetTimeZone( _out_ XLONG *pOffset );
/*!<
  @brief Get the current Time Zone diffrence 
  @param[out] pOffset pOffset
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XTIME TDATE_MTU_STUB_Add( _in_ XTIME date_time,
                      _in_ XLONG      duration );
/*!<
  @brief Add an offset to a date time
  @param[in] date_time date_time
  @param[in] duration duration
  @return XTIME
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG TDATE_MTU_STUB_Diff( _in_ XTIME date_time1,
                  _in_ XTIME date_time2 );
/*!<
  @brief Compute the difference between 2 date times i.e. (date_time1-date_time2)
    maximum value returned is limited by TD_MAX_DURATION
  @param[in] date_time1 date_time1
  @param[in] date_time2 date_time2
  @return XLONG
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC int TDATE_MTU_STUB_Compare( _in_ XTIME  date_time1,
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
PUBFUNC XSTATUS TDATE_MTU_STUB_FromGregorian( _in_  TDATE_GREGORIAN *pGregorian,
                             _out_ XTIME      *pDate_time );
/*!<
  @brief Build a time-date given a Gregorian representation of 
  date (e.g. MM/DD/YYYY) and time(HH:MM:SS).
  @param[in] pGregorian :
  @param[out] pDate_time :
  @return XSTATUS 
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_ToGregorian( _in_  XTIME      date_time,
                           _out_ TDATE_GREGORIAN *pGregorian );
/*!<
  @brief Build a Gregorian representation of date
  (e.g. MM/DD/YYYY) and time(HH:MM:SS) from a date-time.
  @param[in] date_time  :
  @param[out] pGregorian :
  @return XSTATUS 
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_FromMJD( _in_  TDATE_MODIFIED_JULIAN_DATE *pMjd,
                       _out_ XTIME                 *pDate_time );
/*!<
  @brief Build a time-date given a modified julian date value
  @param[in] pMjd :
  @param[out] pDate_time :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_ToMJD( _in_  XTIME                 date_time,
                     _out_ TDATE_MODIFIED_JULIAN_DATE *pMjd );
/*!<
  @brief Build a modified julian date given a time-date
  @param[in] date_time :
  @param[out] pMjd :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetDST_Diff( _in_  XTIME date_time,
                           _out_ XLONG *pDST_Diff );
/*!<
  @brief DST diff between the current and the given time
  @param[in] date_time :
  @param[out] pDST_Diff :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_GetDST( _in_  XTIME date_time,
                      _out_ XBOOL      *pIs_DST );
/*!<
  @brief Get DST of the given Date
  @param[in] date_time :
  @param[out] pIs_DST :
  @return XSTATUS
*//*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TDATE_MTU_STUB_ConvertToLocal( _in_ XTIME utc_date_time, _out_ XTIME *pLocal_date_time );
/*!<
  @brief Convert UTC time to local time (including DST offsets, if there are any).
  @param[in] utc_date_time : the UTC time to convert.
  @param[out] pLocal_date_time : the local time matching the UTC time.
  @return XSTATUS
*//*===========================================================================*/

#endif /* _TDATE_MTU_STUBS_H_ */



