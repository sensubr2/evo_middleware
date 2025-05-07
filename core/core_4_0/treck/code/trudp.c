/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999, 2000
 * Copyright Treck Incorporated 1997, 1998, 1999, 2000
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: UDP functions
 * Filename: trudp.c
 * Author: Odile
 * Date Created: 01/07/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:18  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


#include "trsocket.h" 
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * Local macros
 */

/*
 * Local types
 */

/*
 * tfUdpSendPacket Function Description
 * This function is called by the socket layer when the user issues any
 * send function (such as send(), sendto(), etc.). We expect that there is
 * enough space for us to add the UDP header before the user data. We fill
 * in the UDP header and the IP header source and destination addresses.
 * For UDP checksum computation we build the pseudo header fields. We fill
 * in the other IP header fields that need to be set from the socket entry
 * structure.
 * 1. Fill in UDP header: Make the packet point to the UDP header
 *    and copy socPeerLayer4Port, and socOurLayer4Port in the UDP
 *    header. We copy the UDP datagram length (pktChainDataLength)
 *    in network byte order, and zero the checksum field.
 * 2. Fill in some of the IP header fields: save a pointer to the
 *    IP header and call tfIpSocketToPacket(). Fill in the
 *    IP header fragment field and ULP protocol field. Save the socket
 *    entry TTL and unlock the socket entry.
 * 3. Checksum computation: If UDP checksum is enabled (tvUdpChecksumOn
 *    is 1), we make the packet point to the pseudo header. Note that
 *    since we do not support IP header options, the pseudo header
 *    (with some fields re-arranged, see trtype.h for details) overlays
 *    the bottom of the IP header. We initialize the UDP length in the
 *    pseudo header (overlays IP header checksum) with the value stored in
 *    the UDP header, zero the zero field in the pseudo header
 *    (overlays the IP header ttl). The other pseudo-header fields overlay
 *    the IP header fields initialized in tfIpSocketToPacket().
 *    We compute the UDP checksum.
 *    If the result is 0, we need to change it to 0xFFFF (since a UDP
 *    checksum of 0 would indicate that no checksum has been computed,
 *    and would make the other side not verify the checksum).
 * 4. We fill in the saved IP header TTL field from the socket entry,
 *    the IP header ULP protocol, and the flagsFragOff field.
 * 5. Fill in pktIpHderLen, Point to the IP header and call the IP layer: 
 *    tfIpSendPacket(packetPtr, &socketPtr->socLockEntry)
 *
 * Parameters
 * Parameter  Description
 * socketPtr  Socket entry pointer of the sending socket. We expect
 *            socPeerIpAddress and socPeerLayer4Port to contain the
 *            destination IP address and destination UDP port in
 *            network byte order. socOurLayer4Port should contain the
 *            source UDP port in network byte order. For multihoming, the
 *            user could also have set the socOurIfIpAddress. socIpTtl
 *            and socTos should contain the IP TTL , and TOS respectively
 *            (either set by the user or default values when socket opens.)
 * packetPtr  pointer to message to be sent. We expect pktChainDataLength to
 *            contain the total length of the user data, pktLinkDataPtr
 *            to point to the data to be sent, pktLinkDataLength to contain
 *            the size of the first shared user data area. There should be
 *            enough space ahead of pktLinkDataPtr to add UDP/IP/LL headers.
 *
 * Returns
 * Value   Meaning
 * 0       no error
 * TM_EHOSTUNREACH could not send out
 */
int tfUdpSendPacket (ttSocketEntryPtr socketPtr,
                     ttPacketPtr      packetPtr)
{
    ttIpHeaderPtr     iphPtr;
    ttUdpHeaderPtr    udphPtr;
    ttIpAddress       ourIfIpAddress;
    int               errorCode;
    tt16Bit           udpLength;

/* point to UDP header */
    tm_pkt_llp_hdr(packetPtr, TM_UDP_HEADER_SIZE);
    udphPtr = (ttUdpHeaderPtr)packetPtr->pktLinkDataPtr;
/* copy the UDP datagram length (pktChainDataLength) in network byte order */
    udpLength = (tt16Bit)packetPtr->pktChainDataLength;
    tm_htons(udpLength, udphPtr->udpLength);
/* and zero the checksum field. */
    udphPtr->udpChecksum = TM_16BIT_ZERO;
/* User call: socketPtr != TM_SOCKET_ENTRY_NULL_PTR. */
/* copy socPeerLayer4Port, and socOurLayer4Port in the UDP header */
    udphPtr->udpSrcPort = socketPtr->socOurLayer4Port;
    udphPtr->udpDstPort = socketPtr->socPeerLayer4Port;
/* Point to IP header */
    iphPtr = (ttIpHeaderPtr)(packetPtr->pktLinkDataPtr - TM_IP_MIN_HDR_LEN);
    tm_ip_copy(socketPtr->socOurIfIpAddress, ourIfIpAddress);
/*
 * Fill in IP header source and destination addresses and tos
 * We need to wait after the checksum to fill in the ttl (since the IP header
 * TTL field is zeroed for UDP checksum computation.
 */
    errorCode = tfIpDestToPacket(packetPtr,
                                 ourIfIpAddress,
                                 socketPtr->socPeerIpAddress,
                                 socketPtr->socIpTos,
                                 &socketPtr->socRteCacheStruct,
                                 iphPtr);
    if (errorCode == TM_ENOERROR)
    {
        iphPtr->iphUlp = TM_IP_UDP;
        iphPtr->iphFlagsFragOff = TM_16BIT_ZERO;
        if (tm_context(tvUdpChecksumOn))
        {
/* we make the packet point to the pseudo header. */
            packetPtr->pktLinkDataLength += 
                                        tm_byte_count(TM_PSEUDO_HEADER_SIZE);
            packetPtr->pktLinkDataPtr -= TM_PSEUDO_HEADER_SIZE;
/*
 * Note that since we do not support IP header options, the pseudo-header
 * overlays the IP header. So we do not have to copy the other pseudo-header
 * fields (from the IP header), and do not have to use the pseudoheader
 * pointer.
 */
/* Initialize pseudo header length. Overlays IP header checksum */
           iphPtr->iphChecksum = udphPtr->udpLength; /*pshLayer4Len */
/* Initialize pseudo header zero field. Overlays TTL */
           iphPtr->iphTtl = TM_8BIT_ZERO; /* pshZero */
/* Compute the checksum */
           udphPtr->udpChecksum = tfPacketChecksum(
                                   packetPtr,
                                   (ttPktLen)(
                                     udpLength
                                   + tm_byte_count(TM_PSEUDO_HEADER_SIZE) ) );
/*
 * If the result is 0, we need to change it to 0xFFFF (since a UDP
 * checksum of 0 would indicate that no checksum has been computed,
 * and would make the peer not verify the checksum).
 */
           if (udphPtr->udpChecksum == TM_16BIT_ZERO)
           {
               udphPtr->udpChecksum = 0xFFFFU;
           }
/* LinkDataLength including the IP header */
           packetPtr->pktLinkDataLength += tm_byte_count(
                                              TM_IP_MIN_HDR_LEN
                                            - TM_PSEUDO_HEADER_SIZE );
        } 
        else
        {
/* LinkDataLength including the IP header */
            packetPtr->pktLinkDataLength += tm_byte_count(TM_IP_MIN_HDR_LEN);
        }
/* Point to IP header */
        packetPtr->pktChainDataLength += tm_byte_count(TM_IP_MIN_HDR_LEN);
        packetPtr->pktLinkDataPtr = (tt8BitPtr)iphPtr;
/* Initialize packet IP header length */
        packetPtr->pktIpHdrLen = TM_IP_MIN_HDR_LEN;
/* Initialize IP TTL from value saved earlier */
        if ( tm_16bit_one_bit_set(packetPtr->pktFlags, TM_IP_MULTICAST_FLAG) )
        {
            iphPtr->iphTtl = socketPtr->socIpMcastTtl;
        }
        else
        {
            iphPtr->iphTtl = socketPtr->socIpTtl;
        }
#ifdef TM_SNMP_MIB
/* Number of UDP datagrams sent from this entity. */
        tm_context(tvUdpData).udpOutDatagrams++;
#endif /* TM_SNMP_MIB */
/* Send the packet */
        errorCode = tfIpSendPacket(packetPtr, &socketPtr->socLockEntry);
    }
    else
    {
/* free the packet if we could not send it */
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return errorCode;
}


/*
 * tfUdpIncomingPacket Function Description
 *  The IP layer calls this function when there is an incoming UDP datagram.
 *  RFC768 and RFC1122 makes no mention of double checking UDP length
 *  so we will let the checksum take care of it. We will however check
 *  it inside an ifdef TM_ERROR_CHECKING.
 * 1. Save pointer to IP header and UDP headers. Compute UDP length
 *    from packet IP length.
 * 2. Inside #ifdef TM_ERROR_CHECKING, check whether the computed UDP
 *    length from the IP packet matches the UDP length from the UDP header.
 *    If smaller, free the packet and return. If bigger, tail trim the packet.
 * 3. If checksum field is non zero, check the UDP checksum:
 *    Point to Pseudo header. Save the TTL field and IP checksum fields
 *    since they will be modified during the UDP checksum computation.
 *    If there are IP options, save the content of the other fields
 *    that will be modified in the pseudoheader, and copy the IP fields
 *    that we need for the checksum. We then zero the pseudo header
 *    zero field and store the UDP length in the pseudo-header length field.
 *    Check the UDP checksum on pseudo-header + UDP datagram.
 * 4. Check first on local UDP cache for a match
 *    on destination port. If no match call tfSocketLookup(TM_IP_UDP,
 *    destIpAddres, destPort, 0, 0, TM_16BIT_ZERO).
 *    If no socket entry is found send an ICMP unreachable for port error
 *    message back to the sender, after making the packet point back to the
 *    IP header if we had computed the checksum, and after having restored
 *    the IP header fields modified during the UDP checksum computation
 *    and return.
 * 5. If socket is connected and packet source address/port does not match
 *    socket peer address/port, free the packet.
 * 6. Store peer's data port in shared data, make packet point to user data,
 *    and call  tfSocketIncomingPacket(socketEntryPtr, packetPtr)
 *
 * Parameters
 * Parameter    Description
 * packetPtr    Pointer to ttPacket containing the UDP incoming data.
 *              packetPtr->pktFlags gives the link layer and IP layer
 *               broadcast multicast status.
 *              packetPtr->pktLinkDataPtr points to the IP header,
 *              packetPtr->pktDeviceEntryPtr points to the device the packet
 *               came in.
 *              packetPtr->pktTotalLength is the length of the IP packet.
 *              packetPtr->pktSpecDestIpAddr contains the specific IP
 *               destination address,
 *              packetPtr->pktDestIpAddr contains the IP destination address
 *               from the IP header.
 *              packetPtr->pktSrcIpAddr contains the source address of the
 *               UDP datagram.
 *              packetPtr->pktFlags indicates whether the destination
 *               IP address is broadcast, unicast or multicast
 *              packetPtr->pktIpHdrLen IP header length in bytes
 *              (so that we know whether there are options)
 */
void tfUdpIncomingPacket(ttPacketPtr packetPtr)
{
    ttIpHeaderPtr     iphPtr;
    ttUdpHeaderPtr    udphPtr;
    ttPseudoHeaderPtr pshPtr;
    ttSocketEntryPtr  socketPtr;
    tt32Bit           savedPshDstIpAddr;
    tt32Bit           savedPshSrcIpAddr;
    int               errorCode;
#ifdef TM_USE_DRV_SCAT_RECV
    int               contByteLength;
#endif /* TM_USE_DRV_SCAT_RECV */
    tt16Bit           udpLength;
    tt16Bit           udpLengthFromIp;
    tt16Bit           ipHdrLen;
/* Amount of data to add to point to the UDP header */
    tt16Bit           headTrim;
    tt16Bit           savedPshLayer4Len;
    ttIpPort          destPortNumber;
#define lChecksum     headTrim /* reuse */
#define lUdpLength    udpLengthFromIp /* reuse */
    tt8Bit            computedUdpChecksum;
    tt8Bit            savedPshProtocol;
    tt8Bit            savedPshZero;
    tt8Bit            needFree;

/* assume failure */
    needFree = TM_8BIT_YES;
    pshPtr = (ttPseudoHeaderPtr)0; /* to avoid compiler warning */
    socketPtr = (ttSocketEntryPtr)0; /* to avoid compiler warning */
/* IP header length */
    ipHdrLen = packetPtr->pktIpHdrLen;
#ifdef TM_USE_DRV_SCAT_RECV
/* If IP header + UDP header is not contiguous, make it contiguous */
    contByteLength = tm_byte_count(ipHdrLen) + TM_MAX_BYTES_UDP_HDR;
    if (tm_pkt_hdr_is_not_cont(packetPtr, contByteLength))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, 
                                             contByteLength);
        if (packetPtr == (ttPacketPtr)0)
        {
            goto udpIncomingExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
/* Save pointer to IP header */
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
/* Save pointer to UDP header */
    udphPtr = (ttUdpHeaderPtr)(packetPtr->pktLinkDataPtr + ipHdrLen);
/* UDP length from packet/IP information */
    udpLengthFromIp = (tt16Bit)(   (tt16Bit)packetPtr->pktChainDataLength
                                 - tm_byte_count(ipHdrLen));
/* Check that data length covers at least the size of the UDP header */
    if (udpLengthFromIp < tm_byte_count(TM_UDP_HEADER_SIZE))
    {
        goto outUdpIncoming; /* return */
    }
    tm_ntohs(udphPtr->udpLength, udpLength);
#ifdef TM_ERROR_CHECKING
/* Check that UDP length and IP length agree. RFC does not require this. */
/* UDP length from UDP header */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(udpLength)
#endif/* TM_LINT */
    if (udpLengthFromIp != udpLength)
#ifdef TM_LINT
LINT_UNINIT_SYM_END(udpLength)
#endif/* TM_LINT */
/* UDP header length and IP header length do not agree */
    {
        if (udpLengthFromIp < udpLength)
/* If smaller, free the packet and return. */
        {
            tfKernelWarning("tfUdpIncoming",
           "Discarded incoming UDP packet, UDP length bigger than IP length");
            goto outUdpIncoming; /* return */
        }
/* If bigger, tail trim the packet. */
        tfKernelWarning("tfUdpIncoming", "Trimmed incoming UDP packet");
        tfPacketTailTrim(packetPtr,
                         (ttPktLen)(udpLength+ipHdrLen),
                         TM_SOCKET_UNLOCKED);
    }
#endif /* TM_ERROR_CHECKING */
   computedUdpChecksum = TM_8BIT_ZERO;
/* If udp header checksum field is non zero, need to compute checksum */
   if (udphPtr->udpChecksum != TM_16BIT_ZERO)
   {
/* Point to the Pseudo header for packet checksum */
        headTrim = (tt16Bit)(ipHdrLen - (tt16Bit)TM_PSEUDO_HEADER_SIZE);
        packetPtr->pktLinkDataLength -= tm_byte_count(headTrim);
        pshPtr = (ttPseudoHeaderPtr)(packetPtr->pktLinkDataPtr + headTrim);
        packetPtr->pktLinkDataPtr = (tt8BitPtr)pshPtr;
/* Check the UDP checksum */
        computedUdpChecksum = TM_8BIT_YES;
/*
 * Save ipTtl, and ipChecksum fields modified during UDP checksum
 * computation.
 */
        savedPshZero = pshPtr->pshZero;
        savedPshLayer4Len = pshPtr->pshLayer4Len;
        if (ipHdrLen != TM_IP_MIN_HDR_LEN)
/*
 * If there are IP options. Copy the pseudo header fields from IP header,
 * since the source and destination IP addresses, and ULP protocol fields
 * won't be contiguous to the UDP header.
 */
        {
/*
 * Save the IP overlay header fields, since we will need them to restore the
 * IP header after UDP checksum computation.
 */
            savedPshProtocol = pshPtr->pshProtocol;
            tm_ip_copy(pshPtr->pshDstIpAddr, savedPshDstIpAddr);
            tm_ip_copy(pshPtr->pshSrcIpAddr, savedPshSrcIpAddr);
/* Initialize the Pseudo header fields */
            tm_ip_copy(iphPtr->iphDestAddr, pshPtr->pshDstIpAddr);
            tm_ip_copy(iphPtr->iphSrcAddr, pshPtr->pshSrcIpAddr);
            pshPtr->pshProtocol = TM_IP_UDP;
        }
        pshPtr->pshLayer4Len = udphPtr->udpLength; /* network order */
        pshPtr->pshZero = TM_8BIT_ZERO;
        lUdpLength = (tt16Bit)(   udpLength
                                + tm_byte_count(TM_PSEUDO_HEADER_SIZE) );
        lChecksum = tfPacketChecksum(packetPtr, (ttPktLen)lUdpLength);
        if (lChecksum != TM_16BIT_ZERO)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfUdpIncoming",
                            "Checksum on incoming UDP packet failed");
#endif /* TM_ERROR_CHECKING */
            goto outUdpIncoming; /* return */
        }
/* Amount to head trim to point to User data */
        headTrim = (tt16Bit)(TM_PSEUDO_HEADER_SIZE + TM_UDP_HEADER_SIZE);
    }
    else
    {
/* Amount to head trim to point to User data */
        headTrim = (tt16Bit)(   (tt16Bit)ipHdrLen
                              + (tt16Bit)TM_UDP_HEADER_SIZE );
    }
/* Target incoming socket */
    destPortNumber = udphPtr->udpDstPort; /* network order */
/* Check on cache first */
/* LOCK the cache */
    tm_lock_wait(&tm_context(tvUdpCacheLock));
    socketPtr = tm_context(tvUdpSocketPtr);
    if (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/* LOCK the socket entry in the cache */
        tm_lock_wait(&socketPtr->socLockEntry);
/* Check that is is ours */
        if (    (socketPtr->socOurLayer4Port == destPortNumber)
#ifdef TM_USE_REUSEADDR_LIST
             && (    tm_ip_match(socketPtr->socOurIfIpAddress,
                                 iphPtr->iphDestAddr)
                  || (    tm_16bit_bits_not_set( 
                                  socketPtr->socFlags, 
                                  TM_SOCF_CONNECTED | TM_SOCF_REUSEADDR_LIST)
                       && (    socketPtr->socReuseAddrNextPtr
                            == TM_SOCKET_ENTRY_NULL_PTR ) )
                )
#endif /* TM_USE_REUSEADDR_LIST */
           )
        {
/* Ours: incoming thread has ownership */
            tm_socket_checkout(socketPtr);
/* socketPtr non null, we will need to unlock the socket */
        }
        else
        {
/*
 * Unlock tvUdpSocketPtr.
 */
            tm_unlock(&socketPtr->socLockEntry);
            goto udpLookup;
        }
    }
    else
    {
/* If cache failed, lookup the socket tree */
udpLookup:
        socketPtr = tfSocketLookup( TM_IP_UDP,
                                    iphPtr->iphDestAddr, /* local address */
                                    destPortNumber, /* Local Ip port */
                                    TM_IP_ZERO, /* peer IP address. Unused */
                                    (ttIpPort)0, /* peer Ip Port. Unused */
                                    TM_16BIT_ZERO );
/* If there is no socket at destination port */
        if (socketPtr == TM_SOCKET_ENTRY_NULL_PTR)
        {
/* UNLOCK the cache */
            tm_call_unlock(&tm_context(tvUdpCacheLock));
/* Send ICMP error message for port unreachable */
            if (computedUdpChecksum)
/*
 * Restore modified fields during UDP checksum, if we send an ICMP error
 * message
 */
            {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(pshPtr)
LINT_UNINIT_AUTO_BEGIN(pshPtr)
LINT_UNINIT_AUTO_BEGIN(savedPshZero)
LINT_UNINIT_AUTO_BEGIN(savedPshDstIpAddr)
LINT_UNINIT_AUTO_BEGIN(savedPshLayer4Len)
LINT_UNINIT_AUTO_BEGIN(savedPshProtocol)
LINT_UNINIT_AUTO_BEGIN(savedPshSrcIpAddr)
#endif/* TM_LINT */
                pshPtr->pshZero = savedPshZero;
                pshPtr->pshLayer4Len = savedPshLayer4Len;
                if (ipHdrLen != TM_IP_MIN_HDR_LEN)
/* Options on. More fields were changed */
                {
                    pshPtr->pshProtocol = savedPshProtocol;
                    tm_ip_copy(savedPshDstIpAddr, pshPtr->pshDstIpAddr);
                    tm_ip_copy(savedPshSrcIpAddr, pshPtr->pshSrcIpAddr);
                }
#ifdef TM_LINT
LINT_UNINIT_AUTO_END(savedPshSrcIpAddr)
LINT_UNINIT_AUTO_END(savedPshProtocol)
LINT_UNINIT_AUTO_END(savedPshLayer4Len)
LINT_UNINIT_AUTO_END(savedPshDstIpAddr)
LINT_UNINIT_AUTO_END(savedPshZero)
LINT_UNINIT_AUTO_END(pshPtr)
LINT_NULL_PTR_END(pshPtr)
#endif/* TM_LINT */
            }
/* If we point to Pseudo-header */
            if (headTrim == TM_PSEUDO_HEADER_SIZE + TM_UDP_HEADER_SIZE)
            {
/* point back to IP header */
                packetPtr->pktLinkDataLength +=
                              tm_byte_count(ipHdrLen - TM_PSEUDO_HEADER_SIZE);
                packetPtr->pktLinkDataPtr = (tt8BitPtr)iphPtr;
            }
#ifdef TM_SNMP_MIB
/*
 * Number of received UDP datagrams for which there was no application at
 * the destination port.
 */
            tm_context(tvUdpData).udpNoPorts++;
#endif /* TM_SNMP_MIB */
            tfIcmpErrPacket(packetPtr,
                            TM_ICMP_TYPE_UNREACH,
                            TM_ICMP_CODE_PORT,
                            TM_8BIT_ZERO,
                            TM_DEV_NULL_PTR,
                            TM_IP_ZERO);
            needFree = TM_8BIT_ZERO;
            goto outUdpIncoming;
        }
        else
        {
/* socketPtr non null, update the cache if socketPtr not in the cache. */
            if (     (tm_context(tvUdpSocketPtr) != TM_SOCKET_ENTRY_NULL_PTR)
                 &&  (socketPtr != tm_context(tvUdpSocketPtr)) )
            {
/*
 * checkin previous cached socket entry since we are purging it from the
 * cache
 */
                tm_lock_wait(&(tm_context(tvUdpSocketPtr)->socLockEntry));
                tm_socket_checkin_unlock(tm_context(tvUdpSocketPtr));
            }
            if (socketPtr != tm_context(tvUdpSocketPtr))
            {
/* Initialize the cache */
                tm_context(tvUdpSocketPtr) = socketPtr;
/* Checkout socket, since it is kept in our cache */
                tm_socket_checkout(tm_context(tvUdpSocketPtr));
            }
        }
    }
/* UNLOCK the cache */
    tm_unlock(&tm_context(tvUdpCacheLock));
    if (    (!(socketPtr->socFlags & TM_SOCF_CONNECTED))
/* If socket is connected only allow data from peer address */
         || (    (udphPtr->udpSrcPort == socketPtr->socPeerLayer4Port)
              && tm_ip_match( packetPtr->pktSrcIpAddress,
                              socketPtr->socPeerIpAddress ) ) )
    {
/* Store peer's port number */
        packetPtr->pktSharedDataPtr->dataPortNumber = udphPtr->udpSrcPort;
/* Point to User data */
        packetPtr->pktLinkDataLength -= tm_byte_count(headTrim);
        packetPtr->pktLinkDataPtr =   ((tt8BitPtr)udphPtr)
                                    + TM_UDP_HEADER_SIZE;
        packetPtr->pktChainDataLength =   udpLength
                                        - tm_byte_count(TM_UDP_HEADER_SIZE);
        needFree = TM_8BIT_ZERO;
#ifdef TM_SNMP_MIB
/* Number of UDP datagrams delivered to UDP users. */
        tm_context(tvUdpData).udpInDatagrams++;
#endif /* TM_SNMP_MIB */
        errorCode = tfSocketIncomingPacket(socketPtr, packetPtr);
/*
 * Now that we have queued the data post to any pending thread
 * (recv or select) / CB user.
 */
        if (errorCode == TM_ENOERROR)
        {
            tfSocketNotify(socketPtr, TM_SELECT_READ, TM_CB_RECV, 0);
        }
    }
/* Incoming thread no longer has ownership */
outUdpIncoming:
    if (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        tm_socket_checkin_unlock(socketPtr);
    }
    if (needFree != TM_8BIT_ZERO)
    {
#ifdef TM_SNMP_MIB
/*
 * Number of received UDP datagrams that could not be delivered for
 * reasons other than the lack of an application at the destination port.
 */
        tm_context(tvUdpData).udpInErrors++;
#endif /* TM_SNMP_MIB */
/* socket was not locked, or has just been unlocked */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
#ifdef TM_USE_DRV_SCAT_RECV
udpIncomingExit:
#endif /* TM_USE_DRV_SCAT_RECV */
    return;
#undef lChecksum
#undef lUdpLength
}
