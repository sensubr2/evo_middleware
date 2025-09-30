/*
 * Copyright (c) 1982, 1986, 1990, 1993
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
 *	@(#)sys_socket.c	8.1 (Berkeley) 6/10/93
 * $FreeBSD: src/sys/kern/sys_socket.c,v 1.28.2.2 2001/02/26 04:23:16 jlemon Exp $
 */

#include <port/types.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <port/netfile.h>

#include <mhwsys/protosw.h>
#include <mhwsys/socket.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/filio.h>			/* XXX */
#include <mhwsys/sockio.h>
#include <mhwsys/uio.h>

#include <mhwcore/net/if.h>
#include <mhwcore/net/route.h>

/*
 * File operations on sockets.
 */
static int	soo_read  (struct net_file *fp, struct net_uio *uio,/* struct ucred *cred, */ int flags/*, struct proc *p */);
static int	soo_write (struct net_file *fp, struct net_uio *uio,/* struct ucred *cred,*/ int flags/*, struct proc *p */);
static int	soo_close (struct net_file *fp/*, struct proc *p */);
static int	soo_ioctl (struct net_file *fp, unsigned long cmd, char * data/*, struct proc *p*/);
static int	soo_poll (struct net_file *fp, int events, struct net_ucred *cred, unsigned long selector);
/*  int	soo_stat (struct net_file *fp, struct stat *ub, struct proc *p); */
/*  int	sokqfilter (struct net_file *fp, struct knote *kn); */

struct	net_fileops socketops = {
	soo_read,
	soo_write,
	soo_ioctl,
	soo_poll,
/* sokqfilter, soo_stat, */ 
	soo_close
};

int soo_read(struct net_file *fp, struct net_uio *uio,/*   struct ucred *cred, struct proc *p,*/ int flags) {
	struct socket *so = (struct socket *)fp->f_data;
	return so->so_proto->pr_usrreqs->pru_soreceive(so, 0, uio, 0, 0, 0);
}

int soo_write(struct net_file *fp, struct net_uio *uio,/*   struct ucred *cred, struct proc *p,*/ int flags) {
	struct socket *so = (struct socket *)fp->f_data;
	return so->so_proto->pr_usrreqs->pru_sosend(so, 0, uio, 0, 0, 0/*, uio->uio_procp */);
}

int soo_ioctl(struct net_file *fp, unsigned long cmd, register char * data/*, struct proc *p */) {
	register struct socket *so = (struct socket *)fp->f_data;

	switch (cmd) {

	case MHW_FIONBIO:
		if (*(int *)data)
			so->so_state |= SS_NBIO;
		else
			so->so_state &= ~SS_NBIO;
		return (0);

	case MHW_FIOASYNC:
		if (*(int *)data) {
			so->so_state |= SS_ASYNC;
			so->so_rcv.sb_flags |= SB_ASYNC;
			so->so_snd.sb_flags |= SB_ASYNC;
		} else {
			so->so_state &= ~SS_ASYNC;
			so->so_rcv.sb_flags &= ~SB_ASYNC;
			so->so_snd.sb_flags &= ~SB_ASYNC;
		}
		return (0);

	case MHW_FIONREAD:
		*(int *)data = so->so_rcv.sb_cc;
		return (0);

/*  	case FIOSETOWN: */
/*  		return (fsetown(*(int *)data, &so->so_sigio)); */

/*  	case FIOGETOWN: */
/*  		*(int *)data = fgetown(so->so_sigio); */
/*  		return (0); */

/*  	case SIOCSPGRP: */
/*  		return (fsetown(-(*(int *)data), &so->so_sigio)); */

/*  	case SIOCGPGRP: */
/*  		*(int *)data = -fgetown(so->so_sigio); */
/*  		return (0); */

	case SIOCATMARK:
		*(int *)data = (so->so_state&SS_RCVATMARK) != 0;
		return (0);
	}
	/*
	 * Interface/routing/protocol specific ioctls:
	 * interface and routing ioctls should have a
	 * different entry since a socket's unnecessary
	 */
	if (IOCGROUP(cmd) == 'i')
		return (ifioctl(so, cmd, data/*  , p */));
	if (IOCGROUP(cmd) == 'r')
		return (rtioctl(cmd, data/*  , p */));
	return ((*so->so_proto->pr_usrreqs->pru_control)(so, cmd, data, 0/*  , p */));
}

int soo_poll(struct net_file *fp, int events, struct net_ucred *cred, unsigned long selector) {
	struct socket *so = (struct socket *)fp->f_data;
	return so->so_proto->pr_usrreqs->pru_sopoll(so, events, cred, selector);
}

/*  int */
/*  soo_stat(fp, ub, p) */
/*  	struct net_file *fp; */
/*  	struct stat *ub; */
/*  	struct proc *p; */
/*  { */
/*  	struct socket *so = (struct socket *)fp->f_data; */

/*  	net_bzero((char *)ub, sizeof (*ub)); */
/*  	ub->st_mode = S_IFSOCK; */
	/*
	 * If SS_CANTRCVMORE is set, but there's still data left in the
	 * receive buffer, the socket is still readable.
	 */
/*  	if ((so->so_state & SS_CANTRCVMORE) == 0 || */
/*  	    so->so_rcv.sb_cc != 0) */
/*  		ub->st_mode |= S_IRUSR | S_IRGRP | S_IROTH; */
/*  	if ((so->so_state & SS_CANTSENDMORE) == 0) */
/*  		ub->st_mode |= S_IWUSR | S_IWGRP | S_IWOTH; */
/*  	ub->st_size = so->so_rcv.sb_cc; */
/*  	ub->st_uid = so->so_cred->cr_uid; */
/*  	ub->st_gid = so->so_cred->cr_gid; */
/*  	return ((*so->so_proto->pr_usrreqs->pru_sense)(so, ub)); */
/*  } */

extern struct net_fileops badfileops;

int soo_close(struct net_file *fp/*, struct proc *p*/) {
	int error = 0;

/*  	MhwTraces (1, "#NDS.FR# soo_close : desc=%d / socket=%x\n", fp->f_desc, (unsigned long)fp->f_data); */
	fp->f_ops = &badfileops;
	if (fp->f_data) {
		error = soclose((struct socket *)fp->f_data);
		fp->f_data = 0;
	}
	return (error);
}







