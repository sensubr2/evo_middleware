/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhwcore
**
**  COMPOSANT    : badfileops.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: badfileops.c,v 1.5 2004/07/09 11:29:41 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 08 Juillet 2004 (10:50) 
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
#include <port/internal.h>
#include <port/netfile.h>

/*  static int do_dup (struct net_filedesc *fdp, int old, int new, register_t *retval  *//*, struct proc *p*//*  ); */
static int badfo_readwrite (struct net_file *fp, struct net_uio *uio, /*struct net_ucred *cred,*/ int flags /*, struct proc *p*/);
static int badfo_ioctl (struct net_file *fp, unsigned long com, char * data /*,struct proc *p */);
static int badfo_close (struct net_file *fp/*  , struct proc *p */);
static int badfo_poll (struct net_file *fp, int events, struct net_ucred *cred, unsigned long selector);
/*  static int badfo_kqfilter (struct net_file *fp, struct knote *kn); */
/*  static int badfo_stat (struct net_file *fp, struct stat *sb, struct proc *p); */

struct net_fileops badfileops = {
	badfo_readwrite,
	badfo_readwrite,
	badfo_ioctl,
  	badfo_poll,
/*  	badfo_kqfilter, */
/*  	badfo_stat, */
	badfo_close
};

static int badfo_readwrite(struct net_file *fp, struct net_uio *uio, /*struct net_ucred *cred, struct proc *p,*/ int flags) {
	return (NET_EBADF);
}

static int badfo_ioctl(struct net_file *fp, unsigned long com, char * data /*, struct proc *p*/) {
	return (NET_EBADF);
}

static int badfo_close(struct net_file *fp/*, struct proc *p*/) {
	return (NET_EBADF);
}

static int badfo_poll(struct net_file *fp, int events, struct net_ucred *cred, unsigned long selector) {
	return (0);
}

/*  static int */
/*  badfo_kqfilter(fp, kn) */
/*  	struct net_file *fp; */
/*  	struct knote *kn; */
/*  { */

/*  	return (0); */
/*  } */

/*  static int */
/*  badfo_stat(fp, sb , p) */
/*  	struct net_file *fp; */
/*  	struct stat *sb; */
/*  	struct proc *p; */
/*  { */

/*  	return (NET_EBADF); */
/*  } */

