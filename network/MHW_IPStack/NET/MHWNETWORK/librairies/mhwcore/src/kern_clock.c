/*-
 * Copyright (c) 1982, 1986, 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 * (c) UNIX System Laboratories, Inc.
 * All or some portions of this file are derived from material licensed
 * to the University of California by American Telephone and Telegraph
 * Co. or Unix System Laboratories, Inc. and are reproduced herein with
 * the permission of UNIX System Laboratories, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)kern_clock.c	8.5 (Berkeley) 1/21/94
 * $FreeBSD: src/sys/kern/kern_clock.c,v 1.158 2003/04/29 13:36:02 kan Exp $
 */

#include <port/types.h>
#include <port/MhwNetTime.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/os_dep.h>
#include <port/internal.h>

#ifndef HZ
#define	HZ 1000 /* David */
#endif

int	 hz; /* clock frequency */
int	 tick;
long time_second;
int	ncallout;			/* maximum # of timer events */

int	ticks = 0;
unsigned int swi_softclock = -1;
unsigned int hard_clk;
unsigned int soft_clk;

void hardclock(void*/*  register struct clockframe *frame */);
void* hard_clock (void* args);
extern void* soft_clock (void* args);
/*  static  */void initclocks(void *dummy);
/*
 * Initialize clock frequencies and start both clocks running.
 */
/*  static */ 
void initclocks(void *dummy) {
  int error;
	hz = HZ;
/*  	TUNABLE_INT_FETCH("kern.hz", &hz); */
	tick = 1000000 / hz;
	ncallout = 16 + /*  maxproc + maxfiles */ 16;
/*  	TUNABLE_INT_FETCH("kern.ncallout", &ncallout); */

	error = kern_timeout_callwheel_alloc();
	if (!error)
	  kern_timeout_callwheel_init();
	else
	  return;

	time_second = MhwGetTimeOfDay(NET_NULL); /*0;*/ /* getTimeOfDay !! au lieu de zéro */

	swi_softclock = net_sem_create (0);
	softticks = ticks = MhwGetTimeOfDay (NET_NULL); /* clock init */
	hard_clk = net_thread_create ("hard_clock", NET_PRIO_LOW, hard_clock, NET_NULL);
	soft_clk = net_thread_create ("soft_clock", NET_PRIO_LOW, soft_clock, NET_NULL);
	if (hard_clk == 0 || soft_clk == 0) /* très peu probable */
	  MhwTraces(0, "\n>>>>>>>>>>>> initclocks failed <<<<<<<<<<<<<<\n");
}

static int stop_clock = 0;
/*
 * The real-time timer ;-)), interrupting hz times per second.
 */
#ifdef CPU_USE_CALCULATION
int cpu_use_log = 0;
#endif

void* hard_clock (void* args) {
  int need_softclock = 0;
  MhwTraces (1, "### >>> hard clock thread ID = 0x%x <<< ###\n", net_thread_id () );
  MhwNetSleep (3); /* let time to the system for initialization :-) */
  for (;(stop_clock == 0);) {
	do {
	  MhwNetUSleep (100000); /* wating for 100 msec */
	  ticks = MhwGetTimeOfDay (NET_NULL); /* time since stb boot time */
	} while (TAILQ_FIRST(&callwheel[ticks & callwheelmask]) == NET_NULL);

#ifdef CPU_USE_CALCULATION
	cpu_use_log++;
	if ((cpu_use_log % 50) == 0) {
	  MhwTraces(0, "[cpu use : <%d seconds>]\n", cpu_use_total / 100);
	}
#endif

	/**/
	CPU_USE_GET_TICKS();
	if (stop_clock != 0)
	  break;
	{
	  net_mutex_lock(callout_lock);
	  time_second = ticks / hz;
	  if (TAILQ_FIRST(&callwheel[ticks & callwheelmask]) != NET_NULL) {
		need_softclock = 1;
	  } else if (softticks + 1 == ticks)
		++softticks;
	  net_mutex_unlock(callout_lock);
	  
	  if (need_softclock && swi_softclock != -1) {
		net_sem_post (swi_softclock);
	  }
	}
	CPU_USE_ADD_TICKS();
	/**/
  }

  net_thread_exit (NET_NULL);
  return NET_NULL;
}

void* soft_clock (void* arg) {
  MhwTraces (1, "### >>> soft clock thread ID = 0x%x <<< ###\n", net_thread_id () );
  for (;(stop_clock == 0);) {
	CPU_USE_GET_TICKS();
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("CLK", 3, 0);
#endif
	if (swi_softclock != -1) net_sem_wait (swi_softclock);
	else break;
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("CLK", 3, 1);
#endif
	if (stop_clock == 0)
	  net_softclock(NET_NULL);
	CPU_USE_ADD_TICKS();
  }
  if (swi_softclock != -1) net_sem_post (swi_softclock);
  net_thread_exit (NET_NULL);
  return NET_NULL;
}

void kern_timeout_callwheel_stop (void);
void stop_net_clock (void);
void stop_net_clock () {
	net_mutex_lock(callout_lock);
	tick+=1000;
	stop_clock = 1;
	if (swi_softclock != -1) net_sem_post (swi_softclock);
	net_mutex_unlock(callout_lock);
	if (swi_softclock != -1) net_sem_wait (swi_softclock);

	MhwNetSleep (1); /*securité : laisser le temps à hardclock pour se terminer. 1 sec est largement suffisante*/

	/* destruction */

	if (swi_softclock != -1) net_sem_destroy (swi_softclock);
	swi_softclock = -1;
	kern_timeout_callwheel_stop ();
}

/*
 * Compute number of ticks in the specified amount of time.
 */
int net_tvtohz(struct net_timeval *tv) {
	register unsigned long outcome_ticks;
	register long sec, usec;

	/*
	 * If the number of usecs in the whole seconds part of the time
	 * difference fits in a long, then the total number of usecs will
	 * fit in an unsigned long.  Compute the total and convert it to
	 * ticks, rounding up and adding 1 to allow for the current tick
	 * to expire.  Rounding also depends on unsigned long arithmetic
	 * to avoid overflow.
	 *
	 * Otherwise, if the number of ticks in the whole seconds part of
	 * the time difference fits in a long, then convert the parts to
	 * ticks separately and add, using similar rounding methods and
	 * overflow avoidance.  This method would work in the previous
	 * case but it is slightly slower and assumes that hz is integral.
	 *
	 * Otherwise, round the time difference down to the maximum
	 * representable value.
	 *
	 * If ints have 32 bits, then the maximum value for any timeout in
	 * 10ms ticks is 248 days.
	 */
	sec = tv->tv_sec;
	usec = tv->tv_usec;
	if (usec < 0) {
		sec--;
		usec += 1000000;
	}
	if (sec < 0) {
#ifdef DIAGNOSTIC
/* au cas ou !! */ variable non définie; 
		if (usec > 0) {
			sec++;
			usec -= 1000000;
		}
		MhwTraces(1, "tvotohz: negative time difference %ld sec %ld usec\n", sec, usec);
#endif
		outcome_ticks = 1;
	} else if (sec <= NET_LONG_MAX / 1000000)
		outcome_ticks = (sec * 1000000 + (unsigned long)usec + (tick - 1)) / tick + 1;
	else if (sec <= NET_LONG_MAX / hz)
		outcome_ticks = sec * hz + ((unsigned long)usec + (tick - 1)) / tick + 1;
	else
		outcome_ticks = NET_LONG_MAX;
	if (outcome_ticks > NET_INT_MAX)
		outcome_ticks = NET_INT_MAX;
	return ((int)outcome_ticks);
}
