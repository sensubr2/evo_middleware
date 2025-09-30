/*
 * magic.c - PPP Magic Number routines.
 *
 * Copyright (c) 1989 Carnegie Mellon University.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by Carnegie Mellon University.  The name of the
 * University may not be used to endorse or promote products derived
 * from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

/*  #ifndef lint */
/*  static char rcsid[] = "$FreeBSD: src/usr.sbin/pppd/magic.c,v 1.8 1999/08/28 01:19:05 peter Exp $"; */
/*  #endif */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>
#include <port/os_dep.h>

#include "pppd/pppd.h"
#include "pppd/magic.h"

double drand48(void);
long mrand48 (void);
void srand48 (long);

/*
 * magic_init - Initialize the magic number generator.
 *
 * Attempts to compute a random number seed which will not repeat.
 * The current method uses the current hostid, current process ID
 * and current time, currently.
 */
void magic_init() {
    long seed;
    struct net_timespec t;

    MhwGetTimeOfDay(&t);
    seed = get_host_seed() ^ t.tv_sec ^ (t.tv_nsec / 1000) ^ (long)(&seed);
    srand48(seed);
}

/*
 * magic - Returns the next magic number.
 */
unsigned int magic() {
    return (unsigned int) mrand48();
}

#ifdef NO_DRAND48
/*
 * Substitute procedures for those systems which don't have
 * drand48 et al.
 */

double drand48() {
    return (double)net_random() / (double)0x7fffffffL; /* 2**31-1 */
}

long mrand48() {
    return net_random();
}

void srand48(long seedval) {
    net_srandom((int)seedval);
}
#endif
