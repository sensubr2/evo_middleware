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
**  COMPOSANT    : MhwNetSync.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwNetSync.c,v 1.16 2006/10/19 07:25:54 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 19 Octobre 2006 (09:23) 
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
#include <port/rt_api.h>
#include <mhwsys/select.h>
#include <port/internal.h>

void to_sendevent (void * args); /* CB called if the timeout expires */

/* #define SPL_DEBUG_ 1 */

/*
 * synchronisation avec timeout
 * ----------------------------
 */
struct to_sync {
  int to_true;
  int sem;
  struct callout_handle  co;
};
/*
 * gestion des timeout
 * -------------------
 */
void to_sendevent (void * args) {
  struct to_sync *param = (struct to_sync*)args;
  param->to_true = 1; /* timeout has occurred */
  SendEvent ((void*)param->sem);
}

/*
 * Make all Threads sleeping on the specified identifier runnable.
 * In the current version only one thread is made runnable.
 */
void SendEvent (register void *ident) {
  if (ident == NET_NULL || ident == (void*)0xFFFFFFFF) {
	MhwTraces (0, "### SendEvent : Bad synchronisation tool address <sem:0x%x>\n", (int)ident);
	return;
  }
  net_sem_post ((unsigned int)ident);
}

/*
 * Make a thread sleeping on the specified identifier runnable.
 */
void SendOneEvent (register void *ident) {
  if (ident == NET_NULL || ident == (void*)0xFFFFFFFF) {
	MhwTraces (0, "### SendOneEvent : Bad synchronisation tool address <sem:0x%x>\n", (int)ident);
	return;
  }
  net_sem_post ((unsigned int)ident);
}

/**
 * net layer lock
 */
static unsigned long spl_lock_owner = -1; /* thread ID */
static int           spl_lock_ref   = -1; /* ref count */
static unsigned int  spl_lock       = -1; /* mutex */

/*
 * WaitEvent :
 * Suspends the current thread until a SendEvent or SendOneEvent are
 * performed on the specified identifier.
 * The thread will then be made runnable with the specified priority.
 * Sleeps at most timo/hz seconds (0 means no timeout).
 * Returns 0 if awakened, NET_EWOULDBLOCK if the timeout expires.
 * timo is a multiple of 1/HZ sec. timo/hz seconds (0 means no timeout).
 */
int WaitEvent (void *ident, int priority, const char *wmesg, int timo) {
  struct to_sync args;
  unsigned int sem = (unsigned int)ident;
  unsigned long thread_id =  net_thread_id ();
  int initial_ref = 0, error = 0;

  if (ident == NET_NULL || ident == (void*)0xFFFFFFFF) {
	MhwTraces (0, "### WaitEvent : Bad synchronisation tool address <sem:0x%x>\n", (int)ident);
	return NET_EFAULT;
  }
  if (thread_id == spl_lock_owner) {
	initial_ref = spl_lock_ref;
	spl_lock_ref = 1;
	mhw_net_unlock ();
  }

  args.to_true = 0;
  args.sem = sem;

#ifdef SPL_DEBUG_PRINT
  MhwTraces (1, "\n\t>> WaitEvent [%x]\n", (int)ident);
#endif
  if (timo != 0)
	 args.co = net_timeout (to_sendevent, (void*)&args, timo /* * hz */); /* programmation du timeout */

  error = net_sem_wait (sem);
  if (error != 0)
		MhwTraces (1, "\n ### WaitEvent.net_sem_wait FAILED <%d> ###\n", error);
  if (initial_ref > 0) {
	mhw_net_lock ();
	spl_lock_ref = initial_ref;
  }

  if (args.to_true == 1)
	return NET_ETIMEDOUT; /* cas du timeout */
  else {
	if (timo != 0)
	  net_untimeout (to_sendevent, (void*)&args, args.co); /* annulation du timeout */
  }
  return 0;
}

/**
 * net layer lock
 */
int mhw_net_lock_init () {
  spl_lock_owner = 0;
  spl_lock_ref = 0;
  if (spl_lock != -1 && spl_lock != NET_NULL) { /* on peut le garder mais c'est preferable de tourner la page 
											 et d'en utiliser un new mutex */
		net_mutex_destroy_0 (spl_lock);
  }
  spl_lock = net_mutex_create_0 ();
  return spl_lock;
}

int mhw_net_lock () {
  unsigned long thread_id =  net_thread_id ();
  int error = 0;

#ifdef SPL_DEBUG_
	if (thread_id == 0) {
#ifdef SPL_DEBUG_PRINT
	  MhwTraces (1, "\n FATAL ERROR : nul thread_id\n");
#endif
	  for (;;);
	}
#endif

#ifdef SPL_DEBUG_PRINT
	  MhwTraces (1, "\n<lock request : 0x%08x>\n", thread_id);
#endif
  if (spl_lock_owner != thread_id) { /* the current thread is not the owner*/
	error = net_mutex_lock_0 (spl_lock);
#ifdef SPL_DEBUG_
	if (spl_lock_owner != 0) {
#ifdef SPL_DEBUG_PRINT
	  MhwTraces (1, "\n FATAL ERROR <mutex lock owner (!=0): %8x>\n", spl_lock_owner);
#endif
	  for (;;);
	}
#endif
	spl_lock_owner = thread_id;
  }
#ifdef SPL_DEBUG_
	if (spl_lock_owner != thread_id) {
#ifdef SPL_DEBUG_PRINT
	  MhwTraces (1, "\n FATAL ERROR <mutex lock (!=id): %d>\n", spl_lock_owner);
#endif
	  for (;;);
	}
#endif
	++spl_lock_ref;
#ifdef SPL_DEBUG_PRINT
	  MhwTraces (1, "\n<lock owner : 0x%08x>\n", thread_id);
#endif
	return error;
}

int mhw_net_unlock () {
  int error = 0;

#ifdef SPL_DEBUG_
  unsigned long thread_id =  net_thread_id ();
  if ((spl_lock_owner == 0) || (spl_lock_owner != thread_id) || (spl_lock_ref <= 0)) {
#ifdef SPL_DEBUG_PRINT
	MhwTraces (1, "\n FATAL ERROR <mutex unlock : %d>\n", spl_lock_owner);
#endif
	for (;;);
  }
#endif

  if (--spl_lock_ref == 0) {
	spl_lock_owner = 0;
	error = net_mutex_unlock_0 (spl_lock);
#ifdef SPL_DEBUG_PRINT
	MhwTraces (1, "\n<unlock done : 0x%08x>\n", net_thread_id ());
#endif

  }
  return error;
}







