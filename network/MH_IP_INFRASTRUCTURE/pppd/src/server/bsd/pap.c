/*-
 * Copyright (c) 1996 - 2001 Brian Somers <brian@Awfulhak.org>
 *          based on work by Toshiharu OHNO <tony-o@iij.ad.jp>
 *                           Internet Initiative Japan, Inc (IIJ)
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
 * $FreeBSD: src/usr.sbin/ppp/pap.c,v 1.50 2002/06/17 01:12:38 brian Exp $
 */

#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <stdlib.h>
#include <string.h>		/* strlen/memcpy */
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
static const char * const papcodes[] = {
  "???", "REQUEST", "SUCCESS", "FAILURE"
};
#define MAXPAPCODE (sizeof papcodes / sizeof papcodes[0] - 1)

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

static void
pap_Req(struct authinfo *authp)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct bundle *bundle = authp->physical->dl->bundle;
    struct fsmheader lh;
    struct mbuf *bp;
    u_char *cp;
    int namelen, keylen, plen;

    namelen = strlen(bundle->cfg.auth.name);
    keylen = strlen(bundle->cfg.auth.key);
    plen = namelen + keylen + 2;
    PPPD_LOG_INFO(("\npap_Req: namelen = %d, keylen = %d\n", namelen, keylen));
    PPPD_LOG_INFO(("\nPap Output: %s ********\n", bundle->cfg.auth.name));
    if (*bundle->cfg.auth.name == '\0')
        PPPD_LOG_INFO(("\nSending empty PAP authname!\n"));
    lh.code = PAP_REQUEST;
    lh.id = authp->id;
    lh.length = htons(plen + sizeof(struct fsmheader));
    bp = m_get(plen + sizeof(struct fsmheader)+ 6, MB_PAPOUT);
    bp->m_offset += 4;
    bp->m_len -= 6;
    memcpy(MBUF_CTOP(bp), &lh, sizeof(struct fsmheader));
    cp = MBUF_CTOP(bp) + sizeof(struct fsmheader);
    *cp++ = namelen;
    memcpy(cp, bundle->cfg.auth.name, namelen);
    cp += namelen;
    *cp++ = keylen;
    memcpy(cp, bundle->cfg.auth.key, keylen);
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending Pap Req\r\n",18);
    }
    link_PushPacket(&authp->physical->link, bp, bundle,
            0, PROTO_PAP);
}

static void
SendPapCode(struct authinfo *authp, int code, const char *message)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct fsmheader lh;
    struct mbuf *bp;
    u_char *cp;
    int plen, mlen;

    lh.code = code;
    lh.id = authp->id;
    mlen = strlen(message);
    plen = mlen + 1;
    lh.length = htons(plen + sizeof(struct fsmheader));
    bp = m_get(plen + sizeof(struct fsmheader)+6, MB_PAPOUT);
    bp->m_offset += 4;
    bp->m_len -= 6;
    memcpy(MBUF_CTOP(bp), &lh, sizeof(struct fsmheader));
    cp = MBUF_CTOP(bp) + sizeof(struct fsmheader);
    /*
     * If our message is longer than 255 bytes, truncate the length to
     * 255 and send the entire message anyway.  Maybe the other end will
     * display it... (see pap_Input() !)
     */
    *cp++ = mlen > 255 ? 255 : mlen;
    memcpy(cp, message, mlen);
    PPPD_LOG_INFO(("Pap Output: %s\n", papcodes[code]));
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending Pap Code\r\n",19);
    }
    link_PushPacket(&authp->physical->link, bp, authp->physical->dl->bundle,
            0, PROTO_PAP);
}

static void
pap_Success(struct authinfo *authp)
{

    datalink_GotAuthname(authp->physical->dl, authp->in.name);
    SendPapCode(authp, PAP_ACK, "Greetings!!");
    authp->physical->link.lcp.auth_ineed = 0;
    if (authp->physical->link.lcp.auth_iwait == 0)
    /*
     * Either I didn't need to authenticate, or I've already been
     * told that I got the answer right.
     */
    datalink_AuthOk(authp->physical->dl);
}

static void
pap_Failure(struct authinfo *authp)
{
    SendPapCode(authp, PAP_NAK, "Login incorrect");
    datalink_AuthNotOk(authp->physical->dl);
}

void
pap_Init(struct authinfo *pap, struct physical *p)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside finction <%s> \n", __FUNCTION__));
    auth_Init(pap, p, pap_Req, pap_Success, pap_Failure);
}

struct mbuf *
pap_Input(struct bundle *bundle, struct link *l, struct mbuf *bp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct physical *p = link2physical(l);
    struct authinfo *authp = &p->dl->pap;
    u_char nlen ;
    const char *txt;
    int txtlen;

    if (p == NULL)
    {
      PPPD_LOG_ERROR(("pap_Input: Not a physical link - dropped\n"));
      m_freem(bp);
      return NULL;
    }

    if (bundle_Phase(bundle) != PHASE_NETWORK &&
      bundle_Phase(bundle) != PHASE_AUTHENTICATE)
    {
        PPPD_LOG_ERROR(("Unexpected pap input - dropped !\n"));
        m_freem(bp);
        return NULL;
    }

    if ((bp = auth_ReadHeader(authp, bp)) == NULL &&
      ntohs(authp->in.hdr.length) == 0)
    {
        PPPD_LOG_WARN(("Pap Input: Truncated header !\n"));
        return NULL;
    }

    if (authp->in.hdr.code == 0 || authp->in.hdr.code > MAXPAPCODE)
    {
        PPPD_LOG_INFO(("Pap Input: %d: Bad PAP code !\n", authp->in.hdr.code));
        m_freem(bp);
        return NULL;
    }

    if (authp->in.hdr.code != PAP_REQUEST && authp->id != authp->in.hdr.id
      )
    {
    /* Wrong conversation dude ! */
        PPPD_LOG_INFO(("Pap Input: %s dropped (got id %d, not %d)\n",
               papcodes[authp->in.hdr.code], authp->in.hdr.id, authp->id));
        m_freem(bp);
        return NULL;
    }
    m_settype(bp, MB_PAPIN);
    authp->id = authp->in.hdr.id;		/* We respond with this id */

      if (bp)
    {
        bp = mbuf_Read(bp, &nlen, 1);
		if (bp)
		{
			if (authp->in.hdr.code == PAP_ACK )
			{
		      /*
		       * Don't restrict the length of our acknowledgement freetext to
		       * nlen (a one-byte length).  Show the rest of the ack packet
		       * instead.  This isn't really part of the protocol.....
		       */
		            bp = m_pullup(bp);
				txt = (char *)MBUF_CTOP(bp);
		            txtlen = m_length(bp);
		    }
		    else
		    {
		            bp = auth_ReadName(authp, bp, nlen);
		            txt = authp->in.name;
		            txtlen = strlen(authp->in.name);
		    }
		}
	else
    	{
        	txt = "";
	        txtlen = 0;
    	}	
    }
    else
    {
        txt = "";
        txtlen = 0;
    }

    PPPD_LOG_INFO(("Pap Input: %s (%.*s)\n",
             papcodes[authp->in.hdr.code], txtlen, txt));

    switch (authp->in.hdr.code)
    {
        case PAP_REQUEST:
            break;

        case PAP_ACK:
            auth_StopTimer(authp);
            if (p->link.lcp.auth_iwait == PROTO_PAP)
            {
                p->link.lcp.auth_iwait = 0;
                if (p->link.lcp.auth_ineed == 0)
          /*
           * We've succeeded in our ``login''
           * If we're not expecting  the peer to authenticate (or he already
           * has), proceed to network phase.
           */
                datalink_AuthOk(p->dl);
            }
            break;

        case PAP_NAK:
            auth_StopTimer(authp);
            datalink_AuthNotOk(p->dl);
            break;
    }

    m_freem(bp);
    return NULL;
}
