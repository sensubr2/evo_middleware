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
**  COMPOSANT    : in_cksum.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: in_cksum.h,v 1.3 2006/07/03 13:57:41 lelalem Exp $
**
**  CREATION     : 19 Janvier 2004 (14:23) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 15 Juin 2006 (20:53) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
/*
 * pour chaque processeur il faut rajouter les lignes nécessaire pour l'inclusion du bon fichier
 */

#ifndef PORTABLE_CKSUM

/* i386 */
#ifdef LINUX_PORT
#include <port/linux/in_cksum.h>
#else
/*OS21 */
#ifdef OS21_PORT
#include <port/OS21/in_cksum.h>
#else
#error In the NON-Portable version, The Internet cksum calculation requires implementation of the machine dependent part.
#endif
#endif

#else

unsigned short	in_cksum_skip(struct mbuf *m, int len, int skip);

#define MHW_ADDC(x) if (sum < x) sum+= 1
static __inline unsigned int in_cksum_hdr(const struct ip *ip) {
	register unsigned int sum = 0;
	register unsigned int *aip = (unsigned int *)ip;

	sum += aip [0];
	MHW_ADDC(aip [0]);
	sum += aip [1];
	MHW_ADDC(aip [1]);
	sum += aip [2];
	MHW_ADDC(aip [2]);
	sum += aip [3];
	MHW_ADDC(aip [3]);
	sum += aip [4];
	MHW_ADDC(aip [4]);

	sum = (sum & 0xffff) + (sum >> 16);
	if (sum > 0xffff)
		sum -= 0xffff;

	return ~sum & 0xffff;
}

static __inline void in_cksum_update(struct ip *ip) {
	int __tmpsum;
	__tmpsum = (int)ntohs(ip->ip_sum) + 256;
	ip->ip_sum = htons(__tmpsum + (__tmpsum >> 16));
}

static __inline unsigned short in_addword(unsigned short sum, unsigned short b) {
  unsigned int x = sum;
  x += b;
  if (x > 0xFFFF)
	x += 1;
  return ((unsigned short)x);
}

static __inline unsigned short in_pseudo(unsigned int sum, unsigned int b, unsigned int c) {
  if (sum != 0) {
	sum += b;
	if (sum  <= b) /* carry */
	  sum += 1;
  } else { /* il n y a pas de carry ispice di bisdi :-))*/
	sum += b;
  }

  sum += c;
  if (sum  <= c) /* carry */
	sum += 1;

  sum = (sum & 0xffff) + (sum >> 16);
  if (sum > 0xffff)
	sum -= 0xffff;
  return (sum);
}

#endif /* PORTABLE_CKSUM */
