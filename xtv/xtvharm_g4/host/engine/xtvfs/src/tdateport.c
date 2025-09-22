#include <stdio.h>
#include "xtvfs.h"
#include "tdate.h"
#include "XtvfsDateWrapper.h"
#include <time.h>

#ifndef _ST_64
#include <sys/timeb.h>
#endif

static XSTATUS CORE_GET_CURRENT_DATE_GREGORIAN(TDATE_GREGORIAN *date)
{
	struct tm td;

#ifndef _ST_64
    struct timeb timer;
	ftime(&timer);
	td = *gmtime(&(timer.time));
#else
		time_t timer;
		time(&timer);
		td = *gmtime(&timer);
#endif


	date->year  = (XUSHORT)(td.tm_year + 1900);
	date->month = (XUCHAR)td.tm_mon;
	date->day	= (XUCHAR)td.tm_mday;
	date->hours = (XUCHAR)td.tm_hour;
	date->mins	= (XUCHAR)td.tm_min;
	date->secs	= (XUCHAR)td.tm_sec;
	date->wkday = (XUCHAR)td.tm_wday;
#ifndef _ST_64
	date->milli	= timer.millitm;
#else
	date->milli	=0;
#endif

	return (X_OK);
}
TDATE_PORT_T TDatePort = 
{
	NULL,							  /* CORE_GET_CURRENT_DATE_ANSI*/
	NULL,							  /* CORE_GET_CURRENT_DATE_MODIFIED_JULIAN*/
	CORE_GET_CURRENT_DATE_GREGORIAN,  /* CORE_GET_CURRENT_DATE_GREGORIAN*/
	NULL,							  /* CORE_GET_LOCAL_OFFSET*/
	NULL,							  /* TD_TICKS_INFO_T*/
	TD_UNKNOWN_VALIDITY				  /* TD_FLAGS*/
};
