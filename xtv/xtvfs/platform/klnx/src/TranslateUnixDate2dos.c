/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  UNIX date is number of seconds since 1.1.70
  Dos year is year since 1980
	
\*****************************************************************************/



#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/time.h>
#define TZ sys_tz.tz_minuteswest

#else
#define TZ 0
#endif /*  __KERNEL__ */
#include "xtvfsapi.h"
#include "xtvdisk.h"

XDEBUG_DEFINE_FILE("TranslateUnixDate2dos.c", XFS)


static unsigned long s_DaysTillMonth[] = { 0UL,31UL,59UL,90UL,120UL,151UL,181UL,212UL,243UL,273UL,304UL,334UL };
extern struct timezone sys_tz;



/*---------------------------------------------------------------------------*/
void TranslateUnixDate2dos(unsigned long unixDate, unsigned short *dosTime, unsigned short *dosDate)
/*!<
  \Description: Translate UNIX date to a MS-DOS time and date
  \Parameters: 
      \- unixDate : in : UNIX date
      \- dosTime : out : MS-DOS time
      \- dosDate : out : MS-DOS date
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned long day, year, month, no_leap_day, year_start_day; 
	unsigned long sec, min, hour;
	unsigned long time_zone_offset = (unsigned long)TZ*60UL;
	XDEBUG_DEFINE_FUNC(TranslateUnixDate2dos);


	*dosTime = *dosDate = 0;
	XJMP_GO(unixDate >= (time_zone_offset + 315532800UL));
	unixDate -= time_zone_offset;
	min  = unixDate/60UL;
	sec  = unixDate - (min * 60UL);
	hour = min / 60UL;
	min  -= hour * 60UL;
	day  = hour / 24UL;
	hour -= day * 24UL;
	day  -= 3652UL;
	year = day/365UL;
	year_start_day = ((year+3UL)/4UL) + (365UL*year);
	if (year_start_day > day){ 
		year--;
		year_start_day = ((year+3UL)/4UL) + (365UL*year);
	}
	day -= year_start_day;
	if ((day == 59UL) && !(year & 3UL)) {
		no_leap_day = day;
		month = 2UL;
	} else {
		no_leap_day = ((year & 3UL) || (day <= 59UL)) ? day : (day-1UL);
		for (month = 0UL; month < 12UL; month++){
			if (s_DaysTillMonth[month] > no_leap_day){
				break;
			}
		}
	}
	
	*dosTime = (unsigned short)((sec >> 1) + (min << 5) + (hour << 11));
	*dosDate = (unsigned short)(no_leap_day + 1UL - s_DaysTillMonth[month-1UL] + (month << 5) + (year << 9)) ;
	XDEBUG_EXIT_POINT
	return;
}

#ifdef __KERNEL__
/* get date and time from the host system */
DATESTR *pc_getsysdate(DATESTR *pd)                                
{
	/* we want to use unsigned and could not change DATESTR, so use locals */
	unsigned short time, date; 
	TranslateUnixDate2dos((unsigned long)CURRENT_TIME.tv_sec , &time, &date);
	pd->time = (short)time;
	pd->date = (short)date;
	return pd;

}
#endif /* __KERNEL__ */

/*---------------------------------------------------------------------------*/
int TranslateDosDate2Unix(unsigned short dosTime,unsigned short dosDate)
/*!<
  \Description: Translates  MS-DOS time and date to UNIX date 
  \Parameters: 
      \- dosTime :in,  MS-DOS time
      \- dosDate :in,  MS-DOS date
  \Returns: UNIX date 
\*---------------------------------------------------------------------------*/ 
{
	unsigned int month, year, secs = 0, mins, hours,
				days;  
	XDEBUG_DEFINE_FUNC(TranslateDosDate2Unix);
	
	month = ((dosDate >> 5) - 1) & 15;
	XJMP_GO(month < 12);
	year = dosDate >> 9;
	days = (dosDate & 0x1F) + s_DaysTillMonth[month]+(year/4)+ (year*365)+ 3652;
	if((!(year & 3)) && (month < 2)){ 
		days--;
	}
	hours = (dosTime >> 11) + 24 * days;
	mins  = ((dosTime >> 5) & 0x3F) + 60 * hours;
	secs = ((dosTime & 0x1F)*2) + 60 * mins;
					 
	secs += TZ*60;
XDEBUG_EXIT_POINT
	return secs;
}


