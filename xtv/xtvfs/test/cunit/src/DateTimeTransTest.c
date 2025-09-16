/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: DateTimeTransTest.c
  Description: to test the auxiliary functions TranslateUnixDate2dos() & TranslateDosDate2Unix().
  
\*****************************************************************************/

#include <assert.h>
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include <limits.h>

int TranslateDosDate2Unix(unsigned short time,unsigned short date);
void TranslateUnixDate2dos(unsigned long unix_date, unsigned short *time, unsigned short *date);
static int day_n[] = { 0,31,59,90,120,151,181,212,243,273,304,334,0,0,0,0 };



XDEBUG_DEFINE_FILE("DateTimeTransTest.c", XFS)

/*---------------------------------------------------------------------------*/
static void date_unix2dos(unsigned long unix_date, unsigned short *time, unsigned short *date)
/*
  \Description: Convert linear UNIX date to a MS-DOS time/date pair
  \Parameters: 
      \- unix_date : in : linear UNIX date
      \- time : out : MS-DOS time
      \- date : out : MS-DOS date
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned int day,year,nl_day,month;
	unsigned long tz = 0;

	/* Jan 1 GMT 00:00:00 1980. But what about another time zone? */
	if (unix_date < (tz + 315532800UL)){
		unix_date = 315532800UL;
	} else {
		unix_date -= tz;
	}

	*time = (unsigned short)(((unix_date % 60UL)/2UL)+(((unix_date/60UL) % 60UL) << 5)+
	    (((unix_date/3600UL) % 24UL) << 11));
	day = (unsigned int)((unix_date/86400U)-3652U);
	year = (unsigned int)(day/365U);
	if ((((year+3U)/4U) + (365U*year)) > day){ 
		year--;
	}
	day -= ((year+3U)/4U)+(365U*year);
	if ((day == 59U) && !(year & 3U)) {
		nl_day = day;
		month = 2U;
	}
	else {
		nl_day = ((year & 3U) || (day <= 59U)) ? day : (day-1U);
		for (month = 0U; month < 12U; month++){
			if (day_n[month] > nl_day){
				break;
			}
		}
	}
	*date = (unsigned short)((nl_day+1U+(month << 5)+(year << 9))-day_n[month-1U]);
}

/*---------------------------------------------------------------------------*/
static int date_dos2unix(unsigned short time,unsigned short date)
/*
  \Description: Convert a MS-DOS time/date pair to a UNIX date (seconds since 1 1 70)
  \Parameters: 
      \- time :in,  MS-DOS time
      \- date :in,  MS-DOS date
  \Returns: UNIX date (seconds since 1 1 70)
\*---------------------------------------------------------------------------*/ 
{
	unsigned int month, year, secs;
	unsigned int bissextile_jan_feb; /* 1 for bissextile year january and february, 0 otherwice */ 
	/* first subtract and mask after that... Otherwise, if
	   date == 0, bad things happen */
	month = ((date >> 5) - 1) & 15;
	year = date >> 9;
	bissextile_jan_feb = (!(year & 3)) && (month < 2); 
	secs = ((time & 31)*2) + (60*((time >> 5) & 63)) + ((time >> 11)*3600) + 86400 *
			(((date & 31) + day_n[month]+(year/4)+ (year*365)+ 3653) - (bissextile_jan_feb + 1));
					 
	return secs;
}
/**
 @brief  Test the auxiliary functions TranslateUnixDate2dos() & TranslateDosDate2Unix().
 @return  Always 1
 @ingroup General_Tests
*/
int DateTimeTransTest(void)
{
	unsigned long unix_date, new_unix_date, old_unix_date; 
	unsigned short time, date, old_time, old_date;
	unsigned long delta, sup;
	XDEBUG_DEFINE_FUNC(DateTimeTransTest);

	delta = 1;
	sup = ULONG_MAX - delta;
	for(unix_date = 315532800UL; unix_date < sup; unix_date += delta){
		date_unix2dos(unix_date, &old_time, &old_date);
		TranslateUnixDate2dos(unix_date, &time, &date);
		XDEBUG_ASSERT((old_time == time) && (old_date == date));		
		new_unix_date = TranslateDosDate2Unix(time, date);
		old_unix_date = date_dos2unix(time, date);
		XDEBUG_ASSERT( old_unix_date == new_unix_date );
		XDEBUG_ASSERT( unix_date - new_unix_date < 2);
	}

	return 1;
}
