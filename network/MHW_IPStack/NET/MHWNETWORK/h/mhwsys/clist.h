/*-
 * Copyright (c) 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)clist.h	8.1 (Berkeley) 6/4/93
 * $FreeBSD: src/sys/sys/clist.h,v 1.10 1999/12/29 04:24:38 peter Exp $
 */

#ifndef _MHWSYS_CLIST_H_
#define _MHWSYS_CLIST_H_

#define CBLOCK  2048  /* Clist block size, must be a power of 2. */
                        /* pour etre plus precis JE devrais mettre "CBLOCK=(((PPP_HDRLEN + PPP_FCSLEN + PPP_MRU) + 0x0F) & 0xFFFFFFF0)" */
#define CBQSIZE (CBLOCK/NET_NBBY)   /* Quote bytes/cblock - can do better. */
#define CBSIZE  (CBLOCK - sizeof(struct cblock *) - CBQSIZE)
#define CROUND  (CBLOCK - 1)    /* Clist rounding. */

struct cblock {
	struct cblock *c_next;			/* next cblock in queue */
	unsigned char c_quote[CBQSIZE];	/* quoted characters */
	unsigned char c_info[CBSIZE];	/* characters */
};

#ifdef _KERNEL
/*  extern	struct cblock *cfree; */
/*  extern	int cfreecount; */
#endif

/*
 * Clists are character lists, which is a variable length linked list
 * of cblocks, with a count of the number of characters in the list.
 */
struct clist {
	int	   c_cc;		 /* Number of characters in the clist. */
	int	   c_cbcount;	 /* Number of cblocks. */
	int	   c_cbmax;	     /* Max # cblocks allowed for this clist. */
	int	   c_cbreserved; /* # cblocks reserved for this clist. */
	char   *c_cf;		 /* Pointer to the first cblock. */
	char   *c_cl;		 /* Pointer to the last cblock. */
};

int      b_to_q (char *cp, int cc, struct clist *q);
void	 clist_alloc_cblocks (struct clist *q, int ccmax, int ccres);
void	 clist_free_cblocks (struct clist *q);
int	     net_getc (struct clist *q);
void	 net_ndflush (struct clist *q, int cc);
char	 *net_nextc (struct clist *q, char *cp, int *c);
int	     net_putc (int c, struct clist *q) ;
int      net_unputc(struct clist *clistp);

int      getcFreeCount (void);

#endif
