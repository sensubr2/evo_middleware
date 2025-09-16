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
  File: XtvfsProc.c
  Author: Semion Zak
  Date: June 2014
  Description: Implementation of /proc/xtvfs
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifndef __KERNEL__
#include <limits.h>
#include <stdio.h>
#include <string.h>
#ifdef FUSION 
#include <unistd.h>
#endif
#else
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/jiffies.h>
#include <linux/fs.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs_version.h"
#include "xtvfs.h"
#include "xtvfsdeltask.h"
#include "XtvfsProc.h"
#include "XtvfsProcInternal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define BDEV_SYNC_PERIOD_DEF_VALUE 0
#define BUILD_DATE __DATE__" " __TIME__
#define MAX_XTVFS_FLUSH_PERIOD					5000	/* mSec */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static unsigned long s_BdevSyncPeriod = BDEV_SYNC_PERIOD_DEF_VALUE;
/* Deletion task minimum sleep time between deletions (if there are a lot of messages are waiting in the queue) */
static unsigned long del_task_sleep_time_between_del = DEL_TASK_SLEEP_TIME_BETWEEN_DEL;  /* mSec */

static int sDisableBhCache = 0; /*  by default , linux bh cache is enabled (=0).
								    if not 0 disable bh cache (for tests only).
								    sDisableBhCache is updated via ProcSetDisableBhCache() */

static int s_DoIOLog = 0;
static unsigned long s_MaxXtvfsFlushPeriod = MAX_XTVFS_FLUSH_PERIOD; 	
/* statistics of time intervals between calls to XTVFS_Flush(-1) */
static unsigned long s_MaxFlushInterval = 0, s_AverageFlushInterval = 0, 
					s_StartTime = 0, s_FlushCount, s_FlushIntervalsSum = 0;
/*****************************************************************************\
  \ Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
int DoPrintIO(int doIOLog)
/*!<
  \Description: Enable / disable IO logging, get current logging state 
  \Parameters:
	  \- doIOLog : 
	  -1 - return current state
	  0 - disable IO logging
	  1 - enable IO logging
  \Returns: current logging state
\*---------------------------------------------------------------------------*/
{
	if(doIOLog >= 0){
		s_DoIOLog = doIOLog;
	}
	return s_DoIOLog;
}

int ProcGetDisableBhCache()
{
	return sDisableBhCache;
}

unsigned long DelTaskGetSleepTimeBetweenDel (void)
{
	return del_task_sleep_time_between_del;
}
								    
unsigned long BdevSyncPeriodGet()
{
	return s_BdevSyncPeriod;
}

unsigned long GetMaxFlushPeriod(void)
{
	return s_MaxXtvfsFlushPeriod;
}

/*---------------------------------------------------------------------------*/
void DelTaskSetSleepTimeBetweenDel (unsigned long new_sleep_time)
{
	del_task_sleep_time_between_del = new_sleep_time;
	return;
}


void SetXtvfsFlushInterval(unsigned long interval) 
{
	if(s_StartTime == 0){
		s_StartTime = XtvCurrentTime();
	}
	if(interval > s_MaxFlushInterval){
		s_MaxFlushInterval = interval;
	}
	if(s_FlushIntervalsSum < ULONG_MAX - interval){
		s_FlushIntervalsSum += interval;
		s_FlushCount += 1;
		s_AverageFlushInterval = s_FlushIntervalsSum/s_FlushCount; 
	}
}

#ifdef XTVFS_PROC_FEATURE 
#ifdef FUSION 
 int GetSyncBdevRate(void)
 {
	 /* s_BdevSyncPeriod is same scale as jiffies, meaning value of HZ => 1 second
	 return value should be scaled to 1/10 of a second. Meaning HZ => 10 */

#ifdef __KERNEL__
	 return s_BdevSyncPeriod * 10 / HZ;
#else
	 return s_BdevSyncPeriod * 10 /(sysconf(_SC_CLK_TCK));
#endif
 }
#endif  

/*---------------------------------------------------------------------------*/
/*	**** for tests only ****
   if sDisableBhCache = 0 - enable bh cache, else disable it.
   by default, linux bh cache is enabled.	  
*/
void ProcSetDisableBhCache(int disable_bh)
{
	sDisableBhCache = disable_bh;
}

void SetMaxFlushPeriod(unsigned long period)
{
	s_MaxXtvfsFlushPeriod = period;
}

/* reset parameters independent on written content */
int xtvfs_proc_average_xtvfs_flush_period_write(VFS_FILE * pfile, 
								const char * buf,  size_t count,long long * offset)
{
	s_StartTime = s_MaxFlushInterval = s_FlushCount = 0;
	return count;
}


/*---------------------------------------------------------------------------*/
/*	Generate output string in buffer (out parameter) for use in xtvfs_proc_read			  */
/*---------------------------------------------------------------------------*/

 int VersionGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "XTVFS_VERSION =%s, uild date:time=%s\n", XTVFS_VERSION, BUILD_DATE);
}

 int IO_logGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "log %s\n", DoPrintIO(-1) ? "enabled" : "disabled");
}

 int DiskFlushTimeGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "bdev_sync rate=%d/10 per second\n", GetSyncBdevRate());
}

 int AccelDelTaskGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "DelTaskGetSleepTimeBetweenDel=%lu msec\n", DelTaskGetSleepTimeBetweenDel());
}

 int InodeFindFileGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "%d %d\n",
#ifdef __KERNEL__	/* meaningfull only in fusion */
			getInodeFindFileHandle(),getInodeFindFileRate()
#else
			0, 0
#endif
			);
}
int DisableBhCacheGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "%d\n", ProcGetDisableBhCache());
}

int MaxFlushPeriodGenerate(char	buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "%lu\n", GetMaxFlushPeriod());
}

int FlushIntervalGenerate(char buffer[PROC_BUFFER_SIZE])
{
	return sprintf(buffer, "%lu, %lu, %lu \n", s_MaxFlushInterval, s_AverageFlushInterval, s_FlushCount);
}
	

#ifdef FUSION 
 void SetSyncBdevRate(int val)
 {
	 /* input value is scaled to 1/10 of a second. Meaning value of 10 => 1 second
	 s_BdevSyncPeriod is same scale as jiffies, meaning value of HZ => 1 second
	 HZ in kernel = sysconf(_SC_CLK_TCK) in user space
	  */
#ifdef __KERNEL__
	 s_BdevSyncPeriod = val * HZ / 10;
#else
	 s_BdevSyncPeriod = val * (sysconf(_SC_CLK_TCK)) / 10;
#endif
}
#endif /*FUSION */
#endif /*def XTVFS_PROC_FEATURE */
