/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : linux
**
**  COMPOSANT    : rt_api.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: rt_api.c,v 1.12 2006/05/03 12:17:53 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 25 Avril 2006 (17:58) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h>
#include <port/os_dep.h>
#include <port/rt_api.h>

#define _GNU_SOURCE

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <semaphore.h>
#include <sys/time.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>

/* il faut partager cet appel, c'est proteger par un mutex */
void MhwTraces (int, const char* format, ...);
#define DISPLAY MhwTraces
/**
 * M U T E X
 * ---------
 */

typedef struct net_mutex {
  pthread_mutex_t mutex;
  unsigned int thread_id;
  int ref_count;
} net_mutex;

/* if creation is OK this call returns mutex ID (an int) otherwise -1 */
unsigned int net_mutex_create () {
  struct net_mutex *mtx = (struct net_mutex *) do_malloc (sizeof (net_mutex));
  if (mtx == 0) {
	DISPLAY (1, "\nnet_mutex_create : memory allocation failled\n");
	return 0;
  }
  mtx->thread_id = 0;
  mtx->ref_count = 0;
  pthread_mutex_init (&mtx->mutex, 0 /* fast mutex */);
#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : %8x] - [mutex init : %8x]\n", net_thread_id (), (unsigned int)&mtx->mutex);
#endif
  return (unsigned int)mtx;
}

int net_mutex_lock (unsigned int mutexID) {
  struct net_mutex *mtx = (struct net_mutex *)mutexID;
  int thread_id =  net_thread_id ();
  int error = 0;

  if (mtx->thread_id != thread_id) {/* the current thread is not the owner*/
	error = pthread_mutex_lock (&mtx->mutex);
#ifdef RT_DEBUG
	if (mtx->thread_id != 0) {
	  DISPLAY (1, "\n FATAL ERROR <mutex lock (!=0): %8x>\n", mutexID);
	  for (;;);
	}
#endif
	mtx->thread_id = thread_id;
  }
#ifdef RT_DEBUG
	if (mtx->thread_id != thread_id) {
	  DISPLAY (1, "\n FATAL ERROR <mutex lock (!=id): %8x>\n", mutexID);
	  for (;;);
	}
#endif
	++mtx->ref_count;
	return error;
}

int net_mutex_unlock (unsigned int mutexID) {
  struct net_mutex * mtx = (struct net_mutex*)mutexID;
  int error = 0;

#ifdef RT_DEBUG
  int thread_id =  net_thread_id ();
  if ((mtx->thread_id == 0) || (mtx->thread_id != thread_id) || (mtx->ref_count < 0)) {
	DISPLAY (1, "\n FATAL ERROR <mutex unlock : %8x>\n", mutexID);
	for (;;);
  }
#endif
  if (--mtx->ref_count == 0) {
	mtx->thread_id = 0;
#ifdef RT_DEBUG
#endif
	error = pthread_mutex_unlock (&mtx->mutex);
  }
  return error;
}

int net_mutex_destroy (unsigned int mutexID) {
   struct net_mutex* mtx = (struct net_mutex *)mutexID;
#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : %8x] - [mutex destroy : %8x]\n", net_thread_id (), (unsigned int)mutexID);
  if ((mtx->thread_id != 0) || (mtx->ref_count != 0)) {
	DISPLAY (1, "\n FATAL ERROR <mutex destroy : %8x>\n", mutexID);
	for (;;);
  }
#endif
  pthread_mutex_destroy (&mtx->mutex);
  do_free (mtx);
  return 0;
}

/**
 * S E M A P H O R E
 * -----------------
 */
/* return semaphore ID */
unsigned int net_sem_create (unsigned int value) {
  sem_t *sem = (sem_t*)do_malloc (sizeof (sem_t));
  if (sem == 0) {
	DISPLAY (1, "\nnet_sem_create : memory allocation failled\n");
	return (unsigned int)-1;
  }
  sem_init (sem, 0, value);
#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : %8x] - [sem create : %8x (value=%d)]\n", net_thread_id (), (unsigned int)sem, value);
#endif
  return (unsigned int)sem;
}


int net_sem_wait(unsigned int semID) {
  sem_t *sem = (sem_t*)semID;
  int error;
#ifdef RT_DEBUG
/*      DISPLAY (1, "\n[thread : %8x] - [sem wait avant : %8x]\n", net_thread_id (), (unsigned int)semID); */
#endif
  error = sem_wait (sem);
#ifdef RT_DEBUG
/*      DISPLAY (1, "\n[thread : %8x] - [sem wait après : %8x]\n", net_thread_id (), (unsigned int)semID); */
#endif
  return error;
}

int net_sem_post(unsigned int semID) {
  sem_t *sem = (sem_t*)semID;
  int error;

#ifdef RT_DEBUG
/*    DISPLAY (1, "\n[thread : %8x] - [sem post avant : %8x]\n", net_thread_id (), (unsigned int)semID); */
#endif
  error = sem_post (sem);
#ifdef RT_DEBUG
/*    DISPLAY (1, "\n[thread : %8x] - [sem post après : %8x]\n", net_thread_id (), (unsigned int)semID); */
#endif
  return error;
}

int net_sem_getvalue(unsigned int semID) {
  sem_t *sem = (sem_t*)semID;
  int val = 0, error;
  error = sem_getvalue (sem, &val);
  return (error == 0) ? val : -1;
}

void net_sem_destroy(unsigned int semID) {
  sem_t *sem = (sem_t*)semID;
  int error = 0;
#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : %8x] - [sem destroy : %8x]\n", net_thread_id (), (unsigned int)semID);
#endif
  error = sem_destroy (sem);
  do_free (sem);
}
/**
 * condition variable
 */
unsigned int net_cond_init() {
  pthread_cond_t *pcond = (pthread_cond_t *) do_malloc (sizeof (pthread_cond_t));
  if (pcond == NULL) {
	DISPLAY (1, "\n net_cond_init : allocation error (lack of memory)");
	return 0; /* error case */
  }

#ifdef DBG_SELECT
  DISPLAY (1, "net_cond_int : [%d]\n", (unsigned int)pcond);
#endif
  pthread_cond_init(pcond, NULL);
  return (unsigned int)pcond;
}

int net_cond_signal (unsigned int cond) {
  pthread_cond_t *pcond = (pthread_cond_t *)cond;
  int error;
#ifdef DBG_SELECT
	DISPLAY (1, "av> net_cond_signal : [%d]\n", cond);
#endif
	error = pthread_cond_signal (pcond);
#ifdef DBG_SELECT
	DISPLAY (1, "ap> net_cond_signal : [%d]\n", cond);
#endif
  return 0;
}

int net_cond_broadcast(unsigned int cond) {
  pthread_cond_t *pcond = (pthread_cond_t *)cond;
  int error;

#ifdef DBG_SELECT
	DISPLAY (1, "av> net_cond_broadcast : [%d]\n", cond);
#endif

  error = pthread_cond_broadcast(pcond);

#ifdef DBG_SELECT
	DISPLAY (1, "ap> net_cond_broadcast : [%d]\n", cond);
#endif

  return error;
}

int net_cond_wait(unsigned int cond, unsigned int mutex) {
  struct net_mutex *mtx = (struct net_mutex *)mutex;
  int error;

#ifdef DBG_SELECT
	DISPLAY (1, "av> net_cond_wait : [%d / %d]\n", cond, mutex);
#endif

  error = pthread_cond_wait((pthread_cond_t *)cond, &mtx->mutex);

#ifdef DBG_SELECT
	DISPLAY (1, "ap> net_cond_wait : [%d / %d]\n", cond, mutex);
#endif
  return error;
}

int net_cond_timedwait(unsigned int cond, unsigned int mutex, const struct net_timespec *abstime) {
  int error;
  struct net_mutex *mtx = (struct net_mutex *)mutex;
  struct timespec ts;
  ts.tv_sec  = abstime->tv_sec;
  ts.tv_nsec = abstime->tv_nsec;

  while (ts.tv_nsec > 1000000000L) {
	ts.tv_sec++;
	ts.tv_nsec -= 1000000000L;
  }

  DISPLAY(1, "net_cond_timedwait(%ld sec, %ld nanosec\n", ts.tv_sec, ts.tv_nsec);
  
#ifdef DBG_SELECT
	 DISPLAY(1, "av> net_cond_timedwait : [%d / %d / time : %d]\n", cond, mutex, ts.tv_sec);
#endif

  error = pthread_cond_timedwait((pthread_cond_t *)cond,  &mtx->mutex, &ts);

#ifdef DBG_SELECT
	 DISPLAY(1, "ap> net_cond_timedwait : [%d / %d / time : %d]\n", cond, mutex, ts.tv_sec);
#endif
	 /* si erreur => timeout ou intr */

#define	MHWNETWORK_ETIMEDOUT	(-60)
#define	MHWNETWORK_EINTR	(-4)
	 return (error == ETIMEDOUT ? MHWNETWORK_ETIMEDOUT : (error == EINTR ? MHWNETWORK_EINTR : error));
}

int net_cond_destroy(unsigned int cond) {
  int error = pthread_cond_destroy((pthread_cond_t *)cond);
  do_free ((void*)cond);
  return error; /* 0 : OK - NET_EBUSY : il existe des threads attendant cond */
}

/**
 * Thread management
 * -----------------
 */
/* return  if error  */
unsigned long net_thread_create(char* name, int prio, void * (*body)(void *), void * args) {
  pthread_t t = 0;
  int error = pthread_create(&t, 0, body, args);
  if (error != 0)
	return 0;
#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : <%8x>] --creates--> [thread create : <%s>%8x]\n", net_thread_id (), name, (unsigned int)t);
#endif
#ifdef DBG_THREAD_NAME
  RECORD_THREAD_NAME(name,(unsigned long)t);
#endif
  return  (unsigned long)t;
}

void net_thread_exit (void *retval) {
#ifdef DBG_THREAD_NAME
  DEL_THREAD_NAME(net_thread_id ());
#endif
  pthread_exit(retval);
}

/* Obtain the identifier of the current thread.  */
unsigned long net_thread_id () {
  return pthread_self();
}

/* terminaison ddu process en cours !?!*/
int do_exit (int status) {
  exit (status);
  return 0;
}


/*mutex non recurs */
/* if creation is OK this call returns mutex ID (an int) otherwise -1 */
unsigned int net_mutex_create_0 () {
  pthread_mutex_t *mtx = (pthread_mutex_t*) do_malloc (sizeof (pthread_mutex_t));
  if (mtx == 0) {
	DISPLAY (1, "\nnet_mutex_create_0 : memory allocation failled\n");
	return 0;
  }
  pthread_mutex_init (mtx, 0 /* fast mutex */);

#ifdef RT_DEBUG
  DISPLAY (1, "\n[thread : %8x] - [mutex init : %8x]\n", net_thread_id (), (unsigned int)mtx);
#endif
  return (unsigned int)mtx;
}

int net_mutex_lock_0 (unsigned int mutexID) {
  pthread_mutex_t *mtx = (pthread_mutex_t *)mutexID;
  return pthread_mutex_lock(mtx);
}

int net_mutex_unlock_0 (unsigned int mutexID) {
  pthread_mutex_t * mtx = (pthread_mutex_t*)mutexID;

  return pthread_mutex_unlock (mtx);
}

int net_mutex_destroy_0 (unsigned int mutexID) {
   pthread_mutex_t* mtx = (pthread_mutex_t *)mutexID;
  pthread_mutex_destroy (mtx);
  do_free (mtx);
  return 0;
}

#ifdef DBG_THREAD_NAME
#define MAX_THREAD_NAME_LENGTH 64
#define MAX_THREAD_NUMBER      16
static int current_thread_index = 0;
static struct ThreadNameList_T {
  unsigned long id;
  char name [MAX_THREAD_NAME_LENGTH];
} ThreadNameList [MAX_THREAD_NUMBER];

static unsigned int thread_name_list_lock;

void RECORD_THREAD_NAME(char *name, unsigned long id) {
  int i = strlen (name);
  int len = (i > MAX_THREAD_NAME_LENGTH) ? (MAX_THREAD_NAME_LENGTH - 1) : i;
  if (current_thread_index == 0) /* first time */
	thread_name_list_lock = net_mutex_create_0 ();

  net_mutex_unlock_0 (thread_name_list_lock);
  if (current_thread_index < MAX_THREAD_NUMBER) {
	memcpy (ThreadNameList[current_thread_index].name, name, len);
	ThreadNameList[current_thread_index].name [len] = 0; /* ceinture et bret... */
	ThreadNameList[current_thread_index].id = id;
	current_thread_index++;
  }
  net_mutex_unlock_0(thread_name_list_lock);
}

char* GET_THREAD_NAME(unsigned long id) {
  int i;
  net_mutex_unlock_0 (thread_name_list_lock);
  for (i = 0; i < current_thread_index; i++) {
	if (ThreadNameList[i].id == id) {
	  net_mutex_unlock_0(thread_name_list_lock);
	  return ThreadNameList[i].name;
	}
  }
  net_mutex_unlock_0(thread_name_list_lock);
  return "?????";
}

void DEL_THREAD_NAME(unsigned long id) {
  int i;
  net_mutex_unlock_0 (thread_name_list_lock);
  for (i = 0; i < current_thread_index; i++)
	if (ThreadNameList[i].id == id) {
      ThreadNameList[i].name [0] = 0;
	  ThreadNameList[i].id = -1;
	  net_mutex_unlock_0 (thread_name_list_lock);
      return;
    }
  net_mutex_unlock_0 (thread_name_list_lock);
}
#endif
