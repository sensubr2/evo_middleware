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
**  COMPOSANT    : os_dep.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: os_dep.c,v 1.13 2006/09/05 16:29:30 lelalem Exp $
**
**  CREATION     : 16 Juillet 2003 (10:33) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 31 Aout 2006 (16:25) 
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
#include <port/stdarg.h>
#include <mhwsys/sysctl.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>
#include <port/rt_api.h>
#include <port/os_dep.h>

#ifdef NO_TRACES

void MhwTraces (int type, const char* msg, ...) {
  (void) type;
  (void) msg;
}

#else /* NO_TRACES */

/*
 * traces : sérialisation des traces
 */
unsigned int print_fifo = -1;

#ifdef    MODE_DEBUG
#ifndef   NET_DEBUG
#define   NET_DEBUG
#endif /* NET_DEBUG */
#endif /* MODE_DEBUG */

void MhwTraces (int type, const char* msg, ...) {
  va_list lst;

#if ((defined (MODE_RELEASE)) || !(defined (NET_DEBUG)))
  if (type != 0)
	return;
#endif

  va_start (lst, msg);

  if (print_fifo == -1) { /* boot time !!!*/
	do_vprintf (msg, lst);
  } else {
	net_mutex_lock_0 (print_fifo);
	do_vprintf (msg, lst);
	net_mutex_unlock_0 (print_fifo);
  }
  va_end (lst);

}

#endif /* !NO_TRACES */

void net_panic (const char* msg, ...) {
  va_list lst;
  va_start (lst, msg);
#ifdef NET_DEBUG
  MhwTraces(1, "\nnet_panic : Si cette méthode est appelée c'est que vous avez fait une groSSSS bêtise.\nla perfection n'est pas de ce monde\n");
#endif
  MhwTraces (0, "PANIC => error message : ");
  MhwTraces (0, msg, lst);
  va_end (lst);
#ifdef NET_DEBUG
  MhwTraces(1, "\nnet_panic : >>>>>>>>>>>>>>> ALL IS STOPPED ;-) <<<<<<<<<<<<<<<<\n");
  for (;;);
#endif
}

/* la notion de super user ou de privilèges n'existe pas encore */
/*
 * Test whether the specified credentials imply "super-user"
 * privilege; if so, and we have accounting info, set the flag
 * indicating use of super-powers.
 * Returns 0 or error.
 */
int suser(/*  struct proc *p */) {
	return suser_xxx(0, /*  p, */ 0);
}

int suser_xxx(struct net_ucred *cred/*  , struct proc *proc */, int flag) {
  return (0); /* */
}

/*
 * Default "handler" functions.
 */

/*
 * Handle an int, signed or unsigned.
 * Two cases:
 *     a variable:  point arg1 at it.
 *     a constant:  pass it in arg2.
 */

int sysctl_handle_int(SYSCTL_HANDLER_ARGS) {
	int error = 0;

	if (arg1)
		error = SYSCTL_OUT(req, arg1, sizeof(int));
	else
		error = SYSCTL_OUT(req, &arg2, sizeof(int));

	if (error || !req->newptr)
		return (error);

	if (!arg1)
		error = NET_EPERM;
	else
		error = SYSCTL_IN(req, arg1, sizeof(int));
	return (error);
}

unsigned int net_arc4random (void) {
  return -1;
}

/* histoire d'avoir une sequence tcp pas comme les autre ... */
unsigned int net_read_random_unlimited (void *buf, unsigned int size) {
  unsigned long r, i, j = (size - (unsigned long)1);
  for (i = 0; i < size; i++) {
	r = net_random();
	((char*)buf)[i]  |= (unsigned char)(r & 0x0000000F);
	if (i < j) ((char*)buf)[i+1] = (unsigned char)((r & 0x00F00000) >> 16);
  }
  return 0;
}


int prison_ip(/*  struct proc *p,  */int flag, unsigned long *ip) {
  return 0;
}

void prison_remote_ip(/*  struct proc *p,  */int flag, unsigned long *ip) {
}
#ifdef NET_DEBUG
#define IO_DATA_LENGTH 4096
static char dump_io_data_area[IO_DATA_LENGTH];
static int call_count = 0;
void DUMP_IO(unsigned char *p, int l,int total, char *msg);
void DUMP_IO(unsigned char *p, int l,int total,char *msg) {
  char *buff = dump_io_data_area;
  char* susp = "...";
  int ii = 0, len = l;

  call_count++;
  if (len > (IO_DATA_LENGTH/4)) len = (IO_DATA_LENGTH/4);
  sprintf (buff, "\n<%s : %d> ", msg, call_count);
  while (ii < len) {
	if ((ii % 16) == 0)
	  sprintf (&buff[net_strlen(buff)], "\n0x%08x : ", ii);
    if (ii == len-1)
	sprintf (&buff[net_strlen(buff)], "%02x %s", (p[ii++] & 0x000000FF), susp);
    else
	sprintf (&buff[net_strlen(buff)], "%02x.", (p[ii++] & 0x000000FF));
  }
  MhwTraces (1, "%s\n[printed length=%d/ Total length=%d]\n", buff, len, total);
}
#endif /* NET_DEBUG */


