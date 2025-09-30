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
 * $FreeBSD: src/usr.sbin/ppp/bundle.c,v 1.133 2002/08/27 20:11:57 brian Exp $
 */
#include <stdbool.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_api.h>
#include <bsd_common.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <net/if.h>
#include <net/route.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/un.h>
#include <pppd_messages.h>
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
#include <pppd_server.h>
PPPD_SERVER_Info* g_srv_info = NULL; /* global server parameters */
#define LINKDOWN_MSG_CALLED 1
static const char * const PhaseNames[] = {
  "Dead", "Establish", "Authenticate", "Network", "Terminate"
};

bool callback_flag = false;

const char *
bundle_PhaseName(struct bundle *bundle)
{
  return bundle->phase <= PHASE_TERMINATE ?
    PhaseNames[bundle->phase] : "unknown";
}

void
bundle_NewPhase(struct bundle *bundle, u_int new)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  if (new == bundle->phase)
    return;
  SYSTEM_STATUS lret;
  PPPD_SERVER_DeviceInterface* device_info;
  lret = PPPD_SERVER_GetNode_bundle(bundle, &device_info);
  if(!SYSTEM_STATUS_IS_OK(lret))
  {
	  PPPD_LOG_ERROR(("Could not found the node:: could not close connection"));
	  return;
  }
  PPPD_SERVER_Msg srv_response;
  srv_response.ServerAsyncStateMsg.ptprogressCb = device_info->ptProgressCb;
  /*How to find interface name */

  srv_response.ServerAsyncStateMsg.type = PPPD_ASYNC_PROGRESS;


  if (new <= PHASE_TERMINATE) {
    PPPD_LOG_INFO(("bundle: %s\n", PhaseNames[new]));
  }

  switch (new) {
  case PHASE_DEAD:
    PPPD_LOG_INFO(("<<FSM>>****** PHASE_DEAD \n"));
    bundle->phase = new;
    break;

  case PHASE_ESTABLISH:

    bundle->phase = new;
    PPPD_LOG_INFO(("<<FSM>>********PPPD_STATE_LCP_STARTING**** sending callback \n"));
    srv_response.ServerAsyncStateMsg.currentState = PPPD_STATE_LCP_STARTING;
    lret =  PPPD_SERVER_ipc_send(
    		device_info->ptProcessList->ipcConnHandle,
		0,
		&srv_response);

    break;

  case PHASE_AUTHENTICATE:
	PPPD_LOG_INFO(("<<FSM>>********PPPD_STATE_AUTHENTICATE*** sending callback \n"));
	srv_response.ServerAsyncStateMsg.currentState = PPPD_STATE_AUTHENTICATING;
	lret =  PPPD_SERVER_ipc_send(
			device_info->ptProcessList->ipcConnHandle,
			0,
			&srv_response);

    bundle->phase = new;
    break;

  case PHASE_NETWORK:
	PPPD_LOG_INFO(("<<FSM>>********PPPD_STATE_IPCP_STARTING**** sending callback \n"));
	srv_response.ServerAsyncStateMsg.currentState = PPPD_STATE_IPCP_STARTING;
	lret =  PPPD_SERVER_ipc_send(
			device_info->ptProcessList->ipcConnHandle,
			0,
			&srv_response);
	 /*Call back for ncp */
    if (ncp_fsmStart(&bundle->ncp, bundle))
    {
        bundle->phase = new;
    }
    else
    {
        PPPD_LOG_INFO(("bundle: All NCPs are disabled\n"));
        bundle_Close(bundle);
    }
    break;

  case PHASE_TERMINATE:
    PPPD_LOG_INFO(("<<FSM>>****** PHASE_TERMINATE\n"));
    bundle->phase = new;
    break;
  }
}

static void
bundle_LayerStart(void *v, struct fsm *fp)
{
  /* The given FSM is about to start up ! */
}




static void
bundle_LayerUp(void *v, struct fsm *fp)
{
  /*
   * The given fsm is now up
   * If it's an LCP, adjust our phys_mode.open value and check the
   * autoload timer.
   * If it's the first NCP, calculate our bandwidth
   * If it's the first NCP, set our ``upat'' time
   * If it's the first NCP, start the idle timer.
   * If it's an NCP, tell our -background parent to go away.
   * If it's the first NCP, start the autoload timer
   */

}

static void
bundle_LayerDown(void *v, struct fsm *fp)
{
  /*
   * The given FSM has been told to come down.
   * If it's our last NCP, stop the idle timer.
   * If it's our last NCP, clear our ``upat'' value.
   * If it's our last NCP, stop the autoload timer
   * If it's an LCP, adjust our phys_type.open value and any timers.
   * If it's an LCP and we're in multilink mode, adjust our tun
   * If it's the last LCP, down all NCPs
   * speed and make sure our minimum sequence number is adjusted.
   */

    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO(("\n Enetring .. <%s> \n", __FUNCTION__));

    struct bundle *bundle = (struct bundle *)v;
    ncp2initial(&bundle->ncp);

}

void
bundle_LayerFinish(void *v, struct fsm *fp)
{
  /* The given fsm is now down (fp cannot be NULL)
   *
   * If it's the last NCP, fsm_Close all LCPs
   * If it's the last NCP, bring any MP layer down
   */
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct bundle *bundle = (struct bundle *)v;
	bool post_down_called = 0;

	PPPD_LOG_INFO(("State machine: protocol = 0x%x, state = %d \n", fp->proto, fp->state));
    if (isncp(fp->proto) && !ncp_LayersUnfinished(&bundle->ncp))
    {
		PPPD_LOG_INFO(("bundle phase = %d \n", bundle_Phase(bundle)));
        if (bundle_Phase(bundle) != PHASE_DEAD)
		{
		    PPPD_LOG_INFO(("state machine state NOT DEAD.. moving to TERMINATE \n"));
        bundle_NewPhase(bundle, PHASE_TERMINATE);
		}
    }

    if(fp->proto == PROTO_LCP && fp->state==ST_CLOSED)
    {
    //send_close_response();
    /* Parse the list and get the connection info */
		PPPD_LOG_INFO(("State machine: Protocol is LCP and state is Closed \n"));
		PPPD_LOG_INFO(("Calling PPPD_PostLinkDownMsg \n"));
       PPPD_PostLinkDownMsg(bundle, PPPD_STATUS_OK);
		post_down_called = LINKDOWN_MSG_CALLED;
    }

	PPPD_LOG_INFO(("protocol = 0x%x, state = %d, callback_flag = %d\n", fp->proto, fp->state, callback_flag));
   if (fp->state==ST_STOPPED || (callback_flag==true))
    {
       SYSTEM_STATUS lret;
       PPPD_SERVER_DeviceInterface* device_info;
       lret = PPPD_SERVER_GetNode_bundle(bundle, &device_info);
       if(!SYSTEM_STATUS_IS_OK(lret))
       {
	  PPPD_LOG_ERROR(("Could not found the node:: could not close connection"));
	  return;
       }

		PPPD_LOG_INFO(("protocol = 0x%x, post_down_called = %d \n", fp->proto, post_down_called));
		if(post_down_called != LINKDOWN_MSG_CALLED ) 
		{
			PPPD_LOG_INFO(("Calling PPPD_PostLinkDownMsg \n"));
			PPPD_PostLinkDownMsg(bundle, PPPD_STATUS_OK);
		}

	}
	if((fp->state != ST_STOPPED) && (callback_flag == true))
	{
		PPPD_LOG_INFO(("FSM State %d  callback true\n",fp->state));
    }
    post_down_called = false;
    callback_flag = false;
}

void PPPD_PostLinkDownMsg(struct bundle* bundle, SYSTEM_STATUS ret_status)
{
	PPPD_ITCMsg itc_msg;
	PPPD_CLIENT_Msg* client_msg;
    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("<%s.......%d>\n",__FUNCTION__,__LINE__));
	client_msg = (PPPD_CLIENT_Msg *)PPPD_SERVER_ALLOC(sizeof(PPPD_CLIENT_Msg));
	if (client_msg == NULL)
	{
	PPPD_LOG_INFO(("<%s.......%d>\n",__FUNCTION__,__LINE__));
		PPPD_LOG_ERROR(("malloc of size %d failed",
									sizeof(PPPD_CLIENT_Msg)));
		return;
	}
	memset(client_msg, 0, sizeof(PPPD_CLIENT_Msg));
	client_msg->ClientLinkDownMsg.type = PPPD_LINKDOWN;
	client_msg->ClientLinkDownMsg.bundle_info =  bundle;
	client_msg->ClientLinkDownMsg.ret_status = ret_status;
	itc_msg.recv_msg = client_msg;

	/*assign msg id from the list */
	itc_msg.msg_id = 0;
	itc_msg.msg_len = sizeof(PPPD_CLIENT_Msg);
	/*take connecgtion handle from the list */
	itc_msg.ConnHandle = 0;

	PPPD_LOG_INFO(("<%s.......%d>\n",__FUNCTION__,__LINE__));
	SYSTEM_STATUS lret;
	lret = PPPD_server_itc_send(&g_srv_info->itc_info, &itc_msg );
	if ( SYSTEM_STATUS_IS_OK(lret) )
	{
	PPPD_LOG_INFO(("<%s.......%d>\n",__FUNCTION__,__LINE__));
		PPPD_LOG_INFO(("MESSAGE SENT OVER ITC PASSED"));
	}
	else
	{
	PPPD_LOG_INFO(("<%s.......%d>\n",__FUNCTION__,__LINE__));
		PPPD_LOG_INFO(("MESSAGE SENT OVER ITC FAILED"));
	}
}
void
bundle_Down(struct bundle *bundle, int how)
{

}

void
bundle_Open(struct bundle *bundle)
{
    struct datalink *dl;
	if(NULL != bundle) {
    bundle_NewPhase(bundle,PHASE_ESTABLISH);
    dl = bundle->links;
    datalink_Up(dl, 1, 1);
	}
}

void
bundle_Close(struct bundle *bundle)
{
  /*
   * Please close the given datalink.
   * If name == NULL or name is the last datalink, fsm_Close all NCPs
   * (except our MP)
   * If it isn't the last datalink, just Close that datalink.
   */
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

  struct datalink *dl;
	if(NULL != bundle) {
    dl = bundle->links;
    datalink_Close(dl,CLOSE_LCP);
    if (ncp_LayersUnfinished(&bundle->ncp))
    ncp_Close(&bundle->ncp);
    else
    {
        PPPD_LOG_INFO((" Initialializing NCP \n"));
        ncp2initial(&bundle->ncp);
    }
	}
}
struct bundle *
bundle_Create(
			PPPD_SERVER_Info* server_info,
			PPPD_AuthInfo* tUserConf,PPPD_PPPConfiguration* tPPPConf,
		 	PPPD_IPConfiguration* tIPConf,PPPD_AppConfiguration* tAppConf)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct bundle* bundle;
	PPPD_LOG_INFO(("Requesting memory of (struct bundle) size = %d \n",sizeof(struct bundle)));
	bundle = PPPD_SERVER_ALLOC(sizeof(struct bundle));
    if (bundle==NULL)
    {
       PPPD_LOG_ERROR(("%s:%d Server Alloc Failed\n ",__FUNCTION__,__LINE__));
       return NULL;
    }
	memset(bundle, 0, sizeof(struct bundle));
    bundle->phase = PHASE_DEAD;
    bundle->fsm.LayerStart = bundle_LayerStart;
    bundle->fsm.LayerUp = bundle_LayerUp;
	bundle->fsm.LayerDown = bundle_LayerDown;
 	bundle->fsm.LayerFinish = bundle_LayerFinish;
	bundle->fsm.object = bundle;

    *bundle->cfg.auth.name = '\0';
    *bundle->cfg.auth.key = '\0';
    *bundle->cfg.label = '\0';


	g_srv_info = server_info;
    bundle->links = datalink_Create("deflink", bundle,0);
    if (bundle->links == NULL)
    {
        SYSTEM_STATUS lret;
        lret=PPPD_SERVER_FREE(bundle);
        if(lret!=MEMMAN_API_STATUS_OK)
        PPPD_LOG_ERROR(("Problem in Budle FREE\n"));
        return NULL;
    }
    ncp_Init(&bundle->ncp, bundle);
    PPPD_LOG_INFO(("Inside Budle create :%s\n",(tUserConf->ChapSecrets)));
    /*call back for authentication */
    if(strcmp(tUserConf->AusDomain,"")!=0)
    {
    	//CHAP
        PPPD_LOG_INFO(("**********INSIDE CHAP :\n"));

    	(bundle)->links->physical->link.lcp.cfg.chap05 = NEG_ACCEPTED ;
    	(bundle)->links->chap.appId = (uint32_t)(tAppConf ->ApplicationId);
    	strcpy((bundle)->links->chap.secDomain,tUserConf->AusDomain);
        PPPD_LOG_INFO(("tAppConf ->ApplicationId <%d>- SecDomain <%s> -----ChapSecrets---->%s\n",
	tAppConf ->ApplicationId,(bundle)->links->chap.secDomain,tUserConf->ChapSecrets));

    }
    if(strcmp(tUserConf->PapSecrets,"")!=0)
    {
    	//PAP
        PPPD_LOG_INFO(("Inside PAP\n"));
    	(bundle)->links->physical->link.lcp.cfg.pap = NEG_ACCEPTED;
        PPPD_LOG_INFO(("File path:%d\n",tUserConf->IsFilePath));
    	if(tUserConf->IsFilePath)
    	{
    	    PPPD_LOG_INFO(("Going to read from file:username %s",tUserConf->UserName));
            strcpy(bundle->cfg.auth.name,tUserConf->UserName);
	    auth_GetDetails(bundle,tUserConf->PapSecrets);
    	}
    	else
    	{
  	    strcpy(bundle->cfg.auth.name,tUserConf->UserName);
  	    strcpy(bundle->cfg.auth.key,tUserConf->PapSecrets);
        }
        PPPD_LOG_INFO(("\n%s--------->%s",bundle->cfg.auth.name,bundle->cfg.auth.key));


    }

   (bundle)->links->physical->link.lcp.want_accmap = tPPPConf->Asyncmap;
   (bundle)->links->physical->link.lcp.cfg.accmap = tPPPConf->Asyncmap;
    if((tPPPConf->Compressions) & PPPD_COMPRESSION_DEFLATE)
    {
        PPPD_LOG_INFO(("DEFALTE ENABLED\n"));
        (bundle)->links->physical->link.ccp.cfg.neg[CCP_NEG_DEFLATE] = NEG_ACCEPTED | NEG_ENABLED;
    }
    if( tIPConf->IPCPOptions & PPPD_IPCP_DNS_SERVERS)
    {
        PPPD_LOG_INFO(("DNS IP ENABLED\n"));
    	(bundle)->ncp.ipcp.cfg.ns.dns_neg = NEG_ENABLED;
    }
    (bundle)->links->physical->link.lcp.want_mru = tIPConf->MRU;
    (bundle)->links->physical->link.lcp.cfg.mru = tIPConf->MRU;
    (bundle)->links->physical->link.lcp.cfg.mtu = tIPConf->MTU;
    (bundle)->ncp.ipcp.IPCPOptions = tIPConf->IPCPOptions;
    PPPD_LOG_INFO(("\nMTU :%d MTU..%d",tIPConf->MRU,tIPConf->MTU));
    timer_InitService(1);
    return bundle;
}


struct datalink *
bundle2datalink(struct bundle *bundle, const char *name)
{
  struct datalink *dl;

  if (name != NULL) {
    for (dl = bundle->links; dl; dl = dl->next)
      if (!strcasecmp(dl->name, name))
        return dl;
  } else if (bundle->links && !bundle->links->next)
    return bundle->links;

  return NULL;
}




int
bundle_HighestState(struct bundle *bundle)
{
  struct datalink *dl;
  int result = DATALINK_CLOSED;

  dl = bundle->links;
  if (result < dl->state)
  result = dl->state;
  return result;
}

void
bundle_Destroy(struct bundle *bundle)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct datalink *dl;
    SYSTEM_STATUS lret;
    if(bundle != NULL)
    {
		dl = bundle->links;
		dl = datalink_Destroy(dl);
        lret=PPPD_SERVER_FREE(bundle);
        if(lret!=MEMMAN_API_STATUS_OK)
           PPPD_LOG_ERROR(("Problem in Budle FREE\n"));
        bundle = NULL;
    }
}


