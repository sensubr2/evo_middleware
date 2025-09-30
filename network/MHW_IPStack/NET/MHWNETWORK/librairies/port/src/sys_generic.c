/*
 * Copyright (c) 1982, 1986, 1989, 1993
 *	The Regents of the University of California.  All rights reserved.
 * (c) UNIX System Laboratories, Inc.
 * All or some portions of this file are derived from material licensed
 * to the University of California by American Telephone and Telegraph
 * Co. or Unix System Laboratories, Inc. and are reproduced herein with
 * the permission of UNIX System Laboratories, Inc.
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
 *	@(#)sys_generic.c	8.9 (Berkeley) 2/14/95
 */
#if !defined (WIN32)

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/uio.h>

/*
 * Read system call.
 */
int NetRead(int fd, char * buf, unsigned int nbyte, int flags) {
  	register struct net_file *fp = getFile (fd);
/*  	register struct net_filedesc *fdp = p->p_fd; */
	struct net_uio auio;
	struct net_iovec aiov;
	int cnt;
	int error = 0;
/*  #ifdef KTRACE */
/*  	struct iovec ktriov; */
/*  #endif */

/*  	if (((unsigned int)SCARG(uap, fd)) >= fdp->fd_nfiles || */
/*  	    (fp = fdp->fd_ofiles[SCARG(uap, fd)]) == NET_NULL || */
/*  	    (fp->f_flag & FREAD) == 0) */
/*  		return (NET_EBADF); */

	if (fp == NET_NULL)
	  return -1;
	aiov.iov_base   = (char *)buf;
	aiov.iov_len    = nbyte;
	auio.uio_iov    = &aiov;
	auio.uio_iovcnt = 1;
	auio.uio_resid  = nbyte;
	auio.uio_rw = NET_UIO_READ;
/*  	auio.uio_segflg = NET_UIO_USERSPACE; */
/*  	auio.uio_procp = p; */
/*  #ifdef KTRACE */
	/*
	 * if tracing, save a copy of iovec
	 */
/*  	if (KTRPOINT(p, KTR_GENIO)) */
/*  		ktriov = aiov; */
/*  #endif */
	cnt = (int)nbyte;
	if ((error = (*fp->f_ops->fo_read)(fp, &auio, flags)) != 0)
		if (auio.uio_resid != cnt && (error == NET_ERESTART ||
		    error == NET_EINTR || error == NET_EWOULDBLOCK))
			error = 0;
	cnt -= auio.uio_resid;
/*  #ifdef KTRACE */
/*  	if (KTRPOINT(p, KTR_GENIO) && error == 0) */
/*  		ktrgenio(p->p_tracep, SCARG(uap, fd), NET_UIO_READ, &ktriov, */
/*  		    cnt, error); */
/*  #endif */
/*  	*retval = cnt; */
	if (error)
	  return error;
	return cnt;
}

/*
 * Write system call
 */
int NetWrite(int fd, char* buf, unsigned int nbyte, int flags) {
	register struct net_file *fp = getFile (fd);
	struct net_uio auio;
	struct net_iovec aiov;
	int cnt, error = 0;

/*  	if (((unsigned int)SCARG(uap, fd)) >= fdp->fd_nfiles || */
/*  	    (fp = fdp->fd_ofiles[SCARG(uap, fd)]) == NET_NULL || */
/*  	    (fp->f_flag & FWRITE) == 0) */
/*  		return (NET_EBADF); */
	if (fp == NET_NULL)
	  return -1;
#ifdef SOCK_OPER
	  MhwTraces (0, "\n SOCKET WRITE : <socket desc=%d> / <data length :%d>\n", fd, nbyte);
#endif /* SOCK_OPER */
	aiov.iov_base = (char *)buf;
	aiov.iov_len = nbyte;
	auio.uio_iov = &aiov;
	auio.uio_iovcnt = 1;
	auio.uio_resid = nbyte;
	auio.uio_rw = NET_UIO_WRITE;
/*  	auio.uio_segflg = NET_UIO_USERSPACE; */
	cnt = (int)nbyte;
	if ((error = (*fp->f_ops->fo_write)(fp, &auio, flags)) != 0) {
		if (auio.uio_resid != cnt && (error == NET_ERESTART ||
		    error == NET_EINTR || error == NET_EWOULDBLOCK))
			error = 0;
/*  		if (error == NET_EPIPE) */
/*  			psignal(p, NET_SIGPIPE); */
	}
	cnt -= auio.uio_resid;
	if (error)
	  return error;
	return cnt;
}
#endif /* WIN32 */
