/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhw
**
**  COMPOSANT    : rt_api.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: rt_api.c,v 1.17 2005/08/30 14:15:32 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 30 Aout 2005 (11:30) 
**  PAR          : Lahcen ELALEM (lelalem)
**librairies/port/mhw
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include <port/os_dep.h>
#include <port/rt_api.h>

//#include <MHOK.h>
#if defined (LINUX) || defined (SOLARIS)
#include <errno.h>
#endif

/*  #define _GNU_SOURCE */

/* il faut partager cet appel, c'est proteger par un mutex */
void MhwTraces (int, const char* format, ...);
#define DISPLAY MhwTraces
/**
 * M U T E X
 * ---------
 */

typedef struct net_mutex {
  unsigned long mutex;
  unsigned long thread_id;
  int ref_count;
} net_mutex;

long PoolSem[100];
int PoolSemSize = 0;

/* if creation is OK this call returns mutex ID (an int) otherwise -1 */
unsigned int net_mutex_create () {
unsigned int mutex_handle =0;
struct net_mutex *mutex  = (struct net_mutex *) do_malloc (sizeof (net_mutex));
  if (mutex == 0) {
	DISPLAY (1, "\nnet_mutex_create : memory allocation failled\n");
	return 0;
  }
  mutex->thread_id = 0;
  mutex->ref_count = 0;
  mutex->mutex =  net_sem_create(1);
  mutex_handle = (unsigned int ) mutex;
  return mutex_handle;
  
//  struct net_mutex *mtx = (struct net_mutex *) do_malloc (sizeof (net_mutex));
//  if (mtx == 0) {
//	DISPLAY (1, "\nnet_mutex_create : memory allocation failled\n");
//	return 0;
//  }
//  mtx->thread_id = 0;
//  mtx->ref_count = 0;
//  MHOK_pthread_mutex_init (&mtx->mutex, 0 /* fast mutex */);
//#ifdef RT_DEBUG
//  DISPLAY (1, "\n[thread : %8x] - [mutex init : 0x%08x]\n", net_thread_id (), (unsigned int)&mtx->mutex);
//#endif
//  return (unsigned int)mtx;
}

int net_mutex_lock (unsigned int mutexID) {

  struct net_mutex *mtx = (struct net_mutex *)mutexID;
  unsigned long thread_id =  net_thread_id ();
  int error = 0;

  if (mtx->thread_id != thread_id) {/* the current thread is not the owner*/
	net_sem_wait((unsigned long)mtx->mutex);
//#ifdef RT_DEBUG
	if (mtx->thread_id != 0) {
	  DISPLAY (1, "\n FATAL ERROR <mutex lock (!=0): %8x>\n", mutexID);
	  for (;;);
	}
//#endif
	mtx->thread_id = thread_id;
  }
//#ifdef RT_DEBUG
	if (mtx->thread_id != thread_id) {
	  DISPLAY (1, "\n FATAL ERROR <mutex lock (!=id): %8x>\n", mutexID);
	  for (;;);
	}
//#endif
	++mtx->ref_count;
	return error;
}

int net_mutex_unlock (unsigned int mutexID) {
 struct net_mutex * mtx = (struct net_mutex*)mutexID;
 int error = 0;

//#ifdef RT_DEBUG
  int thread_id =  net_thread_id ();
  if ((mtx->thread_id == 0) || (mtx->thread_id != thread_id) || (mtx->ref_count < 0)) {
	DISPLAY (1, "\n FATAL ERROR <mutex unlock : %8x>\n", mutexID);
	for (;;);
  }
//#endif
  if (--mtx->ref_count == 0) {
	mtx->thread_id = 0;
  	error = net_sem_post (mtx->mutex);
  	}
  return error;
  
 //struct net_mutex * mtx = (struct net_mutex*)mutexID;
 // int error = 0;
//
//#ifdef RT_DEBUG
//  int thread_id =  net_thread_id ();
//  if ((mtx->thread_id == 0) || (mtx->thread_id != thread_id) || (mtx->ref_count < 0)) {
//	DISPLAY (1, "\n FATAL ERROR <mutex unlock : %8x>\n", mutexID);
//	for (;;);
//  }
//#endif
//  if (--mtx->ref_count == 0) {
//	mtx->thread_id = 0;
//#ifdef RT_DEBUG
//#endif
//	error = MHOK_pthread_mutex_unlock (&mtx->mutex);
//  }
//  return error;
}

int net_mutex_destroy (unsigned int mutexID) {
// ****************   NOT IMPLEMENTED   *****************
//   struct net_mutex* mtx = (struct net_mutex *)mutexID;
//#ifdef RT_DEBUG
//  DISPLAY (1, "\n[thread : %8x] - [mutex destroy : %8x]\n", net_thread_id (), (unsigned int)mutexID);
//  if ((mtx->thread_id != 0) || (mtx->ref_count != 0)) {
//	DISPLAY (1, "\n FATAL ERROR <mutex destroy : %8x>\n", mutexID);
//	for (;;);
//  }
//#endif
//  MHOK_pthread_mutex_destroy (&mtx->mutex);
//  do_free (mtx);




//return net_sem_destroy(mutexID);
return 0;
}

/**
 * S E M A P H O R E
 * -----------------
 */
/* return semaphore ID */

unsigned int net_sem_create (unsigned int value) {
void *sem = NULL;
unsigned int semaphore_handle;
int status;

PoolSemSize =0;
if (PoolSemSize == 0)
	{
	status = X_NDS_OS_CreateSemaphore(&sem, value);
	if (status == 0)
		{
			semaphore_handle = (unsigned int*)(sem);
			return (semaphore_handle);
		}
	else 
		{
		  DISPLAY (1, "\n FATAL ERROR <Semaphore Creation Failed>\n");
		  for (;;);
		return -1;
		}
	}
else if (PoolSemSize>0)
	{
	PoolSemSize--;
	semaphore_handle = PoolSem[PoolSemSize];
	return semaphore_handle;
	}
else 
	{
	  DISPLAY (1, "\n FATAL ERROR <Semaphore Creation Failed>\n");
	  for (;;);
	return -1;
	}
  
}

void net_sem_destroy(unsigned int semID) {
int i;
PoolSemSize =0;
for (i=0; i<PoolSemSize; i++)
	if (PoolSem[i] == semID)
	{
	  DISPLAY (1, "\n FATAL ERROR <Semaphore Already destroyed>\n");
	  return;
	};
		
PoolSem[PoolSemSize++] = semID;

}

int net_sem_wait(unsigned int semID) {
	
return (int) X_NDS_OS_RequestSemaphore(semID);	

//  MHOK_sem_t *sem = (MHOK_sem_t*)semID;
//  int error;

//#ifdef RT_DEBUG
///*      DISPLAY (1, "\n[thread : %8x] - [sem wait avant : %8x]\n", net_thread_id (), (unsigned int)semID); */
//#endif
// error = MHOK_sem_wait (sem);
//#ifdef RT_DEBUG
///*      DISPLAY (1, "\n[thread : %8x] - [sem wait après : %8x]\n", net_thread_id (), (unsigned int)semID); */
//#endif
 // return error;

}

int net_sem_post(unsigned int semID) {

return (int)X_NDS_OS_ReleaseSemaphore(semID);


//  MHOK_sem_t *sem = (MHOK_sem_t*)semID;
//  int error;
//
//#ifdef RT_DEBUG
///*    DISPLAY (1, "\n[thread : %8x] - [sem post avant : %8x]\n", net_thread_id (), (unsigned int)semID); */
//#endif
// error = MHOK_sem_post (sem);
//#ifdef RT_DEBUG
///*    DISPLAY (1, "\n[thread : %8x] - [sem post après : %8x]\n", net_thread_id (), (unsigned int)semID); */
//#endif
//  return error;
}

int net_sem_getvalue(unsigned int semID) {
// ****************   NOT IMPLEMENTED   *****************
 // MHOK_sem_t *sem = (MHOK_sem_t*)semID;
 //int val = 0, error;
 // error = MHOK_sem_getvalue (sem, &val);
 // return (error == 0) ? val : -1;
}

/**
 * condition variable
 */
unsigned int net_cond_init() {
//  MHOK_pthread_cond_t *pcond = (MHOK_pthread_cond_t *) do_malloc (sizeof (MHOK_pthread_cond_t));
//  if (pcond == NULL) {
//	DISPLAY (1, "\n net_cond_init : allocation error (lack of memory)");
//	return 0; /* error case */
//  }
//
//#ifdef DBG_SELECT
//  {
//	unsigned long th_id = net_thread_id ();
//	DISPLAY (1, "net_cond_init <0x%x> : [cond => 0x%x]\n", th_id, pcond);
//  }
//#endif
//  MHOK_pthread_cond_init(pcond, NULL);
//  return (unsigned int)pcond;
}

int net_cond_signal (unsigned int cond) {
//  MHOK_pthread_cond_t *pcond = (MHOK_pthread_cond_t *)cond;
//  int error;
//#ifdef DBG_SELECT
//  unsigned long th_id = net_thread_id ();
//  DISPLAY (1, "net_cond_signal <0x%x> : start [cond => 0x%x]\n", th_id, cond);
//#endif
//  error = MHOK_pthread_cond_signal (pcond);
//#ifdef DBG_SELECT
//  DISPLAY (1, "net_cond_signal <0x%x> : end   [cond => 0x%x]\n", th_id, cond);
//#endif
//  return 0;
}

int net_cond_broadcast(unsigned int cond) {
// ****************   NOT IMPLEMENTED   *****************
//  MHOK_pthread_cond_t *pcond = (MHOK_pthread_cond_t *)cond;
//  int error;
//
//#ifdef DBG_SELECT
//  unsigned long th_id = net_thread_id ();
//  DISPLAY (1, "net_cond_broadcast <0x%x> : start [cond => 0x%x]\n", th_id, cond);
//#endif
//
//  error = MHOK_pthread_cond_broadcast(pcond);
//
//#ifdef DBG_SELECT
//  DISPLAY (1, "net_cond_broadcast <0x%x> : end   [cond => 0x%x]\n", th_id, cond);
//#endif
//
//  return error;
}

int net_cond_wait(unsigned int cond, unsigned int mutex) {
//  struct net_mutex *mtx = (struct net_mutex *)mutex;
//  int error;
//
//#ifdef DBG_SELECT
//  unsigned long th_id = net_thread_id ();
//	DISPLAY (1, "net_cond_wait <0x%x> : start [cond => 0x%x / mutex : 0x%x]\n", th_id, cond, mutex);
//#endif
//
//  error = MHOK_pthread_cond_wait((MHOK_pthread_cond_t *)cond, &mtx->mutex);
//
//#ifdef DBG_SELECT
//	DISPLAY (1, "net_cond_wait <0x%x> : end   [cond => 0x%x / mutex : 0x%x]\n", th_id, cond, mutex);
//#endif
//  return error;
}

int net_cond_timedwait(unsigned int cond, unsigned int mutex, const struct net_timespec *abstime) {
//  int error;
//  struct net_mutex *mtx = (struct net_mutex *)mutex;
//  struct MHOK_timespec ts;
//#ifdef DBG_SELECT
//  unsigned long th_id = net_thread_id ();
//#endif
//
//  ts.tv_sec  = ((struct MHOK_timespec*)abstime)->tv_sec;
//  ts.tv_nsec = ((struct MHOK_timespec*)abstime)->tv_nsec;
//
//  while (ts.tv_nsec > 1000000000L) {
//	ts.tv_sec++;
//	ts.tv_nsec -= 1000000000L;
//  }
//  
//#ifdef DBG_SELECT
//  DISPLAY (1, "net_cond_timedwait <0x%x> : start   [cond => 0x%x / mutex : 0x%x] [sec : %d / nano : %d]\n", th_id, cond, mutex, ts.tv_sec, ts.tv_nsec);
//#endif
//
//  error = MHOK_pthread_cond_timedwait((MHOK_pthread_cond_t *)cond,  &mtx->mutex, ((const struct MHOK_timespec*)&ts));
//
//#ifdef DBG_SELECT
//  DISPLAY (1, "net_cond_timedwait <0x%x> : end     [cond => 0x%x / mutex : 0x%x] [sec : %d / nano : %d]\n", th_id, cond, mutex, ts.tv_sec, ts.tv_nsec);
//#endif
//	 /* si erreur => timeout ou intr */
//
//#define	MHWNETWORK_ETIMEDOUT	(-60)
//#define	MHWNETWORK_EINTR	(-4)
//
//#if	(defined(EINTR) && defined(ETIMEDOUT))
//	 return (error == ETIMEDOUT ? MHWNETWORK_ETIMEDOUT
//			 	    : (error == EINTR ? MHWNETWORK_EINTR
//					    	      : error));
//#else
//#if	(defined(ETIMEDOUT))
//	 return (error == ETIMEDOUT ? MHWNETWORK_ETIMEDOUT : error);
//#else
//#if	(defined(EINTR))
//	 return (error == EINTR ? MHWNETWORK_EINTR : error);
//#endif
//#endif
//#endif
}
//
int net_cond_destroy(unsigned int cond) {
//  int error = MHOK_pthread_cond_destroy((MHOK_pthread_cond_t *)cond);
//  do_free ((void*)cond);
//  return error; /* 0 : OK - NET_EBUSY : il existe des threads attendant cond */
}

/**
 * Thread management
 * -----------------
 * NET_PRIO_LOW = MHOK_MIN_P4_PRIO / NET_PRIO_MEDIUM = NET_PRIO_LOW + 1 / NET_PRIO_HIGH = NET_PRIO_LOW + 2
 * The network interface threads, ethernet, ppp, serial, .. have priority => NET_PRIO_HIGH
 * The ip stack soft clock  threads have priority                         => NET_PRIO_LOW
 * The remainder threads (ip stack kernel) have priority                  => NET_PRIO_MEDIUM
 * assumption : MHEDLI has priority => (MHOK_MAX_P4_PRIO - 1)
 */
void net_notify(int sig)
{
}

unsigned long net_thread_create(char* name, int prio, void * (*body)(void *), void * args) {
  //MHOK_pthread_t          t = 0;
  unsigned long t=0;
  //MHOK_pthread_attr_t     Attr;
  //struct MHOK_sched_param SchedParam;
  int error;
/*  #define MHWNETWORK_MHOK_STACK_SIZE (12*1024) */

int status = X_NDS_OS_WithArgCreateProcess(name, /*(NDS_OS_MAIN_FUNCTION *)*/ body, args,17-prio, (16*1024), 4, 4,  &t);
if (status==0)
  return  (unsigned long)t;
else return -1;
}

void MhwNetUSleep (unsigned long nb_usec);

void net_thread_exit (void *retval) {
// ****************   NOT IMPLEMENTED   *****************
//  int x;
//  MhwNetUSleep (5);
//#ifdef DBG_THREAD_NAME
//  DEL_THREAD_NAME(net_thread_id ());
//#endif
//  MHOK_pthread_exit((retval == 0) ? &x : retval);
}

/* Obtain the identifier of the current thread.  */
unsigned long net_thread_id () {
return X_NDS_OS_Get_Task_Handle();
}

/* terminaison du process en cours !?!*/
int do_exit (int status) {
// ****************   NOT IMPLEMENTED   *****************
/*    MHOK_exit (status); */
//  DISPLAY (1, "\ndo_exit\n");
//  return 0;
}


/*mutex non recurs */
/* if creation is OK this call returns mutex ID (an int) otherwise -1 */
unsigned int net_mutex_create_0 () {

return net_sem_create(1);
//  MHOK_pthread_mutex_t *mtx = (MHOK_pthread_mutex_t*) do_malloc (sizeof (MHOK_pthread_mutex_t));
//  if (mtx == 0) {
//	DISPLAY (1, "\nnet_mutex_create_0 : memory allocation failled\n");
//	return 0;
//  }
//  MHOK_pthread_mutex_init (mtx, 0 /* fast mutex */);
//
//#ifdef RT_DEBUG
//  DISPLAY (1, "\n[thread : 0x%08x] - [mutex init : 0x%08x]\n", net_thread_id (), (unsigned int)mtx);
//#endif
//  return (unsigned int)mtx;
}

int net_mutex_lock_0 (unsigned int mutexID) {

return net_sem_wait(mutexID);

//  MHOK_pthread_mutex_t *mtx = (MHOK_pthread_mutex_t *)mutexID;
//  return MHOK_pthread_mutex_lock(mtx);
}

int net_mutex_unlock_0 (unsigned int mutexID) {

return net_sem_post(mutexID);

//  MHOK_pthread_mutex_t * mtx = (MHOK_pthread_mutex_t*)mutexID;
//
//  return MHOK_pthread_mutex_unlock (mtx);
}

int net_mutex_destroy_0 (unsigned int mutexID) {
// ****************   NOT IMPLEMENTED   *****************
//  MHOK_pthread_mutex_t* mtx = (MHOK_pthread_mutex_t *)mutexID;
//  MHOK_pthread_mutex_destroy (mtx);
//  do_free (mtx);
//  return 0;
}

#ifdef DBG_THREAD_NAME
#define MAX_THREAD_NAME_LENGTH 64
#define MAX_THREAD_NUMBER      16
static int current_thread_index = 0;
static struct ThreadNameList_T {
  unsigned long id;
  char name [MAX_THREAD_NAME_LENGTH];
} ThreadNameList [MAX_THREAD_NUMBER];

static MHOK_pthread_mutex_t thread_name_list_lock;

void RECORD_THREAD_NAME(char *name, unsigned long id) {
  int i = strlen (name);
  int len = (i > MAX_THREAD_NAME_LENGTH) ? (MAX_THREAD_NAME_LENGTH - 1) : i;
  if (current_thread_index == 0) /* first time */
	MHOK_pthread_mutex_init (&thread_name_list_lock, 0 /* fast mutex */);

  MHOK_pthread_mutex_unlock (&thread_name_list_lock);
  if (current_thread_index < MAX_THREAD_NUMBER) {
	memcpy (ThreadNameList[current_thread_index].name, name, len);
	ThreadNameList[current_thread_index].name [len] = 0; /* ceinture et bret... */
	ThreadNameList[current_thread_index].id = id;
	current_thread_index++;
  }
  MHOK_pthread_mutex_unlock(&thread_name_list_lock);
}

char* GET_THREAD_NAME(unsigned long id) {
  int i;
  MHOK_pthread_mutex_unlock (&thread_name_list_lock);
  for (i = 0; i < current_thread_index; i++) {
	if (ThreadNameList[i].id == id) {
	  MHOK_pthread_mutex_unlock(&thread_name_list_lock);
	  return ThreadNameList[i].name;
	}
  }
  MHOK_pthread_mutex_unlock(&thread_name_list_lock);
  return "?????";
}

void DEL_THREAD_NAME(unsigned long id) {
  int i;
  MHOK_pthread_mutex_unlock (&thread_name_list_lock);
  for (i = 0; i < current_thread_index; i++)
	if (ThreadNameList[i].id == id) {
      ThreadNameList[i].name [0] = 0;
	  ThreadNameList[i].id = -1;
	  MHOK_pthread_mutex_unlock (&thread_name_list_lock);
      return;
    }
  MHOK_pthread_mutex_unlock (&thread_name_list_lock);
}
#endif

#ifdef THREAD_SEQ
char thread_seq_name[THREAD_SEQ_NAME_SIZE];
int  thread_seq_idx_max = THREAD_SEQ_NAME_SIZE, thread_seq_idx = 0;
#endif

