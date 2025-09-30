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
**  COMPOSANT    : os_dep.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: os_dep.h,v 1.12 2006/09/05 13:45:34 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 31 Aout 2006 (19:44) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef  _OS_DEP_H_
#define  _OS_DEP_H_

#include <port/stdarg.h>

struct net_timeval {
	long	tv_sec;		/* seconds */
	long	tv_usec;	/* and microseconds */
};

struct net_timespec {
	long	tv_sec;		/* seconds */
	long	tv_nsec;	/* nanoseconds */
};

/**
 * les méthodes suivantes devront être implémenter pour chaque OS : linux, mvm, solaris ....
 */
/* network device (com device)*/
long do_open(const char *pathname, int flags, void (*notify)(int));
int do_close(int fd);
int do_setup (int fd, int local);
int do_read (int desc, char* buff, int len, int to);
int do_write(int fd, const char* buf, unsigned int count);
int do_connect(int fd, const char* target);
int do_disconnect(int fd);

void  net_notify (int sig);
/**
 * sig :
 */
#define NET_DISCONNECTED 0x0001
#define NET_TERMINATED   0x0002

/* memory device */

void *do_malloc (unsigned int size);
void *do_malloc_align (unsigned int size, int align);
void do_free (void *ptr);
void *do_malloc_debug (unsigned int size, const char* m, const char* f, const int l);

/* traces */
int do_vprintf (const char *format, va_list ap);

#ifdef NET_DEBUG
void DUMP_IO(unsigned char *p, int l,int total,char *msg);
#else /* NET_DEBUG */
#define DUMP_IO(a,b,c,d)
#endif /* NET_DEBUG */

/* gestion du temps */
long  MhwTime (long *t);
long  MhwGetTimeOfDay (struct net_timespec *ts);
void  MhwGetMicroTime (struct net_timespec *ts);

/* MhwNetSleep & MhwNetUSleep - Endormir le processus pour une durée déterminée. */
void MhwNetSleep  (unsigned long nb_sec);
void MhwNetUSleep (unsigned long nb_usec);

/* exit */
int do_exit (int);

/* stdlib */
int sprintf(char *str, char const *fmt, ...);
int snprintf(char *str, unsigned int n, char const *fmt, ...);

#endif /*_OS_DEP_H_*/
