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
 * $FreeBSD: src/usr.sbin/ppp/link.c,v 1.19 2002/08/27 20:11:57 brian Exp $
 *
 */
#include <sys/types.h>
#include <netinet/in_systm.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <pppd_memman.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <bsd_common.h>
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
#include <ua.h>
#include <pap.h>
#include<modem_data.h>

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

ssize_t write(int fildes, const void *buf, size_t nbyte);

static void Despatch(struct bundle *, struct link *, struct mbuf *, u_short);
void
link_PushPacket(struct link *l, struct mbuf *bp, struct bundle *b, int pri,
                u_short proto)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    int layer;
    char *wbuff;
    int len;

    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#link_PushPacket\r\n",18);
    }
    /*
     * When we ``push'' a packet into the link, it gets processed by the
     * ``push'' function in each layer starting at the top.
     * We never expect the result of a ``push'' to be more than one
     * packet (as we do with ``pull''s).
     */
    for (layer = l->nlayers; layer && bp; layer--)
        if (l->layer[layer - 1]->push != NULL)
        {
            bp = (*l->layer[layer - 1]->push)(b, l, bp, pri, &proto);
            if(g_debug_pppd_enabled)
            {
                PPPD_MSG_Log(debug_fd, bp, m_length(bp));
            }
        }

    if (bp) {
        /* Send the packet to Modem....*/
        SYSTEM_STATUS lret;
        len = m_length(bp);
        wbuff=(char*)PPPD_SERVER_ALLOC(len);
        if(wbuff)
        {
            memcpy(wbuff, MBUF_CTOP(bp),len);
            PPPD_LOG_INFO(("LINK: Before calling Modem_Tx\n"));
            if(g_debug_pppd_enabled)
            {
                PPPD_MSG_Log(debug_fd, wbuff, len);
            }
            if ((lret = MODEM_DATA_RequestTx(wbuff,len)) != MODEM_DATA_STATUS_OK )
            {
                PPPD_LOG_ERROR((" Failed to write on to the device from link\n"));
            }
            PPPD_LOG_INFO(("%s:%s:%d, Data_Write to Modem Device = %d bytes \n", __FILE__,__FUNCTION__,__LINE__, len));

            if(PPPD_SERVER_FREE(wbuff) != MEMMAN_API_STATUS_OK)
                PPPD_LOG_ERROR(("\nMemory Free failed in Link \n"));
        }
        else
        {
            PPPD_LOG_ERROR(("\nMemory Alloc failed in Link \n"));
        }
        m_free(bp);
    }
}

void
link_PullPacket(struct link *l, char *buf, unsigned int len, struct bundle *b)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct mbuf *bp, *lbp[LAYER_MAX], *next;
    u_short lproto[LAYER_MAX], proto;
    int layer;

    /*
     * When we ``pull'' a packet from the link, it gets processed by the
     * ``pull'' function in each layer starting at the bottom.
     * Each ``pull'' may produce multiple packets, chained together using
     * bp->m_nextpkt.
     * Each packet that results from each pull has to be pulled through
     * all of the higher layers before the next resulting packet is pulled
     * through anything; this ensures that packets that depend on the
     * fsm state resulting from the receipt of the previous packet aren't
     * surprised.
     */
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#link_PullPacket\r\n",18);
        PPPD_MSG_Log(debug_fd, buf, len);
    }

    memset(lbp, '\0', sizeof lbp);
    lbp[0] = m_get(len, MB_UNKNOWN);
    memcpy(MBUF_CTOP(lbp[0]), buf, len);
    lproto[0] = 0;
    layer = 0;

    while (layer || lbp[layer]) {
        if (lbp[layer] == NULL) {
            layer--;
            continue;
        }
        bp = lbp[layer];
        lbp[layer] = bp->m_nextpkt;
        bp->m_nextpkt = NULL;
        proto = lproto[layer];

        if (l->layer[layer]->pull != NULL)
            bp = (*l->layer[layer]->pull)(b, l, bp, &proto);

        if (layer == l->nlayers - 1) {
            /* We've just done the top layer, despatch the packet(s) */
            while (bp) {
                next = bp->m_nextpkt;
                bp->m_nextpkt = NULL;
                PPPD_LOG_INFO(("link_PullPacket: Despatch proto 0x%04x\n", proto));
                Despatch(b, l, bp, proto);
                bp = next;
            }
        } else {
            lbp[++layer] = bp;
            lproto[layer] = proto;
        }
    }
}

int
link_Stack(struct link *l, struct layer *layer)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  if (l->nlayers == sizeof l->layer / sizeof l->layer[0]) {
    PPPD_LOG_ERROR(("%s: Oops, cannot stack a %s layer...\n",
               l->name, layer->name));
    return 0;
  }
  l->layer[l->nlayers++] = layer;
  return 1;
}

void
link_EmptyStack(struct link *l)
{
  l->nlayers = 0;
}

static const struct {
  u_short proto;
  struct mbuf *(*fn)(struct bundle *, struct link *, struct mbuf *);
} despatcher[] = {
  { PROTO_IP, ipv4_Input },
  { PROTO_LCP, lcp_Input },
  { PROTO_IPCP, ipcp_Input },
  { PROTO_PAP, pap_Input },
  { PROTO_CHAP, chap_Input },
  { PROTO_CCP, ccp_Input }
};

#define DSIZE (sizeof despatcher / sizeof despatcher[0])

static void
Despatch(struct bundle *bundle, struct link *l, struct mbuf *bp, u_short proto)
{
  int f;

  for (f = 0; f < DSIZE; f++)
    if (despatcher[f].proto == proto) {
      bp = (*despatcher[f].fn)(bundle, l, bp);
      break;
    }

  if (bp) {
    m_freem(bp);
  }
}
