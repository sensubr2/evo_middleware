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
 * $FreeBSD: src/usr.sbin/ppp/datalink.c,v 1.75 2003/03/26 02:03:08 brian Exp $
 */
#include <bsd_common.h>
#include<pppd_memman.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_api.h>

#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <termios.h>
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
#include <pap.h>
#include <ncp.h>
#include <bundle.h>
#include <async.h>
#include <physical.h>
#include <auth.h>
#include <proto.h>
#include <chap.h>
#include <datalink.h>
#include <pppd_server.h>

extern bool callback_flag;
static void datalink_NewState(struct datalink *, int);

void
datalink_ComeDown(struct datalink *dl, int how)
{
    datalink_DontHangup(dl);
}

static void
datalink_LayerStart(void *v, struct fsm *fp)
{
  /* The given FSM is about to start up ! */
    struct datalink *dl = (struct datalink *)v;

    if (fp->proto == PROTO_LCP)
    (*dl->parent->LayerStart)(dl->parent->object, fp);
}

static void
datalink_LayerUp(void *v, struct fsm *fp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  /* The given fsm is now up */
    struct datalink *dl = (struct datalink *)v;
    struct lcp *lcp = &dl->physical->link.lcp;

    if (fp->proto == PROTO_LCP)
    {
        datalink_GotAuthname(dl, "");
        lcp->auth_ineed = lcp->want_auth;
        lcp->auth_iwait = lcp->his_auth;
        if (lcp->his_auth || lcp->want_auth)
        {
            if (bundle_Phase(dl->bundle) != PHASE_NETWORK)
            bundle_NewPhase(dl->bundle, PHASE_AUTHENTICATE);
            PPPD_LOG_INFO(( "%s: his = %s, mine = %s\n", dl->name,
                Auth2Nam(lcp->his_auth, lcp->his_authtype),
                Auth2Nam(lcp->want_auth, lcp->want_authtype)));
            if (lcp->his_auth == PROTO_PAP)
            auth_StartReq(&dl->pap);
            else if(lcp->want_auth == PROTO_CHAP)
            {
               PPPD_LOG_INFO(("\n  Calling the auth_StartReq lcp->want_auth for CHAP \n"));
               auth_StartReq(&dl->chap.auth);
            }
            else
            {
               if ( lcp->his_auth ==  PROTO_CHAP )
                  PPPD_LOG_INFO(("\n lcp->his_auth  id PROTO_CHAP \n" ));
            }

        }
        else
        datalink_AuthOk(dl);
    }
    else if (fp->proto == PROTO_CCP)
    (*dl->parent->LayerUp)(dl->parent->object, &dl->physical->link.ccp.fsm);
}

static void
datalink_AuthReInit(struct datalink *dl)
{
    auth_StopTimer(&dl->pap);
    auth_StopTimer(&dl->chap.auth);
//  chap_ReInit(&dl->chap);
}

void
datalink_GotAuthname(struct datalink *dl, const char *name)
{
    strncpy(dl->peer.authname, name, sizeof dl->peer.authname - 1);
    dl->peer.authname[sizeof dl->peer.authname - 1] = '\0';
}

void
datalink_NCPUp(struct datalink *dl)
{
    int ccpok = ccp_SetOpenMode(&dl->physical->link.ccp);

    if (ccpok)
    {
        fsm_Up(&dl->physical->link.ccp.fsm);
        fsm_Open(&dl->physical->link.ccp.fsm);
    }
    datalink_NewState(dl, DATALINK_OPEN);
    bundle_NewPhase(dl->bundle, PHASE_NETWORK);
    (*dl->parent->LayerUp)(dl->parent->object, &dl->physical->link.lcp.fsm);
}


void
datalink_AuthOk(struct datalink *dl)
{

    datalink_NCPUp(dl);

}

void
datalink_AuthNotOk(struct datalink *dl)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  fsm_Close(&dl->physical->link.lcp.fsm);
  callback_flag = true;
	struct bundle *bundle = dl->bundle;
	PPPD_SERVER_DeviceInterface* session_node;
	SYSTEM_STATUS lret;
	lret = PPPD_SERVER_GetNode_bundle(bundle, &session_node);
	if(SYSTEM_STATUS_IS_OK(lret))
	{
		session_node->errorEvent = PPPD_STATUS_AUTHENTICATION_ERROR;
	}
	else
	{
		PPPD_LOG_ERROR(("Could not found the node with bundle\n"));
	}
  datalink_NewState(dl, DATALINK_LCP);
  datalink_AuthReInit(dl);
}

void
datalink_AuthNoCard(struct datalink *dl)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  fsm_Close(&dl->physical->link.lcp.fsm);
  callback_flag = true;
	struct bundle *bundle = dl->bundle;
	PPPD_SERVER_DeviceInterface* session_node;
	SYSTEM_STATUS lret;
	lret = PPPD_SERVER_GetNode_bundle(bundle, &session_node);
	if(SYSTEM_STATUS_IS_OK(lret))
	{
		session_node->errorEvent = PPPD_STATUS_NO_CART_INSERTED;
	}
	else
	{
		PPPD_LOG_ERROR(("Could not found the node with bundle\n"));
	}
  datalink_NewState(dl, DATALINK_LCP);
  datalink_AuthReInit(dl);
}

static void
datalink_LayerDown(void *v, struct fsm *fp)
{
  /* The given FSM has been told to come down */
    struct datalink *dl = (struct datalink *)v;

    if (fp->proto == PROTO_LCP)
    {
       switch (dl->state)
       {
            case DATALINK_OPEN:
               // peerid_Init(&dl->peer);
                fsm2initial(&dl->physical->link.ccp.fsm);
                datalink_NewState(dl, DATALINK_LCP);  /* before parent TLD */
                (*dl->parent->LayerDown)(dl->parent->object, fp);
                 /* FALLTHROUGH (just in case) */



            case DATALINK_AUTH:
                timer_Stop(&dl->pap.authtimer);
                timer_Stop(&dl->chap.auth.authtimer);
        }
        datalink_NewState(dl, DATALINK_LCP);
        datalink_AuthReInit(dl);
    }
}

static void
datalink_LayerFinish(void *v, struct fsm *fp)
{
  /* The given fsm is now down */
    struct datalink *dl = (struct datalink *)v;

    if (fp->proto == PROTO_LCP)
    {
       // fsm2initial(fp);
        (*dl->parent->LayerFinish)(dl->parent->object, fp);
        datalink_ComeDown(dl,0);
    }

}

struct datalink *
datalink_Create(const char *name, struct bundle *bundle, int type)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct datalink *dl;

    PPPD_LOG_INFO((" Inside finction <%s> \n", __FUNCTION__));

    dl = (struct datalink *)PPPD_SERVER_ALLOC(sizeof(struct datalink));
    if (dl == NULL)
    {
        PPPD_LOG_ERROR(("Failed to allocate memory"));
    return dl;
    }
    memset(dl, 0, sizeof(struct datalink));
    dl->state = DATALINK_CLOSED;
    dl->bundle = bundle;
    dl->next = NULL;
    dl->name = (char *)PPPD_SERVER_ALLOC(strlen(name) + 1U);
    if(dl->name == NULL)
    {
        PPPD_LOG_ERROR(("Failed to allocate memory"));
        PPPD_SERVER_FREE(dl);
    return NULL;
    }
    strcpy(dl->name,name);
    dl->parent = &bundle->fsm;
    dl->fsmp.LayerStart = datalink_LayerStart;
    dl->fsmp.LayerUp = datalink_LayerUp;
    dl->fsmp.LayerDown = datalink_LayerDown;
    dl->fsmp.LayerFinish = datalink_LayerFinish;
    dl->fsmp.object = dl;

    if ((dl->physical = physical_Create(dl, type)) == NULL)
    {
        PPPD_SERVER_FREE(dl->name);
        PPPD_SERVER_FREE(dl);
        return NULL;
    }

    pap_Init(&dl->pap, dl->physical);
    chap_Init(&dl->chap, dl->physical);
    PPPD_LOG_INFO(("%s: Created in %s state\n", dl->name, datalink_State(dl)));

    return dl;
}

struct datalink *
datalink_Destroy(struct datalink *dl)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    SYSTEM_STATUS lret;
    physical_Destroy(dl->physical);
    if(dl->name != NULL)
    {
         lret=PPPD_SERVER_FREE(dl->name);
         if(lret!=MEMMAN_API_STATUS_OK)
             PPPD_LOG_ERROR(("Problem in Dalatlink String FREE\n"));
         dl->name = NULL;
    }
    if(dl!=NULL)
    {
        lret=PPPD_SERVER_FREE(dl);
        if(lret!=MEMMAN_API_STATUS_OK)
           PPPD_LOG_ERROR(("Problem in Datalink FREE\n"));
        dl = NULL;
    }
    return NULL;
}

void
datalink_Up(struct datalink *dl, int runscripts, int packetmode)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));

    datalink_NewState(dl, DATALINK_READY);
    physical_Open(dl->physical, dl->bundle);
    datalink_NewState(dl, DATALINK_LCP);
    fsm_Up(&dl->physical->link.lcp.fsm);
    fsm_Open(&dl->physical->link.lcp.fsm);

}

void
datalink_Close(struct datalink *dl, int how)
{
  /* Please close */
    switch (dl->state)
    {
        case DATALINK_OPEN:
       //     peerid_Init(&dl->peer);
            fsm2initial(&dl->physical->link.ccp.fsm);
      /* FALLTHROUGH */

        case DATALINK_AUTH:
        case DATALINK_LCP:
            datalink_AuthReInit(dl);
            if (how == CLOSE_LCP)
            datalink_DontHangup(dl);
            fsm_Close(&dl->physical->link.lcp.fsm);
            break;
        default:
            datalink_ComeDown(dl, how);
    }
}

void
datalink_Down(struct datalink *dl, int how)
{
  /* Carrier is lost */
    switch (dl->state)
    {
        case DATALINK_OPEN:
      //      peerid_Init(&dl->peer);
            fsm2initial(&dl->physical->link.ccp.fsm);
      /* FALLTHROUGH */

        case DATALINK_AUTH:
        case DATALINK_LCP:
            fsm2initial(&dl->physical->link.lcp.fsm);
        default:
            datalink_ComeDown(dl, how);
    }
}

void
datalink_DontHangup(struct datalink *dl)
{
}


static const char * const states[] = {
  "closed",
  "opening",
  "hangup",
  "dial",
  "carrier",
  "logout",
  "login",
  "ready",
  "lcp",
  "auth",
  "cbcp",
  "open"
};


static void
datalink_NewState(struct datalink *dl, int state)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));

    if ( state != dl->state)
    {
        if (state >= 0 && state < sizeof states / sizeof states[0])
        {
            PPPD_LOG_INFO(("%s: %s -> %s\n", dl->name, datalink_State(dl),
                states[state]));
            dl->state = state;
        }
        else
        PPPD_LOG_ERROR(("%s: Can't enter state %d !\n", dl->name, state));
    }
}

const char *
datalink_State(struct datalink *dl)
{
  if (dl->state < 0 || dl->state >= sizeof states / sizeof states[0])
    return "unknown";
  return states[dl->state];
}

