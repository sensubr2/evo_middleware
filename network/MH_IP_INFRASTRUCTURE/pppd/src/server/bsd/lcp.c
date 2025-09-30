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
 * $FreeBSD: src/usr.sbin/ppp/lcp.c,v 1.105 2002/08/27 20:11:57 brian Exp $
 */

#include<bsd_common.h>
#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
#include <ua.h>

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

/***********************************************************
/. for received LQRs ./
struct lqrreq {
  struct fsm_opt_hdr hdr;
  u_short proto;		/. Quality protocol ./
  u_int32_t period;		/. Reporting interval ./
};
***********************************************************/
static int LcpLayerUp(struct fsm *);
static void LcpLayerDown(struct fsm *);
static void LcpLayerStart(struct fsm *);
static void LcpLayerFinish(struct fsm *);
static void LcpInitRestartCounter(struct fsm *, int);
static void LcpSendConfigReq(struct fsm *);
static void LcpSentTerminateReq(struct fsm *);
static void LcpSendTerminateAck(struct fsm *, u_char);
static void LcpDecodeConfig(struct fsm *, u_char *, u_char *, int,
                            struct fsm_decode *);

static struct fsm_callbacks lcp_Callbacks =
{
    LcpLayerUp,
    LcpLayerDown,
    LcpLayerStart,
    LcpLayerFinish,
    LcpInitRestartCounter,
    LcpSendConfigReq,
    LcpSentTerminateReq,
    LcpSendTerminateAck,
    LcpDecodeConfig,
    fsm_NullRecvResetReq,
    fsm_NullRecvResetAck
};

static const char * const lcp_TimerNames[] =
  {"LCP restart", "LCP openmode", "LCP stopped"};

const char *
HexStr(long val, char *buf, size_t sz)
{
  static char result[21];		/* handles 64 bit numbers */

  if (buf == NULL || sz == 0) {
    buf = result;
    sz = sizeof result;
  }
  snprintf(buf, sz, "<0x%lx>", val);
  return buf;
}

static const char *
protoname(int proto)
{
    static const char * const cftypes[] =
    {
        /* Check out the latest ``Assigned numbers'' rfc (1700) */
        NULL,
        "MRU",		/* 1: Maximum-Receive-Unit */
        "ACCMAP",	/* 2: Async-Control-Character-Map */
        "AUTHPROTO",	/* 3: Authentication-Protocol */
        "QUALPROTO",	/* 4: Quality-Protocol */
        "MAGICNUM",	/* 5: Magic-Number */
        "RESERVED",	/* 6: RESERVED */
        "PROTOCOMP",	/* 7: Protocol-Field-Compression */
        "ACFCOMP",	/* 8: Address-and-Control-Field-Compression */
        "FCSALT",	/* 9: FCS-Alternatives */
        "SDP",		/* 10: Self-Describing-Pad */
        "NUMMODE",	/* 11: Numbered-Mode */
        "MULTIPROC",	/* 12: Multi-Link-Procedure */
        "CALLBACK",	/* 13: Callback */
        "CONTIME",	/* 14: Connect-Time */
        "COMPFRAME",	/* 15: Compound-Frames */
        "NDE",		/* 16: Nominal-Data-Encapsulation */
        "MRRU",		/* 17: Multilink-MRRU */
        "SHORTSEQ",	/* 18: Multilink-Short-Sequence-Number-Header */
        "ENDDISC",	/* 19: Multilink-Endpoint-Discriminator */
        "PROPRIETRY",	/* 20: Proprietary */
        "DCEID",	/* 21: DCE-Identifier */
        "MULTIPP",	/* 22: Multi-Link-Plus-Procedure */
        "LDBACP",	/* 23: Link Discriminator for BACP */
    };

    if (proto < 0 || proto > sizeof cftypes / sizeof *cftypes ||
      cftypes[proto] == NULL)
    return HexStr(proto, NULL, 0);

    return cftypes[proto];
}



static u_int32_t
GenerateMagic(void)
{
    /* Generate random number which will be used as magic number */
    return random();
}

void
lcp_SetupCallbacks(struct lcp *lcp)
{
    lcp->fsm.fn = &lcp_Callbacks;
    lcp->fsm.FsmTimer.name = lcp_TimerNames[0];
    lcp->fsm.OpenTimer.name = lcp_TimerNames[1];
    lcp->fsm.StoppedTimer.name = lcp_TimerNames[2];
}

void
lcp_Init(struct lcp *lcp, struct bundle *bundle, struct link *l,
         const struct fsm_parent *parent)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    /* Initialise ourselves */
    int mincode = parent ? 1 : LCP_MINMPCODE;

    PPPD_LOG_INFO((" Inside finction <%s> \n", __FUNCTION__));

    fsm_Init(&lcp->fsm, "LCP", PROTO_LCP, mincode, LCP_MAXCODE, LogLCP,
           bundle, l, parent, &lcp_Callbacks, lcp_TimerNames);

    lcp->cfg.mru = 0;
    lcp->cfg.max_mru = MAX_MRU;
    lcp->cfg.mtu = 0;
    lcp->cfg.max_mtu = MAX_MTU;
    lcp->cfg.accmap = 0;
    lcp->cfg.openmode = 0;
    lcp->cfg.lqrperiod = DEF_LQRPERIOD;
    lcp->cfg.fsm.timeout = DEF_FSMRETRY;
    lcp->cfg.fsm.maxreq = DEF_FSMTRIES;
    lcp->cfg.fsm.maxtrm = DEF_FSMTRIES;

    lcp->cfg.acfcomp = 0;
    lcp->cfg.chap05 = 0;//TODO
    lcp->cfg.lqr = 0;
    lcp->cfg.pap = NEG_ACCEPTED;//TODO
    lcp->cfg.protocomp = 0;
    *lcp->cfg.ident = '\0';

    lcp_Setup(lcp, lcp->cfg.openmode);
}

void
lcp_Setup(struct lcp *lcp, int openmode)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside finction <%s> \n", __FUNCTION__));
    lcp->fsm.open_mode = openmode;

    lcp->his_mru = DEF_MRU;
    lcp->his_mrru = 0;
    lcp->his_magic = 0;
    lcp->his_lqrperiod = 0;
    lcp->his_acfcomp = 0;
    lcp->his_auth = 0;
    lcp->his_authtype = 0;
    lcp->his_callback.opmask = 0;
    lcp->his_shortseq = 0;
    lcp->mru_req = 0;

    if ((lcp->want_mru = lcp->cfg.mru) == 0)
      lcp->want_mru = DEF_MRU;
    lcp->want_mrru = 0;
    lcp->want_shortseq =  0;
    lcp->want_acfcomp =  0;

    if (lcp->fsm.parent)
    {
        lcp->his_accmap = 0;
        lcp->want_accmap = lcp->cfg.accmap;
        lcp->his_protocomp = 0;
        lcp->want_protocomp = 0;
        lcp->want_magic = GenerateMagic();

        if (IsEnabled(lcp->cfg.chap05))
        {
            lcp->want_auth = PROTO_CHAP;
            lcp->want_authtype = 0x05;
        }
        else if (IsEnabled(lcp->cfg.pap))
        {
            lcp->want_auth = PROTO_PAP;
            lcp->want_authtype = 0;
        }
        else
        {
            lcp->want_auth = 0;
            lcp->want_authtype = 0;
        }
        lcp->want_callback.opmask = 0;
        lcp->want_lqrperiod = IsEnabled(lcp->cfg.lqr) ?
                        lcp->cfg.lqrperiod * 100 : 0;
    }
    lcp->his_reject = lcp->my_reject = 0;
    lcp->auth_iwait = lcp->auth_ineed = 0;
    lcp->LcpFailedMagic = 0;
}

static void
LcpInitRestartCounter(struct fsm *fp, int what)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* Set fsm timer load */
    struct lcp *lcp = fsm2lcp(fp);

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));

    fp->FsmTimer.load = lcp->cfg.fsm.timeout * SECTICKS;
    switch (what)
    {
        case FSM_REQ_TIMER:
			PPPD_LOG_INFO(("lcp->cfg.fsm.maxreq %d\n",lcp->cfg.fsm.maxreq));
            fp->restart = lcp->cfg.fsm.maxreq;
            break;
        case FSM_TRM_TIMER:
			PPPD_LOG_INFO(("lcp->cfg.fsm.maxtrm %d\n",lcp->cfg.fsm.maxtrm));
            fp->restart = lcp->cfg.fsm.maxtrm;
            break;
        default:
			PPPD_LOG_INFO(("fp->restart %d \n",fp->restart));
            fp->restart = 1;
            break;
     }
}

static void
LcpSendConfigReq(struct fsm *fp)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    /* Send config REQ please */
    struct lcp *lcp = fsm2lcp(fp);
    u_char buff[200];
    struct fsm_opt *o;
    u_int16_t proto;
    u_short maxmru;
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    o = (struct fsm_opt *)buff;
    if (lcp->want_acfcomp && !REJECTED(lcp, TY_ACFCOMP))
        INC_FSM_OPT(TY_ACFCOMP, 2, o);

    if (lcp->want_protocomp && !REJECTED(lcp, TY_PROTOCOMP))
        INC_FSM_OPT(TY_PROTOCOMP, 2, o);

    if (!REJECTED(lcp, TY_ACCMAP))
    {
        ua_htonl(&lcp->want_accmap, o->data);
        INC_FSM_OPT(TY_ACCMAP, 6, o);
    }
    maxmru = 0;
    if (lcp->cfg.max_mru && (!maxmru || maxmru > lcp->cfg.max_mru))
        maxmru = lcp->cfg.max_mru;
    if (maxmru && lcp->want_mru > maxmru)
    {
        PPPD_LOG_WARN(("%s: Reducing configured MRU from %u to %u\n",
                    fp->link->name, lcp->want_mru, maxmru));
        lcp->want_mru = maxmru;
    }
    if (!REJECTED(lcp, TY_MRU))
    {
        ua_htons(&lcp->want_mru, o->data);
        INC_FSM_OPT(TY_MRU, 4, o);
    }

    if (lcp->want_magic && !REJECTED(lcp, TY_MAGICNUM))
    {
        ua_htonl(&lcp->want_magic, o->data);
        INC_FSM_OPT(TY_MAGICNUM, 6, o);
    }

    if (lcp->want_lqrperiod && !REJECTED(lcp, TY_QUALPROTO))
    {
        proto = PROTO_LQR;
        ua_htons(&proto, o->data);
        ua_htonl(&lcp->want_lqrperiod, o->data + 2);
        INC_FSM_OPT(TY_QUALPROTO, 8, o);
    }

    switch (lcp->want_auth)
    {
        case PROTO_PAP:
            proto = PROTO_PAP;
            ua_htons(&proto, o->data);
            INC_FSM_OPT(TY_AUTHPROTO, 4, o);
            break;

        case PROTO_CHAP:
            proto = PROTO_CHAP;
            ua_htons(&proto, o->data);
            o->data[2] = lcp->want_authtype;
            INC_FSM_OPT(TY_AUTHPROTO, 5, o);
            break;
    }
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending Config Req\r\n",21);
    }
    fsm_Output(fp, CODE_CONFIGREQ, fp->reqid, buff, (u_char *)o - buff,
            MB_LCPOUT);
}

    void
lcp_SendProtoRej(struct lcp *lcp, u_char *option, int count)
{
    /* Don't understand `option' */
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending Protocol Rejection\r\n",29);
    }
    fsm_Output(&lcp->fsm, CODE_PROTOREJ, lcp->fsm.reqid, option, count,
            MB_LCPOUT);
}
    static void
LcpSentTerminateReq(struct fsm *fp)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    /* Term REQ just sent by FSM */
}

    static void
LcpSendTerminateAck(struct fsm *fp, u_char id)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    /* Send Term ACK please */
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending Terminate Ack\r\n",24);
    }
    fsm_Output(fp, CODE_TERMACK, id, NULL, 0, MB_LCPOUT);
}

static void
LcpLayerStart(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* We're about to start up ! */
    struct lcp *lcp = fsm2lcp(fp);

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    PPPD_LOG_INFO(("%s: LayerStart\n", fp->link->name));
    lcp->LcpFailedMagic = 0;
    fp->more.reqs = fp->more.naks = fp->more.rejs = lcp->cfg.fsm.maxreq * 3;
    lcp->mru_req = 0;
}

static void
LcpLayerFinish(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* We're now down */
  PPPD_LOG_INFO(("%s: LayerFinish\n", fp->link->name));
}

static int
LcpLayerUp(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* We're now up */
    struct physical *p = link2physical(fp->link);
    struct lcp *lcp = fsm2lcp(fp);

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    PPPD_LOG_INFO(("%s: LayerUp\n", fp->link->name));
    physical_SetAsyncParams(p, lcp->want_accmap, lcp->his_accmap);
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#LCP FSM UP\r\n",13);
    }
//  lqr_Start(lcp);
//  hdlc_StartTimer(&p->hdlc);
    fp->more.reqs = fp->more.naks = fp->more.rejs = lcp->cfg.fsm.maxreq * 3;

//  lcp_SendIdentification(lcp);

  return 1;
}

static void
LcpLayerDown(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* About to come down */

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    PPPD_LOG_INFO(("%s: LayerDown\n", fp->link->name));
    lcp_Setup(fsm2lcp(fp), 0);
}
static int
lcp_auth_nak(struct lcp *lcp, struct fsm_decode *dec)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct fsm_opt nak;

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    nak.hdr.id = TY_AUTHPROTO;

    if (IsAccepted(lcp->cfg.pap))
    {
        nak.hdr.len = 4;
        nak.data[0] = (unsigned char)(PROTO_PAP >> 8);
        nak.data[1] = (unsigned char)PROTO_PAP;
        fsm_nak(dec, &nak);
        return 1;
    }

    nak.hdr.len = 5;
    nak.data[0] = (unsigned char)(PROTO_CHAP >> 8);
    nak.data[1] = (unsigned char)PROTO_CHAP;

    if (IsAccepted(lcp->cfg.chap05))
    {
        nak.data[2] = 0x05;
        fsm_nak(dec, &nak);
    }
    else
    {
        return 0;
    }

    return 1;
}

static void
LcpDecodeConfig(struct fsm *fp, u_char *cp, u_char *end, int mode_type,
                struct fsm_decode *dec)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    /* Deal with incoming PROTO_LCP */
    struct lcp *lcp = fsm2lcp(fp);
    int sz, pos, op, callback_req, chap_type;
    u_int32_t magic, accmap;
    u_short mru, phmtu, maxmtu, maxmru, wantmtu, wantmru, proto;
    char request[20], desc[22];
    struct fsm_opt *opt, nak;

    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
    sz = op = callback_req = 0;

    while (end - cp >= sizeof(opt->hdr))
    {
        if ((opt = fsm_readopt(&cp)) == NULL)
        break;

        snprintf(request, sizeof request, " %s[%d]", protoname(opt->hdr.id),
             opt->hdr.len);

        switch (opt->hdr.id)
        {
                case TY_MRU:
      		    lcp->mru_req = 1;
                    ua_ntohs(opt->data, &mru);
                    PPPD_LOG_INFO(("%s %d\n", request, mru));

                    switch (mode_type)
                    {
                        case MODE_REQ:
                            maxmtu = 0;
        		    if (lcp->cfg.max_mtu && (!maxmtu || maxmtu > lcp->cfg.max_mtu))
          		    maxmtu = lcp->cfg.max_mtu;
        		    wantmtu = lcp->cfg.mtu;
        		    if (maxmtu && wantmtu > maxmtu)
        		    {
          			PPPD_LOG_INFO(("%s: Reducing configured MTU from %u to %u\n",
                    			 fp->link->name, wantmtu, maxmtu));
          			wantmtu = maxmtu;
        		    }
			    if (maxmtu && mru > maxmtu)
			    {
          			lcp->his_mru = maxmtu;
          			nak.hdr.id = TY_MRU;
          			nak.hdr.len = 4;
          			ua_htons(&lcp->his_mru, nak.data);
          			fsm_nak(dec, &nak);
        		    }
        		    else if (wantmtu && mru < wantmtu)
        		    {
          			/* Push him up to MTU or MIN_MRU */
          			lcp->his_mru = wantmtu;
          			nak.hdr.id = TY_MRU;
          			nak.hdr.len = 4;
          			ua_htons(&lcp->his_mru, nak.data);
          			fsm_nak(dec, &nak);
        		    }
        		    else
        		    {
          			lcp->his_mru = mru;
          			fsm_ack(dec, opt);
        		    }
        		    break;
      			case MODE_NAK:
        		    maxmru = 0;
        		    if (lcp->cfg.max_mru && (!maxmru || maxmru > lcp->cfg.max_mru))
          		    maxmru = lcp->cfg.max_mru;
        		    wantmru = lcp->cfg.mru > maxmru ? maxmru : lcp->cfg.mru;
        		    if (wantmru && mru > wantmru)
          		    lcp->want_mru = wantmru;
        		    else if (mru > maxmru)
          		    lcp->want_mru = maxmru;
        		    else if (mru < MIN_MRU)
          		    lcp->want_mru = MIN_MRU;
        		    else
          		    lcp->want_mru = mru;

        		    break;
      			case MODE_REJ:
        		    lcp->his_reject |= (1 << opt->hdr.id);
        		    break;
      		    }
      		    break;

                case TY_ACCMAP:
      		    ua_ntohl(opt->data, &accmap);
      		    PPPD_LOG_INFO(("%s 0x%08lx\n", request, (u_long)accmap));
      		    switch (mode_type)
      		    {
      			case MODE_REQ:
        		    lcp->his_accmap = accmap;
        		    fsm_ack(dec, opt);
        		    break;
      			case MODE_NAK:
        		    lcp->want_accmap = accmap;
        		    break;
      			case MODE_REJ:
        		    lcp->his_reject |= (1 << opt->hdr.id);
        		    break;
        	    }
      		    break;

                case TY_AUTHPROTO:
      		    ua_ntohs(opt->data, &proto);
                    chap_type = opt->hdr.len == 5 ? opt->data[2] : 0;

      		    PPPD_LOG_INFO(("%s 0x%04x (%s)\n", request, proto,
                    Auth2Nam(proto, chap_type)));
		    switch (mode_type)
		    {
      			case MODE_REQ:
        		    switch (proto)
        		    {
        			case PROTO_PAP:
          			    if (opt->hdr.len == 4 && IsAccepted(lcp->cfg.pap))
          			    {
            				lcp->his_auth = proto;
            				lcp->his_authtype = 0;
            				fsm_ack(dec, opt);
          			    }
          			    else if (!lcp_auth_nak(lcp, dec))
          			    {
            				lcp->my_reject |= (1 << opt->hdr.id);
            				fsm_rej(dec, opt);
          			    }

          			    break;

        			case PROTO_CHAP:
          			    if ((chap_type == 0x05 && IsAccepted(lcp->cfg.chap05)))
          			    {

            				lcp->his_auth = proto;
            				lcp->his_authtype = chap_type;
            				fsm_ack(dec, opt);
          			    }
          			    else
          			    {
            				if (chap_type != 0x05)
              				PPPD_LOG_WARN(("%s not supported\n",
                         		Auth2Nam(PROTO_CHAP, chap_type)));
			                if (!lcp_auth_nak(lcp, dec))
			                {
              				    lcp->my_reject |= (1 << opt->hdr.id);
              				    fsm_rej(dec, opt);
                                        }
                                    }
          			    break;

        			default:
          			    PPPD_LOG_INFO(("%s 0x%04x - not recognised\n",
                    							request, proto));
          			    if (!lcp_auth_nak(lcp, dec))
          			    {
            				lcp->my_reject |= (1 << opt->hdr.id);
            				fsm_rej(dec, opt);
          			    }
          			    break;
        		    }
        		    break;

      			case MODE_NAK:
        		    switch (proto)
        		    {
        			case PROTO_PAP:
          			    if (IsEnabled(lcp->cfg.pap))
          			    {
            				lcp->want_auth = PROTO_PAP;
            				lcp->want_authtype = 0;
          			    }
          			    else
          			    {
            				PPPD_LOG_INFO(("Peer will only send PAP (not enabled)\n"));
            				lcp->his_reject |= (1 << opt->hdr.id);
          			    }

          			    break;
        			case PROTO_CHAP:
          			    if (chap_type == 0x05 && IsEnabled(lcp->cfg.chap05))
          			    {
            			        lcp->want_auth = PROTO_CHAP;
            			        lcp->want_authtype = 0x05;
			            }
			            else
			            {
            				PPPD_LOG_INFO(("Peer will only send %s (not %s)\n",
                       			Auth2Nam(PROTO_CHAP, chap_type),
                       		        "supported"));
            				lcp->his_reject |= (1 << opt->hdr.id);
          			    }
          			    break;
        			default:
          			    /* We've been NAK'd with something we don't understand :-( */
          			    lcp->his_reject |= (1 << opt->hdr.id);
          			    break;
        		    }
        		    break;

      			case MODE_REJ:
        		    lcp->his_reject |= (1 << opt->hdr.id);
        		    break;
      		    }
      		    break;
    		case TY_MAGICNUM:
      		    ua_ntohl(opt->data, &magic);
                    PPPD_LOG_INFO(("%s 0x%08lx\n", request, (u_long)magic));

                    switch (mode_type)
                    {
                        case MODE_REQ:
                            if (lcp->want_magic)
                            {
          			/* Validate magic number */
                                if (magic == lcp->want_magic)
                                {
            		            sigset_t emptyset;

            			    PPPD_LOG_INFO(("Magic is same (%08lx) - %d times\n",
                      					(u_long)magic, ++lcp->LcpFailedMagic));
            			    lcp->want_magic = GenerateMagic();
            			    fsm_nak(dec, opt);
            			    ualarm(TICKUNIT * (4 + 4 * lcp->LcpFailedMagic), 0);
            			    sigemptyset(&emptyset);
            			    sigsuspend(&emptyset);
          		        }
          		        else
          		        {
                                    lcp->his_magic = magic;
                                    lcp->LcpFailedMagic = 0;
                                    fsm_ack(dec, opt);
                                }
                            }
                            else
                            {
                                lcp->my_reject |= (1 << opt->hdr.id);
                                fsm_rej(dec, opt);
                            }
                            break;
                        case MODE_NAK:
                            PPPD_LOG_INFO((" Magic 0x%08lx is NAKed!\n", (u_long)magic));
                            lcp->want_magic = GenerateMagic();
                            break;
                        case MODE_REJ:
                            PPPD_LOG_INFO((" Magic 0x%08x is REJected!\n", magic));
                            lcp->want_magic = 0;
                            lcp->his_reject |= (1 << opt->hdr.id);
                            break;
                    }
                    break;

    		case TY_PROTOCOMP:
      		    PPPD_LOG_INFO(("%s\n", request));

      		    switch (mode_type)
      		    {
      			case MODE_REQ:
        		    if (IsAccepted(lcp->cfg.protocomp))
        		    {
          			lcp->his_protocomp = 1;
          			fsm_ack(dec, opt);
        		    }
        		    else
        		    {
				#ifdef OLDMST
          			/* MorningStar before v1.3 needs NAK */
          			    fsm_nak(dec, opt);
				#else
          			    fsm_rej(dec, opt);
          			    lcp->my_reject |= (1 << opt->hdr.id);
				#endif
        		    }
        		    break;
      		        case MODE_NAK:
      			case MODE_REJ:
        		    lcp->want_protocomp = 0;
           		    lcp->his_reject |= (1 << opt->hdr.id);
        		    break;
      		    }
      		    break;

    		case TY_ACFCOMP:
      		    PPPD_LOG_INFO(("%s\n", request));
      		    switch (mode_type)
      		    {
      			case MODE_REQ:
        		    if (IsAccepted(lcp->cfg.acfcomp))
        		    {
          			lcp->his_acfcomp = 1;
          			fsm_ack(dec, opt);
        		    }
        		    else
        		    {
				#ifdef OLDMST
          			    /* MorningStar before v1.3 needs NAK */
          			    fsm_nak(dec, opt);
				#else
          			    fsm_rej(dec, opt);
          			    lcp->my_reject |= (1 << opt->hdr.id);
				#endif
        		    }

        		    break;
      			case MODE_NAK:
      			case MODE_REJ:
        		    lcp->want_acfcomp = 0;
        		    lcp->his_reject |= (1 << opt->hdr.id);
        		    break;
      		    }
      		    break;
    		default:
      		    sz = (sizeof desc - 2) / 2;
      		    if (sz > opt->hdr.len - 2)
        	    sz = opt->hdr.len - 2;
      		    pos = 0;
      		    desc[0] = sz ? ' ' : '\0';
      		    for (pos = 0; sz--; pos++)
        		sprintf(desc+(pos<<1)+1, "%02x", opt->data[pos]);

      		    PPPD_LOG_INFO(("%s%s\n", request, desc));

      		    if (mode_type == MODE_REQ)
      		    {
        		fsm_rej(dec, opt);
        		lcp->my_reject |= (1 << opt->hdr.id);
                    }
                    break;

        }
        if (mode_type == MODE_REQ && !lcp->mru_req)
        {
            mru = DEF_MRU;
            phmtu = 0;
            if (phmtu && mru > phmtu)
            mru = phmtu;
            if (mru > lcp->cfg.max_mtu)
            mru = lcp->cfg.max_mtu;
            if (mru < DEF_MRU)
            {
                /* Don't let the peer use the default MRU */
                lcp->his_mru = lcp->cfg.mtu && lcp->cfg.mtu < mru ? lcp->cfg.mtu : mru;
                nak.hdr.id = TY_MRU;
                nak.hdr.len = 4;
                ua_htons(&lcp->his_mru, nak.data);
                fsm_nak(dec, &nak);
                lcp->mru_req = 1;	/* Don't keep NAK'ing this */
            }
        }
        fsm_opt_normalise(dec);
    }
}

extern struct mbuf *
lcp_Input(struct bundle *bundle, struct link *l, struct mbuf *bp)
{
    /* Got PROTO_LCP from link */
    m_settype(bp, MB_LCPIN);
    fsm_Input(&l->lcp.fsm, bp);
    return NULL;
}
