/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : MhwNetTime.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwNetTime.h,v 1.6 2006/02/21 11:37:52 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 28 Novembre 2005 (16:26) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifndef _MHW_NET_TIME_H_
#define _MHW_NET_TIME_H_

#include <port/os_dep.h>

/*  struct net_timeval { */
/*  	long	tv_sec; */		/* seconds */
/*  	long	tv_usec;	 *//* and microseconds */
/*  }; */

/*  struct net_timespec { */
/*  	long	tv_sec; */		/* seconds */
/*  	long	tv_nsec;	 *//* nanoseconds */
/*  }; */

extern int hz;                       /* system clock's frequency */
extern int ticks;
extern int tick;                     /* usec per tick (1000000 / hz) */
extern long  time_second;


#include <mhwsys/callout.h> /*  struct callout_handle; */
/*  struct callout_handle timeout (net_timeout_t *ftn, void *arg, int to_ticks); */
/*  void untimeout (net_timeout_t *ftn, void *arg, struct callout_handle handle); */
/*
 * timeout --
 *	Execute a function after a specified length of time.
 *
 * untimeout --
 *	Cancel previous timeout function call.
 */
struct callout_handle  net_timeout(net_timeout_t *fcnt, void *args, int to_ticks);
void                  net_untimeout(net_timeout_t *fcnt, void *args, struct callout_handle  id);
void                  net_softclock(void *dummy);
int                   net_tvtohz (struct net_timeval *);

/* Gestion des synchronisations avec timeout */
/* ---------------------------------------- */

/*
 * WaitEvent :
 * Suspends the current thread until a SendEvent or SendOneEvent are
 * performed on the specified identifier.
 * The thread will then be made runnable with the specified priority.
 * Sleeps at most timo/hz seconds (0 means no timeout).
 * Returns 0 if awakened, NET_EWOULDBLOCK if the timeout expires.
 */
int WaitEvent(void *ident, int priority, const char *wmesg, int timo);

/*
 * Make all Threads sleeping on the specified identifier runnable.
 * In the current version only one thread is made runnable.
 */
void SendEvent(void *ident);

/*
 * Make a thread sleeping on the specified identifier runnable.
 */
void SendOneEvent (register void *ident);

#endif /* _MHW_NET_TIME_H_ */
