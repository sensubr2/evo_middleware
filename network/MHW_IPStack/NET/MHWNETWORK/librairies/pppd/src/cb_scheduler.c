/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : pppd
**
**  COMPOSANT    : cb_scheduler.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: cb_scheduler.c,v 1.9 2006/04/26 11:54:17 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:02) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <port/os_dep.h>
#include <util/util.h>

#include "pppd/pppd.h"

void calltimeout (void);
struct net_timeval *timeleft (struct net_timeval *);

struct	ppp_callout {
  struct net_timeval	c_time;		/* time at which to call routine */
  void		*c_arg;		/* argument to routine */
  void		(*c_func) (void *); /* routine */
  struct		ppp_callout *c_next;
};

static struct ppp_callout *pppcallout = NET_NULL;	/* Callout list */
static struct net_timespec timenow;		/* Current time */

/*
 * ppp_timeout - Schedule a timeout.
 *
 * Note that this timeout takes the number of seconds, NOT hz (as in
 * the kernel).
 */
void ppp_timeout(void (*func) (void *), void *arg, int time) {
  struct ppp_callout *newp, *p, **pp;
  int unit = 0; /* temporaire !!!!!*/

  MAINDEBUG((NET_LOG_DEBUG, "\nTimeout %lx:%lx in %d seconds.", (long) func, (long) arg, time));
  
  /*
   * Allocate timeout.
   */
  if ((newp = (struct ppp_callout *) NetMalloc(sizeof(struct ppp_callout), 0)) == NET_NULL) {
	MhwTraces (NET_LOG_ERR, "\nOut of memory in ppp_timeout()!");
	cleanup(unit);
  }
  newp->c_arg = arg;
  newp->c_func = func;
  MhwGetTimeOfDay(&timenow);
  newp->c_time.tv_sec = timenow.tv_sec + time;
  newp->c_time.tv_usec = timenow.tv_nsec / 1000;
  
  /*
   * Find correct place and link it in.
   */
  for (pp = &pppcallout; ((p = *pp) != NET_NULL); pp = &p->c_next)
	if (newp->c_time.tv_sec < p->c_time.tv_sec
	    || (newp->c_time.tv_sec == p->c_time.tv_sec
			&& newp->c_time.tv_usec < p->c_time.tv_sec))
	  break;
  newp->c_next = p;
  *pp = newp;
}

/*
 * ppp_untimeout - Unschedule a timeout.
 */
void ppp_untimeout(void (*func) (void *), void *arg) {
  struct ppp_callout **copp, *freep;
  int unit = 0;

  MAINDEBUG((NET_LOG_DEBUG, "\nUntimeout %lx:%lx.", (long) func, (long) arg));
  
  /*
   * Find first matching timeout and remove it from the list.
   */
  for (copp = &pppcallout; ((freep = *copp) != NET_NULL); copp = &freep->c_next)
	if (freep->c_func == func && freep->c_arg == arg) {
	  *copp = freep->c_next;
#ifdef NET_DEBUG
	  net_memset((char *)freep, 0,  sizeof (struct ppp_callout));
#endif
	  (void) NetFree((char *) freep);
	  freep = NET_NULL;
	  break;
	}
}

/*
 * calltimeout - Call any timeout routines which are now due.
 */
void calltimeout() {
  struct ppp_callout *p;
  int unit = 0;

  while (pppcallout != NET_NULL) {
	p = pppcallout;

	if (MhwGetTimeOfDay(&timenow) < 0) {
	  MhwTraces(NET_LOG_ERR, "Failed to get time of day");
	  cleanup(unit);
	}

	MAINDEBUG((NET_LOG_ERR, "pppd.calltimeout :\ncallout infos = %8d sec %8d usec \nnow infos     = %8d sec %8d usec\n",
			   p->c_time.tv_sec, p->c_time.tv_usec, timenow.tv_sec, (timenow.tv_nsec / 1000)));
	if (!(p->c_time.tv_sec < timenow.tv_sec
	      || (p->c_time.tv_sec == timenow.tv_sec
			  && p->c_time.tv_usec <= (timenow.tv_nsec / 1000))))
	  break;		/* no, it's not time yet */

	pppcallout = p->c_next;
	(*p->c_func)(p->c_arg);

#ifdef NET_DEBUG
	  net_memset((char *)p, 0,  sizeof (struct ppp_callout));
#endif
	  NetFree((char *) p);
	  p = NET_NULL;
  }
}


/*
 * timeleft - return the length of time until the next timeout is due.
 */
struct net_timeval * timeleft(struct net_timeval *tvp) {
  if (pppcallout == NET_NULL)
	return NET_NULL;

  MhwGetTimeOfDay(&timenow);

  if (pppcallout->c_time.tv_sec >= timenow.tv_sec)
	tvp->tv_sec = pppcallout->c_time.tv_sec   - timenow.tv_sec;
  else {
	tvp->tv_sec = tvp->tv_usec = 0;
	return tvp;
  }
  if (pppcallout->c_time.tv_usec >= (timenow.tv_nsec / 1000))
	tvp->tv_usec = pppcallout->c_time.tv_usec - (timenow.tv_nsec / 1000);
  else {
	tvp->tv_usec = 1000000 - ((timenow.tv_nsec/1000) - pppcallout->c_time.tv_usec);
	tvp->tv_sec -= 1;
  }

  return tvp;
}

