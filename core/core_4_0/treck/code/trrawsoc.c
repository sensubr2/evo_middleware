/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     tfRawSocket() API + tfRawIncomingPacket()
 * Filename:        trrawsoc.c
 * Author:          Odile
 * Date Created:    07/26/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:42  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

#include "trsocket.h" 
#include "trmacro.h"

#ifdef TM_USE_RAW_SOCKET

#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * tfRawSocket function Description:
 * Create a raw socket. A raw socket enables the user to send or
 * receive data just above the IP layer.
 * Given a transport layer protocol and IP address, returns a raw socket
 * bound to TM_RAW_IP_PORT, and ipAddress. Note that ipAddress can be
 * a zero IP address, if the user does not want to bind to a specific
 * IP address.
 * The user can use this API, only if TM_USE_RAW_SOCKET has
 * been defined in trsystem.h.
 * Example of tfRawSocket() usage is shown in the loop back test
 * module txscatlp.c.
 * Parameters
 * ipAddress        User IP address
 * protocol         protocol for example:
 *                   . IPPROTO_IGMP
 *                   . IPPROTO_OSPF
 *                   . IPPROTO_ICMP
 * Return value
 * >= 0             success
 * TM_SOCKET_ERROR  failure.
 *
 * In case of failure, error code can be obtained by calling
 * tfGetSocketError(TM_SOCKET_ERROR):
 *      TM_EINVAL       Invalid protocol for raw socket send/receive.
 *                      The following protocols are disallowed:
 *                          IPPROTO_UDP
 *                          IPPROTO_TCP
 *      TM_EINVAL       There is no interface configured with the specified
 *                      IP address (only if ipAddress parameter is not zero.)
 *      TM_EADDRINUSE   A raw socket has already been opened for this protocol
 *      TM_EBADF        Invalid socket descriptor
 */
int tfRawSocket(ttUserIpAddress ipAddress, int protocol)
{
    int                 socketDescriptor;
    int                 errorCode;
    struct sockaddr_in  addr;
    ttSockAddrPtrUnion  tempSockAddr;

    tempSockAddr.sockInPtr = &addr;
/* Check parameter */
/*
 * Set return value to TM_SOCKET_ERROR, and error code
 * to TM_EINVAL, if protocol is UDP, or TCP. Otherwise allow the raw socket
 * open.
 */
    if ( (protocol == IPPROTO_TCP) || (protocol == IPPROTO_UDP) )
    {
        socketDescriptor = TM_SOCKET_ERROR;
        errorCode = TM_EINVAL;
    }
    else
    {
/* Create a raw socket of type given by the user */
        socketDescriptor = socket(PF_INET, SOCK_RAW, protocol);
        errorCode = TM_ENOERROR;
        if (socketDescriptor != TM_SOCKET_ERROR)
        {
/*
 * Bind to raw socket port.
 */
            addr.sin_len = sizeof(struct sockaddr_in);
            addr.sin_family = PF_INET;
            addr.sin_port = TM_RAW_IP_PORT;
            tm_ip_copy(ipAddress, addr.sin_addr.s_addr);
            errorCode = bind( socketDescriptor,
                              tempSockAddr.sockPtr,
                              sizeof(struct sockaddr_in));
            if (errorCode == TM_SOCKET_ERROR)
            {
/* Retrieve the socket error for failed bind call */
                errorCode = tfGetSocketError(socketDescriptor);
                socketDescriptor = TM_SOCKET_ERROR;
                (void)tfClose(socketDescriptor);
            }
        }
    }
    if (errorCode != TM_ENOERROR)
    {
        tfSocketErrorRecord(TM_SOCKET_ERROR, errorCode);
    }
    return socketDescriptor;
}
    
/*
 * tfRawIncomingPacket function description:
 * Called from tfIpIncomingPacket() when an IP datagram comes from the
 * network, and when the IP header ULP protocol is neither
 * TCP, nor UDP.
 * When tfRawIncomingPacket is called the packetPtr link data pointer
 * points to the IP header of the incoming IP datagram.
 * . Save the ulp (obtained from iphPtr->iphUlp).
 * . Check a one socket cache to retrieve the socket entry pointer for
 *   the incoming data:
 * . Lock the cache.
 * . If cache is empty, or cache contains a raw socket for a different
 *   protocol:
 *     .. call tfSocketLookup()
 *     .. Cache socketPtr in local cache if a raw socket for the ULP
 *        protocol is found.
 * . Unlock the cache
 * . if there is a socket, queue to the socket by calling
 *   tfSocketIncomingPacket.
 * . If tfSocketIncomingPacket did not fail, notify the socket of
 *   the received data:
 * . If packet did not get queued, then free the packet
 * Parameters
 * Parameter    Description
 * packetPtr    Pointer to ttPacket containing the raw ULP incoming data.
 *              packetPtr->pktLinkDataPtr points to the IP header,
 *              packetPtr->pktTotalLength is the length of the IP packet.
 *              packetPtr->pktSpecDestIpAddr contains the specific IP
 *              destination address, and packetPtr->pktSrcIpAddr
 *              contains the source address of the IP datagram.
 *              packetPtr->pktFlags indicates whether the destination
 *              IP address is broadcast, unicast or multicast
 *              packetPtr->pktIpHdrLen IP header length in bytes
 *              (so that we know whether there are options)
 */
void tfRawIncomingPacket(ttPacketPtr packetPtr)
{
    ttSocketEntryPtr  socketPtr;
    ttIpHeaderPtr     iphPtr;
    tt8Bit            ulp;
    tt8Bit            needFree;
    int               errorCode;

/* assume failure to queue the packet to a raw socket */
    needFree = TM_8BIT_YES;
    socketPtr = (ttSocketEntryPtr)0; /* to avoid compiler warning */
    iphPtr = (ttIpHeaderPtr)(packetPtr->pktLinkDataPtr);
/* protocol */
    ulp = iphPtr->iphUlp;
/* Check on cache first */
/* LOCK the cache */
    tm_lock_wait(&tm_context(tvRawCacheLock));
    socketPtr = tm_context(tvRawSocketPtr);
    if (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/* LOCK the socket entry in the cache */
        tm_lock_wait(&socketPtr->socLockEntry);
/* Check that is is ours */
        if (socketPtr->socProtocolNumber == ulp)
        {
/* Ours (only one raw socket per ULP): incoming thread has ownership */
            tm_socket_checkout(socketPtr);
        }
        else
        {
/*
 * Keep cache locked.
 * We will re-initialize the cache from the socket tree, if we find
 * an entry.
 */
            goto rawLookup;
        }
    }
    else
    {
/* If cache failed, lookup the socket tree */
rawLookup:
        socketPtr = tfSocketLookup(ulp,
                                   iphPtr->iphDestAddr, /* Local IP address */
                                   TM_RAW_IP_PORT, /* Local Ip port */
                                   TM_IP_ZERO, /* peer Ip address. Not used */
                                   (ttIpPort)0, /* No peer IP port */
                                   TM_16BIT_ZERO);
/* If there is no socket at destination port */
        if (socketPtr == TM_SOCKET_ENTRY_NULL_PTR)
        {
            if (tm_context(tvRawSocketPtr) != TM_SOCKET_ENTRY_NULL_PTR)
            {
                tm_call_unlock(&tm_context(tvRawSocketPtr)->socLockEntry);
            }
/* UNLOCK the cache */
            tm_call_unlock(&tm_context(tvRawCacheLock));
            goto outRawIncoming;
        }
        else
        {
            if (tm_context(tvRawSocketPtr) != TM_SOCKET_ENTRY_NULL_PTR)
            {
/*
 * checkin previous cached socket entry since we are purging it from the
 * cache
 */
                tm_socket_checkin_unlock(tm_context(tvRawSocketPtr));
            }
/* Initialize the cache */
            tm_context(tvRawSocketPtr) = socketPtr;
/* Checkout socket, since it is kept in our cache */
            tm_socket_checkout(tm_context(tvRawSocketPtr));
        }
    }
/* UNLOCK the cache */
    tm_unlock(&tm_context(tvRawCacheLock));
#ifdef TM_LINT
LINT_BOOLEAN_BEGIN
#endif/* TM_LINT */
    if (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
#ifdef TM_LINT
LINT_BOOLEAN_END
#endif/* TM_LINT */
    {
        if (    (!(socketPtr->socFlags & TM_SOCF_CONNECTED))
/* If socket is connected only allow data from peer address */
             || (tm_ip_match( packetPtr->pktSrcIpAddress,
                              socketPtr->socPeerIpAddress ) ) )
        {
            needFree = TM_8BIT_ZERO;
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
/* Incoming thread no longer has ownership of the socket. */
        tm_socket_checkin_unlock(socketPtr);
    }
outRawIncoming:
    if (needFree != TM_8BIT_ZERO)
    {
/* socket was not locked, or has just been unlocked */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    return;
}
#else /* !TM_USE_RAW_SOCKET */
/* Suppress PC-LINT compile error for unused header files */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/* TM_LINT */

/* To allow link for builds when TM_USE_RAW_SOCKET is not defined */
int tvRawSocDummy = 0;
#endif /* TM_USE_RAW_SOCKET */
