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
 * $FreeBSD: src/usr.sbin/ppp/chap.c,v 1.85 2003/11/10 21:56:02 brian Exp $
 */
#include <bsd_common.h>
#include <pppd_memman.h>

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

#if MOCKS
#include <vgc_rp.h>
#include <vgc_ai.h>
#include <vgc_api.h>
#include <camm_common.h>
#include <camm_client.h>
#endif

extern bool g_debug_pppd_enabled; /* PPPD debug feature */

/* Defines the VGC authentication error event to be notified to client */ 
//SYSTEM_STATUS auth_error_event = PPPD_STATUS_AUTHENTICATION_ERROR;
/* Defines the count of vgc component errors during a single PPP Session estbd */ 
static const char * const chapcodes[] = {
  "???", "CHALLENGE", "RESPONSE", "SUCCESS", "FAILURE"
};
#define MAXCHAPCODE (sizeof chapcodes / sizeof chapcodes[0] - 1)



static void
ChapOutput(struct physical *physical, u_int code, u_int id,
	   const u_char *ptr, int count, const char *text)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  int plen;
  struct fsmheader lh;
  struct mbuf *bp;

  plen = sizeof(struct fsmheader) + count;
  lh.code = code;
  lh.id = id;
  lh.length = htons(plen);
  bp = m_get(plen + 6, MB_CHAPOUT);
  bp->m_offset += 4;
  bp->m_len -= 6;
  memcpy(MBUF_CTOP(bp), &lh, sizeof(struct fsmheader));
  if (count)
    memcpy(MBUF_CTOP(bp) + sizeof(struct fsmheader), ptr, count);
  if (text == NULL) 
  {
    PPPD_LOG_INFO(("Chap Output: %s\n", chapcodes[code]));
  }
  else 
  {
    PPPD_LOG_INFO(("Chap Output: %s (%s)\n", chapcodes[code], text));
  }

  if(g_debug_pppd_enabled)
  {
      write(debug_fd,"#Sending Chap Output\r\n",21);
  }
  link_PushPacket(&physical->link, bp, physical->dl->bundle,
                  0, PROTO_CHAP);
}
static void
chap_Respond(struct chap *chap, char *name, char *key, u_char type)
{

    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    VGC_RP_HANDLE objHandle;
    uint8_t isSupported;
    uint32_t challengeSize;
	uint8_t *ans = NULL;
    int    namelen;
    int    resplen;
    int    domlength;

    PPPD_LOG_INFO(("\n Entering .........<%s> \n", __FUNCTION__ ));

    VGC_RP_APP_ID application_id_struct;
    application_id_struct.application = chap->appId;
    application_id_struct.provider = chap->appId;
    application_id_struct.instance = chap->appId;
    application_id_struct.terminal = chap->appId;

    SYSTEM_STATUS lret;
#ifndef MOCKS
    lret = VGC_RP_Init();
    if(!SYSTEM_STATUS_IS_OK(lret))
    {
    	PPPD_LOG_INFO(("<%s %d> VGC_RP_Init fails\n", __FILE__, __LINE__ ));
	return;
    }
#endif
    if(VGC_RP_BackChannel_CreateObject(&objHandle)== VGC_RP_STATUS_OK)
    {

        PPPD_LOG_INFO(("\n VGC_RP_BackChannel_CreateObject SUCCESS \n"));
    	if(VGC_RP_BackChannel_SetApplicationId(objHandle,&application_id_struct)== VGC_RP_STATUS_OK)
    	{
            PPPD_LOG_INFO(("\n VGC_RP_BackChannel_SetApplicationId SUCCESS \n"));
    	    if(VGC_RP_BackChannel_IsAuthenticationTypeSupported(objHandle,VGC_RP_CHAP,&isSupported) ==
    	       VGC_RP_STATUS_OK)
    	    {
                PPPD_LOG_INFO(("\n VGC_RP_BackChannel_IsAuthenticationTypeSupported  SUCCESS \n"));
    	    	if(isSupported)
    	    	{
                    PPPD_LOG_INFO(("\n Is Supported   SUCCESS \n"));
    	    	    VGC_RP_BackChannel_SetAuthenticationType(objHandle,VGC_RP_CHAP);
                    PPPD_LOG_INFO(("\n VGC_RP_BackChannel_SetAuthenticationType  SUCCESS \n"));
    	    	    challengeSize = (uint32_t)chap->challenge.peer[0];

                    PPPD_LOG_INFO(("challengeSize = <%d> \n", challengeSize ));

    		    uint32_t responseSize = CHAPAUTHRESPONSELEN;

    	    	    lret = VGC_RP_BackChannel_NetworkResponseToChallenge(
					objHandle, &chap->challenge.peer[1],
							challengeSize, (uint8_t *)chap->authresponse,
							&responseSize, (uint8_t *) chap->auth.in.name);
		    if(!SYSTEM_STATUS_IS_OK(lret))
		    {
                    	PPPD_LOG_INFO(("VGC_RP_BackChannel_NetworkResponseToChallenge FAILED with return value = %d \n", lret));
						switch(lret) 
						{
							case VGC_RP_STATUS_CARD_ERROR:
								{
#if 0
									struct bundle *bndl = chap->auth.physical->dl->bundle;
							   PPPD_LOG_ERROR(("VGC_RP_STATUS_CARD_ERROR occurred \n"));
									PPPD_SERVER_DeviceInterface* session_node;
									lret = PPPD_SERVER_GetNode_bundle(bndl, &session_node);
									if(lret == PPPD_STATUS_OK)
									{
										session_node->errorEvent = PPPD_STATUS_NO_CART_INSERTED;
									}
									else
									{
										PPPD_LOG_ERROR(("Could not find the node bundle issue\n"));
									}		
#endif 
									PPPD_LOG_ERROR(("VGC_RP_STATUS_CARD_ERROR occurred \n"));
									datalink_AuthNoCard(chap->auth.physical->dl);
							   break;
								}
							case VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE:
							   PPPD_LOG_ERROR(("VGC_RP_STATUS_INSUFFICIENT_BUFFER_SIZE occurred \n"));
							   datalink_AuthNotOk(chap->auth.physical->dl);
							   break;
							default:
                               datalink_AuthNotOk(chap->auth.physical->dl);
							   PPPD_LOG_ERROR(("Unknown VGC Error occurred \n"));
							   break;

						}
						/* Send out Chap Response with CHAP_RESPONSE with wrong challenge */
#if 0
						ChapOutput(
								chap->auth.physical,
								CHAP_RESPONSE,   /*fix for CQ378906*/
								chap->auth.id,
								(const u_char *)"No cart inserted", 16, NULL );
#endif
		    }
					else 
					{
                    PPPD_LOG_INFO(("VGC_RP_BackChannel_NetworkResponseToChallenge SUCCESS \n"));
                    PPPD_LOG_INFO(("\n responseSize = <%d> \n", responseSize));
                    resplen = responseSize;
    	    	    namelen = strlen(chap->auth.in.name);
    	    	    domlength=strlen(chap->secDomain);

					PPPD_LOG_INFO(("\n resplen = <%d> , namelen <%d> , domlength <%d> \n", resplen, namelen,  domlength ));

#if MOCKS
						ans=(uint8_t *) PPPD_SERVER_ALLOC(MAX_CHAP_RESPONSE_LENGTH);
		    if(ans == NULL)
		    {
			PPPD_LOG_INFO(("PPPD_SERVER_ALLOC failed\n"));
			return;
		    }
						memset(ans, '\0', MAX_CHAP_RESPONSE_LENGTH);
    	    	    *ans=resplen;
    	    	    memcpy(ans + 1, chap->authresponse, resplen);
    	    	    memcpy(ans + 1 + resplen, chap->auth.in.name,namelen);
    	    	    ChapOutput(
				chap->auth.physical,
				CHAP_RESPONSE,
				chap->auth.id,
               			ans, 1 + resplen + namelen, NULL );

#else
    	    	    //TODO alloc memory for "ans" (resplen + namelen + 1)
		    ans=(uint8_t *)PPPD_SERVER_ALLOC(MAX_CHAP_RESPONSE_LENGTH);
		    if(ans == NULL)
		    {
			PPPD_LOG_INFO(("PPPD_SERVER_ALLOC failed\n"));
			return;
		    }
						memset(ans, '\0', MAX_CHAP_RESPONSE_LENGTH);
						/* auth response +  name +  AUS domain - @ + secDomain */
						*ans=resplen; /* Lenght of response 1 byte*/
    	    	    memcpy(ans + 1, chap->authresponse, resplen);
    	    	    memcpy(ans + 1 + resplen, chap->auth.in.name,namelen);
    	    	    //Append Aus Domain as @AusDomain
    	    	    memcpy(ans + 1 + resplen+ namelen,"@",1);
    	    	    memcpy(ans + 1 + resplen+ namelen + 1,chap->secDomain,domlength);
    	    	    ChapOutput(
				chap->auth.physical,
				CHAP_RESPONSE,
				chap->auth.id,
               			ans, 1 + resplen + namelen + 1+domlength , NULL );

#endif
					if(ans != NULL)
        {
						SYSTEM_STATUS eReturnStatus;
						eReturnStatus = PPPD_SERVER_FREE(ans);
						switch(eReturnStatus)
						{
							case MEMMAN_API_STATUS_OK:
								PPPD_LOG_INFO(("Successfully freed memory \n"));
								break;
							case MEMMAN_API_STATUS_NOT_BLOCK:
								PPPD_LOG_ERROR(("Failed to Free Memory, error = MEMMAN_API_STATUS_NOT_BLOCK\n"));
								break;
							case MEMMAN_API_STATUS_INVALID_PARAMETER:
								PPPD_LOG_ERROR(("Failed to Free Memory, error = MEMMAN_API_STATUS_INVALID_PARAMETER\n"));
								break;
							case MEMMAN_API_STATUS_ALREADY_FREE:
								PPPD_LOG_ERROR(("Failed to Free Memory, error = MEMMAN_API_STATUS_ALREADY_FREE\n"));
								break;
							case MEMMAN_API_STATUS_BAD_BLOCK_ADDRESS:
								PPPD_LOG_ERROR(("Failed to Free Memory, error = MEMMAN_API_STATUS_BAD_BLOCK_ADDRESS\n"));
								break;
							case MEMMAN_API_STATUS_CORRUPTED:
								PPPD_LOG_ERROR(("Failed to Free Memory, error = MEMMAN_API_STATUS_CORRUPTED\n"));
								break;
							default:
								PPPD_LOG_ERROR(("Failed to Free Memory, Unknown error \n"));
								break;
						}
						ans = NULL;
        }
               	}
            }
        }
		}
        VGC_RP_BackChannel_DestroyObject(objHandle);
    }

}

static void
chap_Challenge(struct authinfo *authp)
{
}

static void
chap_Success(struct authinfo *authp)
{
}

static void
chap_Failure(struct authinfo *authp)
{
}



void
chap_Init(struct chap *chap, struct physical *p)
{
    auth_Init(&chap->auth, p, chap_Challenge, chap_Success, chap_Failure);
    *chap->challenge.local = *chap->challenge.peer = '\0';
}
struct mbuf *
chap_Input(struct bundle *bundle, struct link *l, struct mbuf *bp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct physical *p = link2physical(l);
    struct chap *chap = &p->dl->chap;
    int len;
    u_char alen;
    if (bundle_Phase(bundle) != PHASE_NETWORK &&
      bundle_Phase(bundle) != PHASE_AUTHENTICATE)
    {
        PPPD_LOG_INFO(("Unexpected chap input - dropped !\n"));
        m_freem(bp);
        return NULL;
    }

    m_settype(bp, MB_CHAPIN);
    if ((bp = auth_ReadHeader(&chap->auth, bp)) == NULL &&
      ntohs(chap->auth.in.hdr.length) == 0)
    {	
    PPPD_LOG_WARN(( "Chap Input: Truncated header !\n"));
    }
    else if (chap->auth.in.hdr.code == 0 || chap->auth.in.hdr.code > MAXCHAPCODE) 
    {
    PPPD_LOG_INFO(("Chap Input: %d: Bad CHAP code !\n",
               chap->auth.in.hdr.code));
	}
    else
    {
        len = m_length(bp);

        if (chap->auth.in.hdr.code != CHAP_CHALLENGE &&
          chap->auth.id != chap->auth.in.hdr.id )
        {
      /* Wrong conversation dude ! */
            PPPD_LOG_INFO(("Chap Input: %s dropped (got id %d, not %d)\n",
                 chapcodes[chap->auth.in.hdr.code], chap->auth.in.hdr.id,
                 chap->auth.id));
            m_freem(bp);
            return NULL;
    }
    chap->auth.id = chap->auth.in.hdr.id;	/* We respond with this id */
		uint8_t ans[len+1];
    switch (chap->auth.in.hdr.code)
    {
        case CHAP_CHALLENGE:
            bp = mbuf_Read(bp, &alen, 1);
            len -= alen + 1;
            if (len < 0)
            {
                PPPD_LOG_ERROR(("Chap Input: Truncated challenge !\n"));
                m_freem(bp);
                return NULL;
            }
            *chap->challenge.peer = alen;
#if MOCKS
/*****************************************************************************************/
            //ONLY FOR MOCKED UP VGC....DELETED FOR ACTUAL ONE...USE THE BELOW COMMENTED
            //ONE FOR ACTUAL CASE

            memcpy(((chap->challenge.peer)+1),&(chap->auth.in.hdr),sizeof(struct fsmheader));
            *((chap->challenge.peer)+5) = alen;
            bp = mbuf_Read(bp, chap->challenge.peer + 6, alen);
/*****************************************************************************************/
#else
            bp = mbuf_Read(bp, chap->challenge.peer + 1, alen);
#endif
            bp = auth_ReadName(&chap->auth, bp, len);
            break;

        case CHAP_RESPONSE:
            break;

        case CHAP_SUCCESS:
        case CHAP_FAILURE:
        /* chap->auth.in.name is already set up at CHALLENGE time */
            bp = mbuf_Read(bp, ans, len);
            ans[len] = '\0';
            break;
    }

    switch (chap->auth.in.hdr.code)
    {
        case CHAP_CHALLENGE:
        case CHAP_RESPONSE:
            if (*chap->auth.in.name) {
            PPPD_LOG_INFO(("Chap Input: %s (%d bytes from %s%s)\n",
                     chapcodes[chap->auth.in.hdr.code], alen,
                     chap->auth.in.name,
                     ""));
			}
            else {
            PPPD_LOG_INFO(("Chap Input: %s (%d bytes%s)\n",
                     chapcodes[chap->auth.in.hdr.code], alen,
                     ""));
			}
            break;

        case CHAP_SUCCESS:
        case CHAP_FAILURE:
            if (*ans) {
            PPPD_LOG_INFO(("Chap Input: %s (%s)\n",
                     chapcodes[chap->auth.in.hdr.code], ans));
			}
            else {
            PPPD_LOG_INFO(("Chap Input: %s\n",
                     chapcodes[chap->auth.in.hdr.code]));
			}
            break;
    }

    switch (chap->auth.in.hdr.code)
    {
        case CHAP_CHALLENGE:
          chap_Respond(chap, bundle->cfg.auth.name, bundle->cfg.auth.key +
                       (*bundle->cfg.auth.key == '!' ? 1 : 0),
                       p->link.lcp.his_authtype
                      );
            break;

        case CHAP_RESPONSE:
            break;

        case CHAP_SUCCESS:
            if (p->link.lcp.auth_iwait == PROTO_CHAP)
            {
                p->link.lcp.auth_iwait = 0;
                if (p->link.lcp.auth_ineed == 0)
                {
            /*
             * We've succeeded in our ``login''
             * If we're not expecting  the peer to authenticate (or he already
             * has), proceed to network phase.
             */
                    datalink_AuthOk(p->dl);
                }
            }
            break;

        case CHAP_FAILURE:
            datalink_AuthNotOk(p->dl);
            break;
    }
  }

  m_freem(bp);
  return NULL;
}
