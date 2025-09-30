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
**  IDENTIFIER	 : $Id: rt_api_condvar.c,v 1.3 2006/02/21 11:38:12 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 28 Novembre 2005 (16:25) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/rt_api.h>
#include <port/os_dep.h>

static void cv_wakeup (unsigned int sem);
static int  cv_sleep  (unsigned int sem, int timo /* ticks number */);

/**
 * condition variable
 */
unsigned int net_cond_init() {
  return net_sem_create (0);
}

int net_cond_signal (unsigned int cond) {
  cv_wakeup(cond);
  return 0;
}

int net_cond_broadcast(unsigned int cond) {
  /* not implemented */
  (void)cond;
  return 0;
}

int net_cond_wait(unsigned int cond, unsigned int mutex) {
  net_mutex_unlock_0 (mutex);
  cv_sleep (cond, 0); /* no timeout */
  net_mutex_lock_0 (mutex);

  return 0;
}

int net_cond_timedwait(unsigned int cond, unsigned int mutex, const struct net_timespec *abstime) {
  int error;
  int ticks_count;
  struct net_timespec to;

  to.tv_sec  = abstime->tv_sec;
  to.tv_nsec = abstime->tv_nsec;
  while (to.tv_nsec > 1000000000L) {
	to.tv_sec++;
	to.tv_nsec -= 1000000000L;
  }

  /* timespec to ticks */
  /* precision = (1000000000 / hz) nsec */
  ticks_count = (to.tv_sec * hz) + (to.tv_nsec / (1000000000 / hz));

  net_mutex_unlock_0 (mutex);
  error = cv_sleep (cond, ticks_count);
  net_mutex_lock_0 (mutex);

#define	MHWNETWORK_ETIMEDOUT	(-60)
#define	MHWNETWORK_EINTR	(-4)

#if	(defined(EINTR) && defined(ETIMEDOUT))
	 return (error == ETIMEDOUT ? MHWNETWORK_ETIMEDOUT
			 	    : (error == EINTR ? MHWNETWORK_EINTR
					    	      : error));
#else
#if	(defined(ETIMEDOUT))
	 return (error == ETIMEDOUT ? MHWNETWORK_ETIMEDOUT : error);
#else
#if	(defined(EINTR))
	 return (error == EINTR ? MHWNETWORK_EINTR : error);
#endif
#endif
#endif
}

int net_cond_destroy(unsigned int cond) {
  net_sem_destroy(cond);
  return 0;
}

/* ------------------------------------------------------------------------------------------ */
/*                                      timeout management                                    */
/* ------------------------------------------------------------------------------------------ */

static void timeout_cb (void * args); /* CB called if the timeout expires */

/*
 * synchronisation avec timeout
 * ----------------------------
 */
struct to_cb_args { /* timeout callback args*/
  int to_true;
  int sem;
};

/*
 * cb pour la gestion du timeout
 * -----------------------------
 */
void timeout_cb (register void * args) {
  struct to_cb_args *param = (struct to_cb_args*)args;
  unsigned int sem = (unsigned int)param->sem;
  param->to_true = 1; /* timeout has occurred */
  if (sem) net_sem_post (sem); /* make thread sleeping on this semaphore runnable */
}

/*
 * Make Thread sleeping on the specified identifier runnable.
 * In the current version only one thread is made runnable.
 */
void cv_wakeup (register unsigned int sem) {
  if (sem) net_sem_post (sem);
}

/*
 * Suspends the current thread until a SendEvent is performed on the specified identifier.
 * The thread will then be made runnable.
 * Sleeps at most timo seconds (0 means no timeout).
 * Returns 0 if awakened, NET_EWOULDBLOCK if the timeout expires.
 */
int cv_sleep (register unsigned int sem, int timo /* ticks number */) {
  struct to_cb_args args;
  struct callout_handle coh;
  if (timo != 0) {
	args.to_true = 0;
	args.sem     = sem;
  	coh = net_timeout (timeout_cb, (void*)&args, timo * hz); /* programmation du timeout */
  }

  net_sem_wait (sem);

  if (args.to_true == 1)
	return NET_EWOULDBLOCK; /* cas du timeout */
  else
  	net_untimeout (timeout_cb, (void*)&args, coh); /* programmation du timeout */
  return 0;
}


