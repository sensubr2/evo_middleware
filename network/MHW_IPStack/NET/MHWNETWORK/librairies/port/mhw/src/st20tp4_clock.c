/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: st20tp4_clock.c,v 1.2 2006/05/03 12:15:31 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 12 Avril 2006 (11:24) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifdef	ST20TP4
#define	_MHOK_OS20_WORKAROUND_
#ifdef	_MHOK_OS20_WORKAROUND_
/*
 * The following functions are an attempt at working around the fact that
 * functions based on the timespec structure have only a precision rounded
 * at the closest second with the OS20 implementation of MHOK
 */
/******************************************************************************
 *                                                                            *
 * STPT Test Suite (stptts)
 *                                                                            *
 * The STMicroelectronics POSIX Threads (STPT) provides a subset of the POSIX
 * API [P] with specific focus on the  POSIX Thread area.                     *
 *                                                                            *
 *                                                                            *
 ******************************************************************************/

#include <time.h>
#include <task.h>
#include <ostime.h>
#include <stdio.h>
#include <limits.h>

#include <stpt.h>

/*
 * Number of ticks in a high priority process second
 */
#define HI_P_ONE_SECOND (1000000)

/*
 * Misc macros for time
 */
#define _STPT_NANOSECONDS_IN_A_MICROSECOND ((long)1000)
#define _STPT_NANOSECONDS_IN_A_SECOND      ((long)1000000000L)
#define _STPT_MICROSECONDS_IN_A_SECOND     ((long)1000000)

static	struct	timespec	lOrigTimespec = { 0L, 0L };
static	unsigned long		lOrigTime;

/*
 * The following value has been taken out of the posix/src/_os.h file
 * provided by ST
 */
#define _STPT_OS20_DEFAULT_TICKS_PER_SEC (15625UL)
#define	_STPT_NANOSECOND_IN_A_OS20_TICK\
	(_STPT_NANOSECONDS_IN_A_SECOND / _STPT_OS20_DEFAULT_TICKS_PER_SEC)

/*
 * The following implementation simply fetches the hardware clock
 * when required and computes the corresponding sec/nsec value
 * according to the tick value of this hw clock. Wrapping of the
 * hw clock should not be a problem as long as we call the rtcTime()
 * function at least once every 76H21 hours (we are using unsigned long
 * variables => the difference between 2 unsigned long variables will
 * still be positive)
 */
static int rtcTime(struct timespec *ts)
{
	unsigned long	deltaTime;

	if (NET_NULL == ts)
	{
		return (-1);
	}

	*ts = lOrigTimespec;
	deltaTime = time_now() - lOrigTime;	/* in ticks */

	ts->tv_sec +=  (deltaTime / _STPT_OS20_DEFAULT_TICKS_PER_SEC);
	ts->tv_nsec += (deltaTime % _STPT_OS20_DEFAULT_TICKS_PER_SEC) * _STPT_NANOSECOND_IN_A_OS20_TICK;

	while (ts->tv_nsec >= _STPT_NANOSECONDS_IN_A_SECOND)
	{
		ts->tv_sec++;
		ts->tv_nsec -= _STPT_NANOSECONDS_IN_A_SECOND;
	}

	return 0;
}

static int rtcSetTime(const struct timespec *ts)
{
	if (NET_NULL == ts)
	{
		return (-1);
	}

	lOrigTimespec = *ts;

	lOrigTime = time_now(); /* in us */

	return 0;
}

static int rtcResolution(struct timespec *ts)
{
	ts->tv_nsec = _POSIX_CLOCKRES_MIN % _STPT_NANOSECONDS_IN_A_SECOND;
	ts->tv_sec = _POSIX_CLOCKRES_MIN / _STPT_NANOSECONDS_IN_A_SECOND;

	return 0;
}

static void rtcDeinit(void)
{}

static int rtcInit(void *unused)
{
	lOrigTime = time_now();	/* in us */

	printf("NDS rtcInit called\n");

	return (0);
}

static stpt_rtcPlugin_t st20RTCPlugin = {
	rtcTime,
	rtcSetTime,
	rtcResolution,
	rtcInit,
	rtcDeinit,
};

stpt_rtcPlugin_t *stpt_rtcST20Plugin(void)
{
	return (&st20RTCPlugin);
}
#endif		/* _MHOK_OS20_WORKAROUND_ */
#endif		/* ST20TP4 */
