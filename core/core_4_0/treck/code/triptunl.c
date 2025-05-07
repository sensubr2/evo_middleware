/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: IPv4 tunneling (incoming only)
 *
 * Filename: triptunl.c
 * Author: Jason
 * Date Created: 7/8/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:20  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 */

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

void tfIpEncapIncomingPacket(ttPacketPtr packetPtr, tt8Bit ulp);

/* 
 * tfUseIpTunneling Function description
 * Enables the reception of encapsulated IP packets.
 *
 * Sets the global IP decapsulation function pointer to tfDecapIncomingPacket.
 */
void tfUseIpTunneling( void )
{
    tm_context(tvIpDecapFuncPtr) = tfIpEncapIncomingPacket;
}
 

/*
 * tfDecapIncomingPacket Function description
 * Decapsulates an incoming IP-in-IP tunneled packet. 
 * 
 * 1. Increment the tunnel count for this packet.  If this count exceeds the 
 *    maximum allowed, discard this packet.  This is designed to protect against 
 *    excessive recursion.
 * 2. For IP within IP encapsulated packets...
 *     2.1. Set the packet data pointer to pointer at the inner IP header and 
 *          adjust the packet length accordingly.
 *     2.2. Pass this inner packet back to the IP layer for processing.
 * 3. For minimally encapsulated packets...
 *     3.1. Save fields from the forwarding header (original source and 
 *          destination address, checksum and protocol).
 *     3.2. Build new IP header over forwarding header and outer IP header.
 *     3.3. Adjust packet data pointers and lengths and pass decapsulated packet 
 *          back to IP layer for processing.
 * 
 * Parameter    Description
 * packetPtr    Pointer to incoming packet structure
 * ulp          Protocol number of outer IP header
 * 
 */
void tfIpEncapIncomingPacket(ttPacketPtr packetPtr, tt8Bit ulp)
{
    ttIpHeaderPtr iphPtr;
    tt16Bit       ipHdrLen;

/*
 * 1. Increment the tunnel count for this packet.  If this count exceeds the 
 *    maximum allowed, discard this packet.  This is designed to protect against 
 *    excessive recursion.
 */
    packetPtr->pktTunnelCount++;
    if (packetPtr->pktTunnelCount > TM_IP_MAX_TUNNEL_COUNT)
    {
/* drop this packet... */
    }

/* 2. For IP within IP encapsulated packets... */
    if (ulp == TM_IP_IP_ENCAP)
    {
        iphPtr = (ttIpHeaderPtr) packetPtr->pktLinkDataPtr;

/*
 *     2.1. Set the packet data pointer to pointer at the inner IP header and 
 *          adjust the packet length accordingly.
 */
        ipHdrLen = tm_ip_hdr_len(iphPtr->iphVersLen);
        tm_pkt_ulp_hdr(packetPtr, ipHdrLen);

/*     2.2. Pass this inner packet back to the IP layer for processing. */
        tfIpIncomingPacket(packetPtr);
    }


/* 3. For minimally encapsulated packets... */
    else
    {
        if (ulp == TM_IP_MIN_ENCAP)
        {

/*
 *     3.1. Save fields from the forwarding header (original source and 
 *          destination address, checksum and protocol).
 */

/*     3.2. Build new IP header over forwarding header and outer IP header. */

/*
 *     3.3. Adjust packet data pointers and lengths and pass decapsulated packet 
 *          back to IP layer for processing.
 */
        }

    }
}








