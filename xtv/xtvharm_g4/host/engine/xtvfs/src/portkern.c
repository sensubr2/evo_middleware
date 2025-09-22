/*
// portkern.c
//
//   EBS - ERTFS
//
//   Copyright EBS Inc , 1993,1994,1995
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//    Module description:
//        This file contains subroutines that are kernel specific.
//        See also portkern.h
*/
#ifdef ANSI_TIME_FUNCTION
#include <time.h>
#endif

#include <string.h>
#include <pcdisk.h>

#include <tdate.h>

//#ifdef USE_PORT_LAYER
  #include "XtvPorting.h"
//#endif
#include "XtvFsUtil.h"

/* moved this to IBM's porting file p_vxwork.c;
   is used to declare taskIdSelf() which also
   implemented in p_vxwork.c
#ifdef RW_MULTI_THREAD
  #include <tasklib.h>
#endif
*/

#if (OS20)
#include <semaphor.h>
#include <interrup.h>
#include <ostime.h>

/*#include "Porting.h" */
#define IDE_INTR_LEVEL 1
#else
#define REUVEN_TIME_FUNCTION
#endif

static int	s_SemCount = 10;




/* Declare semaphores */

#if (defined(POLLOS))
/* POLLOS DOESN'T NEED SEMAPHORES */
#else 
void *fs_drivesem[NDRIVES];
void *fs_iosem[NDRIVES];
void *fs_critsem;
#endif

/* Declare signals */
void *ide_signal[2];

/* Resource initialization routine. This is a non-reentrant routine that is
   called by _pc_memory_init() which is in turn called by the check mem
   macros at the entry to the API calls.
   This routine creates the signals and semaphores required by the
   file system and starts a timer task running to control the floppy
   motor
*/

void init_user_table(void);

XTVFSSTATUS FsSemInit()
{
	XTVFSSTATUS ret = 0;
	int i = 0;
//    for (i = 0; i < NDRIVES; i++)
    {
        if ((ret = (XTVFSSTATUS)NDS_OS_CreateSemaphore(&fs_drivesem[i], 1)) != 0)
            return ret;
        if ((ret = (XTVFSSTATUS)NDS_OS_CreateSemaphore(&fs_iosem[i], 1)) != 0)
            return(FALSE);
    }
    /* Semaphores for exclusive access to the buffer pool and other
    // critical regions.. */
    if ((ret = (XTVFSSTATUS)NDS_OS_CreateSemaphore(&fs_critsem, 1)) != 0)
            return(ret);
	s_SemCount = 1;
    return(ret);
}

int ks_resource_init(void)   /*__fn__*/
{

    /* Initialize a user table */
    init_user_table();
    return(TRUE);
}

/* Claim and release semaphores. These are called by macros defied in
   portkern.h
*/

extern int XtvFsInitialised(void);

int IsDriveFree()
{
#if (defined(PLUS))
	STATUS stat;
	if(!XtvFsInitialised())
		return 0;
	stat = NU_Obtain_Semaphore(fs_drivesem, NU_NO_SUSPEND);
	if(stat == NU_SUCCESS){
		NU_Release_Semaphore(fs_drivesem);
		return 1;
	}
#endif /* plus */
	return 0;

}

void ks_claim_logdrive(int driveno)
{
    NDS_OS_RequestSemaphore(fs_drivesem[driveno]);
	if(s_SemCount != 1)
		XDBG_Printf("\n In: s_SemCount = %d != 1\n", s_SemCount);
	s_SemCount--;
}

void ks_release_logdrive(int driveno)
{
	if(s_SemCount != 0)
		XDBG_Printf("\n Out:s_SemCount = %d != 0\n", s_SemCount);
	s_SemCount++;

    NDS_OS_ReleaseSemaphore(fs_drivesem[driveno]);
}

void ks_claim_fscritical(void)
{
   NDS_OS_RequestSemaphore(fs_critsem);
}

void ks_release_fscritical(void)
{
   NDS_OS_ReleaseSemaphore(fs_critsem);
}

void ks_claim_drive_io(int driveno)
{
   NDS_OS_RequestSemaphore(fs_iosem[driveno]);
}

void ks_release_drive_io(int driveno)
{
      NDS_OS_ReleaseSemaphore(fs_iosem[driveno]);
}






/* Timer management functions 
 ********************************************************************
 ks_get_ticks() - get period since system startup

   Returns number of ticks since system startup
*/


SYSTEM_USER user_table[NUM_USERS];

void init_user_table(void)
{
    memset((PFBYTE)user_table, 0, sizeof(user_table));
}


PSYSTEM_USER get_system_user(void)
{
int i;
	unsigned long t = NDS_OS_Get_Task_Handle();
    for (i = 0; i < NUM_USERS; i++)
    {
        if (t == user_table[i].task_handle)
            return(&user_table[i]);
    }
    /* Didn't find one.. so assign one from between 1 and n */
    for (i = 1; i < NUM_USERS; i++)
    {
        if (!user_table[i].task_handle)
        {
return_it:
            memset((PFBYTE)&user_table[i], 0, sizeof(user_table[i]));
            user_table[i].task_handle = t;
            return(&user_table[i]);
        }
    }
    /* We are out of user structures so use element 0 */
    i = 0;
    goto return_it;
}


/* pc_free_all_users() - Run down the user list releasing drive resources
 *
 * This routine is called by RTFS when it closes a drive.
 * The routine must release the current directory object for that drive
 * for each user. If a user does not have a CWD for the drive it should
 * not call pc_freeobj.
 *
 * In the reference port we cycle through our array of user structures
 * to provide the enumeration. Other implementations are equally valid.
 */

void  pc_free_all_users(int driveno)                            /*__fn__*/
{
int i;
    for (i = 0; i < NUM_USERS; i++)
    {
        if (user_table[i].task_handle && user_table[i].lcwd[driveno])
        {
            pc_freeobj((DROBJ *)user_table[i].lcwd[driveno]);
            user_table[i].lcwd[driveno] = 0;
        }
    }
}


/* int set_errno() - set errno for the calling task
//
//    Saves errno for the calling task in array based on callers taskid.
//
//    Returns -1
*/
int set_errno(int error)    /*__fn__*/
{
    get_system_user()->rtfs_errno = error;
    return(-1);
}


/* ********************************************************************
// int get_errno() - get errno for the calling task
//
//    Returns errno for the calling task in array based on callers taskid.
*/
int get_errno(void)    /*__fn__*/
{
    return(get_system_user()->rtfs_errno);
}

/* Miscelaneous functions */

void pc_report_error(int error_number)          /*__fn__*/
{
    tm_printf_2("Error %d\n", error_number);
}


/*
*****************************************************************************
    PC_GETSYSDATE - Get the current system time and date (USER SUPPLIED)


Summary

    #include <pcdisk.h>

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
    #include <pcdisk.h>

    DATESTR crdate;

    Load the inode copy name,ext,attr,cluster, size,datetime
    pc_init_inode( pobj->finode, filename, fileext,
                    attr, cluster, 0L ,pc_getsysdate(&crdate) );

*****************************************************************************
*/


/* get date and time from the host system */
DATESTR *pc_getsysdate(DATESTR *pd)                                 /*__fn__*/
{


    word  year;     /* relative to 1980 */
    word  month;    /* 1 - 12 */
    word  day;      /* 1 - 31 */
    word  hour;
    word  minute;
    word  sec;      /* Note: seconds are 2 second/per. ie 3 == 6 seconds */

#ifdef ANSI_TIME_FUNCTION
 /* This code will work if yoiu have ANSI time functions. otherwise get
    rid of it and look below where the time is wired to 3/28/8.
    You may modify that code to work in your environment. */
    struct tm *timeptr;
    time_t timer;

    time(&timer);
    timeptr = localtime(&timer);

    hour    =   (word) timeptr->tm_hour;
    minute  =   (word) timeptr->tm_min;
    sec =   (word) (timeptr->tm_sec/2);
    /* Date comes back relative to 1900 (eg 93). The pc wants it relative to
        1980. so subtract 80 */
    year  = (word) (timeptr->tm_year-80);
    month = (word) (timeptr->tm_mon+1);
    day   = (word) timeptr->tm_mday;
#else
	/************************************************/
	/*  Oren Added current time support in 27.11.00 */
	/************************************************/
#ifdef REUVEN_TIME_FUNCTION
	{
		TDATE_TIME      CurTime;
		TDATE_GREGORIAN CurTimeG;

		TDATE_GetCurrent(&CurTime);
		TDATE_ToGregorian(CurTime,&CurTimeG);
		hour = CurTimeG.hours;
		minute = CurTimeG.mins;
		sec = CurTimeG.secs;
		year = CurTimeG.year-1980;
		month = CurTimeG.month;
		day = CurTimeG.day;
	}
/*
	XDBG_Printf("\n SZ@NDS: pc_getsysdate %d.%d.%d : %d/%d/%d", hour, minute, sec, day, month, year);
*/
#else
    /* This code is useless but very generic */
    /* Hardwire for now */
    /* 7:37:28 PM */
	hour = 19;

  minute = 37;

  sec = 14;

    /* 3-28-88 */
  year = 8;       /* relative to 1980 */


  month = 3;      /* 1 - 12 */


  day = 28;       /* 1 - 31 */
#endif

#endif
    pd->time = (word) ( (hour << 11) | (minute << 5) | sec);
    pd->date = (word) ( (year << 9) | (month << 5) | day);
/*
	XDBG_Printf("\n SZ@NDS: pc_getsysdate 0x%x: 0x%x", pd->time, pd->date);
*/
    return (pd);
}



