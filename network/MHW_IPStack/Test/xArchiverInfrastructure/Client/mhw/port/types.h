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
**  COMPOSANT    : types.h
**  VERSION      :
**
**  IDENTIFIER   : $Id: types.h,v 1.5 2005/03/30 08:45:21 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 29 Mars 2005 (11:02)
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    :
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef  _PORT_TYPES_H_
#define  _PORT_TYPES_H_

#include "MhwNetworkConfig.h"

#include "MhwEndian.h"
#include "stdarg.h"

/* OS dependency */
/* ================== */
#ifndef NULL
#define NULL    0
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

#ifndef NBBY
#define NBBY           8               /* number of bits in a byte */
#endif

#ifndef USHRT_MAX
#define USHRT_MAX      65535U          /* max value for an unsigned short */
#endif

#ifndef SHRT_MAX
#define SHRT_MAX       0x7fff          /* max value for a short */
#endif

#ifndef INT_MAX
#define INT_MAX        0x7fffffff      /* max value for an int */
#endif

#define    net_offsetof(type, field)   ((unsigned int)(&((type *)0)->field))
#define    net_setbit(a,i)     ((a)[(i)/NBBY] |= 1<<((i)%NBBY))
#define    net_isset(a,i)      ((a)[(i)/NBBY] & (1<<((i)%NBBY)))
#define    net_clrbit(a,i)     ((a)[(i)/NBBY] &= ~(1<<((i)%NBBY)))


#if defined(__cplusplus)
#define __BEGIN_DECLS   extern "C" {
#define __END_DECLS }
#else
#define __BEGIN_DECLS
#define __END_DECLS
#endif

/* TYPES */
/* ----- */
typedef unsigned int    netid;
typedef unsigned int    net_size_t;
typedef unsigned int    net_boolean_t;
typedef unsigned char   net_sa_fam_t;
typedef unsigned short  u_short;

#ifndef LONG_LONG
typedef int                net_int_64;
typedef unsigned int       net_uint_64;
/*  #define LONG_MAX        0x7fffffffL */
#else
typedef long long          net_int_64;
typedef unsigned long long net_uint_64;
/*  #define LONG_MAX        0x7fffffffffffffffL */
#endif

typedef net_int_64          net_off_t;     /* file offset */
typedef net_int_64          net_uquad_t;   /* quads */
typedef void net_timeout_t (void *);       /* timeout function type */

/**
 * cas mise au point de la gestion de memoire network
 */
#ifdef NET_MEM_DEBUG
#define NetMalloc(size,how) NetMallocDebug((size),(NULL),(__FILE__),(__LINE__))
#endif

#endif /*_PORT_TYPES_H_*/
