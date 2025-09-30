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
**  COMPOSANT    : rt_api.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: rt_api.h,v 1.5 2005/06/24 15:48:01 tdanis Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 27 Aout 2004 (13:35) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _H_RT_API_H_
#define _H_RT_API_H_

/* real time management */
#
/**
 * M U T E X
 * ---------
 */
/* if creation is OK this call returns mutex ID (an int) otherwise -1 */
unsigned int net_mutex_create (void);
int net_mutex_lock (unsigned int mutexID);
int net_mutex_unlock (unsigned int mutexID);
int net_mutex_destroy (unsigned int mutexID);

/**
 * S E M A P H O R E
 * -----------------
 */
/* return semaphore ID */
unsigned int net_sem_create (unsigned int value);

int net_sem_wait(unsigned int semID);
int net_sem_post(unsigned int semID);
int net_sem_getvalue(unsigned int semID);
void net_sem_destroy(unsigned int semID);

/**
 * condition variable
 */
unsigned int net_cond_init(void);
int net_cond_signal(unsigned int cond);
int net_cond_broadcast(unsigned int cond);
int net_cond_wait(unsigned int cond, unsigned int mutex);
int net_cond_timedwait(unsigned int cond, unsigned int mutex, const struct net_timespec *abstime);
int net_cond_destroy(unsigned int cond);

/**
 * Thread management
 * -----------------
 */
typedef void * (*thread_body)(void *);
unsigned long net_thread_create(char* name, int prio, void * (*body)(void *), void * args);
void net_thread_exit (void *retval);
unsigned long net_thread_id (void);

/* mutex recurs */
unsigned int net_mutex_create_0 (void);
int net_mutex_lock_0 (unsigned int mutexID);
int net_mutex_unlock_0 (unsigned int mutexID);
int net_mutex_destroy_0 (unsigned int mutexID);

/*
 * Relative priority levels
 */
#define	NET_PRIO_LOW	0
#define	NET_PRIO_MEDIUM	1
#define	NET_PRIO_HIGH	2

/* for debug purpose only */
#ifdef DBG_THREAD_NAME
void RECORD_THREAD_NAME(char *name, unsigned long id);
char* GET_THREAD_NAME(unsigned long id);
void DEL_THREAD_NAME(unsigned long id);
#endif

/* for debug purpose */
/* ================= */
#ifdef THREAD_SEQ
#define THREAD_SEQ_NAME_SIZE 4096
extern char thread_seq_name[];
extern int  thread_seq_idx_max, thread_seq_idx;
#define THREAD_SEQ_SET(name, len, flg) { \
{ \
  int i = 0; \
  if ((thread_seq_idx + len + 4) >= thread_seq_idx_max) { \
    while (thread_seq_idx < thread_seq_idx_max) { \
	  thread_seq_name[thread_seq_idx++] = ' '; \
    } \
	thread_seq_idx = 0; \
  } \
  if (flg == 0) \
    thread_seq_name[thread_seq_idx++] = 'I'; \
  else \
	thread_seq_name[thread_seq_idx++] = 'O'; \
  thread_seq_name[thread_seq_idx++] = '-'; \
  do { \
	thread_seq_name[thread_seq_idx++] = name [i++]; \
  } while (i < len); \
  thread_seq_name[thread_seq_idx++] = '.'; thread_seq_name[thread_seq_idx] = '#'; \
} \
}
#endif

#endif /* _H_RT_API_H_ */
