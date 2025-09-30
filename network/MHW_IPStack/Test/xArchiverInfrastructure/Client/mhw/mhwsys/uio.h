/*
 * Copyright (c) 1982, 1986, 1993, 1994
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
 *	@(#)uio.h	8.5 (Berkeley) 2/22/94
 * $FreeBSD: src/sys/sys/uio.h,v 1.11.2.1 2001/09/28 16:58:35 dillon Exp $
 */

#ifndef _MHWSYS_UIO_H_
#define	_MHWSYS_UIO_H_

/*
 * XXX
 * iov_base should be a void *.
 */
struct net_iovec {
	char	     *iov_base;	/* Base address. */
	net_size_t	 iov_len;	/* Length. */
};

enum	net_uio_rw { NET_UIO_READ, NET_UIO_WRITE };

/* Segment flag values. */
/*  enum net_uio_seg { */
/*  	NET_UIO_USERSPACE,		 *//* from user data space */
/*  	NET_UIO_SYSSPACE,		 *//* from system space */
/*  	NET_UIO_USERISPACE,		 *//* from user I space */
/*  	NET_UIO_NOCOPY		 *//* don't copy, already in object */
/*  }; */

/*  #ifdef _KERNEL */

struct net_uio {
	struct	net_iovec *uio_iov;
	int	uio_iovcnt;
	net_off_t	uio_offset;
	int	uio_resid;
/*  	enum	uio_seg uio_segflg; */
	enum	net_uio_rw uio_rw;
/*  	struct	proc *uio_procp; */
};

/*
 * Limits
 */
#define NET_UIO_MAXIOV	1024		/* max 1K of iov's */
#define NET_UIO_SMALLIOV	8		/* 8 on stack, else malloc */

/*  struct vm_object; */

/*  void	uio_yield (void); */
int	net_uiomove (char *, int, struct net_uio *);
/*  int	uiomoveco (char *, int, struct uio *, struct vm_object *); */
/*  int	uioread (int, struct uio *, struct vm_object *, int *); */

/*  #else  *//* !_KERNEL */

/*  #include <sys/cdefs.h> */

/*  __BEGIN_DECLS */
/*  net_size_t	readv (int, const struct iovec *, int); */
/*  net_size_t	writev (int, const struct iovec *, int); */
/*  __END_DECLS */

/*  #endif  *//* _KERNEL */

#endif /* !_MHWSYS_UIO_H_ */
