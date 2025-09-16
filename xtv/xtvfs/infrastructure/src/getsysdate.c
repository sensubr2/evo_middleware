/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: getsysdate.c $    $Revision: 7 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 17:58 $    $Modtime: 7/29/04 14:01 $
  
\*****************************************************************************/
#ifndef __KERNEL__

#include "xtvdisk.h"
#include "xtvfs.h"
/* temporary, to work with 2 tdate.h versions */
#define XTIME   TDATE_TIME
#include "tdate.h"

/*
XSTATUS TDATE_ToGregorian(TDATE_GREGORIAN *pGregorian );
XSTATUS TDATE_GetCurrent( XTIME		*date_time);
*/

/******************************************************************************
    PC_GETSYSDATE - Get the current system time and date (USER SUPPLIED)
Summary
 
 
    DATESTR *pc_getsysdate(pd)
        DATESTR *pd;    put result here
 
 
 Description
    When the system needs to date stamp a file it will call this routine
    to get the current time and date. YOU must modify the shipped routine
    to support your hardware's time and date routines. If you don't modify
    this routine the file date on all files will be the same.
 
    The source for this routine is in file pc_udate.c and is self explanatory.
 
    NOTE: Be sure to retain the property of returning its argument. The
            package depends on it.
 
 Returns
    The argument it was passed. A structure containing date and time info.
 
Example:
    #include <xtvdisk.h>
 
    DATESTR crdate;
 
    Load the inode copy name,ext,attr,cluster, size,datetime
    pc_init_inode( pobj->finode, filename, fileext,
                    attr, cluster, 0L ,pc_getsysdate(&crdate) );
 
*****************************************************************************
*/


/* get date and time from the host system */
DATESTR *pc_getsysdate(DATESTR *pd)                                 /*__fn__*/
{


	int year;     /* relative to 1980 */
	unsigned int  month;    /* 1 - 12 */
	unsigned int  day;      /* 1 - 31 */
	unsigned int  hour;
	unsigned int  minute;
	unsigned int  sec;      /* Note: seconds are 2 second/per. ie 3 == 6 seconds */

	TDATE_TIME      CurTime;
	TDATE_GREGORIAN CurTimeG;

	TDATE_GetCurrent(&CurTime);
	TDATE_ToGregorian(CurTime,&CurTimeG);
	hour = CurTimeG.hours;
	minute = CurTimeG.mins;
	sec = CurTimeG.secs;
	year = CurTimeG.year-1980;
	if(year < 0)
		year = 0;
	else if(year >= 0x40)
		year = 0x37;
	month = CurTimeG.month;
	day = CurTimeG.day;

	pd->time = (unsigned short) ( (hour << 11) | (minute << 5) | sec);
	pd->date = (unsigned short) ( (year << 9) | (month << 5) | day);
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf(" SZ@NDS: pc_getsysdate %d.%d.%d : %d/%d/%d\n", hour, minute, sec, day, month, year);
	XDBG_Printf(" SZ@NDS: pc_getsysdate 0x%x: 0x%x\n", pd->time, pd->date);
#endif
	return (pd);
}
/*
XSTATUS TDATE_ToGregorian( TDATE_GREGORIAN *pGregorian )
{
	XLONG day_time;
	XSTATUS				status = XSTATUS_OK;

	day_time = (XLONG)(XtvCurrentTime());
	pGregorian->year = 1980;
	pGregorian->month = 1;
	pGregorian->day = 1;
	pGregorian->wkday = 1;
	pGregorian->hours = day_time / (60 * 60);
	day_time -= pGregorian->hours * (60 * 60);
	pGregorian->mins = day_time / 60;
	day_time -= pGregorian->mins * 60;
	pGregorian->secs = (char)day_time;
	pGregorian->milli = 0;
	return(status);
}

XSTATUS TDATE_GetCurrent( XTIME		*date_time)
{
	XSTATUS				status = XSTATUS_OK;

	date_time->time = (XULONG)(XtvCurrentTime());
	date_time->milli = 0;

	return(status);
}
*/
#endif /*__KERNEL__*/

