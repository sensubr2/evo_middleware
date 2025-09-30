/*
 * Copyright (c) 1982, 1986, 1988, 1990, 1993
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
 *	@(#)uipc_socket.c	8.3 (Berkeley) 4/15/94
 * $FreeBSD: src/sys/kern/uipc_socket.c,v 1.68.2.22 2002/12/15 09:24:23 maxim Exp $
 */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/rt_api.h>
#include <util/util.h>
#include <port/MhwMath.h>
#include <port/os_dep.h>

#include <mhwsys/mbuf.h>
#include <mhwsys/domain.h>
#include <mhwsys/protosw.h>
#include <mhwsys/socket.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sysctl.h>
#include <mhwsys/uio.h>

#ifdef INET
/*  static int	 do_setopt_accept_filter(struct socket *so, struct sockopt *sopt); */
#endif /* INET */

/*  static void 	filt_sordetach(struct knote *kn); */
/*  static int 	filt_soread(struct knote *kn, long hint); */
/*  static void 	filt_sowdetach(struct knote *kn); */
/*  static int	filt_sowrite(struct knote *kn, long hint); */
/*  static int	filt_solisten(struct knote *kn, long hint); */

/*  static struct filterops solisten_filtops =  */
/*  	{ 1, NET_NULL, filt_sordetach, filt_solisten }; */
/*  static struct filterops soread_filtops = */
/*  	{ 1, NET_NULL, filt_sordetach, filt_soread }; */
/*  static struct filterops sowrite_filtops =  */
/*  	{ 1, NET_NULL, filt_sowdetach, filt_sowrite }; */

/*  struct	vm_zone *socket_zone; */
net_uint_64	so_gencnt;	/* generation count for sockets */

/*  MALLOC_DEFINE(M_SONAME, "soname", "socket name"); */
/*  MALLOC_DEFINE(M_PCB, "pcb", "protocol control block"); */

/*  SYSCTL_DECL(_kern_ipc); */

static int somaxconn = SOMAXCONN;
/*  SYSCTL_INT(_kern_ipc, KIPC_SOMAXCONN, somaxconn, CTLFLAG_RW, */
/*      &somaxconn, 0, "Maximum pending socket connection queue size"); */

/*
 * Socket operation routines.
 * These routines are called by the routines in
 * sys_socket.c or from a system process, and
 * implement the semantics of socket operations by
 * switching out to the protocol specific routines.
 */

/*
 * Get a socket structure from our zone, and initialize it.
 * We don't implement `waitok' yet (see comments in uipc_domain.c).
 * Note that it would probably be better to allocate socket
 * and PCB at the same time, but I'm not convinced that all
 * the protocols can be easily modified to do this.
 */
struct socket* soalloc (int waitok) {
	struct socket *so = NET_NULL;

	MALLOC(so, struct socket *, sizeof(struct socket)/*  , type*/, waitok);
	if (so) {
		/* XXX race condition for reentrant kernel */
		net_bzero(so, sizeof(*so));
		so->so_gencnt = ++so_gencnt;
		TAILQ_INIT(&so->so_aiojobq);
	}

	so->connection_sync = net_sem_create (0);
	so->so_rcv.wait_data = net_sem_create (0);
	so->so_snd.wait_data = net_sem_create (0);
	so->so_snd.lock = net_sem_create (0);

	return so;
}

int socreate(int dom, struct socket **aso, register int type, int proto) {
	register struct protosw *prp;
	register struct socket *so;
	register int error;

	if (proto)
		prp = pffindproto(dom, proto, type);
	else
		prp = pffindtype(dom, type);

	if (prp == 0 || prp->pr_usrreqs->pru_attach == 0)
		return (NET_EPROTONOSUPPORT);

/*  	if (p->p_prison && jail_socket_unixiproute_only && */
/*  	    prp->pr_domain->dom_family != PF_LOCAL && */
/*  	    prp->pr_domain->dom_family != PF_INET && */
/*  	    prp->pr_domain->dom_family != PF_ROUTE) { */
/*  		return (NET_EPROTONOSUPPORT); */
/*  	} */

	if (prp->pr_type != type)
		return (NET_EPROTOTYPE);
	so = soalloc(0);
	if (so == 0)
		return (NET_ENOBUFS);

	TAILQ_INIT(&so->so_incomp);
	TAILQ_INIT(&so->so_comp);
	so->so_type = type;
/*  	so->so_cred = p->p_ucred; */
/*  	crhold(so->so_cred); */
	so->so_proto = prp;
	error = (*prp->pr_usrreqs->pru_attach)(so, proto);
	if (error) {
		so->so_state |= SS_NOFDREF;
		sofree(so);
		return (error);
	}

#ifdef SOCK_OPER
	MhwTraces (0, "mhwcore.mhw_socket.socreate : new socket 0x%08x\n", (int)so);
#endif

	*aso = so;
	return (0);
}

int sobind(struct socket *so, struct sockaddr *nam) {
	int s = splnet();
	int error;

	error = (*so->so_proto->pr_usrreqs->pru_bind)(so, nam);
	splx(s);
	return (error);
}

/*  void EMPTY_SEM(unsigned int sem); */
/*  void EMPTY_SEM(unsigned int sem) { */
/*    int j, i = net_sem_getvalue (sem); */
/*    if (i != -1) */
/*  	for (j = 0; j < i; j++) */
/*  	  net_sem_wait (sem); */
/*  } */
void sodealloc(struct socket *so) {

	so->so_gencnt = ++so_gencnt;
	if (so->so_rcv.sb_hiwat)
/*  		(void)chgsbsize(so->so_cred->cr_uidinfo, */
/*  		    &so->so_rcv.sb_hiwat, 0, RLIM_INFINITY); */
	  so->so_rcv.sb_hiwat = 0;
	if (so->so_snd.sb_hiwat)
/*  		(void)chgsbsize(so->so_cred->cr_uidinfo, */
/*  		    &so->so_snd.sb_hiwat, 0, RLIM_INFINITY); */
	  so->so_snd.sb_hiwat = 0;
#ifdef INET
	if (so->so_accf != NET_NULL) {
		if (so->so_accf->so_accept_filter != NET_NULL && 
			so->so_accf->so_accept_filter->accf_destroy != NET_NULL) {
			so->so_accf->so_accept_filter->accf_destroy(so);
		}
		if (so->so_accf->so_accept_filter_str != NET_NULL)
			FREE(so->so_accf->so_accept_filter_str/*  , M_ACCF */);
		FREE(so->so_accf/*  , M_ACCF */);
	}
#endif /* INET */
/*  	crfree(so->so_cred); */

	if (so->connection_sync)  { /*  EMPTY_SEM(so->connection_sync); */ net_sem_destroy (so->connection_sync);so->connection_sync = 0; }
	if (so->so_rcv.wait_data) { /*  EMPTY_SEM(so->so_rcv.wait_data); */
	  net_sem_destroy (so->so_rcv.wait_data);
	  so->so_rcv.wait_data =0;
	}
	if (so->so_snd.wait_data) { /*  EMPTY_SEM(so->so_snd.wait_data); */ 
	  net_sem_destroy (so->so_snd.wait_data); 
	  so->so_snd.wait_data = 0;
	}
	if (so->so_snd.lock)      { /*  EMPTY_SEM(so->so_snd.lock); */ net_sem_destroy (so->so_snd.lock); so->so_snd.lock = 0; }

	net_bzero((char *)&so->so_rcv, sizeof (so->so_rcv));
	FREE(so/*  , type */);
/*  	zfreei(socket_zone, (char *)so); */
}

int solisten(register struct socket *so, int backlog) {
	int s, error;

	s = splnet();
	error = (*so->so_proto->pr_usrreqs->pru_listen)(so);
	if (error) {
		splx(s);
		return (error);
	}
	if (TAILQ_EMPTY(&so->so_comp))
		so->so_options |= SO_ACCEPTCONN;
	if (backlog < 0 || backlog > somaxconn)
		backlog = somaxconn;
	so->so_qlimit = backlog;
	splx(s);

	return (0);
}

void sofree(register struct socket *so) {
	struct socket *head = so->so_head;

	if (so->so_pcb || (so->so_state & SS_NOFDREF) == 0)
		return;
	if (head != NET_NULL) {
		if (so->so_state & SS_INCOMP) {
			TAILQ_REMOVE(&head->so_incomp, so, so_list);
			head->so_incqlen--;
		} else if (so->so_state & SS_COMP) {
			/*
			 * We must not decommission a socket that's
			 * on the accept(2) queue.  If we do, then
			 * accept(2) may hang after select(2) indicated
			 * that the listening socket was ready.
			 */
			return;
		} else {
			net_panic("sofree: not queued");
		}
		so->so_state &= ~SS_INCOMP;
		so->so_head = NET_NULL;
	}
	sbrelease(&so->so_snd, so);
	sorflush(so);
	sodealloc(so);
}

/*
 * Close a socket on last file table reference removal.
 * Initiate disconnect if connected.
 * Free socket when disconnect complete.
 */
int soclose(register struct socket *so) {
	int s = splnet();		/* conservative */
	int error = 0;

/* 	MhwTraces (1, "soclose : socket = %x\n", (unsigned long)so); */
/*  	funsetown(so->so_sigio); */
	if (so->so_options & SO_ACCEPTCONN) {
		struct socket *sp, *sonext;

		sp = TAILQ_FIRST(&so->so_incomp);
		for (; sp != NET_NULL; sp = sonext) {
			sonext = TAILQ_NEXT(sp, so_list);
			(void) soabort(sp);
		}
		for (sp = TAILQ_FIRST(&so->so_comp); sp != NET_NULL; sp = sonext) {
			sonext = TAILQ_NEXT(sp, so_list);
			/* Dequeue from so_comp since sofree() won't do it */
			TAILQ_REMOVE(&so->so_comp, sp, so_list);
			so->so_qlen--;
			sp->so_state &= ~SS_COMP;
			sp->so_head = NET_NULL;
			(void) soabort(sp);
		}
	}
	if (so->so_pcb == 0)
		goto discard;
	if (so->so_state & SS_ISCONNECTED) {
		if ((so->so_state & SS_ISDISCONNECTING) == 0) {
			error = sodisconnect(so);
			if (error)
				goto drop;
		}
		if (so->so_options & SO_LINGER) {
			if ((so->so_state & SS_ISDISCONNECTING) &&
			    (so->so_state & SS_NBIO))
				goto drop;
			while (so->so_state & SS_ISCONNECTED) {
				error = WaitEvent((void*)so->connection_sync, 0, "soclos", so->so_linger * hz);
				if (error)
					break;
			}
		}
	}
drop:
	if (so->so_pcb) {
		int error2 = (*so->so_proto->pr_usrreqs->pru_detach)(so);
		if (error == 0)
			error = error2;
	}
discard:
	if (so->so_state & SS_NOFDREF)
		net_panic("soclose: NOFDREF");
	so->so_state |= SS_NOFDREF;
	sofree(so);
	splx(s);
	return (error);
}

/*
 * Must be called at splnet...
 */
int
soabort(so)
	struct socket *so;
{
	int error;

	error = (*so->so_proto->pr_usrreqs->pru_abort)(so);
	if (error) {
		sofree(so);
		return error;
	}
	return (0);
}

int
soaccept(so, nam)
	register struct socket *so;
	struct sockaddr **nam;
{
	int s = splnet();
	int error;

	if ((so->so_state & SS_NOFDREF) == 0)
		net_panic("soaccept: !NOFDREF");
	so->so_state &= ~SS_NOFDREF;
#ifdef SOCK_OPER
	MhwTraces (0, "accept => socket fille : %x\n", (int)so);
#endif
	error = (*so->so_proto->pr_usrreqs->pru_accept)(so, nam);
	splx(s);
	return (error);
}

int
soconnect(so, nam)
	register struct socket *so;
	struct sockaddr *nam;
{
	int s;
	int error;

	if (so->so_options & SO_ACCEPTCONN)
		return (NET_EOPNOTSUPP);
#ifdef SOCK_OPER
	MhwTraces (0, "connect => socket : %x\n", (int)so);
#endif
	s = splnet();
	/*
	 * If protocol is connection-based, can only connect once.
	 * Otherwise, if connected, try to disconnect first.
	 * This allows user to disconnect by connecting to, e.g.,
	 * a null address.
	 */
	if (so->so_state & (SS_ISCONNECTED|SS_ISCONNECTING) &&
	    ((so->so_proto->pr_flags & PR_CONNREQUIRED) ||
	    ((error = sodisconnect(so)) != 0)))
		error = NET_EISCONN;
	else
		error = (*so->so_proto->pr_usrreqs->pru_connect)(so, nam);
	splx(s);
	return (error);
}

int
soconnect2(so1, so2)
	register struct socket *so1;
	struct socket *so2;
{
	int s = splnet();
	int error;

	error = (*so1->so_proto->pr_usrreqs->pru_connect2)(so1, so2);
	splx(s);
	return (error);
}

int
sodisconnect(so)
	register struct socket *so;
{
	int s = splnet();
	int error;

	if ((so->so_state & SS_ISCONNECTED) == 0) {
		error = NET_ENOTCONN;
		goto bad;
	}
	if (so->so_state & SS_ISDISCONNECTING) {
		error = NET_EALREADY;
		goto bad;
	}
	error = (*so->so_proto->pr_usrreqs->pru_disconnect)(so);
bad:
	splx(s);
	return (error);
}

#define	SBLOCKWAIT(f)	(((f) & MSG_DONTWAIT) ? M_NOWAIT : M_WAITOK)
/*
 * Send on a socket.
 * If send must go all at once and message is larger than
 * send buffering, then hard error.
 * Lock against other senders.
 * If must go all at once and not enough room now, then
 * inform user that this would block and do nothing.
 * Otherwise, if nonblocking, send as much as possible.
 * The data to be sent is described by "uio" if nonzero,
 * otherwise by the mbuf chain "top" (which must be null
 * if uio is not).  Data provided in mbuf chain must be small
 * enough to send all at once.
 *
 * Returns nonzero on error, timeout or signal; callers
 * must check for short counts if NET_EINTR/NET_ERESTART are returned.
 * Data and control buffers are freed on return.
 */
int sosend(
	register struct socket *so,
	struct sockaddr *addr,
	struct net_uio *uio,
	struct mbuf *top,
	struct mbuf *control,
	int flags
) {
	struct mbuf **mp;
	register struct mbuf *m;
	register long space, len, resid;
	int clen = 0, error, s, dontroute, mlen;
	int atomic = sosendallatonce(so) || top;

#ifdef SOCK_OPER
	MhwTraces (0, "socket send => socket : %x\n", (int)so);
#endif

	if (uio)
		resid = uio->uio_resid;
	else
		resid = top->m_pkthdr.len;
	/*
	 * In theory resid should be unsigned.
	 * However, space must be signed, as it might be less than 0
	 * if we over-committed, and we must use a signed comparison
	 * of space and resid.  On the other hand, a negative resid
	 * causes us to loop sending 0-length segments to the protocol.
	 *
	 * Also check to make sure that MSG_EOR isn't used on SOCK_STREAM
	 * type sockets since that's an error.
	 */
	if (resid < 0 || (so->so_type == SOCK_STREAM && (flags & MSG_EOR))) {
		error = NET_EINVAL;
		goto out;
	}

	dontroute =
	    (flags & MSG_DONTROUTE) && (so->so_options & SO_DONTROUTE) == 0 &&
	    (so->so_proto->pr_flags & PR_ATOMIC);
/*  	if (p) */
/*  		p->p_stats->p_ru.ru_msgsnd++; */
	if (control)
		clen = control->m_len;
#define	snderr(errno)	{ error = errno; splx(s); goto release; }

restart:
	error = sblock(&so->so_snd, SBLOCKWAIT(flags));
	if (error)
		goto out;
	do {
		s = splnet();
		if (so->so_state & SS_CANTSENDMORE)
			snderr(NET_EPIPE);
		if (so->so_error) {
			error = so->so_error;
			so->so_error = 0;
			splx(s);
			goto release;
		}
		if ((so->so_state & SS_ISCONNECTED) == 0) {
			/*
			 * `sendto' and `sendmsg' is allowed on a connection-
			 * based socket if it supports implied connect.
			 * Return NET_ENOTCONN if not connected and no address is
			 * supplied.
			 */
			if ((so->so_proto->pr_flags & PR_CONNREQUIRED) &&
			    (so->so_proto->pr_flags & PR_IMPLOPCL) == 0) {
				if ((so->so_state & SS_ISCONFIRMING) == 0 &&
				    !(resid == 0 && clen != 0))
					snderr(NET_ENOTCONN);
			} else if (addr == 0)
			    snderr(so->so_proto->pr_flags & PR_CONNREQUIRED ?
				   NET_ENOTCONN : NET_EDESTADDRREQ);
		}
		space = sbspace(&so->so_snd);
		if (flags & MSG_OOB)
			space += 1024;
		if ((atomic && resid > so->so_snd.sb_hiwat) || clen > so->so_snd.sb_hiwat) {
		  MhwTraces (0, "sosend : atomic = %d / resid = %d / hiwat = %d\n", atomic, resid, so->so_snd.sb_hiwat);
		  snderr(NET_EMSGSIZE);
		}
		if (space < resid + clen &&
		    (atomic || space < so->so_snd.sb_lowat || space < clen)) {
			if (so->so_state & SS_NBIO)
				snderr(NET_EWOULDBLOCK);
			sbunlock(&so->so_snd);
			error = sbwait(&so->so_snd);
			splx(s);
			if (error)
				goto out;
			goto restart;
		}
		splx(s);
		mp = &top;
		space -= clen;
		do {
		    if (uio == NET_NULL) {
			/*
			 * Data is prepackaged in "top".
			 */
			resid = 0;
			if (flags & MSG_EOR)
				top->m_flags |= M_EOR;
		    } else do {
			if (top == 0) {
				MGETHDR(m, M_WAIT, MT_DATA);
				if (m == NET_NULL) {
					error = NET_ENOBUFS;
					goto release;
				}
				mlen = MHLEN;
				m->m_pkthdr.len = 0;
				m->m_pkthdr.rcvif = (struct ifnet *)0;
			} else {
				MGET(m, M_WAIT, MT_DATA);
				if (m == NET_NULL) {
					error = NET_ENOBUFS;
					goto release;
				}
				mlen = MLEN;
			}
			if (resid >= (int)MINCLSIZE) {
				MCLGET(m, M_WAIT);
				if ((m->m_flags & M_EXT) == 0)
					goto nopages;
				mlen = MCLBYTES;
				len = min(min(mlen, resid), space);
			} else {
nopages:
				len = min(min(mlen, resid), space);
				/*
				 * For datagram protocols, leave room
				 * for protocol headers in first mbuf.
				 */
				if (atomic && top == 0 && len < mlen)
					MH_ALIGN(m, len);
			}
			space -= len;
			error = net_uiomove(mtod(m, char *), (int)len, uio);
			resid = uio->uio_resid;
			m->m_len = len;
			*mp = m;
			top->m_pkthdr.len += len;
			if (error)
				goto release;
			mp = &m->m_next;
			if (resid <= 0) {
				if (flags & MSG_EOR)
					top->m_flags |= M_EOR;
				break;
			}
		    } while (space > 0 && atomic);
		    if (dontroute)
			    so->so_options |= SO_DONTROUTE;
		    s = splnet();				/* XXX */
		    /*
		     * XXX all the SS_CANTSENDMORE checks previously
		     * done could be out of date.  We could have recieved
		     * a reset packet in an interrupt or maybe we slept
		     * while doing page faults in uiomove() etc. We could
		     * probably recheck again inside the splnet() protection
		     * here, but there are probably other places that this
		     * also happens.  We must rethink this.
		     */
		    error = (*so->so_proto->pr_usrreqs->pru_send)(so,
			(flags & MSG_OOB) ? PRUS_OOB :
			/*
			 * If the user set MSG_EOF, the protocol
			 * understands this flag and nothing left to
			 * send then use PRU_SEND_EOF instead of PRU_SEND.
			 */
			((flags & MSG_EOF) &&
			 (so->so_proto->pr_flags & PR_IMPLOPCL) &&
			 (resid <= 0)) ?
				PRUS_EOF :
			/* If there is more to send set PRUS_MORETOCOME */
			(resid > 0 && space > 0) ? PRUS_MORETOCOME : 0,	top, addr, control);
		    splx(s);
		    if (dontroute)
			    so->so_options &= ~SO_DONTROUTE;
		    clen = 0;
		    control = 0;
		    top = 0;
		    mp = &top;
		    if (error)
			goto release;
		} while (resid && space > 0);
	} while (resid);

release:
	sbunlock(&so->so_snd);
out:
	if (top)
		m_freem(top);
	if (control)
		m_freem(control);
	return (error);
}

/*
 * Implement receive operations on a socket.
 * We depend on the way that records are added to the sockbuf
 * by sbappend*.  In particular, each record (mbufs linked through m_next)
 * must begin with an address if the protocol so specifies,
 * followed by an optional mbuf or mbufs containing ancillary data,
 * and then zero or more mbufs of data.
 * In order to avoid blocking network interrupts for the entire time here,
 * we splx() while doing the actual copy to user space.
 * Although the sockbuf is locked, new data may still be appended,
 * and thus we must maintain consistency of the sockbuf during that time.
 *
 * The caller may receive the data as a single mbuf chain by supplying
 * an mbuf **mp0 for use in returning the chain.  The uio is then used
 * only for the count in uio_resid.
 */
int
soreceive(so, psa, uio, mp0, controlp, flagsp)
	register struct socket *so;
	struct sockaddr **psa;
	struct net_uio *uio;
	struct mbuf **mp0;
	struct mbuf **controlp;
	int *flagsp;
{
	register struct mbuf *m, **mp;
	register int flags, len, error, s, offset;
	struct protosw *pr = so->so_proto;
	struct mbuf *nextrecord;
	int moff, type = 0;
	int orig_resid = uio->uio_resid;

#ifdef SOCK_OPER
	MhwTraces (0, "receive => socket : %x\n", (int)so);
#endif
#ifdef NET_DEBUG
/*  	MhwTraces(1, "socket receive \n"); */
#endif
	mp = mp0;
	if (psa)
		*psa = 0;
	if (controlp)
		*controlp = 0;
	if (flagsp)
		flags = *flagsp &~ MSG_EOR;
	else
		flags = 0;
	if (flags & MSG_OOB) {
		m = m_get(M_WAIT, MT_DATA);
		if (m == NET_NULL)
			return (NET_ENOBUFS);
		error = (*pr->pr_usrreqs->pru_rcvoob)(so, m, flags & MSG_PEEK);
		if (error)
			goto bad;
		do {
			error = net_uiomove(mtod(m, char *),
			    (int) min(uio->uio_resid, m->m_len), uio);
			m = m_free(m);
		} while (uio->uio_resid && error == 0 && m);
bad:
		if (m)
			m_freem(m);
		return (error);
	}
	if (mp)
		*mp = (struct mbuf *)0;
	if (so->so_state & SS_ISCONFIRMING && uio->uio_resid)
		(*pr->pr_usrreqs->pru_rcvd)(so, 0);

restart:
	error = sblock(&so->so_rcv, SBLOCKWAIT(flags));
	if (error)
		return (error);
	s = splnet();

	m = so->so_rcv.sb_mb;
	/*
	 * If we have less data than requested, block awaiting more
	 * (subject to any timeout) if:
	 *   1. the current count is less than the low water mark, or
	 *   2. MSG_WAITALL is set, and it is possible to do the entire
	 *	receive operation at once if we block (resid <= hiwat).
	 *   3. MSG_DONTWAIT is not set
	 * If MSG_WAITALL is set but resid is larger than the receive buffer,
	 * we have to do the receive in sections, and thus risk returning
	 * a short count if a timeout or signal occurs after we start.
	 */
	if (m == 0 || (((flags & MSG_DONTWAIT) == 0 &&
	    so->so_rcv.sb_cc < uio->uio_resid) &&
	    (so->so_rcv.sb_cc < so->so_rcv.sb_lowat ||
	    ((flags & MSG_WAITALL) && uio->uio_resid <= so->so_rcv.sb_hiwat)) &&
	    m->m_nextpkt == 0 && (pr->pr_flags & PR_ATOMIC) == 0)) {
		NET_ASSERT(m != 0 || !so->so_rcv.sb_cc, ("receive 1"));
		if (so->so_error) {
			if (m)
				goto dontblock;
			error = so->so_error;
			if ((flags & MSG_PEEK) == 0)
				so->so_error = 0;
			goto release;
		}
		if (so->so_state & SS_CANTRCVMORE) {
			if (m)
				goto dontblock;
			else
				goto release;
		}
		for (; m; m = m->m_next)
			if (m->m_type == MT_OOBDATA  || (m->m_flags & M_EOR)) {
				m = so->so_rcv.sb_mb;
				goto dontblock;
			}
		if ((so->so_state & (SS_ISCONNECTED|SS_ISCONNECTING)) == 0 &&
		    (so->so_proto->pr_flags & PR_CONNREQUIRED)) {
			error = NET_ENOTCONN;
			goto release;
		}
		if (uio->uio_resid == 0)
			goto release;
		if ((so->so_state & SS_NBIO) || (flags & MSG_DONTWAIT)) {
			error = NET_EWOULDBLOCK;
			goto release;
		}
		sbunlock(&so->so_rcv);
		error = sbwait(&so->so_rcv);
		splx(s);
		if (error)
			return (error);
		goto restart;
	}
dontblock:
/*  	if (uio->uio_procp) */
/*  		uio->uio_procp->p_stats->p_ru.ru_msgrcv++; */
	nextrecord = m->m_nextpkt;
	if (pr->pr_flags & PR_ADDR) {
		NET_ASSERT(m->m_type == MT_SONAME, ("receive 1a"));
		orig_resid = 0;
		if (psa)
			*psa = dup_sockaddr(mtod(m, struct sockaddr *),
					    mp0 == 0);
		if (flags & MSG_PEEK) {
			m = m->m_next;
		} else {
			sbfree(&so->so_rcv, m);
			so->so_rcv.sb_mb = m_free(m);
			m = so->so_rcv.sb_mb;
		}
	}
	while (m && m->m_type == MT_CONTROL && error == 0) {
		if (flags & MSG_PEEK) {
			if (controlp)
				*controlp = m_copy(m, 0, m->m_len);
			m = m->m_next;
		} else {
			sbfree(&so->so_rcv, m);
			if (controlp) {
				if (pr->pr_domain->dom_externalize &&
				    mtod(m, struct cmsghdr *)->cmsg_type ==
				    SCM_RIGHTS)
				   error = (*pr->pr_domain->dom_externalize)(m);
				*controlp = m;
				so->so_rcv.sb_mb = m->m_next;
				m->m_next = 0;
				m = so->so_rcv.sb_mb;
			} else {
				so->so_rcv.sb_mb = m_free(m);
				m = so->so_rcv.sb_mb;
			}
		}
		if (controlp) {
			orig_resid = 0;
			controlp = &(*controlp)->m_next;
		}
	}
	if (m) {
		if ((flags & MSG_PEEK) == 0)
			m->m_nextpkt = nextrecord;
		type = m->m_type;
		if (type == MT_OOBDATA)
			flags |= MSG_OOB;
	}
	moff = 0;
	offset = 0;
	while (m && uio->uio_resid > 0 && error == 0) {
		if (m->m_type == MT_OOBDATA) {
			if (type != MT_OOBDATA)
				break;
		} else if (type == MT_OOBDATA)
			break;
		else
		    NET_ASSERT(m->m_type == MT_DATA || m->m_type == MT_HEADER,
			("receive 3"));
		so->so_state &= ~SS_RCVATMARK;
		len = uio->uio_resid;
		if (so->so_oobmark && len > so->so_oobmark - offset)
			len = so->so_oobmark - offset;
		if (len > m->m_len - moff)
			len = m->m_len - moff;
		/*
		 * If mp is set, just pass back the mbufs.
		 * Otherwise copy them out via the uio, then free.
		 * Sockbuf must be consistent here (points to current mbuf,
		 * it points to next record) when we drop priority;
		 * we must note any additions to the sockbuf when we
		 * block interrupts again.
		 */
		if (mp == 0) {
			splx(s);
			error = net_uiomove(mtod(m, char *) + moff, (int)len, uio);
			s = splnet();
			if (error)
				goto release;
		} else
			uio->uio_resid -= len;
		if (len == m->m_len - moff) {
			if (m->m_flags & M_EOR)
				flags |= MSG_EOR;
			if (flags & MSG_PEEK) {
				m = m->m_next;
				moff = 0;
			} else {
				nextrecord = m->m_nextpkt;
				sbfree(&so->so_rcv, m);
				if (mp) {
					*mp = m;
					mp = &m->m_next;
					so->so_rcv.sb_mb = m = m->m_next;
					*mp = (struct mbuf *)0;
				} else {
					so->so_rcv.sb_mb = m = m_free(m);
				}
				if (m)
					m->m_nextpkt = nextrecord;
			}
		} else {
			if (flags & MSG_PEEK)
				moff += len;
			else {
				if (mp)
					*mp = m_copym(m, 0, len, M_WAIT);
				m->m_data += len;
				m->m_len -= len;
				so->so_rcv.sb_cc -= len;
			}
		}
		if (so->so_oobmark) {
			if ((flags & MSG_PEEK) == 0) {
				so->so_oobmark -= len;
				if (so->so_oobmark == 0) {
					so->so_state |= SS_RCVATMARK;
					break;
				}
			} else {
				offset += len;
				if (offset == so->so_oobmark)
					break;
			}
		}
		if (flags & MSG_EOR)
			break;
		/*
		 * If the MSG_WAITALL flag is set (for non-atomic socket),
		 * we must not quit until "uio->uio_resid == 0" or an error
		 * termination.  If a signal/timeout occurs, return
		 * with a short count but without error.
		 * Keep sockbuf locked against other readers.
		 */
		while (flags & MSG_WAITALL && m == 0 && uio->uio_resid > 0 &&
		    !sosendallatonce(so) && !nextrecord) {
			if (so->so_error || so->so_state & SS_CANTRCVMORE)
				break;
			/*
			 * The window might have closed to zero, make
			 * sure we send an ack now that we've drained
			 * the buffer or we might end up blocking until
			 * the idle takes over (5 seconds).
			 */
			if (pr->pr_flags & PR_WANTRCVD && so->so_pcb)
				(*pr->pr_usrreqs->pru_rcvd)(so, flags);
			error = sbwait(&so->so_rcv);
			if (error) {
				sbunlock(&so->so_rcv);
				splx(s);
				return (0);
			}
			m = so->so_rcv.sb_mb;
			if (m)
				nextrecord = m->m_nextpkt;
		}
	}

	if (m && pr->pr_flags & PR_ATOMIC) {
		flags |= MSG_TRUNC;
		if ((flags & MSG_PEEK) == 0)
			(void) sbdroprecord(&so->so_rcv);
	}
	if ((flags & MSG_PEEK) == 0) {
		if (m == 0)
			so->so_rcv.sb_mb = nextrecord;
		if (pr->pr_flags & PR_WANTRCVD && so->so_pcb)
			(*pr->pr_usrreqs->pru_rcvd)(so, flags);
	}
	if (orig_resid == uio->uio_resid && orig_resid &&
	    (flags & MSG_EOR) == 0 && (so->so_state & SS_CANTRCVMORE) == 0) {
		sbunlock(&so->so_rcv);
		splx(s);
		goto restart;
	}

	if (flagsp)
		*flagsp |= flags;
release:
	sbunlock(&so->so_rcv);
	splx(s);
	return (error);
}

int
soshutdown(so, how)
	register struct socket *so;
	register int how;
{
	register struct protosw *pr = so->so_proto;

	if (!(how == SHUT_RD || how == SHUT_WR || how == SHUT_RDWR))
		return (NET_EINVAL);

	if (how != SHUT_WR)
		sorflush(so);
	if (how != SHUT_RD)
		return ((*pr->pr_usrreqs->pru_shutdown)(so));
	return (0);
}

void
sorflush(so)
	register struct socket *so;
{
	register struct sockbuf *sb = &so->so_rcv;
	register struct protosw *pr = so->so_proto;
	register int s;
	struct sockbuf asb;

	sb->sb_flags |= SB_NOINTR;
	(void) sblock(sb, M_WAITOK);
	s = splimp();
	socantrcvmore(so);
	sbunlock(sb);
	asb = *sb;
/*  	if (asb.sb_flags & SB_KNOTE) { */
/*  		sb->sb_sel.si_note = asb.sb_sel.si_note; */
/*  		sb->sb_flags = SB_KNOTE; */
/*  	} */
	splx(s);
	if (pr->pr_flags & PR_RIGHTS && pr->pr_domain->dom_dispose)
		(*pr->pr_domain->dom_dispose)(asb.sb_mb);
	sbrelease(&asb, so);
}

#ifdef INET
/*  static int */
/*  do_setopt_accept_filter(so, sopt) */
/*  	struct	socket *so; */
/*  	struct	sockopt *sopt; */
/*  { */
/*  	struct accept_filter_arg	*afap = NET_NULL; */
/*  	struct accept_filter	*afp; */
/*  	struct so_accf	*af = so->so_accf; */
/*  	int	error = 0; */

	/* do not set/remove accept filters on non listen sockets */
/*  	if ((so->so_options & SO_ACCEPTCONN) == 0) { */
/*  		error = NET_EINVAL; */
/*  		goto out; */
/*  	} */

	/* removing the filter */
/*  	if (sopt == NET_NULL) { */
/*  		if (af != NET_NULL) { */
/*  			if (af->so_accept_filter != NET_NULL &&  */
/*  				af->so_accept_filter->accf_destroy != NET_NULL) { */
/*  				af->so_accept_filter->accf_destroy(so); */
/*  			} */
/*  			if (af->so_accept_filter_str != NET_NULL) { */
/*  				FREE(af->so_accept_filter_str *//*  , M_ACCF *//*  ); */
/*  			} */
/*  			FREE(af *//*  , M_ACCF *//*  ); */
/*  			so->so_accf = NET_NULL; */
/*  		} */
/*  		so->so_options &= ~SO_ACCEPTFILTER; */
/*  		return (0); */
/*  	} */
	/* adding a filter */
	/* must remove previous filter first */
/*  	if (af != NET_NULL) { */
/*  		error = NET_EINVAL; */
/*  		goto out; */
/*  	} */
	/* don't put large objects on the kernel stack */
/*  	MALLOC(afap, struct accept_filter_arg *, sizeof(*afap) *//*  , M_TEMP, M_WAITOK *//*  ); */
/*  	error = sooptcopyin(sopt, afap, sizeof *afap, sizeof *afap); */
/*  	afap->af_name[sizeof(afap->af_name)-1] = '\0'; */
/*  	afap->af_arg[sizeof(afap->af_arg)-1] = '\0'; */
/*  	if (error) */
/*  		goto out; */
/*  	afp = accept_filt_get(afap->af_name); */
/*  	if (afp == NET_NULL) { */
/*  		error = NET_ENOENT; */
/*  		goto out; */
/*  	} */
/*  	MALLOC(af, struct so_accf *, sizeof(*af) *//*  , M_ACCF, M_WAITOK *//*  ); */
/*  	net_bzero(af, sizeof(*af)); */
/*  	if (afp->accf_create != NET_NULL) { */
/*  		if (afap->af_name[0] != '\0') { */
/*  			int len = net_strlen(afap->af_name) + 1; */

/*  			MALLOC(af->so_accept_filter_str, char *, len *//*  , M_ACCF, M_WAITOK *//*  ); */
/*  			net_strcpy(af->so_accept_filter_str, afap->af_name); */
/*  		} */
/*  		af->so_accept_filter_arg = afp->accf_create(so, afap->af_arg); */
/*  		if (af->so_accept_filter_arg == NET_NULL) { */
/*  			FREE(af->so_accept_filter_str *//*  , M_ACCF *//*  ); */
/*  			FREE(af *//*  , M_ACCF *//*  ); */
/*  			so->so_accf = NET_NULL; */
/*  			error = NET_EINVAL; */
/*  			goto out; */
/*  		} */
/*  	} */
/*  	af->so_accept_filter = afp; */
/*  	so->so_accf = af; */
/*  	so->so_options |= SO_ACCEPTFILTER; */
/*  out: */
/*  	if (afap != NET_NULL) */
/*  		FREE(afap *//*  , M_TEMP *//*  ); */
/*  	return (error); */
/*  } */
#endif /* INET */

/*
 * Perhaps this routine, and sooptcopyout(), below, ought to come in
 * an additional variant to handle the case where the option value needs
 * to be some kind of integer, but not a specific size.
 * In addition to their use here, these functions are also called by the
 * protocol-level pr_ctloutput() routines.
 */
int sooptcopyin(struct sockopt *sopt, void *buf, net_size_t len, net_size_t minlen) {
	net_size_t	valsize;

	/*
	 * If the user gives us more than we wanted, we ignore it,
	 * but if we don't get the minimum length the caller
	 * wants, we return NET_EINVAL.  On success, sopt->sopt_valsize
	 * is set to however much we actually retrieved.
	 */
	if ((valsize = sopt->sopt_valsize) < minlen)
		return NET_EINVAL;
	if (valsize > len)
		sopt->sopt_valsize = valsize = len;

/*  	if (sopt->sopt_p != 0) */
/*  		return (copyin(sopt->sopt_val, buf, valsize)); */

	net_memcpy(buf, sopt->sopt_val, valsize);
	return 0;
}

int
sosetopt(so, sopt)
	struct socket *so;
	struct sockopt *sopt;
{
	int	error, optval;
	struct	linger l;
	struct	net_timeval tv;
	unsigned long  val;

	error = 0;
	if (sopt->sopt_level != SOL_SOCKET) {
		if (so->so_proto && so->so_proto->pr_ctloutput)
			return ((*so->so_proto->pr_ctloutput)
				  (so, sopt));
		error = NET_ENOPROTOOPT;
	} else {
		switch (sopt->sopt_name) {
#ifdef INET
/*  		case SO_ACCEPTFILTER: */
/*  			error = do_setopt_accept_filter(so, sopt); */
/*  			if (error) */
/*  				goto bad; */
/*  			break; */
#endif /* INET */
		case SO_LINGER:
			error = sooptcopyin(sopt, &l, sizeof l, sizeof l);
			if (error)
				goto bad;

			so->so_linger = l.l_linger;
			if (l.l_onoff)
				so->so_options |= SO_LINGER;
			else
				so->so_options &= ~SO_LINGER;
			break;

		case SO_DEBUG:
		case SO_KEEPALIVE:
		case SO_DONTROUTE:
		case SO_USELOOPBACK:
		case SO_BROADCAST:
		case SO_REUSEADDR:
		case SO_REUSEPORT:
		case SO_OOBINLINE:
		case SO_TIMESTAMP:
			error = sooptcopyin(sopt, &optval, sizeof optval, sizeof optval);
			if (error)
				goto bad;
			if (optval)
				so->so_options |= sopt->sopt_name;
			else
				so->so_options &= ~sopt->sopt_name;
			break;

		case SO_SNDBUF:
		case SO_RCVBUF:
		case SO_SNDLOWAT:
		case SO_RCVLOWAT:
			error = sooptcopyin(sopt, &optval, sizeof optval,
					    sizeof optval);
			if (error)
				goto bad;

			/*
			 * Values < 1 make no sense for any of these
			 * options, so disallow them.
			 */
			if (optval < 1) {
				error = NET_EINVAL;
				goto bad;
			}

			switch (sopt->sopt_name) {
			case SO_SNDBUF:
			case SO_RCVBUF:
				if (sbreserve(sopt->sopt_name == SO_SNDBUF ?
				    &so->so_snd : &so->so_rcv, (unsigned long)optval,
				    so/*  , curproc */) == 0) {
					error = NET_ENOBUFS;
					goto bad;
				}
				break;

			/*
			 * Make sure the low-water is never greater than
			 * the high-water.
			 */
			case SO_SNDLOWAT:
				so->so_snd.sb_lowat =
				    (optval > so->so_snd.sb_hiwat) ?
				    so->so_snd.sb_hiwat : optval;
				break;
			case SO_RCVLOWAT:
				so->so_rcv.sb_lowat =
				    (optval > so->so_rcv.sb_hiwat) ?
				    so->so_rcv.sb_hiwat : optval;
				break;
			}
			break;

		case SO_SNDTIMEO:
		case SO_RCVTIMEO:
			error = sooptcopyin(sopt, &tv, sizeof (tv), sizeof(tv));
			if (error)
				goto bad;

			/* assert(hz > 0); */
			if (tv.tv_sec < 0 || tv.tv_sec > NET_SHRT_MAX / hz ||
			    tv.tv_usec < 0 || tv.tv_usec >= 1000000) {
				error = NET_EDOM;
				goto bad;
			}
			/* assert(tick > 0); */
			/* assert(NET_ULONG_MAX - NET_SHRT_MAX >= 1000000); */
			val = (unsigned long)(tv.tv_sec * hz) + tv.tv_usec / tick;
			if (val > NET_SHRT_MAX) {
				error = NET_EDOM;
				goto bad;
			}
			if (val == 0 && tv.tv_usec != 0)
				val = 1;

			switch (sopt->sopt_name) {
			case SO_SNDTIMEO:
				so->so_snd.sb_timeo = val;
				break;
			case SO_RCVTIMEO:
				so->so_rcv.sb_timeo = val;
				break;
			}
			break;
		default:
			error = NET_ENOPROTOOPT;
			break;
		}
		if (error == 0 && so->so_proto && so->so_proto->pr_ctloutput) {
			(void) ((*so->so_proto->pr_ctloutput)
				  (so, sopt));
		}
	}
bad:
	return (error);
}

/* Helper routine for getsockopt */
int sooptcopyout(struct sockopt *sopt, void *buf, net_size_t len) {
	int	error;
	net_size_t	valsize;

	error = 0;

	/*
	 * Documented get behavior is that we always return a value,
	 * possibly truncated to fit in the user's buffer.
	 * Traditional behavior is that we always tell the user
	 * precisely how much we copied, rather than something useful
	 * like the total amount we had available for her.
	 * Note that this interface is not idempotent; the entire answer must
	 * generated ahead of time.
	 */
	valsize = min(len, sopt->sopt_valsize);
	sopt->sopt_valsize = valsize;
	if (sopt->sopt_val != 0) {
/*  		if (sopt->sopt_p != 0) */
/*  			error = copyout(buf, sopt->sopt_val, valsize); */
/*  		else */
			net_memcpy (sopt->sopt_val, buf, valsize);
	}
	return error;
}

int sogetopt(struct socket *so, struct sockopt *sopt) {
	int	error, optval;
	struct	linger l;
	struct	net_timeval tv;
	struct accept_filter_arg *afap;

	error = 0;
	if (sopt->sopt_level != SOL_SOCKET) {
		if (so->so_proto && so->so_proto->pr_ctloutput) {
			return ((*so->so_proto->pr_ctloutput)
				  (so, sopt));
		} else
			return (NET_ENOPROTOOPT);
	} else {
		switch (sopt->sopt_name) {
#ifdef INET
		case SO_ACCEPTFILTER:
			if ((so->so_options & SO_ACCEPTCONN) == 0)
				return (NET_EINVAL);
			MALLOC(afap, struct accept_filter_arg *, sizeof(*afap)/*  ,M_TEMP*/, M_WAITOK);
			net_bzero(afap, sizeof(*afap));
			if ((so->so_options & SO_ACCEPTFILTER) != 0) {
				net_strcpy(afap->af_name, so->so_accf->so_accept_filter->accf_name);
				if (so->so_accf->so_accept_filter_str != NET_NULL)
					net_strcpy(afap->af_arg, so->so_accf->so_accept_filter_str);
			}
			error = sooptcopyout(sopt, afap, sizeof(*afap));
			FREE(afap/*  , M_TEMP */);
			break;
#endif /* INET */
			
		case SO_LINGER:
			l.l_onoff = so->so_options & SO_LINGER;
			l.l_linger = so->so_linger;
			error = sooptcopyout(sopt, &l, sizeof l);
			break;

		case SO_USELOOPBACK:
		case SO_DONTROUTE:
		case SO_DEBUG:
		case SO_KEEPALIVE:
		case SO_REUSEADDR:
		case SO_REUSEPORT:
		case SO_BROADCAST:
		case SO_OOBINLINE:
		case SO_TIMESTAMP:
			optval = so->so_options & sopt->sopt_name;
integer:
			error = sooptcopyout(sopt, &optval, sizeof optval);
			break;

		case SO_TYPE:
			optval = so->so_type;
			goto integer;

		case SO_ERROR:
			optval = so->so_error;
			so->so_error = 0;
			goto integer;

		case SO_SNDBUF:
			optval = so->so_snd.sb_hiwat;
			goto integer;

		case SO_RCVBUF:
			optval = so->so_rcv.sb_hiwat;
			goto integer;

		case SO_SNDLOWAT:
			optval = so->so_snd.sb_lowat;
			goto integer;

		case SO_RCVLOWAT:
			optval = so->so_rcv.sb_lowat;
			goto integer;

		case SO_SNDTIMEO:
		case SO_RCVTIMEO:
			optval = (sopt->sopt_name == SO_SNDTIMEO ?
				  so->so_snd.sb_timeo : so->so_rcv.sb_timeo);

			tv.tv_sec = optval / hz;
			tv.tv_usec = (optval % hz) * tick;
			error = sooptcopyout(sopt, &tv, sizeof tv);
			break;			

		default:
			error = NET_ENOPROTOOPT;
			break;
		}
		return (error);
	}
}

/* XXX; prepare mbuf for (__FreeBSD__ < 3) routines. */
/*  int soopt_getm(struct sockopt *sopt, struct mbuf **mp) { */
/*  	struct mbuf *m, *m_prev; */
/*  	int sopt_size = sopt->sopt_valsize; */

/*  	MGET(m, sopt->sopt_p ? M_WAIT : M_DONTWAIT, MT_DATA); */
/*  	if (m == 0) */
/*  		return NET_ENOBUFS; */
/*  	if (sopt_size > MLEN) { */
/*  		MCLGET(m, sopt->sopt_p ? M_WAIT : M_DONTWAIT); */
/*  		if ((m->m_flags & M_EXT) == 0) { */
/*  			m_free(m); */
/*  			return NET_ENOBUFS; */
/*  		} */
/*  		m->m_len = min(MCLBYTES, sopt_size); */
/*  	} else { */
/*  		m->m_len = min(MLEN, sopt_size); */
/*  	} */
/*  	sopt_size -= m->m_len; */
/*  	*mp = m; */
/*  	m_prev = m; */

/*  	while (sopt_size) { */
/*  		MGET(m, sopt->sopt_p ? M_WAIT : M_DONTWAIT, MT_DATA); */
/*  		if (m == 0) { */
/*  			m_freem(*mp); */
/*  			return NET_ENOBUFS; */
/*  		} */
/*  		if (sopt_size > MLEN) { */
/*  			MCLGET(m, sopt->sopt_p ? M_WAIT : M_DONTWAIT); */
/*  			if ((m->m_flags & M_EXT) == 0) { */
/*  				m_freem(*mp); */
/*  				return NET_ENOBUFS; */
/*  			} */
/*  			m->m_len = min(MCLBYTES, sopt_size); */
/*  		} else { */
/*  			m->m_len = min(MLEN, sopt_size); */
/*  		} */
/*  		sopt_size -= m->m_len; */
/*  		m_prev->m_next = m; */
/*  		m_prev = m; */
/*  	} */
/*  	return 0; */
/*  } */

/* XXX; copyin sopt data into mbuf chain for (__FreeBSD__ < 3) routines. */
/*  int */
/*  soopt_mcopyin(struct sockopt *sopt, struct mbuf *m) */
/*  { */
/*  	struct mbuf *m0 = m; */

/*  	if (sopt->sopt_val == NET_NULL) */
/*  		return 0; */
/*  	while (m != NET_NULL && sopt->sopt_valsize >= m->m_len) { */
/*  		if (sopt->sopt_p != NET_NULL) { */
/*  			int error; */

/*  			error = copyin(sopt->sopt_val, mtod(m, char *), */
/*  				       m->m_len); */
/*  			if (error != 0) { */
/*  				m_freem(m0); */
/*  				return(error); */
/*  			} */
/*  		} else */
/*  			ByteCopy(sopt->sopt_val, mtod(m, char *), m->m_len); */
/*  		sopt->sopt_valsize -= m->m_len; */
/*  		(char *)sopt->sopt_val += m->m_len; */
/*  		m = m->m_next; */
/*  	} */
/*  	if (m != NET_NULL) */ /* should be allocated enoughly at ip6_sooptmcopyin() */
/*  		net_panic("ip6_sooptmcopyin"); */
/*  	return 0; */
/*  } */

/* XXX; copyout mbuf chain data into soopt for (__FreeBSD__ < 3) routines. */
/*  int */
/*  soopt_mcopyout(struct sockopt *sopt, struct mbuf *m) */
/*  { */
/*  	struct mbuf *m0 = m; */
/*  	net_size_t valsize = 0; */

/*  	if (sopt->sopt_val == NET_NULL) */
/*  		return 0; */
/*  	while (m != NET_NULL && sopt->sopt_valsize >= m->m_len) { */
/*  		if (sopt->sopt_p != NET_NULL) { */
/*  			int error; */

/*  			error = copyout(mtod(m, char *), sopt->sopt_val, */
/*  				       m->m_len); */
/*  			if (error != 0) { */
/*  				m_freem(m0); */
/*  				return(error); */
/*  			} */
/*  		} else */
/*  			ByteCopy(mtod(m, char *), sopt->sopt_val, m->m_len); */
/*  	       sopt->sopt_valsize -= m->m_len; */
/*  	       (char *)sopt->sopt_val += m->m_len; */
/*  	       valsize += m->m_len; */
/*  	       m = m->m_next; */
/*  	} */
/*  	if (m != NET_NULL) { */
		/* enough soopt buffer should be given from user-land */
/*  		m_freem(m0); */
/*  		return(NET_EINVAL); */
/*  	} */
/*  	sopt->sopt_valsize = valsize; */
/*  	return 0; */
/*  } */

void sohasoutofband(register struct socket *so) {
/*  	if (so->so_sigio != NET_NULL) */
/*  		pgsigio(so->so_sigio, SIGURG, 0); */
	selwakeup((void*)&(so->so_rcv.sb_sel));
}

int sopoll(struct socket *so, int events, struct net_ucred *cred, unsigned long selector) {
  int revents = 0;
  int s = splnet();
  
#ifdef SOCK_OPER
	MhwTraces (0, "sopoll <0x%x> : Socket => 0x%x / Event => 0x%x\n", selector, (int)so, events);
#endif

  if (events & (POLLIN | POLLRDNORM))
	if (soreadable(so)) {
	  revents |= events & (POLLIN | POLLRDNORM);

#ifdef DBG_SELECT
	MhwTraces (0, "sopoll <0x%x> : Socket is readable => 0x%x\n", selector, (int)so);
#endif
	}
  if (events & (POLLOUT | POLLWRNORM))
	if (sowriteable(so)) {
	  revents |= events & (POLLOUT | POLLWRNORM);
#ifdef DBG_SELECT
	MhwTraces (0, "sopoll <0x%x> : Socket is writable => 0x%x\n", selector, (int)so);
#endif
	}

  if (events & (POLLPRI | POLLRDBAND))
	if (so->so_oobmark || (so->so_state & SS_RCVATMARK))
	  revents |= events & (POLLPRI | POLLRDBAND);

  if (revents == 0) {
	if (events & (POLLIN | POLLPRI | POLLRDNORM | POLLRDBAND)) {
/* 	  if (so->so_rcv.sb_flags | SB_SEL) */
/* 		MhwTraces (1, "sopoll : so->so_rcv.sb_flags | SB_SEL is true <id: 0x%x>\n", selector); */
	  so->so_rcv.sb_sel.so = so;
	  selrecord(selector, (void*)&(so->so_rcv.sb_sel));
	  so->so_rcv.sb_flags |= SB_SEL;
#ifdef DBG_SELECT
	  MhwTraces (0, "sopoll <0x%x> : calling selrecord for 0x%x (snd)\n", selector, (int)so);
#endif
	}

	if (events & (POLLOUT | POLLWRNORM)) {
/* 	  if (so->so_snd.sb_flags | SB_SEL) */
/* 		MhwTraces (1, "sopoll : so->so_snd.sb_flags | SB_SEL is true <id: 0x%x>\n", selector); */
	  so->so_snd.sb_sel.so = so;
	  selrecord(selector, (void*)&(so->so_snd.sb_sel));
	  so->so_snd.sb_flags |= SB_SEL;
#ifdef DBG_SELECT
	  MhwTraces (0, "sopoll <0x%x> : calling selrecord for 0x%x (rcv)\n", selector, (int)so);
#endif
	}
  }

  splx(s);
#ifdef DBG_SELECT
  MhwTraces (0, "sopoll <0x%x> : END (ret : %d)\n", selector, revents);
#endif
  return (revents);
}

/*  int */
/*  sokqfilter(struct file *fp, struct knote *kn) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */
/*  	struct sockbuf *sb; */
/*  	int s; */

/*  	switch (kn->kn_filter) { */
/*  	case EVFILT_READ: */
/*  		if (so->so_options & SO_ACCEPTCONN) */
/*  			kn->kn_fop = &solisten_filtops; */
/*  		else */
/*  			kn->kn_fop = &soread_filtops; */
/*  		sb = &so->so_rcv; */
/*  		break; */
/*  	case EVFILT_WRITE: */
/*  		kn->kn_fop = &sowrite_filtops; */
/*  		sb = &so->so_snd; */
/*  		break; */
/*  	default: */
/*  		return (1); */
/*  	} */

/*  	s = splnet(); */
/*  	SLIST_INSERT_HEAD(&sb->sb_sel.si_note, kn, kn_selnext); */
/*  	sb->sb_flags |= SB_KNOTE; */
/*  	splx(s); */
/*  	return (0); */
/*  } */

/*  static void */
/*  filt_sordetach(struct knote *kn) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */
/*  	int s = splnet(); */

/*  	SLIST_REMOVE(&so->so_rcv.sb_sel.si_note, kn, knote, kn_selnext); */
/*  	if (SLIST_EMPTY(&so->so_rcv.sb_sel.si_note)) */
/*  		so->so_rcv.sb_flags &= ~SB_KNOTE; */
/*  	splx(s); */
/*  } */

/*  static int */
/*  filt_soread(struct knote *kn, long hint) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */

/*  	kn->kn_data = so->so_rcv.sb_cc; */
/*  	if (so->so_state & SS_CANTRCVMORE) { */
/*  		kn->kn_flags |= EV_EOF;  */
/*  		kn->kn_fflags = so->so_error; */
/*  		return (1); */
/*  	} */
/*  	if (so->so_error)	 *//* temporary udp error */
/*  		return (1); */
/*  	if (kn->kn_sfflags & NOTE_LOWAT) */
/*  		return (kn->kn_data >= kn->kn_sdata); */
/*  	return (kn->kn_data >= so->so_rcv.sb_lowat); */
/*  } */

/*  static void */
/*  filt_sowdetach(struct knote *kn) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */
/*  	int s = splnet(); */

/*  	SLIST_REMOVE(&so->so_snd.sb_sel.si_note, kn, knote, kn_selnext); */
/*  	if (SLIST_EMPTY(&so->so_snd.sb_sel.si_note)) */
/*  		so->so_snd.sb_flags &= ~SB_KNOTE; */
/*  	splx(s); */
/*  } */

/*  static int */
/*  filt_sowrite(struct knote *kn, long hint) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */

/*  	kn->kn_data = sbspace(&so->so_snd); */
/*  	if (so->so_state & SS_CANTSENDMORE) { */
/*  		kn->kn_flags |= EV_EOF;  */
/*  		kn->kn_fflags = so->so_error; */
/*  		return (1); */
/*  	} */
/*  	if (so->so_error)	 *//* temporary udp error */
/*  		return (1); */
/*  	if (((so->so_state & SS_ISCONNECTED) == 0) && */
/*  	    (so->so_proto->pr_flags & PR_CONNREQUIRED)) */
/*  		return (0); */
/*  	if (kn->kn_sfflags & NOTE_LOWAT) */
/*  		return (kn->kn_data >= kn->kn_sdata); */
/*  	return (kn->kn_data >= so->so_snd.sb_lowat); */
/*  } */

/*  static int */
/*  filt_solisten(struct knote *kn, long hint) */
/*  { */
/*  	struct socket *so = (struct socket *)kn->kn_fp->f_data; */

/*  	kn->kn_data = so->so_qlen; */
/*  	return (! TAILQ_EMPTY(&so->so_comp)); */
/*  } */
