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
**  COMPOSANT    : MhwUtil.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwUtil.c,v 1.4 2004/06/02 11:10:06 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 28 Mai 2004 (10:59) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetTime.h>
#include <mhwsys/queue.h>
#include <port/internal.h>
#include <port/MhwNetError.h>
#include <port/MhwNetMemory.h>
#include <mhwsys/uio.h>
#include <port/netfile.h>
#include <util/util.h>

/*
 * General routine to allocate a hash table.
 */
void *hashinit(elements/*  , type */, hashmask)
	int elements;
/*  	struct malloc_type *type; */
	unsigned long *hashmask;
{
	long hashsize;
	LIST_HEAD(generic, generic) *hashtbl;
	int i;

	if (elements <= 0)
		net_panic("hashinit: bad elements");
	for (hashsize = 1; hashsize <= elements; hashsize <<= 1)
		continue;
	hashsize >>= 1;
	hashtbl = NetMalloc((unsigned int)hashsize * sizeof(*hashtbl)/*  , type*/, (net_boolean_t)M_WAITOK);
	for (i = 0; i < hashsize; i++)
		LIST_INIT(&hashtbl[i]);
	*hashmask = hashsize - 1;
	return (hashtbl);
}

static int primes[] = { 1, 13, 31, 61, 127, 251, 509, 761, 1021, 1531, 2039,
			2557, 3067, 3583, 4093, 4603, 5119, 5623, 6143, 6653,
			7159, 7673, 8191, 12281, 16381, 24571, 32749 };
#define NPRIMES (sizeof(primes) / sizeof(primes[0]))

/*
 * General routine to allocate a prime number sized hash table.
 */
void *phashinit(elements/*  , type */, nentries)
	int elements;
/*  	struct malloc_type *type; */
	unsigned long *nentries;
{
	long hashsize;
	LIST_HEAD(generic, generic) *hashtbl;
	int i;

	if (elements <= 0)
		net_panic("phashinit: bad elements");
	for (i = 1, hashsize = primes[1]; hashsize <= elements;) {
		i++;
		if (i == NPRIMES)
			break;
		hashsize = primes[i];
	}
	hashsize = primes[i - 1];
	hashtbl = NetMalloc((unsigned int)hashsize * sizeof(*hashtbl)/*  , type*/, (net_boolean_t)M_WAITOK);
	for (i = 0; i < hashsize; i++)
		LIST_INIT(&hashtbl[i]);
	*nentries = hashsize;
	return (hashtbl);
}
