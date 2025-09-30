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
**  COMPOSANT    : internal.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: internal.h,v 1.10 2006/07/03 13:59:03 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 07 Juin 2006 (13:49) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/ 

#ifndef _INTERNAL_H_
#define _INTERNAL_H_

/**
 * traces
 */
void MhwTraces (int type, const char* msg, ...);
void  net_perror (int code);
void display_date(char * msg, unsigned long time);

/* hash */
void  *hashinit (int count/*  , struct malloc_type *type */, unsigned long *hashmask);
void  *phashinit (int count/*  , struct malloc_type *type */, unsigned long *nentries);


/* Structure Noyau !!?!*/
/* =================== */
/**
 * Credentials.
 * comment identifier un utilisateur.
 * est ce que la notion de super user a un sens dans notre cas ? 
 */
struct net_ucred {
  netid   cr_uid; /* effective user id */
};

/* Variables Globales */
/* ================== */

extern int securelevel;               /* system security level (see init(8)) */

/* protection des structure internes / priorité  des couches */
int    splimp (void);
int    splnet (void);
int    spltty (void);
void   splx (int);
int    splhigh (void);
#define	schednetisr(anisr)

int prison_ip(/*  struct proc *p,  */int flag, unsigned long *ip);
void prison_remote_ip(/*  struct proc *p,  */int flag, unsigned long *ip);
int suser(void/*  struct proc *p */);
int suser_xxx(struct net_ucred *cred/*  , struct proc *proc */, int flag);

/* sync */
int mhw_net_lock (void);
int mhw_net_unlock (void);
int mhw_net_lock_init (void);

#endif /* _INTERNAL_H_ */
