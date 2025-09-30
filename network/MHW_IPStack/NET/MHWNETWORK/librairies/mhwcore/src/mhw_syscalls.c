/*
 * Copyright (c) 1982, 1986, 1989, 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * sendfile(2) and related extensions:
 * Copyright (c) 1998, David Greenman. All rights reserved. 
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
 *	@(#)uipc_syscalls.c	8.4 (Berkeley) 2/21/94
 * $FreeBSD: src/sys/kern/uipc_syscalls.c,v 1.65.2.17 2003/04/04 17:11:16 tegge Exp $
 */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>


#include <mhwsys/filio.h>
#include <mhwsys/mbuf.h>
#include <mhwsys/protosw.h>
#include <mhwsys/socket.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/uio.h>
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
#include <mhwsys/ktrace.h>
#endif

#ifdef NET_DEBUG
/* pour les trces de debug */
#include <mhwcore/netinet/in.h>
#endif

extern int startup_done;
#define IS_NETWORK_UP() {\
    if (startup_done == 0) {\
        MhwTraces (0, "\n\t The Network Stack Is Down, You Have To Try To Initialize It First :-))\n"); \
        return -1; \
	}\
}

/*  static void sf_buf_init(void *arg); */
/*  SYSINIT(sock_sf, SI_SUB_MBUF, SI_ORDER_ANY, sf_buf_init, NET_NULL) */

static int sendit (int s, struct msghdr *mp, int flags);
static int recvit (int s, struct msghdr *mp, char * namelenp);
  
static int accept1 (int sd, char * name, int *anamelen, int compat);
/*  static int do_sendfile (struct sendfile_args *uap, int compat); */
static int getsockname1 (int fdes, char * asa, int *alen, int compat);
static int getpeername1 (int	fdes, char * asa, int *alen, int compat);

/*  static SLIST_HEAD(, sf_buf) sf_freelist; */
/*  static unsigned int sf_base; */
/*  static struct sf_buf *sf_bufs; */
/*  static int sf_buf_alloc_want; */

/*
 * System call interface to the socket abstraction.
 */
#if defined(COMPAT_43) || defined(COMPAT_SUNOS)
#define COMPAT_OLDSOCK
#endif

static __inline int fioctl( struct net_file *fp, unsigned long com, char *data) {
	int error;

	net_fhold(fp);
	error = (*fp->f_ops->fo_ioctl)(fp, com, data);
	net_fdrop(fp);
	return (error);
}

extern	struct net_fileops socketops; /* socket operations */
extern  struct net_filedesc *fdp; /* file descriptor table */

int mhw_socket (
	   int domain,
	   int type,
	   int protocol
) {
/*  	struct net_filedesc *fdp = p->p_fd; */
	struct socket *so;
	struct net_file *fp;
	int fd, error;

	IS_NETWORK_UP();
	error = net_falloc(&fp, &fd);
	if (error)
		return (error);
	net_fhold(fp);
	error = socreate(domain, &so, type, protocol);
	if (error) {
		if (fdp->fd_ofiles[fd] == fp) {
			fdp->fd_ofiles[fd] = NET_NULL;
			net_fdrop(fp);
		}
	} else {
		fp->f_data = (char *)so;
		fp->f_flag = MHW_FREAD | MHW_FWRITE;
		fp->f_ops = &socketops;
		fp->f_type = MHW_DTYPE_SOCKET;

		/* valeur de retour */
/*  		p->p_retval[0] = fd; */
		error = fd;
#ifdef DBG_SELECT
		MhwTraces (1, "socket creation : (FLGS [so:%x]): {R:%x / W:%x}\n", so, (so)->so_rcv.sb_flags, (so)->so_snd.sb_flags);
#endif
	}
	net_fdrop(fp);
/*  	MhwTraces (1, "#NDS.FR# mhw_socket call : <desc=%d / socket object=0x%x ###\n", fd, so); */
	return (error);
}

int	mhw_bind (int s, const struct sockaddr *name , unsigned int namelen) {
/*  int bind (int s, char * name, int namelen) { */
	struct net_file *fp;
	struct sockaddr *sa;
	int error;

	error = holdsock(fdp, s, &fp);
	if (error)
		return error;
	error = getsockaddr(&sa, (char *)name, namelen);
	if (error) {
		net_fdrop(fp);
		return (error);
	}
	error = sobind((struct socket *)fp->f_data, sa);
	/**/
	net_memcpy((char *)name, (char *)sa, sizeof (struct sockaddr)); /* me : à verifier s'il faut le faire */
	/**/
	FREE(sa/*  , M_SONAME */);
	net_fdrop(fp);
	return (error);
}

int mhw_listen(int s, int backlog) {
	struct net_file *fp;
	int error;

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);
	error = solisten((struct socket *)fp->f_data, backlog);
	net_fdrop(fp);
	return(error);
}

static int accept1(int sd, char * name, int *anamelen, int compat) {
/*  	struct net_filedesc *fdp = p->p_fd; */
	struct net_file *lfp = NET_NULL;
	struct net_file *nfp = NET_NULL;
	struct sockaddr *sa;
	int namelen, error, s;
	struct socket *head, *so;
	int fd;
	unsigned int fflag;		/* type must match fp->f_flag */
	int tmp = 0;

	int retval = 0; /* valeur de retour : descripteur de socket*/

	if (name) {
		net_memcpy((char *)&namelen, (char *)anamelen, sizeof (namelen));
		if (namelen < 0)
			return (NET_EINVAL);
	}
	error = holdsock(fdp, sd, &lfp);
	if (error)
		return (error);
	s = splnet();
	head = (struct socket *)lfp->f_data;
	if ((head->so_options & SO_ACCEPTCONN) == 0) {
		splx(s);
		error = NET_EINVAL;
		goto done;
	}
	while (TAILQ_EMPTY(&head->so_comp) && head->so_error == 0) {
		if (head->so_state & SS_CANTRCVMORE) {
			head->so_error = NET_ECONNABORTED;
			break;
		}
		if ((head->so_state & SS_NBIO) != 0) {
			head->so_error = NET_EWOULDBLOCK;
			break;
		}
		error = WaitEvent((void*)head->connection_sync, 0, "accept", 0);
		if (error) {
			splx(s);
			goto done;
		}
	}
	if (head->so_error) {
		error = head->so_error;
		head->so_error = 0;
		splx(s);
		goto done;
	}

	/*
	 * At this point we know that there is at least one connection
	 * ready to be accepted. Remove it from the queue prior to
	 * allocating the file descriptor for it since net_falloc() may
	 * block allowing another process to accept the connection
	 * instead.
	 */
	so = TAILQ_FIRST(&head->so_comp);
	TAILQ_REMOVE(&head->so_comp, so, so_list);
	head->so_qlen--;

	fflag = lfp->f_flag;
	error = net_falloc(&nfp, &fd);
	if (error) {
		/*
		 * Probably ran out of file descriptors. Put the
		 * unaccepted connection back onto the queue and
		 * do another wakeup so some other process might
		 * have a chance at it.
		 */
		TAILQ_INSERT_HEAD(&head->so_comp, so, so_list);
		head->so_qlen++;
		SendOneEvent ((void*)head->connection_sync);
		splx(s);
		goto done;
	}
	net_fhold(nfp);

/*  	p->p_retval[0] = fd; */
	retval = fd;

	/* connection has been removed from the listen queue */
/*  	KNOTE(&head->so_rcv.sb_sel.si_note, 0); */

	so->so_state &= ~SS_COMP;
	so->so_head = NET_NULL;
/*  	if (head->so_sigio != NET_NULL) */
/*  		fsetown(fgetown(head->so_sigio), &so->so_sigio); */

	nfp->f_data = (char *)so;
	nfp->f_flag = fflag;
	nfp->f_ops = &socketops;
	nfp->f_type = MHW_DTYPE_SOCKET;
	/* Sync socket nonblocking/async state with file flags */
	tmp = fflag & MHW_FNONBLOCK;
	(void) fioctl(nfp, MHW_FIONBIO, (char *)&tmp/*  , p */);
	tmp = fflag & MHW_FASYNC;
	(void) fioctl(nfp, MHW_FIOASYNC, (char *)&tmp/*  , p */);
	sa = 0;
	error = soaccept(so, &sa);
	if (error) {
		/*
		 * return a namelen of zero for older code which might
	 	 * ignore the return value from accept.
		 */	
		if (name != NET_NULL) {
			namelen = 0;
			net_memcpy ((char *)anamelen, (char *)&namelen, sizeof(*anamelen));
		}
		goto noconnection;
	}
	if (sa == NET_NULL) {
		namelen = 0;
		if (name)
			goto gotnoname;
		splx(s);
		error = 0;
		goto done;
	}
	if (name) {
		/* check sa_len before it is destroyed */
		if (namelen > sa->sa_len)
			namelen = sa->sa_len;
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
		if (compat)
			((struct osockaddr *)sa)->sa_family = sa->sa_family;
#endif
/*  		error = copyout(sa, (char *)name, (unsigned int)namelen); */
		net_memcpy ((char *)name, sa, (unsigned int)namelen);
gotnoname:
		net_memcpy ((char *)anamelen, (char *)&namelen, sizeof (*anamelen));
		error = 0;
	}
noconnection:
	if (sa)
		FREE(sa/*  , M_SONAME */);

	/*
	 * close the new descriptor, assuming someone hasn't ripped it
	 * out from under us.
	 */
	if (error) {
		if (fdp->fd_ofiles[fd] == nfp) {
			fdp->fd_ofiles[fd] = NET_NULL;
			net_fdrop(nfp);
		}
	}
	splx(s);

	/*
	 * Release explicitly held references before returning.
	 */
done:
	if (nfp != NET_NULL)
		net_fdrop(nfp);
	net_fdrop(lfp);

	if (error == 0)
	  return retval;

	return (error);
}

int	mhw_accept (int sd, struct sockaddr *name, unsigned int *anamelen) {
/*  int accept(int sd, char * name, int *anamelen) { */
	return (accept1(sd, (char *)name, anamelen, 0));
}

#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int
oaccept(int sd, char * name, int *anamelen) {

	return (accept1(sd, name, anamelen, 1));
}
#endif /* COMPAT_OLDSOCK */

int	mhw_connect (int sd, const struct sockaddr *name, unsigned int namelen) {
/*  int connect (int sd, char * name, int namelen) { */
	struct net_file *fp;
	register struct socket *so;
	struct sockaddr *sa;
	int error, s;

	error = holdsock(fdp, sd, &fp);
	if (error)
		return (error);
	so = (struct socket *)fp->f_data;
	if ((so->so_state & SS_NBIO) && (so->so_state & SS_ISCONNECTING)) {
		error = NET_EALREADY;
		goto done;
	}
	error = getsockaddr(&sa, (char *)name, namelen);
	if (error)
		goto done;
	error = soconnect(so, sa);
	if (error)
		goto bad;
	if ((so->so_state & SS_NBIO) && (so->so_state & SS_ISCONNECTING)) {
		FREE(sa/*  , M_SONAME */);
		error = NET_EINPROGRESS;
		goto done;
	}
	s = splnet();
	while ((so->so_state & SS_ISCONNECTING) && so->so_error == 0) {
		error = WaitEvent((void*)so->connection_sync, 0, "connec", so->so_timeo);
		if (error)
			break;
	}
	if (error == 0) {
		error = so->so_error;
		so->so_error = 0;
	}
	splx(s);
bad:
	so->so_state &= ~SS_ISCONNECTING;
	FREE(sa/*  , M_SONAME */);
	if (error == NET_ERESTART)
		error = NET_EINTR;
done:
#ifdef NET_DEBUG
	if (error == 0) {
	  unsigned long serv_addr = ((struct sockaddr_in*)name)->sin_addr.s_addr;
	  
	  MhwTraces (1, "connection done => server address = <%3d.%3d.%3d.%3d>\n", 
		((char*)(&serv_addr))[0] & 0x00FF, ((char*)(&serv_addr))[1] & 0x00FF, ((char*)(&serv_addr))[2] & 0x00FF, ((char*)(&serv_addr))[3] & 0x00FF);
	}
#endif

	net_fdrop(fp);
	return (error);
}

int mhw_socketpair(int domain, int type, int protocol, int *rsv) {
/*  	register struct net_filedesc *fdp = p->p_fd; */
	struct net_file *fp1, *fp2;
	struct socket *so1, *so2;
	int fd, error, sv[2];

	error = socreate(domain, &so1, type, protocol);
	if (error)
		return (error);
	error = socreate(domain, &so2, type, protocol);
	if (error)
		goto free1;
	error = net_falloc(&fp1, &fd);
	if (error)
		goto free2;
	net_fhold(fp1);
	sv[0] = fd;
	fp1->f_data = (char *)so1;
	error = net_falloc(&fp2, &fd);
	if (error)
		goto free3;
	net_fhold(fp2);
	fp2->f_data = (char *)so2;
	sv[1] = fd;
	error = soconnect2(so1, so2);
	if (error)
		goto free4;
	if (type == SOCK_DGRAM) {
		/*
		 * Datagram socket connection is asymmetric.
		 */
		 error = soconnect2(so2, so1);
		 if (error)
			goto free4;
	}
	fp1->f_flag = fp2->f_flag = MHW_FREAD | MHW_FWRITE;
	fp1->f_ops = fp2->f_ops = &socketops;
	fp1->f_type = fp2->f_type = MHW_DTYPE_SOCKET;
	net_memcpy ((char *)rsv, (char *)sv, 2 * sizeof (int));
	net_fdrop(fp1);
	net_fdrop(fp2);
	return (0);
free4:
	if (fdp->fd_ofiles[sv[1]] == fp2) {
		fdp->fd_ofiles[sv[1]] = NET_NULL;
		net_fdrop(fp2);
	}
	net_fdrop(fp2);
free3:
	if (fdp->fd_ofiles[sv[0]] == fp1) {
		fdp->fd_ofiles[sv[0]] = NET_NULL;
		net_fdrop(fp1);
	}
	net_fdrop(fp1);
free2:
	(void)soclose(so2);
free1:
	(void)soclose(so1);
	return (error);
}

static int
sendit(s, mp, flags)
	int s;
	register struct msghdr *mp;
	int flags;
{
	struct net_file *fp;
	struct net_uio auio;
	register struct net_iovec *iov;
	register int i;
	struct mbuf *control;
	struct sockaddr *to;
	int len, error;
	struct socket *so;
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	struct net_iovec *ktriov = NET_NULL;
	struct net_uio ktruio;
#endif

	int retval = 0;

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);
	auio.uio_iov = mp->msg_iov;
	auio.uio_iovcnt = mp->msg_iovlen;
/*  	auio.uio_segflg = NET_UIO_USERSPACE; */
	auio.uio_rw = NET_UIO_WRITE;
/*  	auio.uio_procp = p; */
	auio.uio_offset = 0;			/* XXX */
	auio.uio_resid = 0;
	iov = mp->msg_iov;
	for (i = 0; i < mp->msg_iovlen; i++, iov++) {
		if ((auio.uio_resid += iov->iov_len) < 0) {
			net_fdrop(fp);
			return (NET_EINVAL);
		}
	}
	if (mp->msg_name) {
		error = getsockaddr(&to, mp->msg_name, mp->msg_namelen);
		if (error) {
			net_fdrop(fp);
			return (error);
		}
	} else {
		to = 0;
	}
	if (mp->msg_control) {
		if (mp->msg_controllen < sizeof(struct cmsghdr)
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
		    && mp->msg_flags != MSG_COMPAT
#endif
		) {
			error = NET_EINVAL;
			goto bad;
		}
		error = sockargs(&control, mp->msg_control,
		    mp->msg_controllen, MT_CONTROL);
		if (error)
			goto bad;
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
		if (mp->msg_flags == MSG_COMPAT) {
			register struct cmsghdr *cm;

			M_PREPEND(control, sizeof(*cm), M_WAIT);
			if (control == 0) {
				error = NET_ENOBUFS;
				goto bad;
			} else {
				cm = mtod(control, struct cmsghdr *);
				cm->cmsg_len = control->m_len;
				cm->cmsg_level = SOL_SOCKET;
				cm->cmsg_type = SCM_RIGHTS;
			}
		}
#endif
	} else {
		control = 0;
	}
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	if (KTRPOINT(p, KTR_GENIO)) {
		int iovlen = auio.uio_iovcnt * sizeof (struct net_iovec);

		MALLOC(ktriov, struct net_iovec *, iovlen, M_TEMP, M_WAITOK);
		ByteCopy((char *)auio.uio_iov, (char *)ktriov, iovlen);
		ktruio = auio;
	}
#endif
	len = auio.uio_resid;
	so = (struct socket *)fp->f_data;
	error = so->so_proto->pr_usrreqs->pru_sosend(so, to, &auio, 0, control, flags);
	if (error) {
		if (auio.uio_resid != len && (error == NET_ERESTART ||
		    error == NET_EINTR || error == NET_EWOULDBLOCK))
			error = 0;
/*  		if (error == NET_EPIPE) */
/*  			psignal(p, SIGPIPE); */
	}
	if (error == 0)
/*  		p->p_retval[0] = len - auio.uio_resid; */
	  retval = len - auio.uio_resid;

#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	if (ktriov != NET_NULL) {
		if (error == 0) {
			ktruio.uio_iov = ktriov;
			ktruio.uio_resid = p->p_retval[0];
			ktrgenio(p->p_tracep, s, NET_UIO_WRITE, &ktruio, error);
		}
		FREE(ktriov/*  , M_TEMP */);
	}
#endif
bad:
	net_fdrop(fp);
	if (to)
		FREE(to/*  , M_SONAME */);
	if (error == 0)
	  return retval;
	return (error);
}

int mhw_sendto (int s, const char* buf, net_size_t len, int flags, const struct sockaddr * to, unsigned int tolen) {
	struct msghdr msg;
	struct net_iovec aiov;

	msg.msg_name = (char *)to;
	msg.msg_namelen = tolen;
	msg.msg_iov = &aiov;
	msg.msg_iovlen = 1;
	msg.msg_control = 0;
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
	msg.msg_flags = 0;
#endif
	aiov.iov_base = (char*)buf;
	aiov.iov_len = len;
	return (sendit(s, &msg, flags));
}

#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int osend(int s, char * buf, int len, int flags) {
	struct msghdr msg;
	struct net_iovec aiov;

	msg.msg_name = 0;
	msg.msg_namelen = 0;
	msg.msg_iov = &aiov;
	msg.msg_iovlen = 1;
	aiov.iov_base = buf;
	aiov.iov_len = len;
	msg.msg_control = 0;
	msg.msg_flags = 0;
	return (sendit(s, &msg, flags));
}

int osendmsg(int s, char * amsg, int flags) {
	struct msghdr msg;
	struct net_iovec aiov[NET_UIO_SMALLIOV], *iov;
	int error;

	net_memcpy ((char *)&msg, amsg, sizeof (struct omsghdr));
	if ((unsigned int)msg.msg_iovlen >= NET_UIO_SMALLIOV) {
	  if ((unsigned int)msg.msg_iovlen >= NET_UIO_MAXIOV) {
		MhwTraces (0, "osendmsg : iovlen = %d / NET_UIO_MAXIOV = %d\n", msg.msg_iovlen, NET_UIO_MAXIOV);
		return (NET_EMSGSIZE);
	  }
		MALLOC(iov, struct net_iovec *,
		      sizeof(struct net_iovec) * (unsigned int)msg.msg_iovlen/*  , M_IOV, */
/*  		      M_WAITOK */);
	} else
		iov = aiov;
	net_memcpy ((char *)iov, (char *)msg.msg_iov, (unsigned)(msg.msg_iovlen * sizeof (struct net_iovec)));
	msg.msg_flags = MSG_COMPAT;
	msg.msg_iov = iov;
	error = sendit(s, &msg, flags);
done:
	if (iov != aiov)
		FREE(iov/*  , M_IOV */);
	return (error);
}
#endif

int mhw_sendmsg (int s, const struct msghdr *amsg, int flags) {
/*  int sendmsg(int	s, char * amsg, int flags) { */
	struct msghdr msg;
	struct net_iovec aiov[NET_UIO_SMALLIOV], *iov;
	int error;

	net_memcpy ((char *)&msg, (char *)amsg, sizeof (msg));
	if ((unsigned int)msg.msg_iovlen >= NET_UIO_SMALLIOV) {
	  if ((unsigned int)msg.msg_iovlen >= NET_UIO_MAXIOV) {
		MhwTraces (0, "mhw_sendmsg : iovlen = %d / NET_UIO_MAXIOV = %d\n", msg.msg_iovlen, NET_UIO_MAXIOV);
		return (NET_EMSGSIZE);
	  }
		MALLOC(iov, struct net_iovec *,
		       sizeof(struct net_iovec) * (unsigned int)msg.msg_iovlen/* , M_IOV*/, M_WAITOK);
	} else
		iov = aiov;

/*  	if (msg.msg_iovlen && */
/*  	    (error = copyin((char *)msg.msg_iov, (char *)iov, (unsigned)(msg.msg_iovlen * sizeof (struct net_iovec))))) */
/*  		goto done; */
	net_memcpy ((char *)iov, (char *)msg.msg_iov, (unsigned)(msg.msg_iovlen * sizeof (struct net_iovec)));

	msg.msg_iov = iov;
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
	msg.msg_flags = 0;
#endif
	error = sendit(s, &msg, flags);
/*  done: */
	if (iov != aiov)
		FREE(iov/*  , M_IOV */);
	return (error);
}

static int
recvit(s, mp, namelenp)
/*  	register struct proc *p; */
	int s;
	register struct msghdr *mp;
	char * namelenp;
{
	struct net_file *fp;
	struct net_uio auio;
	register struct net_iovec *iov;
	register int i;
	int len, error;
	struct mbuf *m, *control = 0;
	char * ctlbuf;
	struct socket *so;
	struct sockaddr *fromsa = 0;
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	struct net_iovec *ktriov = NET_NULL;
	struct net_uio ktruio;
#endif

	int retval = 0;

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);
	auio.uio_iov = mp->msg_iov;
	auio.uio_iovcnt = mp->msg_iovlen;
/*  	auio.uio_segflg = UIO_USERSPACE; */
	auio.uio_rw = NET_UIO_READ;
/*  	auio.uio_procp = p; */
	auio.uio_offset = 0;			/* XXX */
	auio.uio_resid = 0;
	iov = mp->msg_iov;
	for (i = 0; i < mp->msg_iovlen; i++, iov++) {
		if ((auio.uio_resid += iov->iov_len) < 0) {
			net_fdrop(fp);
			return (NET_EINVAL);
		}
	}
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	if (KTRPOINT(p, KTR_GENIO)) {
		int iovlen = auio.uio_iovcnt * sizeof (struct net_iovec);

		MALLOC(ktriov, struct net_iovec *, iovlen, M_TEMP, M_WAITOK);
		ByteCopy((char *)auio.uio_iov, (char *)ktriov, iovlen);
		ktruio = auio;
	}
#endif
	len = auio.uio_resid;
	so = (struct socket *)fp->f_data;
	error = so->so_proto->pr_usrreqs->pru_soreceive(so, &fromsa, &auio,
	    (struct mbuf **)0, mp->msg_control ? &control : (struct mbuf **)0,
	    &mp->msg_flags);
	if (error) {
		if (auio.uio_resid != len && (error == NET_ERESTART ||
		    error == NET_EINTR || error == NET_EWOULDBLOCK))
			error = 0;
	}
#ifdef KTRACE
/* au cas ou !! */ variable non définie; 
	if (ktriov != NET_NULL) {
		if (error == 0) {
			ktruio.uio_iov = ktriov;
			ktruio.uio_resid = len - auio.uio_resid;
			ktrgenio(p->p_tracep, s, NET_UIO_READ, &ktruio, error);
		}
		FREE(ktriov, M_TEMP);
	}
#endif
	if (error)
		goto out;

/*  	p->p_retval[0] = len - auio.uio_resid; */
	retval = len - auio.uio_resid;

	if (mp->msg_name) {
		len = mp->msg_namelen;
		if (len <= 0 || fromsa == 0)
			len = 0;
		else {
#ifndef MIN
#define MIN(a,b) ((a)>(b)?(b):(a))
#endif
			/* save sa_len before it is destroyed by MSG_COMPAT */
			len = MIN(len, fromsa->sa_len);
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
			if (mp->msg_flags & MSG_COMPAT)
				((struct osockaddr *)fromsa)->sa_family =
				    fromsa->sa_family;
#endif
			net_memcpy ((char *)mp->msg_name, fromsa, (unsigned)len);
			error = 0;
		}
		mp->msg_namelen = len;
		net_memcpy (namelenp, (char *)&len, sizeof (int));
	}
	if (mp->msg_control) {
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
		/*
		 * We assume that old recvmsg calls won't receive access
		 * rights and other control info, esp. as control info
		 * is always optional and those options didn't exist in 4.3.
		 * If we receive rights, trim the cmsghdr; anything else
		 * is tossed.
		 */
		if (control && mp->msg_flags & MSG_COMPAT) {
			if (mtod(control, struct cmsghdr *)->cmsg_level !=
			    SOL_SOCKET ||
			    mtod(control, struct cmsghdr *)->cmsg_type !=
			    SCM_RIGHTS) {
				mp->msg_controllen = 0;
				goto out;
			}
			control->m_len -= sizeof (struct cmsghdr);
			control->m_data += sizeof (struct cmsghdr);
		}
#endif
		len = mp->msg_controllen;
		m = control;
		mp->msg_controllen = 0;
		ctlbuf = (char *) mp->msg_control;

		while (m && len > 0) {
			unsigned int tocopy;

			if (len >= m->m_len) 
				tocopy = m->m_len;
			else {
				mp->msg_flags |= MSG_CTRUNC;
				tocopy = len;
			}
		
			net_memcpy (ctlbuf, (char *)mtod(m, char *), tocopy);
			error = 0;
			ctlbuf += tocopy;
			len -= tocopy;
			m = m->m_next;
		}
		mp->msg_controllen = ctlbuf - (char *)mp->msg_control;
	}
out:
	net_fdrop(fp);
	if (fromsa)
		FREE(fromsa/*  , M_SONAME */);
	if (control)
		m_freem(control);
	if (error == 0)
	  return retval;
	return (error);
}

int mhw_recvfrom (int s, char * buf, net_size_t len, int flags, struct sockaddr *from, unsigned int *fromlenaddr) {
/*  int recvfrom(int s, char * buf, net_size_t len, int flags, char * from, int *fromlenaddr) { */
	struct msghdr msg;
	struct net_iovec aiov;
/*  	int error; */

	if (fromlenaddr)
		net_memcpy((char *)&msg.msg_namelen, (char *)fromlenaddr, sizeof (msg.msg_namelen));
	else
		msg.msg_namelen = 0;
	msg.msg_name = from;
	msg.msg_iov = &aiov;
	msg.msg_iovlen = 1;
	aiov.iov_base = (char *)buf;
	aiov.iov_len = len;
	msg.msg_control = 0;
	msg.msg_flags = flags;
	return (recvit(s, &msg, (char *)fromlenaddr));
}

#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int
orecvfrom(int s, char * buf, net_size_t len, int flags, char * from, int *fromlenaddr) {
	flags |= MSG_COMPAT;
	return (recvfrom(s, buf, len, flags, from, fromlenaddr));
}
#endif


#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int orecv(int s, char * buf, int len, int flags) {
	struct msghdr msg;
	struct net_iovec aiov;

	msg.msg_name = 0;
	msg.msg_namelen = 0;
	msg.msg_iov = &aiov;
	msg.msg_iovlen = 1;
	aiov.iov_base = buf;
	aiov.iov_len = len;
	msg.msg_control = 0;
	msg.msg_flags = flags;
	return (recvit(s, &msg, (char *)0));
}

/*
 * Old recvmsg.  This code takes advantage of the fact that the old msghdr
 * overlays the new one, missing only the flags, and with the (old) access
 * rights where the control fields are now.
 */
int
orecvmsg(int s, struct omsghdr *msg, int flags) {
	struct msghdr msg;
	struct net_iovec aiov[UIO_SMALLIOV], *iov;
	int error;

	net_memcpy((char *)&msg, (char *)amsg, sizeof (struct omsghdr));
	if ((unsigned int)msg.msg_iovlen >= UIO_SMALLIOV) {
		if ((unsigned int)msg.msg_iovlen >= UIO_MAXIOV)
			return (NET_EMSGSIZE);
		MALLOC(iov, struct net_iovec *,
		      sizeof(struct net_iovec) * (unsigned int)msg.msg_iovlen/*  , M_IOV, */
/*  		      M_WAITOK */);
	} else
		iov = aiov;
	msg.msg_flags = flags | MSG_COMPAT;
	net_memcpy ((char *)iov, (char *)msg.msg_iov, (unsigned)(msg.msg_iovlen * sizeof (struct net_iovec)));
	msg.msg_iov = iov;
	error = recvit(s, &msg, (char *)&amsg->msg_namelen);

	if (msg.msg_controllen && error == 0) {
		net_memcpy ((char *)&amsg->msg_accrightslen, (char *)&msg.msg_controllen, sizeof (int));
	}
done:
	if (iov != aiov)
		FREE(iov/*  , M_IOV */);
	return (error);
}
#endif

int mhw_recvmsg(int	s, struct msghdr *amsg, int flags) {
	struct msghdr msg;
	struct net_iovec aiov[NET_UIO_SMALLIOV], *uiov, *iov;
	register int error;

	net_memcpy ((char *)&msg, (char *)amsg, sizeof (msg));
	if ((unsigned int)msg.msg_iovlen >= NET_UIO_SMALLIOV) {
		if ((unsigned int)msg.msg_iovlen >= NET_UIO_MAXIOV)
			return (NET_EMSGSIZE);
		MALLOC(iov, struct net_iovec *, sizeof(struct net_iovec) * (unsigned int)msg.msg_iovlen/* , M_IOV*/, M_WAITOK);
	} else
		iov = aiov;
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
	msg.msg_flags = flags &~ MSG_COMPAT;
#else
	msg.msg_flags = flags;
#endif
	uiov = msg.msg_iov;
	msg.msg_iov = iov;
	net_memcpy ((char *)iov, (char *)uiov, (unsigned)(msg.msg_iovlen * sizeof (struct net_iovec)));
	error = recvit(s, &msg, (char *)0);
	if (!error) {
		msg.msg_iov = uiov;
		net_memcpy ((char *)amsg, (char *)&msg, sizeof(msg));
	}
/*  done: */
	if (iov != aiov)
		FREE(iov/*  , M_IOV */);
	return (error);
}

int mhw_shutdown(int s, int how) {
	struct net_file *fp;
	int error;

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);
/* 	MhwTraces (0, "#NDF.FR# mhw_shutdown : desc=%d / so=0x%08x\n", s, (unsigned long)fp->f_data); */
	error = soshutdown((struct socket *)fp->f_data, how);
	net_fdrop(fp);
	return(error);
}

int	mhw_setsockopt (int s, int level, int name, const char * val, unsigned int valsize) {
/*  int setsockopt(int s, int level, int name, char * val, int valsize) { */
	struct net_file *fp;
	struct sockopt sopt;
	int error;

	if (val == 0 && valsize != 0)
		return (NET_EFAULT);
/*  	if (valsize < 0) */
/*  		return (NET_EINVAL); */

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);

	sopt.sopt_dir = SOPT_SET;
	sopt.sopt_level = level;
	sopt.sopt_name = name;
	sopt.sopt_val = (char*)val;
	sopt.sopt_valsize = valsize;
/*  	sopt.sopt_p = p; */
	error = sosetopt((struct socket *)fp->f_data, &sopt);
	net_fdrop(fp);
	return(error);
}

int	mhw_getsockopt (int s, int level, int name, char * val, unsigned int *avalsize) {
/*  int getsockopt(int	s, int level, int name, char * val, int *avalsize) { */
	int	valsize, error;
	struct	net_file *fp;
	struct	sockopt sopt;

	error = holdsock(fdp, s, &fp);
	if (error)
		return (error);
	if (val) {
		net_memcpy((char *)&valsize, (char *)avalsize, sizeof (valsize));
		if (valsize < 0) {
			net_fdrop(fp);
			return (NET_EINVAL);
		}
	} else {
		valsize = 0;
	}

	sopt.sopt_dir = SOPT_GET;
	sopt.sopt_level = level;
	sopt.sopt_name = name;
	sopt.sopt_val = val;
	sopt.sopt_valsize = (net_size_t)valsize; /* checked non-negative above */
/*  	sopt.sopt_p = p; */

	error = sogetopt((struct socket *)fp->f_data, &sopt);
	if (error == 0) {
		valsize = sopt.sopt_valsize;
		net_memcpy ((char *)avalsize, (char *)&valsize, sizeof (valsize));
	}
	net_fdrop(fp);
	return (error);
}

/*
 * Get socket name.
 */
static int getsockname1(int fdes, char * asa, int *alen, int compat) {
	struct net_file *fp;
	register struct socket *so;
	struct sockaddr *sa;
	int len, error = 0;

	error = holdsock(fdp, fdes, &fp);
	if (error)
		return (error);
	net_memcpy ((char *)&len, (char *)alen, sizeof (len));
	if (len < 0) {
		net_fdrop(fp);
		return (NET_EINVAL);
	}
	so = (struct socket *)fp->f_data;
	sa = 0;
	error = (*so->so_proto->pr_usrreqs->pru_sockaddr)(so, &sa);
	if (error)
		goto bad;
	if (sa == 0) {
		len = 0;
		goto gotnothing;
	}

	len = MIN(len, sa->sa_len);
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
	if (compat)
		((struct osockaddr *)sa)->sa_family = sa->sa_family;
#endif
	error = 0;
	net_memcpy ((char *)asa, sa, (unsigned int)len);
gotnothing:
	net_memcpy ((char *)alen, (char *)&len, sizeof (len));
bad:
	if (sa)
		FREE(sa/*  , M_SONAME */);
	net_fdrop(fp);
	return (error);
}

int	mhw_getsockname (int fdes, struct sockaddr *asa, unsigned int *alen) {
/*  int getsockname(int fdes, char * asa, int *alen) { */
	return (getsockname1(fdes, (char *)asa, alen, 0));
}

#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int ogetsockname(int fdes, char * asa, int *alen) {
	return (getsockname1(fdes, asa, alen, 1));
}
#endif /* COMPAT_OLDSOCK */

/*
 * Get name of peer for connected socket.
 */
static int getpeername1(int	fdes, char * asa, int *alen, int compat) {
	struct net_file *fp;
	register struct socket *so;
	struct sockaddr *sa;
	int len, error;

	error = holdsock(fdp, fdes, &fp);
	if (error)
		return (error);
	so = (struct socket *)fp->f_data;
	if ((so->so_state & (SS_ISCONNECTED|SS_ISCONFIRMING)) == 0) {
		net_fdrop(fp);
		return (NET_ENOTCONN);
	}
	net_memcpy ((char *)&len, (char *)alen, sizeof (len));
	if (len < 0) {
		net_fdrop(fp);
		return (NET_EINVAL);
	}
	sa = 0;
	error = (*so->so_proto->pr_usrreqs->pru_peeraddr)(so, &sa);
	if (error)
		goto bad;
	if (sa == 0) {
		len = 0;
		goto gotnothing;
	}
	len = MIN(len, sa->sa_len);
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
	if (compat)
		((struct osockaddr *)sa)->sa_family =
		    sa->sa_family;
#endif
	net_memcpy ((char *)asa, sa, (unsigned int)len);
gotnothing:
	net_memcpy ((char *)alen, (char *)&len, sizeof (len));
bad:
	if (sa)
		FREE(sa/*  , M_SONAME */);
	net_fdrop(fp);
	return (error);
}

int	mhw_getpeername (int fdes, struct sockaddr *asa, unsigned int *alen) {
/*  int getpeername(int	fdes, char * asa, int *alen) { */
	return (getpeername1(fdes, (char *)asa, alen, 0));
}

#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
int
ogetpeername (int	fdes, char * asa, int *alen) {
	/* XXX uap should have type `getpeername_args *' to begin with. */
	return (getpeername1(fdes, asa, alen, 1));
}
#endif /* COMPAT_OLDSOCK */

int
sockargs(mp, buf, buflen, type)
	struct mbuf **mp;
	char * buf;
	int buflen, type;
{
	register struct sockaddr *sa;
	register struct mbuf *m;
	int error = 0;

	if ((unsigned int)buflen > MLEN) {
#ifdef COMPAT_OLDSOCK
/* au cas ou !! */ variable non définie; 
		if (type == MT_SONAME && (unsigned int)buflen <= 112)
			buflen = MLEN;		/* unix domain compat. hack */
		else
#endif
		return (NET_EINVAL);
	}
	m = m_get(M_WAIT, type);
	if (m == NET_NULL)
		return (NET_ENOBUFS);
	m->m_len = buflen;
	net_memcpy (mtod(m, char *), buf, (unsigned int)buflen);
	*mp = m;
	if (type == MT_SONAME) {
	  sa = mtod(m, struct sockaddr *);
	  
#if defined(COMPAT_OLDSOCK) && NET_BYTE_ORDER != NET_BIG_ENDIAN
	  if (sa->sa_family == 0 && sa->sa_len < AF_MAX)
		sa->sa_family = sa->sa_len;
#endif
	  sa->sa_len = buflen;
	}
	return (error);
}

int getsockaddr(namp, uaddr, len)
	struct sockaddr **namp;
	char * uaddr;
	net_size_t len;
{
	struct sockaddr *sa;

	if (len > SOCK_MAXADDRLEN)
		return NET_ENAMETOOLONG;
	MALLOC(sa, struct sockaddr *, len/*  , M_SONAME*/, M_WAITOK);
	net_memcpy (sa, uaddr, len);
#if defined(COMPAT_OLDSOCK) && NET_BYTE_ORDER != NET_BIG_ENDIAN
	if (sa->sa_family == 0 && sa->sa_len < AF_MAX)
	  sa->sa_family = sa->sa_len;
#endif
	sa->sa_len = len;
	*namp = sa;
	return 0;
}

/*
 * holdsock() - load the struct file pointer associated
 * with a socket into *fpp.  If an error occurs, non-zero
 * will be returned and *fpp will be set to NET_NULL.
 */
int holdsock(struct net_filedesc *fdesc_p, int fdes, struct net_file **fpp) {
	register struct net_file *fp = NET_NULL;
	int error = 0;

	if ((fdes < 0) || (fdes >= MHW_MAXFILES) || ((fp = fdesc_p->fd_ofiles[fdes]) == NET_NULL)) {
		error = NET_EBADF;
	} else if (fp->f_type != MHW_DTYPE_SOCKET) {
		error = NET_ENOTSOCK;
		fp = NET_NULL;
	} else {
		net_fhold(fp);
	}
	*fpp = fp;
	return (error);
}

/*
 * Allocate a pool of sf_bufs (sendfile(2) or "super-fast" if you prefer. :-))
 */
/*  static void */
/*  sf_buf_init(void *arg) */
/*  { */
/*  	int i; */

/*  	SLIST_INIT(&sf_freelist); */
/*  	sf_base = kmem_alloc_pageable(kernel_map, nsfbufs * PAGE_SIZE); */
/*  	sf_bufs = malloc(nsfbufs * sizeof(struct sf_buf) *//*  , M_TEMP, M_NOWAIT *//*  ); */
/*  	net_bzero(sf_bufs, nsfbufs * sizeof(struct sf_buf)); */
/*  	for (i = 0; i < nsfbufs; i++) { */
/*  		sf_bufs[i].kva = sf_base + i * PAGE_SIZE; */
/*  		SLIST_INSERT_HEAD(&sf_freelist, &sf_bufs[i], free_list); */
/*  	} */
/*  } */

/*
 * Get an sf_buf from the freelist. Will block if none are available.
 */
/*  struct sf_buf * */
/*  sf_buf_alloc() */
/*  { */
/*  	struct sf_buf *sf; */
/*  	int s; */
/*  	int error; */

/*  	s = splimp(); */
/*  	while ((sf = SLIST_FIRST(&sf_freelist)) == NET_NULL) { */
/*  		sf_buf_alloc_want = 1; */
/*  		error = tsleep(&sf_freelist,  *//*  PVM|PCATCH *//*  0, "sfbufa", 0); */
/*  		if (error) */
/*  			break; */
/*  	} */
/*  	if (sf != NET_NULL) { */
/*  		SLIST_REMOVE_HEAD(&sf_freelist, free_list); */
/*  		sf->refcnt = 1; */
/*  	} */
/*  	splx(s); */
/*  	return (sf); */
/*  } */

/*  #define dtosf(x)	(&sf_bufs[((unsigned int)(x) - (unsigned int)sf_base) >> PAGE_SHIFT]) */
/*  void */
/*  sf_buf_ref(char * addr, unsigned int size) */
/*  { */
/*  	struct sf_buf *sf; */

/*  	sf = dtosf(addr); */
/*  	if (sf->refcnt == 0) */
/*  		net_panic("sf_buf_ref: referencing a free sf_buf"); */
/*  	sf->refcnt++; */
/*  } */

/*
 * Lose a reference to an sf_buf. When none left, detach mapped page
 * and release resources back to the system.
 *
 * Must be called at splimp.
 */
/*  void */
/*  sf_buf_free(char * addr, unsigned int size) */
/*  { */
/*  	struct sf_buf *sf; */
/*  	struct vm_page *m; */
/*  	int s; */

/*  	sf = dtosf(addr); */
/*  	if (sf->refcnt == 0) */
/*  		net_panic("sf_buf_free: freeing free sf_buf"); */
/*  	sf->refcnt--; */
/*  	if (sf->refcnt == 0) { */
/*  		pmap_qremove((unsigned int)addr, 1); */
/*  		m = sf->m; */
/*  		s = splvm(); */
/*  		vm_page_unwire(m, 0); */
		/*
		 * Check for the object going away on us. This can
		 * happen since we don't hold a reference to it.
		 * If so, we're responsible for freeing the page.
		 */
/*  		if (m->wire_count == 0 && m->object == NET_NULL) */
/*  			vm_page_free(m); */
/*  		splx(s); */
/*  		sf->m = NET_NULL; */
/*  		SLIST_INSERT_HEAD(&sf_freelist, sf, free_list); */
/*  		if (sf_buf_alloc_want) { */
/*  			sf_buf_alloc_want = 0; */
/*  			wakeup(&sf_freelist); */
/*  		} */
/*  	} */
/*  } */












