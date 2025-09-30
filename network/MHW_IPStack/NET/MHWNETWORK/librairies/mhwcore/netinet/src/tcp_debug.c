/*
 * Copyright (c) 1982, 1986, 1993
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
 *	@(#)tcp_debug.c	8.1 (Berkeley) 6/10/93
 * $FreeBSD: src/sys/netinet/tcp_debug.c,v 1.16.2.1 2000/07/15 07:14:31 kris Exp $
 */
#include <port/types.h>
#include <util/util.h>
#include <port/internal.h>

#ifndef INET
#error The option TCPDEBUG requires option INET.
#endif

#ifdef TCPDEBUG
/* load symbolic names */
#define PRUREQUESTS
#define TCPSTATES
#define	TCPTIMERS
#define	TANAMES
#endif

#include <mhwsys/protosw.h>
#include <mhwsys/socket.h>

#include <mhwcore/netinet/in.h>
#include <mhwcore/netinet/in_systm.h>
#include <mhwcore/netinet/ip.h>
#ifdef INET6
#include <mhwcore/netinet/ip6.h>
#endif
#include <mhwcore/netinet/ip_var.h>
#include <mhwcore/netinet/tcp.h>
#include <mhwcore/netinet/tcp_fsm.h>
#include <mhwcore/netinet/tcp_timer.h>
#include <mhwcore/netinet/tcp_var.h>
#include <mhwcore/netinet/tcpip.h>
#include <mhwcore/netinet/tcp_debug.h>

#ifdef TCPDEBUG
static int	tcpconsdebug = 1;
#endif

static struct tcp_debug tcp_debug[TCP_NDEBUG];
static int	tcp_debx;

#define IO_BUFFER_LENGTH  1024
int sprintf(char *str, char const *fmt, ...);
/*
 * Tcp debug routines
 */
void tcp_trace(short act, short ostate, struct tcpcb *tp, void *ipgen, struct tcphdr *th, int req) {
#ifdef INET6
	int isipv6;
#endif /* INET6 */
	tcp_seq seq = 0L, ack = 0L;
	unsigned char flags = 0;
	unsigned short len = 0;
	struct tcp_debug *td = &tcp_debug[tcp_debx++];

	char iobuffer[IO_BUFFER_LENGTH];
	int iobuffer_index = 0;
	struct ip * ip_h;

#ifndef TCPDEBUG
	(void)seq;
	(void)ack;
	(void)flags;
	(void)len;
	(void)iobuffer;
	(void)iobuffer_index;
	(void)ip_h;
#endif
#ifdef INET6

	isipv6 = (ipgen != NET_NULL && IP_VHL_V(((struct ip *)ipgen)->ip_vhl) == 6) ? 1 : 0;
#endif /* INET6 */
	td->td_family =
#ifdef INET6
		(isipv6 != 0) ? AF_INET6 :
#endif
		AF_INET;
	if (tcp_debx == TCP_NDEBUG)
		tcp_debx = 0;
	td->td_time = iptime();
	td->td_act = act;
	td->td_ostate = ostate;
	td->td_tcb = (char *)tp;
	if (tp)
		td->td_cb = *tp;
	else
		net_bzero((char *)&td->td_cb, sizeof (*tp));
	if (ipgen) {
		switch (td->td_family) {
		case AF_INET:
			ByteCopy((char *)ipgen, (char *)&td->td_ti.ti_i,
			      sizeof(td->td_ti.ti_i));
			net_bzero((char *)td->td_ip6buf, sizeof(td->td_ip6buf));
			break;
#ifdef INET6
		case AF_INET6:
			ByteCopy((char *)ipgen, (char *)td->td_ip6buf,
			      sizeof(td->td_ip6buf));
			net_bzero((char *)&td->td_ti.ti_i,
			      sizeof(td->td_ti.ti_i));
			break;
#endif
		default:
			net_bzero((char *)td->td_ip6buf, sizeof(td->td_ip6buf));
			net_bzero((char *)&td->td_ti.ti_i,
			      sizeof(td->td_ti.ti_i));
			break;
		}
	} else {
		net_bzero((char *)&td->td_ti.ti_i, sizeof(td->td_ti.ti_i));
		net_bzero((char *)td->td_ip6buf, sizeof(td->td_ip6buf));
	}
	if (th) {
		switch (td->td_family) {
		case AF_INET:
			td->td_ti.ti_t = *th;
			net_bzero((char *)&td->td_ti6.th, sizeof(td->td_ti6.th));
			break;
#ifdef INET6
		case AF_INET6:
			td->td_ti6.th = *th;
			net_bzero((char *)&td->td_ti.ti_t,
			      sizeof(td->td_ti.ti_t));
			break;
#endif
		default:
			net_bzero((char *)&td->td_ti.ti_t,
			      sizeof(td->td_ti.ti_t));
			net_bzero((char *)&td->td_ti6.th, sizeof(td->td_ti6.th));
			break;
		}
	} else {
		net_bzero((char *)&td->td_ti.ti_t, sizeof(td->td_ti.ti_t));
		net_bzero((char *)&td->td_ti6.th, sizeof(td->td_ti6.th));
	}
	td->td_req = req & 0x0000FFFF;
#ifdef TCPDEBUG
	if (tcpconsdebug == 0)
		return;

	if (tp)
		 sprintf (&iobuffer [iobuffer_index], "\n%u %s : ", ntohl(td->td_time), tcpstates[ostate]);
	else
		sprintf (&iobuffer [iobuffer_index], "\n???????? ");

	iobuffer_index = net_strlen (iobuffer);

	sprintf (&iobuffer [iobuffer_index], "%s ", tanames[act]);
	iobuffer_index = net_strlen (iobuffer);

	switch (act) {

	case TA_INPUT:
	case TA_OUTPUT:
	case TA_DROP:
		if (ipgen == NET_NULL || th == NET_NULL)
			break;
		seq = th->th_seq;
		ack = th->th_ack;
		ip_h = (struct ip6_hdr *)ipgen;
		len =
#ifdef INET6
			isipv6 ? ((struct ip6_hdr *)ipgen)->ip6_plen :
#endif
			ip_h->ip_len;
		if (act == TA_OUTPUT) {
			seq = ntohl(seq);
			ack = ntohl(ack);
			len = ntohs((unsigned short)len);
		}
		if ((len != 0) && (act == TA_OUTPUT))
			len -= sizeof (struct tcphdr);
		if (len)
		  sprintf (&iobuffer [iobuffer_index], "seq => [%u:%u] (%u) ", seq, seq+len, len);
		else
		  sprintf (&iobuffer [iobuffer_index], "seq => %u ", seq);
		iobuffer_index = net_strlen (iobuffer);

		sprintf (&iobuffer [iobuffer_index], " ack=%u, urp=%u ", ack, th->th_urp);
		iobuffer_index = net_strlen (iobuffer);

		flags = th->th_flags;
		if (flags) {
			char *cp = "<";
#define pf(f) {					                              \
	if (th->th_flags & TH_##f) {		                      \
		sprintf (&iobuffer [iobuffer_index], "%s %s", cp, #f); \
		iobuffer_index = net_strlen (iobuffer);                   \
		cp = ",";			                                  \
	}					                                      \
}
			pf(SYN); pf(ACK); pf(FIN); pf(RST); pf(PUSH); pf(URG);
			sprintf (&iobuffer [iobuffer_index], ">");
			iobuffer_index = net_strlen (iobuffer);
		}
		break;

	case TA_USER:
	  sprintf (&iobuffer [iobuffer_index], " %s ", prurequests[req&0xff]);
	  iobuffer_index = net_strlen (iobuffer);
	  if ((req & 0xff) == PRU_SLOWTIMO) {
		sprintf (&iobuffer [iobuffer_index], "<%s> ", tcptimers[(req&0x0000FFFF)>>8]);
		iobuffer_index = net_strlen (iobuffer);
	  }
	  break;
	}
	if (tp) {
/*  		if (iobuffer_index >= IO_BUFFER_LENGTH) { */
/*  		  MhwTraces(tcpconsdebug, "%s", iobuffer); */
/*  		  iobuffer_index = 0; */
/*  		} */
		sprintf (&iobuffer [iobuffer_index], " -> %s ", tcpstates[tp->t_state]);
		iobuffer_index = net_strlen (iobuffer);
	}
	/* print out internal state of tp !?! */
	MhwTraces(tcpconsdebug, "%s\n", iobuffer);
	iobuffer_index = 0;
	if (tp == 0)
		return;
	MhwTraces(tcpconsdebug, "Rx : <nxt = %u, wnd = %u, up = %u> / Tx : <una = %u, nxt = %u, max = %u>",
	    (unsigned long)tp->rcv_nxt, tp->rcv_wnd, (unsigned long)tp->rcv_up,
	    (unsigned long)tp->snd_una, (unsigned long)tp->snd_nxt, (unsigned long)tp->snd_max);
	MhwTraces(tcpconsdebug, "Tx : <wl1 = %u, wl2 = %u, wnd = %u>\n",
	    (unsigned long)tp->snd_wl1, (unsigned long)tp->snd_wl2, tp->snd_wnd);
#endif /* TCPDEBUG */
}
