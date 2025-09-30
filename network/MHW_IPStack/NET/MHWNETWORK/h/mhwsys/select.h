/*-
 * Copyright (c) 1992, 1993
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
 *	@(#)select.h	8.2 (Berkeley) 1/4/94
 * $FreeBSD: src/sys/sys/select.h,v 1.6.2.1 2000/05/05 03:50:02 jlemon Exp $
 */

#if !defined (WIN32)
#ifndef _MHWSYS_SELECT_H_
#define	_MHWSYS_SELECT_H_

/*
 * Used to maintain information about processes that wish to be
 * notified when I/O becomes possible.
 */
struct net_selinfo {
  struct socket* so; /* */
  short	        si_flags;	 /* see below */
};

#define	POLLIN		0x0001		/* any readable data available */
#define	POLLRDNORM	0x0040		/* non-OOB/URG data available */
#define	POLLOUT		0x0004		/* file descriptor is writeable */
#define	POLLWRNORM	POLLOUT		/* no write type differentiation */
#define	POLLPRI		0x0002		/* OOB/Urgent readable data */
#define	POLLRDBAND	0x0080		/* OOB/Urgent readable data */

void selrecord(unsigned int selector, void *channel);
void selwakeup (void *channel);

/*
 * Select uses bit masks of file descriptors in longs.  These macros
 * manipulate such bit fields (the filesystem macros use chars).
 * FD_SETSIZE may be defined by the user, but the default here should
 * be enough for most uses.
 */
/*  #ifndef	FD_SETSIZE */
#define	MHWFD_SETSIZE	_MHW_MAXFILES
/*  #endif */

typedef	unsigned long	mhwfd_mask;
#define	MHWNFDBITS	(sizeof(mhwfd_mask) * NET_NBBY)	/* bits per mask */

#ifndef mhw_howmany
#define	mhw_howmany(x, y)	(((x) + ((y) - 1)) / (y))
#endif

typedef	struct mhwfd_set {
	mhwfd_mask	fds_bits[mhw_howmany(MHWFD_SETSIZE, MHWNFDBITS)];
} mhwfd_set;

extern void net_bcopy(const void *src0, void *dst0, register net_size_t length);
extern void net_bzero(void *dst0, net_size_t length);

#define	mhw_fdset_mask(n)	((mhwfd_mask)1 << ((n) % MHWNFDBITS))
#define	MHWFD_SET(n, p)	((p)->fds_bits[(n)/MHWNFDBITS] |= mhw_fdset_mask(n))
#define	MHWFD_CLR(n, p)	((p)->fds_bits[(n)/MHWNFDBITS] &= ~mhw_fdset_mask(n))
#define	MHWFD_ISSET(n, p)	((p)->fds_bits[(n)/MHWNFDBITS] & mhw_fdset_mask(n))
#define	MHWFD_COPY(f, t)	net_bcopy(f, t, sizeof(*(f)))
#define	MHWFD_ZERO(p)	net_bzero(p, sizeof(*(p)))

struct net_timeval;
struct net_file;
struct net_ucred;
int mhw_select(int nd, mhwfd_set *fd_in, mhwfd_set *fd_ou, mhwfd_set *fd_ex, struct net_timeval *tvp);
/*  int mhw_poll  (struct net_file *fp, int events, struct net_ucred *active_cred, unsigned long selector); */

#endif /* !_MHWSYS_SELECT_H_ */
#endif /* !WIN32 */
