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
 * $FreeBSD: src/usr.sbin/ppp/ipcp.c,v 1.119 2003/06/19 18:55:49 ume Exp $
 */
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

#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_api.h>

#include <errno.h>
#include <fcntl.h>
#include <arpa/nameser.h>
#include <resolv.h>
#include <stdarg.h>
#include <stdlib.h>
#include <bsd_common.h>
#include <hdlc.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <net/if.h>
#include <net/route.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/un.h>

#include <errno.h>
#include <fcntl.h>
#include <paths.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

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

#undef REJECTED
#define	REJECTED(p, x)	((p)->peer_reject & (1<<(x)))
#define isip(ch) (((ch) >= '0' && (ch) <= '9') || (ch) == '.')

int IPCP=0;
struct compreq {
  u_short proto;
  u_char slots;
  u_char compcid;
};

static int IpcpLayerUp(struct fsm *);
static void IpcpLayerDown(struct fsm *);
static void IpcpLayerStart(struct fsm *);
static void IpcpLayerFinish(struct fsm *);
static void IpcpInitRestartCounter(struct fsm *, int);
static void IpcpSendConfigReq(struct fsm *);
static void IpcpSentTerminateReq(struct fsm *);
static void IpcpSendTerminateAck(struct fsm *, u_char);
static void IpcpDecodeConfig(struct fsm *, u_char *, u_char *, int, struct fsm_decode *);

static struct fsm_callbacks ipcp_Callbacks = {
  IpcpLayerUp,
  IpcpLayerDown,
  IpcpLayerStart,
  IpcpLayerFinish,
  IpcpInitRestartCounter,
  IpcpSendConfigReq,
  IpcpSentTerminateReq,
  IpcpSendTerminateAck,
  IpcpDecodeConfig,
  fsm_NullRecvResetReq,
  fsm_NullRecvResetAck
};


const char *
NumStr(long val, char *buf, size_t sz)
{
  static char result[23];		/* handles 64 bit numbers */

  if (buf == NULL || sz == 0) {
    buf = result;
    sz = sizeof result;
  }
  snprintf(buf, sz, "<%ld>", val);
  return buf;
}

static const char *
protoname(int proto)
{
  static struct {
    int id;
    const char *txt;
  } cftypes[] = {
    /* Check out the latest ``Assigned numbers'' rfc (rfc1700.txt) */
    { 1, "IPADDRS" },		/* IP-Addresses */	/* deprecated */
    { 2, "COMPPROTO" },		/* IP-Compression-Protocol */
    { 3, "IPADDR" },		/* IP-Address */
    { 129, "PRIDNS" },		/* 129: Primary DNS Server Address */
    { 130, "PRINBNS" },		/* 130: Primary NBNS Server Address */
    { 131, "SECDNS" },		/* 131: Secondary DNS Server Address */
    { 132, "SECNBNS" }		/* 132: Secondary NBNS Server Address */
  };
  int f;

  for (f = 0; f < sizeof cftypes / sizeof *cftypes; f++)
    if (cftypes[f].id == proto)
      return cftypes[f].txt;

  return NumStr(proto, NULL, 0);
}

void
ipcp_Init(struct ipcp *ipcp, struct bundle *bundle, struct link *l,
          const struct fsm_parent *parent)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  static const char * const timer_names[] =
    {"IPCP restart", "IPCP openmode", "IPCP stopped"};

  PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));

  fsm_Init(&ipcp->fsm, "IPCP", PROTO_IPCP, 1, IPCP_MAXCODE, LogIPCP,
           bundle, l, parent, &ipcp_Callbacks, timer_names);
  ipcp->cfg.ns.dns[0].s_addr = INADDR_NONE;
  ipcp->cfg.ns.dns[1].s_addr = INADDR_NONE;
  ipcp->cfg.ns.dns_neg = 0x00;
  ipcp->cfg.ns.nbns[0].s_addr = INADDR_ANY;
  ipcp->cfg.ns.nbns[1].s_addr = INADDR_ANY;

  ipcp->cfg.fsm.timeout = DEF_FSMRETRY;
  ipcp->cfg.fsm.maxreq = DEF_FSMTRIES;
  ipcp->cfg.fsm.maxtrm = DEF_FSMTRIES;
  ipcp->cfg.vj.neg = 0;

  memset(&ipcp->my_ip, '\0', sizeof(struct in_addr) );
  memset(&ipcp->cfg.ns.dns[0], '\0', sizeof(struct in_addr) );
  memset(&ipcp->cfg.ns.dns[1], '\0', sizeof(struct in_addr) );
  memset(&ipcp->peer_ip, '\0', sizeof(struct in_addr));
  ipcp_Setup(ipcp, INADDR_NONE);
}

void
ipcp_Destroy(struct ipcp *ipcp)
{
}

void
ipcp_SetLink(struct ipcp *ipcp, struct link *l)
{
  ipcp->fsm.link = l;
}

void
ipcp_Setup(struct ipcp *ipcp, u_int32_t mask)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));

  PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));
  IPCP = 1;
  ipcp->fsm.open_mode = 0;
  ipcp->heis1172 = 0;
  ipcp->peer_req = 0;
  ipcp->peer_compproto = 0;
  ipcp->my_compproto = 0;
  ipcp->peer_reject = 0;
  ipcp->my_reject = 0;
  /* Copy startup values into ipcp->ns.dns */
  if (ipcp->cfg.ns.dns[0].s_addr != INADDR_NONE)
    memcpy(ipcp->ns.dns, ipcp->cfg.ns.dns, sizeof ipcp->ns.dns);
}

static void
IpcpInitRestartCounter(struct fsm *fp, int what)
{
  /* Set fsm timer load */
  struct ipcp *ipcp = fsm2ipcp(fp);

  fp->FsmTimer.load = ipcp->cfg.fsm.timeout * SECTICKS;
  switch (what) {
    case FSM_REQ_TIMER:
      fp->restart = ipcp->cfg.fsm.maxreq;
      break;
    case FSM_TRM_TIMER:
      fp->restart = ipcp->cfg.fsm.maxtrm;
      break;
    default:
      fp->restart = 1;
      break;
  }
}

static void
IpcpSendConfigReq(struct fsm *fp)
{
  /* Send config REQ please */
  struct ipcp *ipcp = fsm2ipcp(fp);
  u_char buff[24];
  struct fsm_opt *o;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

  o = (struct fsm_opt *)buff;

  if (!REJECTED(ipcp, TY_IPADDR)) {
    memcpy(o->data, &ipcp->my_ip.s_addr, 4);
    INC_FSM_OPT(TY_IPADDR, 6, o);
  }

  if (ipcp->my_compproto && !REJECTED(ipcp, TY_COMPPROTO)) {
    if (ipcp->heis1172) {
      u_int16_t proto = PROTO_VJCOMP;

      ua_htons(&proto, o->data);
      INC_FSM_OPT(TY_COMPPROTO, 4, o);
    } else {
      struct compreq req;

      req.proto = htons(ipcp->my_compproto >> 16);
      req.slots = (ipcp->my_compproto >> 8) & 255;
      req.compcid = ipcp->my_compproto & 1;
      memcpy(o->data, &req, 4);
      INC_FSM_OPT(TY_COMPPROTO, 6, o);
    }
  }

  if (IsEnabled(ipcp->cfg.ns.dns_neg)) {
    if (!REJECTED(ipcp, TY_PRIMARY_DNS - TY_ADJUST_NS)) {
      memcpy(o->data, &ipcp->ns.dns[0].s_addr, 4);
      INC_FSM_OPT(TY_PRIMARY_DNS, 6, o);
    }

    if (!REJECTED(ipcp, TY_SECONDARY_DNS - TY_ADJUST_NS)) {
      memcpy(o->data, &ipcp->ns.dns[1].s_addr, 4);
      INC_FSM_OPT(TY_SECONDARY_DNS, 6, o);
    }
  }

  fsm_Output(fp, CODE_CONFIGREQ, fp->reqid, buff, (u_char *)o - buff,
             MB_IPCPOUT);
}

static void
IpcpSentTerminateReq(struct fsm *fp)
{
  /* Term REQ just sent by FSM */
}

static void
IpcpSendTerminateAck(struct fsm *fp, u_char id)
{
  /* Send Term ACK please */
  fsm_Output(fp, CODE_TERMACK, id, NULL, 0, MB_IPCPOUT);
}

static void
IpcpLayerStart(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* We're about to start up ! */
  struct ipcp *ipcp = fsm2ipcp(fp);

  PPPD_LOG_INFO(("%s: LayerStart.\n", fp->link->name));
  fp->more.reqs = fp->more.naks = fp->more.rejs = ipcp->cfg.fsm.maxreq * 3;
  ipcp->peer_req = 0;
}

static void
IpcpLayerFinish(struct fsm *fp)
{
  /* We're now down */
  PPPD_LOG_FN_ENTRY((__FUNCTION__));

  PPPD_LOG_INFO(("%s: LayerFinish.\n", fp->link->name));
}

static void
IpcpLayerDown(struct fsm *fp)
{
  /* About to come down */
  SYSTEM_STATUS lret;
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  struct ipcp *ipcp = fsm2ipcp(fp);
  PPPD_SERVER_DeviceInterface* device_info;
  lret = PPPD_SERVER_GetNode_bundle(fp->bundle, &device_info);
  if(!SYSTEM_STATUS_IS_OK(lret))
  {
	  PPPD_LOG_ERROR(("Could not found the node:: could not close connection"));
  }

  if(device_info != NULL)
  {
  int mtu;
  mtu=fp->bundle->links->physical->link.lcp.cfg.mtu;
 IPCP =1;
	  lret = delete_tunnelInterface(device_info->interface_name, mtu, ipcp->my_ip,ipcp->peer_ip);
	  if(!SYSTEM_STATUS_IS_OK(lret))
	  {	
		  PPPD_LOG_ERROR(("Failed to Delete tunnel interface"));
	  }
	  else
	  {
		  PPPD_LOG_INFO(("successfully Deleted tunnel interface"));
	  }	
}
}

static int
IpcpLayerUp(struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* We're now up */
  struct ipcp *ipcp = fsm2ipcp(fp);

	SYSTEM_STATUS lret = PPPD_STATUS_OK;
  PPPD_SERVER_DeviceInterface* device_info;
  lret = PPPD_SERVER_GetNode_bundle(fp->bundle, &device_info);
  if(!SYSTEM_STATUS_IS_OK(lret))
  {
		PPPD_LOG_ERROR(("Could not found the node \n"));
  }
	if(lret == PPPD_STATUS_OK)
	{
		int mtu;
		mtu=fp->bundle->links->physical->link.lcp.cfg.mtu;
		PPPD_LOG_INFO(("MTUS is = %d\n",mtu));
		PPPD_LOG_INFO(("SETTING XNET PARAMS:.........\n"));
		lret = initialize_tunnelInterface(device_info->interface_name, mtu, ipcp->my_ip, \
				ipcp->peer_ip, &(ipcp->ns.dns[0]) );
		if(!SYSTEM_STATUS_IS_OK(lret))
		{
			PPPD_LOG_ERROR(("Failed to Initialize tunnel interface"));
		}
	}

  PPPD_SERVER_Msg srv_response;
  strcpy(srv_response.ServerAsyncErrorMsg.interfaceName, device_info->interface_name);
  srv_response.ServerAsyncErrorMsg.type = PPPD_ASYNC_ERROR;
	if(lret == PPPD_STATUS_OK)
	{
		PPPD_LOG_INFO(("successfully Initialized tunnel interface"));
		device_info->deviceState = OPENED;
		srv_response.ServerAsyncErrorMsg.error_code = PPPD_STATUS_OK;
  PPPD_LOG_INFO(("<<FSM>>********PPPD_STATE_IPLAYER_UP**** sending callback \n"));
  lret =  PPPD_SERVER_ipc_send(
    		device_info->ptProcessList->ipcConnHandle,
				0, &srv_response);

		if(lret != PPPD_STATUS_OK)
    {
			PPPD_LOG_ERROR(("Ipc send failure \n"));
     }
		else
		{
			PPPD_LOG_INFO(("%s: LayerUp.\n", fp->link->name));
		}
        if(g_debug_pppd_enabled)
        {
            write(debug_fd,"#IPCP LAYER IS UP\n",17);
        }
  IPCP=0;
		/*
		 * Check if the PPPD_GetOptions API has been invoked during the link establishment process,
		 * If so then inform the Client with the parameters
		 */
		if(device_info->optionsFlag == true)
		{
			PPPD_LOG_INFO(("Response to PPPD_GetOptions API is pending... \n"));
			lret = PPPD_SERVER_UpdateOptionsMsg(device_info);
			if(lret != PPPD_STATUS_OK)
			{
				PPPD_LOG_ERROR(("PPPD_SERVER_UpdateOptionsMsg failed \n"));
			}
			else 
			{
				PPPD_LOG_INFO(("PPPD_SERVER_UpdateOptionsMsg success \n"));
			}
		}
		else
		{
			PPPD_LOG_INFO(("No Response to PPPD_GetOptions API is pending... \n"));
		}
	}
	else
	{
		PPPD_LOG_INFO(("Calling PPPD_PostLinkDownMsg... \n"));
		PPPD_PostLinkDownMsg(device_info->bundle_info, PPPD_STATUS_FAILURE);
		PPPD_LOG_INFO(("Completed PPPD_PostLinkDownMsg... \n"));
		/* Inform the PPPD's Client that an error occured */
		srv_response.ServerAsyncErrorMsg.error_code = PPPD_STATUS_FAILURE;
		lret =  PPPD_SERVER_ipc_send(
				device_info->ptProcessList->ipcConnHandle,
				0, &srv_response);

		if(lret != PPPD_STATUS_OK)
		{
			PPPD_LOG_ERROR(("Ipc send failure \n"));
		}
	}

  return 1;
}

static void
ipcp_ValidateReq(struct ipcp *ipcp, struct in_addr ip, struct fsm_decode *dec)
{
  ipcp->peer_ip = ip;
  *dec->ackend++ = TY_IPADDR;
  *dec->ackend++ = 6;
  memcpy(dec->ackend, &ip.s_addr, 4);
  dec->ackend += 4;
}

static void
IpcpDecodeConfig(struct fsm *fp, u_char *cp, u_char *end, int mode_type,
                 struct fsm_decode *dec)
{
  /* Deal with incoming PROTO_IPCP */
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  struct ipcp *ipcp = fsm2ipcp(fp);
  int gotdnsnak;
  u_int32_t compproto;
  struct compreq *pcomp;
  struct in_addr ipaddr, dstipaddr;
  char tbuff[100], tbuff2[100];
  struct fsm_opt *opt;

  gotdnsnak = 0;

  while (end - cp >= sizeof(opt->hdr)) {
    if ((opt = fsm_readopt(&cp)) == NULL)
      break;

    snprintf(tbuff, sizeof tbuff, " %s[%d]", protoname(opt->hdr.id),
             opt->hdr.len);

    switch (opt->hdr.id) {
    case TY_IPADDR:		/* RFC1332 */
      memcpy(&ipaddr.s_addr, opt->data, 4);
      PPPD_LOG_INFO(("%s %s\n", tbuff, inet_ntoa(ipaddr)));

      switch (mode_type) {
      case MODE_REQ:
        ipcp->peer_req = 1;
        ipcp_ValidateReq(ipcp, ipaddr, dec);
        break;

      case MODE_NAK:
          ipcp->my_ip = ipaddr;
        break;

      case MODE_REJ:
        ipcp->peer_reject |= (1 << opt->hdr.id);
        break;
      }
      break;

    case TY_COMPPROTO:
      pcomp = (struct compreq *)opt->data;
      compproto = (ntohs(pcomp->proto) << 16) + (pcomp->slots << 8) +
                  pcomp->compcid;

      switch (mode_type) {
      case MODE_REQ:
        if (!IsAccepted(ipcp->cfg.vj.neg))
          fsm_rej(dec, opt);
        break;

      case MODE_NAK:
        compproto = 0;
        PPPD_LOG_INFO(("%s changing compproto: %08x --> %08x\n",
                   tbuff, ipcp->my_compproto, compproto));
        ipcp->my_compproto = compproto;
        break;

      case MODE_REJ:
        ipcp->peer_reject |= (1 << opt->hdr.id);
        break;
      }
      break;

    case TY_IPADDRS:		/* RFC1172 */
      memcpy(&ipaddr.s_addr, opt->data, 4);
      memcpy(&dstipaddr.s_addr, opt->data + 4, 4);
      snprintf(tbuff2, sizeof tbuff2, "%s %s,", tbuff, inet_ntoa(ipaddr));
      PPPD_LOG_INFO(("%s %s\n", tbuff2, inet_ntoa(dstipaddr)));

      switch (mode_type) {
      case MODE_REQ:
        fsm_rej(dec, opt);
        break;

      case MODE_NAK:
      case MODE_REJ:
        break;
      }
      break;

    case TY_PRIMARY_DNS:	/* DNS negotiation (rfc1877) */
    case TY_SECONDARY_DNS:
      memcpy(&ipaddr.s_addr, opt->data, 4);
      PPPD_LOG_INFO(("%s %s\n", tbuff, inet_ntoa(ipaddr)));

      switch (mode_type) {
      case MODE_REQ:
        if (!IsAccepted(ipcp->cfg.ns.dns_neg)) {
          ipcp->my_reject |= (1 << (opt->hdr.id - TY_ADJUST_NS));
          fsm_rej(dec, opt);
          break;
        }
        break;

      case MODE_NAK:
        if (IsEnabled(ipcp->cfg.ns.dns_neg)) {
          gotdnsnak = 1;
          memcpy(&ipcp->ns.dns[opt->hdr.id == TY_PRIMARY_DNS ? 0 : 1].s_addr,
                 opt->data, 4);
        }
        break;

      case MODE_REJ:		/* Can't do much, stop asking */
        ipcp->peer_reject |= (1 << (opt->hdr.id - TY_ADJUST_NS));
        break;
      }
      break;

    case TY_PRIMARY_NBNS:	/* M$ NetBIOS nameserver hack (rfc1877) */
    case TY_SECONDARY_NBNS:
      memcpy(&ipaddr.s_addr, opt->data, 4);
      PPPD_LOG_INFO(("%s %s\n", tbuff, inet_ntoa(ipaddr)));

      switch (mode_type) {
      case MODE_REQ:
        break;

      }
      ipcp->my_reject |= (1 << opt->hdr.id);
      fsm_rej(dec, opt);
      break;

    default:
      if (mode_type != MODE_NOP) {
        ipcp->my_reject |= (1 << opt->hdr.id);
        fsm_rej(dec, opt);
      }
      break;
    }
  }

  if (gotdnsnak) {
  }

  if (mode_type != MODE_NOP) {
    if (mode_type == MODE_REQ && !ipcp->peer_req) {
      if (dec->rejend == dec->rej && dec->nakend == dec->nak) {
        /*
         * Pretend the peer has requested an IP.
         * We do this to ensure that we only send one NAK if the only
         * reason for the NAK is because the peer isn't sending a
         * TY_IPADDR REQ.  This stops us from repeatedly trying to tell
         * the peer that we have to have an IP address on their end.
         */
        ipcp->peer_req = 1;
      }
    }
    fsm_opt_normalise(dec);
  }
}

extern struct mbuf *
ipcp_Input(struct bundle *bundle, struct link *l, struct mbuf *bp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* Got PROTO_IPCP from link */
  m_settype(bp, MB_IPCPIN);
  if (bundle_Phase(bundle) == PHASE_NETWORK && IPCP)
    fsm_Input(&bundle->ncp.ipcp.fsm, bp);
  else {
    if ((bundle_Phase(bundle) < PHASE_NETWORK) || (!IPCP))
      PPPD_LOG_WARN(("%s: Error: Unexpected IPCP in phase %s (ignored)\n",
                 l->name, bundle_PhaseName(bundle)));
    m_freem(bp);
  }
  return NULL;
}
int
ipcp_PushPacket(struct ipcp *ipcp, struct link *l,struct mbuf *bp)
{
    struct bundle *bundle = ipcp->fsm.bundle;
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

    if (ipcp->fsm.state != ST_OPENED)
        return 0;

    /*
     * If ccp is not open but is required, do nothing.
     */
    if (l->ccp.fsm.state != ST_OPENED && ccp_Required(&l->ccp)) {
        PPPD_LOG_INFO(("%s: Not transmitting... waiting for CCP\n", l->name));
        return 0;
    }
    if(g_debug_pppd_enabled)
    {
        write(debug_fd,"#Sending IPCP packet\r\n",21);
    }
    link_PushPacket(l, bp, bundle, 0, PROTO_IP);
    return 0;
}
