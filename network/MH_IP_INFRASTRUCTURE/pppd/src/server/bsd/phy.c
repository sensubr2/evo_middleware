/*
 * Written by Eivind Eklund <eivind@yes.no>
 *    for Yes Interactive
 *
 * Copyright (C) 1998, Yes Interactive.  All rights reserved.
 *
 * Redistribution and use in any form is permitted.  Redistribution in
 * source form should include the above copyright and this set of
 * conditions, because large sections american law seems to have been
 * created by a bunch of jerks on drugs that are now illegal, forcing
 * me to include this copyright-stuff instead of placing this in the
 * public domain.  The name of of 'Yes Interactive' or 'Eivind Eklund'
 * may not be used to endorse or promote products derived from this
 * software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 *
 * $FreeBSD: src/usr.sbin/ppp/phy.c,v 1.54 2002/11/15 22:42:00 peter Exp $
 *
 */
#include <bsd_common.h>
#include <pppd_memman.h>

#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/un.h>


#include <sys/select.h>
#include <net/if.h>
#include <net/route.h>


#include <errno.h>
#include <fcntl.h>
#include <paths.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
#include <utmp.h>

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
#include <acf.h>
#include <chap.h>
#include <datalink.h>

#define PPPOTCPLINE "ppp"

/* This is local buffer used for storing partial data received 
 * gs_iPPPD_prevBuffFill gives number of bytes the data is 
 * avaiable in the buffer. */
static char gs_cPPPD_prevBuff[(2 * (IPDATA_LENGTH + 2)) + 1] = {0};
static int gs_iPPPD_prevBuffFill = 0;

struct physical *
physical_Create(struct datalink *dl, int type)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct physical *p;

	PPPD_LOG_INFO((" Inside finction \n"));

	p = (struct physical *)PPPD_SERVER_ALLOC(sizeof(struct physical));
    if (!p)
    {	
    	PPPD_LOG_ERROR(("Failed to allocate memory"));
    return NULL;
    }	
	memset(p, 0, sizeof(struct physical));
    p->link.type = PHYSICAL_LINK;
    p->link.name = dl->name;
    p->link.len = sizeof *p;
    p->dl = dl;
  /* The sample period is fixed - see physical2iov() & iov2physical() */
    link_EmptyStack(&p->link);
    async_Init(&p->async);
    lcp_Init(&p->link.lcp, dl->bundle, &p->link, &dl->fsmp);
    ccp_Init(&p->link.ccp, dl->bundle, &p->link, &dl->fsmp);
    memset(&gs_cPPPD_prevBuff, 0, ((2 * (IPDATA_LENGTH + 2)) + 1));
    gs_iPPPD_prevBuffFill = 0;
    return p;
}



void
physical_Destroy(struct physical *p)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));
    SYSTEM_STATUS lret;
    if(p!=NULL)
    {
        lret=PPPD_SERVER_FREE(p);
		if(!(SYSTEM_STATUS_IS_OK(lret)))
				PPPD_LOG_ERROR(("Error in Memory Release\n"));
				
        p=NULL;
    }
}


int
physical_Open(struct physical *p, struct bundle *bundle)
{
    physical_SetupStack(p, "unknown", PHYSICAL_NOFORCE);
    return 1;
}

void
physical_SetupStack(struct physical *p, const char *who, int how)
{
  link_EmptyStack(&p->link);
  link_Stack(&p->link, &asynclayer);
  link_Stack(&p->link, &hdlclayer);
  link_Stack(&p->link, &acflayer);
  link_Stack(&p->link, &protolayer);
  link_Stack(&p->link, &ccplayer);


}
void
physical_DescriptorRead(char *rbuff, int rbuffSize , struct bundle *bundle)
{
    struct physical *p = bundle->links->physical;
    char stpByteVal;
    int index = 0, pktStart, dataLeft;
    
    /* Setup search stop byte */
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
    stpByteVal = *(rbuff + rbuffSize - 1);
    *(rbuff + rbuffSize - 1) = HDLC_SYN;

    if ((*(gs_cPPPD_prevBuff + 0) != HDLC_SYN) ||  /* Prev buffer always start with Sync Byte */
        (gs_iPPPD_prevBuffFill > IPDATA_LENGTH)) /* Some thing very wrong, some sync byte lost? */
    {
        /* Empty Prev buffer */
		PPPD_LOG_INFO(("Descarding Pervious buffer if any\n"));
        gs_iPPPD_prevBuffFill = 0;
        *(gs_cPPPD_prevBuff + 0) = '\0';
	while(*(rbuff + index++) != HDLC_SYN);
	if ((index == rbuffSize) && (stpByteVal != HDLC_SYN))
        {
		/* Data cannot be accepted */
		return;
	}
	/* Reset index to point to HDLC_SYN & restore stpByteVal */
	index--;
        }

    /* Restore stpByteVale */
    *(rbuff + rbuffSize - 1) = stpByteVal;

    memcpy((gs_cPPPD_prevBuff + gs_iPPPD_prevBuffFill), rbuff + index, (rbuffSize - index));
    dataLeft = gs_iPPPD_prevBuffFill + rbuffSize - index;
    gs_iPPPD_prevBuffFill = dataLeft;

    *(gs_cPPPD_prevBuff + dataLeft) = HDLC_SYN;
    dataLeft--;
    pktStart = 0;
    index = 1;

    while (dataLeft)
        {
        while(*(gs_cPPPD_prevBuff + index++) != HDLC_SYN);
        if (index > gs_iPPPD_prevBuffFill)
            {
	    /* No more packet to be pushed */
	    break;
            }
		if ((index - pktStart) == 2)
                {
	    /* Consecutive HDLC_SYN */
	    pktStart++;
	    dataLeft--;
	    continue;
	}

	/* Send frame to protocol handlers */

	link_PullPacket(&(p->link), gs_cPPPD_prevBuff + pktStart, (index - pktStart), bundle);


	dataLeft = dataLeft - (index - pktStart) + 1;
	pktStart = (index - 1);
    }
    memmove(gs_cPPPD_prevBuff, gs_cPPPD_prevBuff + pktStart, dataLeft + 1);
    gs_iPPPD_prevBuffFill = dataLeft + 1;
    return;
}
void
physical_SetAsyncParams(struct physical *p, u_int32_t mymap, u_int32_t hismap)
{

    async_SetLinkParams(&p->async, mymap, hismap);
}

