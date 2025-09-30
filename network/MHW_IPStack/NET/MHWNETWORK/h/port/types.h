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
**  IDENTIFIER   : $Id: types.h,v 1.7 2006/05/03 12:27:54 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:51) 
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

#include <MhwNetworkConfig.h>

#include <port/MhwEndian.h>
#include <port/stdarg.h>
#include <port/cpu_use_calculation.h>

/* OS dependency */
/* ================== */
#ifndef NET_NULL
#define NET_NULL    0
#endif
#ifndef NET_FALSE
#define NET_FALSE 0
#endif

#ifndef NET_TRUE
#define NET_TRUE 1
#endif

#ifndef NET_NBBY
#define NET_NBBY           8               /* number of bits in a byte */
#endif

#ifndef NET_USHRT_MAX
#define NET_USHRT_MAX      65535U          /* max value for an unsigned short */
#endif

#ifndef NET_SHRT_MAX
#define NET_SHRT_MAX       0x7fff          /* max value for a short */
#endif

#ifndef NET_INT_MAX
#define NET_INT_MAX        0x7fffffff      /* max value for an int */
#endif

#define    net_offsetof(type, field)   ((unsigned int)(&((type *)0)->field))
#define    net_setbit(a,i)     ((a)[(i)/NET_NBBY] |= 1<<((i)%NET_NBBY))
#define    net_isset(a,i)      ((a)[(i)/NET_NBBY] & (1<<((i)%NET_NBBY)))
#define    net_clrbit(a,i)     ((a)[(i)/NET_NBBY] &= ~(1<<((i)%NET_NBBY)))


#if defined(__cplusplus)
#define	__BEGIN_DECLS	extern "C" {
#define	__END_DECLS	}
#else
#define	__BEGIN_DECLS
#define	__END_DECLS
#endif

/* TYPES */
/* ----- */
typedef unsigned int    netid;
typedef	unsigned int    net_size_t;
typedef	unsigned int    net_boolean_t;
typedef unsigned char   net_sa_fam_t;

#ifndef LONG_LONG
typedef int                net_int_64;
typedef unsigned int       net_uint_64;
/*  #define NET_LONG_MAX        0x7fffffffL */
#else
typedef long long          net_int_64;
typedef unsigned long long net_uint_64;
/*  #define NET_LONG_MAX        0x7fffffffffffffffL */
#endif

typedef net_int_64          net_off_t;     /* file offset */
typedef net_int_64          net_uquad_t;   /* quads */
typedef void net_timeout_t (void *);       /* timeout function type */

/**
 * cas mise au point de la gestion de memoire network
 */
#ifdef NET_MEM_DEBUG
#define NetMalloc(size,how) NetMallocDebug((size),(NET_NULL),(__FILE__),(__LINE__))
#endif

#endif /*_PORT_TYPES_H_*/
