/*-
 * Copyright (c) 1998 Brian Somers <brian@Awfulhak.org>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $FreeBSD: src/usr.sbin/ppp/ip.c,v 1.18 2001/08/14 16:05:51 brian Exp $
 */
#include<bsd_common.h>

#include <sys/param.h>
#include <netinet/in_systm.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <net/if.h>
#include <net/route.h>
#include <netdb.h>
#include <sys/un.h>

#include <errno.h>
#include <fcntl.h>
#include <arpa/nameser.h>
#include <resolv.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>

#include <hdlc.h>
#include <layer.h>
#include <defs.h>
#include <mbuf.h>
#include <timer.h>
#include <fsm.h>
#include <ip.h>
#include <ipcp.h>
#include <descriptor.h>
#include <lcp.h>
#include <ccp.h>
#include <link.h>
#include <ncp.h>
#include <bundle.h>
#include <async.h>
#include <physical.h>
#include <auth.h>
#include <proto.h>
#include <chap.h>
#include <datalink.h>


struct mbuf *
ipv4_Input(struct bundle *bundle, struct link *l, struct mbuf *bp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  int nb;
  int nw;
  if (bundle->ncp.ipcp.fsm.state != ST_OPENED) {
    PPPD_LOG_WARN(( "ipv4_Input: IPCP not open - packet dropped\n"));
    m_freem(bp);
    return NULL;
  }

  char data[MAX_MRU];
  m_settype(bp, MB_IPIN);
  nb = m_length(bp);
  
  mbuf_Read(bp, data, nb);
  nw = write(bundle->tun_fd, data, nb);
  if (nw != nb) {
    if (nw == -1) {
      PPPD_LOG_ERROR(( "ip_Input: %s: wrote %d, got %s\n",
                 l->name, nb, strerror(errno)));
	}
    else {
      PPPD_LOG_ERROR(("ip_Input: %s: wrote %d, got %d\n", l->name, nb, nw));
	}
  }

  return NULL;
}

