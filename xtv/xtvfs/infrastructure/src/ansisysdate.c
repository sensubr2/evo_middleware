/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: ANSIsysdate.c $    $Revision: 2 $
  VSS last change:    $Author: Ekoelewy $    $Date: 9/02/04 5:13p $    $Modtime: 8/30/04 11:45a $
  
\*****************************************************************************/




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

#ifndef __KERNEL__
#include <time.h>
#include "xtvfsapi.h"
#include "xtvdisk.h"

static SYS_DATE_MODE sys_date_mode = SYS_DATE_SYSTEM ; 

static int sys_date_year ;
static unsigned int sys_date_month ; 
static unsigned int sys_date_day ; 
static unsigned int sys_date_hour ; 
static unsigned int sys_date_minute ; 
static unsigned int sys_date_sec ; 

static DATESTR *get_system_time(DATESTR *pd)  {
		int year;     /* relative to 1980 */
	unsigned int  month;    /* 1 - 12 */
	unsigned int  day;      /* 1 - 31 */
	unsigned int  hour;
	unsigned int  minute;
	unsigned int  sec;      /* Note: seconds are 2 second/per. ie 3 == 6 seconds */

	/* This code will work if yoiu have ANSI time functions. otherwise get
	   rid of it and look below where the time is wired to 3/28/8.
	   You may modify that code to work in your environment. */
	struct tm *timeptr;
	time_t timer;

	time(&timer);
	timeptr = localtime(&timer);

	hour    = timeptr->tm_hour;
	minute  = timeptr->tm_min;
	sec		= (timeptr->tm_sec/2);
	/* Date comes back relative to 1900 (eg 93). The pc wants it relative to
	    1980. so subtract 80 */
	year  = (timeptr->tm_year-80);
	month = (timeptr->tm_mon+1);
	day   = timeptr->tm_mday;

	pd->time = (unsigned short) ( (hour << 11) | (minute << 5) | sec);
	pd->date = (unsigned short) ( (year << 9) | (month << 5) | day);
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf(" SZ@NDS: pc_getsysdate %d.%d.%d : %d/%d/%d\n", hour, minute, sec, day, month, year);
	XDBG_Printf(" SZ@NDS: pc_getsysdate 0x%x: 0x%x\n", pd->time, pd->date);
#endif
	return (pd);

}


static DATESTR *get_user_defined_time(DATESTR *pd) 
{                                
	pd->time = (unsigned short) ( (sys_date_hour << 11) | (sys_date_minute << 5) | sys_date_sec);
	pd->date = (unsigned short) ( (sys_date_year << 9) | (sys_date_month << 5) | sys_date_day);

	return (pd);
}

/* get date and time from the host system */
DATESTR *pc_getsysdate(DATESTR *pd)                                 /*__fn__*/
{
	if (SYS_DATE_SYSTEM == sys_date_mode) {
		get_system_time(pd);
	} else {
		get_user_defined_time(pd) ; 
	}

	return (pd);
}

void sys_date_set_mode (SYS_DATE_MODE new_mode) 
{
	sys_date_mode = new_mode ; 
}
void sys_date_set_user_defined_time(int year, unsigned int month, unsigned int day, 
									unsigned int hour, unsigned int minute, unsigned int sec) 
{
	sys_date_year = year - 1980 ; 
	sys_date_month = month ; 
	sys_date_day = day ; 
	sys_date_hour = hour ; 
	sys_date_minute = minute; 
	sys_date_sec = sec ; 
}

#endif /* __KERNEL__ */
