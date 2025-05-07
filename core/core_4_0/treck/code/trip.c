/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: IP functions
 * Filename: trip.c
 * Author: Odile
 * Date Created: 12/04/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
/* API includes */
#include "apitype.h"
#include "apidev.h"
#include "apievent.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiofs.h"
#endif

#ifdef TM_USE_IPSEC
#include  <trsecapi.h>
#endif

/*
 * local macros
 */

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(tm_iface_net_match)
LINT_UNREF_MACRO(tm_iface_multi_member)
#endif/* TM_LINT */

#define TM_IP_OPT_VAL           0   /* offset to option name */
#define TM_IP_OPT_LEN           1   /* offset to option length */
#define TM_IP_OPT_OFFSET        2   /* offset to option offset */
/* Minimum value for option offset-1 */
#define TM_IP_OPT_MINOFF        (tt8Bit)3
 /* last option */
#define TM_IP_OPT_EOL           (tt8Bit)0
#define TM_IP_OPT_NOP           (tt8Bit)1   /* no (empty) option */
#define TM_IP_OPT_RR            (tt8Bit)7   /* Record route */
#define TM_IP_OPT_LSR           (tt8Bit)131 /* Loose source route */
#define TM_IP_OPT_SSR           (tt8Bit)137 /* Strict source route */

#define TM_OPT_RR_FLAG          0x1
#define TM_OPT_SSR_FLAG         0x2
#define TM_OPT_LSR_FLAG         0x4


/* upper 4 bits of 8bit verLen */
#define tm_ip_version(verLen)   (tt8Bit)((verLen&0xF0) >> 4)


#if ( defined(TM_TMS320_C3) )
#define tm_get_ip_opt(optPtr, offset) \
    (*optPtr >> (24 - (TM_IP_OPT_VAL << 3))) & 0xff
#elif ( defined(TM_TMS320_C5) )
#define tm_get_ip_opt(optPtr, offset) \
    (*(optPtr + (offset>>1)) >> (8 - ((offset % 2) << 3))) & 0xff
#else /* !TM_TMS320_C3_C5 */
#define tm_get_ip_opt(optPtr, offset) \
    optPtr[offset]
#endif /* !TM_TMS320_C3_C5 */


#ifdef TM_SINGLE_INTERFACE_HOME
/* ipAddr is directed broadcast for device */
#define tm_ip_d_broad_match(devPtr, ipAddr) \
        ( tm_ll_is_lan(devPtr) \
          && tm_ip_match(ipAddr, devPtr->devDBroadIpAddr) )
#define tm_iface_any_conf(ifaceMhomePtr)  tfIfaceConfig(TM_IP_BROADCAST_FLAG)

#else /* !TM_SINGLE_INTERFACE_HOME */
/* Get device/multi-home index of address match. */
#define tm_iface_addr_match(ipAddress, ifaceMhomePtr) \
        tfIfaceMatch(ipAddress, tfMhomeAddrMatch, ifaceMhomePtr)
/* Get device/multi-home index of network match. */
#define tm_iface_net_match(ipAddress, ifaceMhomePtr) \
        tfIfaceMatch(ipAddress, tfMhomeNetMatch, ifaceMhomePtr)
/* Get device/multi-home index of directed broadcast match. */
#define tm_iface_dbroad_match(ipAddress, ifaceMhomePtr) \
        tfIfaceMatch(ipAddress, tfMhomeDBroadMatch, ifaceMhomePtr)
#define tm_iface_non_zero_addr(ifaceMhomePtr) \
        tfIfaceMatch(TM_IP_ZERO, tfMhomeNoMatchAddr, ifaceMhomePtr)
#define tm_iface_any_conf(ifaceMhomePtr) \
        tfIfaceMatch(TM_IP_ZERO, tfMhomeAnyConf, ifaceMhomePtr)
#define tm_iface_multi_member(ipAddress, ifaceMhomePtr) \
        tfIfaceMatch(ipAddress, tfIgmpMember, ifaceMhomePtr)

#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * Local functions
 */
#ifndef TM_SINGLE_INTERFACE_HOME
static void tfIpForwardPacket(ttPacketPtr    fwdPacketPtr,
                              tt8Bit         optFlag,
                              ttIpAddressPtr sRouteIpAddrPtr,
                              ttIpAddressPtr rRouteIpAddrPtr);

/* Get multi-home index of zero network match for a given interface */
int tfMhomeZeroNet (ttDeviceEntryPtr   devPtr,
                    ttIpAddress        ipAddress,
                    tt8BitPtr          ifaceMhomePtr);

/* Get multi-home index of any non zero address for a given interface */
int tfMhomeNoMatchAddr (ttDeviceEntryPtr   devPtr,
                        ttIpAddress        ipAddr,
                        tt8BitPtr          ifaceMhomePtr);

#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * tfIpSendPacket() Function Description
 * This function is called by the ULP (ICMP, IGMP, TCP, or UDP), or by the
 * forward function.
 * 1) If TM_IP_FORWARD_FLAG is not set (called from ULP):
 *     1) if outgoing device is not known and destination is not limited
 *        broadcast try and get that information from a one entry router
 *        cache that keep the last sent packet route and if not there, or
 *        that route is no longer valid, from the routing table based
 *        on our destination IP address. If successful, we get a route
 *        pointer otherwise we free the ttPacket and return an error. If
 *        source IP address is zero, use the outgoing device/multihome index
 *        source IP address (from the route). We also store the outgoing
 *        device pointer in pktDeviceEntryPtr.
 *     3) If outgoing device is not known, and destination is limited
 *        broadcast, broadcast on first configured interface. If source
 *        Ip address in IP Header is zero, copy source address from
 *        first configured interface. We also store the outgoing device
 *        pointer in pktDeviceEntryPtr.
 *     4) If destination address is multicast, set the TM_IP_MULTICAST_FLAG
 *        otherwise if destination address is directed broadcast, set
 *        the TM_IP_BROADCAST_FLAG.
 *     5) We attempt to build the IP header. Note that the source IP address,
 *        destination IP address, Don't fragment bit, tos and
 *        ttl have already been set by the ULP.
 *  2) If device is LAN and TM_IP_MULTICAST_FLAG is set then map
 *     to Ethernet multicast address  if device is capable otherwise to
 *     Ethernet broadcast. If device is LAN and destination IP address
 *     is broadcast, then map to Ethernet broadcast address. If device is
 *     LAN and routing entry has valid ethernet address get that ethernet
 *     address. In all these cases, we will set
 *     TM_ETHERNET_ADDRESS_FLAG and copy the ethernet address in
 *     the ethernet address destination area of the ethernet header. Also
 *     if device is LAN, we store the TM_ETHER_IP_TYPE in the ethernet header.
 *  3) We then check for fragmentation. We check the route/outgoing
 *     interface MTU. If packet is small enough, we send the packet to
 *     the device calling tfDeviceSend(packetPtr) if ethernet address is
 *     already stored, otherwise we call tfArpResolve() and return.
 *  4) Otherwise if packet is too big and we do not fragment
 *     is set or tvIpFragment is not set, we return an error (so that
 *     tfIpForwardPacket can send an ICMP error message back (for PATH MTU
 *     discovery.)). Otherwise we call tfIpFragmentPacket(packetPtr) to
 *     fragment the packet
 *
 *     Note: when tfDeviceSend(packetPtr) is called,
 *     packetPtr->pktChainDataLength contains the total length of the IP
 *     packet,
 *     packetPtr->pktDeviceEntryPtr contains the pointer to the outgoing
 *     device,
 *     The ethernet address and type are already stored in the ethernet
 *     header.
 * End of tfIpSendPacket description
 * tfIpSendPacket Parameters Description:
 * locEntryPtr            pointer to socket entry lock, or IP forward lock
 * packetPtr
 * packetPtr->pktChainDataLength contains the size of the IP datagram,
 * packetPtr->pktLinkDataPtr points to the IP datagram,
 * packetPtr->pktLinkDataLength includes the IP header size.
 * packetPtr->pktIpHdrLen is the IP header length.
 * packetPtr->pktFlags contains the IP flags.
 *
 * The IP header already contains source IP address, Destination IP address,
 * do/donot fragment bit, ULP protocol, ttl, and tos from the ULP.
 * More about source IP address set by the ULP:
 * If TCP is the TL and a SYN has been received, TCP would use the TCP IP
 * address the remote peer knows about as a source address. Also for
 * multi-homing a UDP application should be able to specify the source IP
 * address, a response should have the same source IP address as the
 * destination of the request. For ICMP (multihoming) also a response should
 * have the same source IP address as the destination of the request. For
 * TCP (multihoming) when the TCP sends its first SYN, it must either use a
 * source IP address elected by the user, otherwise select its source IP
 * address from the IP layer and use it in every other segment.
 *
 * Returns
 * Value   Meaning
 * Different error values
 */

#ifdef TM_LINT
LINT_UNACCESS_SYM_BEGIN(ipTotalLength)
LINT_UNACCESS_SYM_BEGIN(ipId)
#endif/* TM_LINT */
int tfIpSendPacket (ttPacketPtr packetPtr, ttLockEntryPtr lockEntryPtr)
{
    ttIpHeaderPtr       iphPtr;
    ttRteEntryPtr       rtePtr;
    ttDeviceEntryPtr    devPtr;
    ttSharedDataPtr     pktShrDataPtr;
    tt16Bit             pktFlags;
    ttPktLen            devMtu;
    tt16Bit             ipId;
    tt16Bit             ipTotalLength;
    int                 errorCode;
    int                 is_lan;
    int                 etherBroadMcast;
    tt8BitPtr           etherPtr;
    ttLinkLayerEntryPtr linkLayerProtocolPtr;
    tt8Bit              is_gateway;
    tt8Bit              socketLockFlag;
#ifdef TM_LOCK_NEEDED
    tt8Bit              socketCache;
#endif /* TM_LOCK_NEEDED */
    tt8Bit              sendArpRequest;
#ifdef TM_USE_IPSEC
    ttSadbRecordPtr     saPtr;
    int                 ipsecStatus;
#endif /*TM_USE_IPSEC*/
    int                 naterr;

    errorCode = TM_ENOERROR; /* assume success */
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
    pktShrDataPtr = packetPtr->pktSharedDataPtr;
    rtePtr = pktShrDataPtr->dataRtePtr;
    pktFlags = packetPtr->pktFlags;
    devPtr = packetPtr->pktDeviceEntryPtr;
    socketLockFlag = TM_SOCKET_LOCKED; /* valid only if socketCache true */
#ifdef TM_LOCK_NEEDED
    socketCache = TM_8BIT_ZERO; /* assume no lock or Ip forward lock */
    if (lockEntryPtr != (ttLockEntryPtr)0) /* socket or IP forward cache */
    {
        if (lockEntryPtr != &tm_context(tvRtIpForwCacheLock))
        {
            socketCache = TM_8BIT_YES; /* only for socket lock */
        }
    }
#endif /* TM_LOCK_NEEDED */
    if (tm_16bit_bits_not_set(pktFlags, TM_IP_FORWARD_FLAG))
    {
#ifdef TM_SNMP_MIB
/*
 * Number of IP datagrams which local IP user-protocols (including ICMP)
 * supplied to IP in requests for transmission (does not include forwarded
 * packets).
 */
        tm_context(tvIpData).ipOutRequests++;
#endif /* TM_SNMP_MIB */
/* TM_IP_FORWARD_FLAG is not set (called from ULP) */
        if ( tm_16bit_bits_not_set( pktFlags, TM_IP_DEST_ROUTE_SET) )
/* Non socket IP send, and tfIpDestToPacket() not bypassed */
        {
#ifdef TM_ERROR_CHECKING
            if (lockEntryPtr != (ttLockEntryPtr)0)
            {
/* Should never happen */
                tfKernelError("tfIpSendPacket",
                              "socket send with no destination route set");
            }
#else /* TM_ERROR_CHECKING */
            lockEntryPtr = lockEntryPtr; /* To avoid compiler warning */
#endif /* TM_ERROR_CHECKING */
#ifdef TM_LOCK_NEEDED
            tm_lock_wait(&tm_context(tvRtIpSendCacheLock));
            lockEntryPtr = &tm_context(tvRtIpSendCacheLock);
#endif /* TM_LOCK_NEEDED */
            errorCode = tfIpDestToPacket(packetPtr,
                                         iphPtr->iphSrcAddr,
                                         iphPtr->iphDestAddr,
                                         TM_IP_DEF_TOS,
                                         &tm_context(tvRtIpSendCache),
                                         iphPtr);
            if (errorCode != TM_ENOERROR)
            {
                goto badIpSend;
            }
/* Values updated by tfIpDestToPacket */
            rtePtr = pktShrDataPtr->dataRtePtr;
            pktFlags = packetPtr->pktFlags;
            devPtr = packetPtr->pktDeviceEntryPtr;
        }
#ifdef TM_ERROR_CHECKING
        if ( tm_16bit_bits_not_set(pktFlags, TM_OUTPUT_DEVICE_FLAG) )
        {
/* This could not happen. */
            tfKernelError("tfIpSendPacket",
                          "No output device initialized");
            tm_thread_stop;
        }
#endif /* TM_ERROR_CHECKING */

/*
 * We attempt to build the IP header. Note that the source IP address,
 * destination IP address, Don't fragment bit, IP length, tos and
 * ttl have already been set by the ULP.
 */
        tm_kernel_set_critical;
        ipId = ++tvIpId;
        tm_kernel_release_critical;
        tm_htons(ipId, iphPtr->iphId);
        iphPtr->iphVersLen = tm_ip_set_vers_Len(packetPtr->pktIpHdrLen);
        iphPtr->iphFlagsFragOff &= TM_IP_DONT_FRAG;
/* for ipTotalLength, if need fragment later, it will change. However, IPsec
 * need it to be here, no matter fragment later or no fragment.
 */
        ipTotalLength = (tt16Bit)packetPtr->pktChainDataLength;
        tm_htons(ipTotalLength, iphPtr->iphTotalLength);

/* Device MTU */
        devMtu = (ttPktLen)devPtr->devMtu;

#ifndef TM_USE_IPSEC
/* for IPsec, we always calculate checksum, so that
 * we have good packet header when IPsec applied .
 * (this packet could be tunneled )
 */
        if (packetPtr->pktChainDataLength <= devMtu)
        {
#endif /* TM_USE_IPSEC */
/* No fragmentation */
/*  Copy ttPktLen pktChainDataLength to 16-bit */
            iphPtr->iphChecksum = (tt16Bit)0;
            if (iphPtr->iphVersLen == TM_IP_NOOPT_VERSLEN)
/* fast checksum for IP header with no options */
            {
                iphPtr->iphChecksum =
                    tfIpHdr5Checksum((tt16BitPtr)((void *)iphPtr));
            }
            else
            {
                iphPtr->iphChecksum = tfPacketChecksum(packetPtr,
                    (ttPktLen)tm_byte_count(packetPtr->pktIpHdrLen));
            }
#ifndef TM_USE_IPSEC
        }
#endif

    }
    else 
/* forward case */
    {
/* device MTU */
        devMtu = (ttPktLen)devPtr->devMtu;
    }



#ifdef TM_USE_IPSEC

    if(tm_is_ike_packet(iphPtr, (packetPtr->pktIpHdrLen)))
    {
        goto outIpsecPolicy;
    }

 
    if(pktShrDataPtr->dataSocketEntryPtr != (ttSocketEntryPtr)0)
    {
        if(tm_8bit_one_bit_set
            (pktShrDataPtr->dataSocketEntryPtr->socFlags2,
            TM_SOCF2_IPSEC_BYPASS))
        {
            goto outIpsecPolicy;
        }
        else if(tm_8bit_one_bit_set
            (pktShrDataPtr->dataSocketEntryPtr->socFlags2,
            TM_SOCF2_IPSEC_DISCARD))
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfIpSendPacket", "Policy requires discarding");
#endif
            errorCode = TM_EPOLICYDISCARD;
            goto badIpSend;
        }
    }

    if(packetPtr->pktSadbRecordPtr != (ttSadbRecordPtr)0)
    {
/* we already have the SA queued in packet, this packet
 * come from post-IKE Phase 2 processing.
 * we apply this SA directly and don't add HEAD |TRAILER any more
 */
        goto applyIpsecPolicy;
    }

    ipsecStatus =
        ((ttIpsecEntryPtr)(tm_context(tvIpsecPtr)))->ipsecPolicyQueryFuncPtr  
            (packetPtr, &saPtr, TM_IPSEC_OUTBOUND);
    switch(ipsecStatus)
    {
    case TM_IPSEC_POLICY_NOPOLICY:
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfIpSendPacket", "IPSEC no policy found");
#endif
        errorCode = TM_EPOLICYNOTFOUND;
        goto badIpSend;
    case TM_IPSEC_POLICY_NOSA:
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfIpSendPacket", "IPSEC no SA found");
#endif
        errorCode = TM_ESANOTFOUND; 
/* should queue the packet if TM_USE_IKE defined */
        goto badIpSend; 
/* If TM_USE_IKE is not defined, we just free the packet.
 * Otherwise, the packet is already queued,
 */
    case TM_IPSEC_POLICY_BYPASS:
        goto outIpsecPolicy;
/* do nothing, we just bypass IPSEC processing */
    case TM_IPSEC_POLICY_DISCARD:
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfIpSendPacket", "Policy requires discarding");
#endif
        errorCode = TM_EPOLICYDISCARD;
        goto badIpSend;
    case TM_IPSEC_POLICY_IPSEC:
/* need ipsec processing*/
        break;
    case TM_IPSEC_PACKET_QUEUED:
        errorCode = TM_IPSEC_PACKET_QUEUED;
        goto outIpSend;
    default:
        errorCode = TM_EPOLICYDISCARD;
        goto badIpSend;
    }

/* The following is a draft, skip it */
/*
    if ((ttSocketEntry.socIpPreallocHdrLen < ttIpsecPolicy.secpHdrLen)
        && (ttSocketEntry.soc6IpPreallocHdrLen <
            ttSocketEntry.soc6IpMaxPreallocHdrLen)
    {
        if (ttIpsecPolicy.secpHdrLen < ttSocketEntry.soc6IpMaxPreallocHdrLen)
        {
            ttSocketEntry.soc6IpPreallocHdrLen = ttIpsecPolicy.secpHdrLen;
        }
        else
        {
            ttSocketEntry.soc6IpPreallocHdrLen =
                ttSocketEntry.soc6IpMaxPreallocHdrLen;
        }
    }
*/
/* apply the policy to this packet */
    packetPtr->pktSadbRecordPtr = (ttVoidPtr)saPtr;

applyIpsecPolicy:

/*check to see if we have enough space for the header and|or trailer */
    if(packetPtr->pktIpsecLevel == 0)
    {
        errorCode = tfPacketHeadTailAdd(&packetPtr,
            packetPtr->pktIpHdrLen); 
/* just copy the ip header */

        if(errorCode != TM_ENOERROR)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfIpSendPacket",
                "IPSEC can't add Head|Tail to packet");
#endif
            goto badIpSend;
        }
    }

    errorCode =  ((ttIpsecEntryPtr)(tm_context(tvIpsecPtr)))->
        ipsecApplyOutgoingPolicyFuncPtr(packetPtr);
    if(errorCode != TM_ENOERROR)
    {
        if(errorCode == TM_IPSEC_PACKET_QUEUED)
        {
            packetPtr = (ttPacketPtr)0;
            goto outIpSend;
        }
        else
        {
            goto badIpSend;
        }
    }

outIpsecPolicy:
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
    pktShrDataPtr = packetPtr->pktSharedDataPtr;

#endif /*TM_USE_IPSEC*/



    if (tm_nat_public(devPtr))
    {
        naterr = (*devPtr->devNatFuncPtr)(&packetPtr, TM_NAT_SEND);
        if (naterr != TM_ENOERROR)
        {
            goto badIpSend;
        }
/* In case we changed packetPtr */
        iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
        pktShrDataPtr = packetPtr->pktSharedDataPtr;
    }
#ifdef TM_SNMP_MIB
/* Reset flags that could have been set if packet is forwarded or echoed */
    pktFlags &= (tt16Bit)( ~(   TM_LL_BROADCAST_FLAG
                              | TM_LL_MULTICAST_FLAG
                              | TM_LL_UNICAST_FLAG ) );
#endif /* TM_SNMP_MIB */
    sendArpRequest = TM_8BIT_ZERO;
    is_lan = tm_ll_is_lan(devPtr);
    if (is_lan)
    {
#ifdef TM_BYPASS_ETHER_LL
/* Check for mininum size ethernet packet */
        if ( packetPtr->pktChainDataLength < TM_ETHER_IP_MIN_PACKET )
        {
            if (packetPtr->pktChainDataLength ==
                                             packetPtr->pktLinkDataLength)
            {
                packetPtr->pktLinkDataLength = TM_ETHER_IP_MIN_PACKET;
                packetPtr->pktChainDataLength = TM_ETHER_IP_MIN_PACKET;
            }
            else
            {
                tfPacketTailAdd( packetPtr,
                                   (int)TM_ETHER_IP_MIN_PACKET
                                 - (int)packetPtr->pktChainDataLength );
            }
        }
#endif /* TM_BYPASS_ETHER_LL */
        if ( tm_16bit_bits_not_set( pktShrDataPtr->dataFlags,
                                    TM_BUF_HDR_RECYCLED) )
        {
#ifdef TM_BYPASS_ETHER_LL
/* Build ethernet header */
/*
 * Cannot yet make the packet point to ethernet header (in case of
 * fragmentation)
 */
            etherPtr = (tt8BitPtr)iphPtr - TM_ETHER_HEADER_SIZE;
/*
 * Store source Ethernet Address
 */
            tm_ether_copy( packetPtr->pktDeviceEntryPtr->devPhysAddrArr,
                           ((ttEtherHeaderPtr)etherPtr)->ethSrcAddr);
/*
 * We also store the TM_ETHER_IP_TYPE in the ethernet header.
 *
 */
            ((ttEtherHeaderPtr)etherPtr)->ethType = TM_ETHER_IP_TYPE;
#else /* TM_BYPASS_ETHER_LL */
             etherPtr = (tt8BitPtr)&pktShrDataPtr->dataEthernetAddress[0];
/*
 * Indicate ethernet type
 */
            pktFlags |= TM_NETWORK_LAYER_IP;
#endif /* TM_BYPASS_ETHER_LL */

/* Check for most common case first */
            if ( tm_16bit_one_bit_set(pktFlags, TM_IP_RTE_FLAG) )
            {
                if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_INDIRECT) )
                {
/* point to ARP entry */
                    rtePtr = rtePtr->rteClonedPtr;
                    pktShrDataPtr->dataRtePtr = rtePtr;
                    is_gateway = TM_8BIT_YES;
                }
                else
                {
                    is_gateway = TM_8BIT_ZERO;
                }
                if ( tm_16bit_all_bits_set( rtePtr->rteFlags,
                                            TM_RTE_LINK_LAYER|TM_RTE_CLONED) )
/* resolved ARP, or Directed broadcast, or multicast entry */
                {
                    if (rtePtr->rteRefresh == TM_8BIT_YES)
                    {
/* Set while protected with cache lock */
                        rtePtr->rteRefresh = TM_8BIT_ZERO;
                        sendArpRequest = TM_8BIT_YES;
                        if (is_gateway != TM_8BIT_ZERO)
                        {
/* copy intermediate gateway IP address for ARP request. */
                            tm_ip_copy( rtePtr->rteLeafNode.rtnLSKey,
                                        pktShrDataPtr->dataSpecDestIpAddress);
                        }
                        else
                        {
/* copy destination address for ARP request */
                            tm_ip_copy( iphPtr->iphDestAddr,
                                        pktShrDataPtr->dataSpecDestIpAddress);
                        }
                    }
                    tm_ether_copy(rtePtr->rteHSEnetAdd,
                                 ((ttEtherHeaderPtr)etherPtr)->ethDstAddr);
                    pktFlags |= TM_ETHERNET_ADDRESS_FLAG;
#ifdef TM_SNMP_MIB
                    if ( tm_16bit_bits_not_set( rtePtr->rteFlags,
                                                TM_RTE_ARP) )
/* Directed Broadcast or multicast entry */
                    {
                        if ( tm_16bit_one_bit_set( rtePtr->rteFlags,
                                                   TM_RTE_MCAST ) )
                        {
/* Multicast entry */
                            pktFlags |= TM_LL_MULTICAST_FLAG;
                        }
                        else
                        {
                            if ( tm_16bit_one_bit_set( rtePtr->rteFlags,
                                                       TM_RTE_BCAST ) )
                            {
/* Directed Broadcast entry */
                                pktFlags |= TM_LL_BROADCAST_FLAG;
                            }
                        }
                    }
#endif /* TM_SNMP_MIB */
                }
                else
                {
#ifdef TM_ERROR_CHECKING
                    if ( tm_16bit_bits_not_set( rtePtr->rteFlags,
                                                TM_RTE_CLONED ) )
                    {
                        goto noArpEntry;
                    }
#endif /* TM_ERROR_CHECKING */
                    tm_kernel_set_critical;
/* Let ARP timer know that this entry is being resolved */
                    rtePtr->rteTtl = TM_RTE_INF;
/*
 * Increase ARP entry owner count so that entry does not disappear,
 * while we are waiting for ARP resolution. We need to do it here
 * before we unlock our cache.
 */
                    rtePtr->rteOwnerCount++;
                    tm_kernel_release_critical;
                    if (is_gateway != TM_8BIT_ZERO)
                    {
/* copy intermediate gateway IP address for ARP resolve. */
                        tm_ip_copy( rtePtr->rteLeafNode.rtnLSKey,
                                    pktShrDataPtr->dataSpecDestIpAddress);
                    }
                    else
                    {
/* copy destination address for ARP resolve */
                        tm_ip_copy( iphPtr->iphDestAddr,
                                    pktShrDataPtr->dataSpecDestIpAddress);
                    }
                }
            }
            else
            {
/*
 * This would happen if destination is limited broadcast, or we
 * did not get a routing pointer because we knew that our destination
 * was multicast or directed broadcast, or we already have our Ethernet
 * address in packetPtr->pktEthernetAddress
 */
                if ( tm_16bit_bits_not_set( pktFlags,
                                            TM_ETHERNET_ADDRESS_FLAG) )
                {
/*
 * Map multicast or broadcast destination IP address to Ethernet address
 */

                    etherBroadMcast = tfIpBroadMcastToLan(
                                                 iphPtr->iphDestAddr,
                                                 packetPtr->pktDeviceEntryPtr,
                                                 packetPtr->pktMhomeIndex,
                                                 etherPtr );
                    if (etherBroadMcast != TM_ETHER_UCAST)
                    {
#ifdef TM_SNMP_MIB
                        if (etherBroadMcast == TM_ETHER_BCAST)
                        {
                            pktFlags = (tt16Bit)(
                                        pktFlags
                                      | (tt16Bit)(   TM_ETHERNET_ADDRESS_FLAG
                                                   | TM_LL_BROADCAST_FLAG) );
                        }
                        else
                        {
                            pktFlags = (tt16Bit)(
                                        pktFlags
                                      | (tt16Bit)(   TM_ETHERNET_ADDRESS_FLAG
                                                   | TM_LL_MULTICAST_FLAG) );
                        }
#else /* !TM_SNMP_MIB */
                        pktFlags |= TM_ETHERNET_ADDRESS_FLAG;
#endif /* TM_SNMP_MIB */
                    }
#ifdef TM_ERROR_CHECKING
                    else
                    {
/* No ARP cache. This should not happen */
noArpEntry:             tfKernelError("tfIpSendPacket", "no ARP cache entry");
                        errorCode = TM_EHOSTUNREACH;
                        goto badIpSend;
                    }
#endif /* TM_ERROR_CHECKING */
                }
#ifdef TM_BYPASS_ETHER_LL
                else
                {
                    tm_ether_copy(pktShrDataPtr->dataEthernetAddress,
                                  ((ttEtherHeaderPtr)etherPtr)->ethDstAddr);
                }
#endif /* TM_BYPASS_ETHER_LL */
            }
        }
        else
        {
            pktFlags |= TM_ETHERNET_ADDRESS_FLAG;

            if (    (rtePtr != (ttRteEntryPtr)0)
                 && (rtePtr->rteRefresh == TM_8BIT_YES) )
            {
/* Set while protected with cache lock */
                rtePtr->rteRefresh = TM_8BIT_ZERO;
                sendArpRequest = TM_8BIT_YES;
                if (tm_16bit_one_bit_set( packetPtr->pktFlags2,
                                          TM_PF2_INDIRECT) )
                {
/* copy intermediate gateway IP address for ARP request. */
                    tm_ip_copy( rtePtr->rteLeafNode.rtnLSKey,
                                pktShrDataPtr->dataSpecDestIpAddress);
                }
                else
                {
/* copy destination address for ARP request */
                    tm_ip_copy( iphPtr->iphDestAddr,
                                pktShrDataPtr->dataSpecDestIpAddress);
                }
            }
        }
    }
/* Now that we have our ARP entry pointer , it is OK to unlock the cache */
#ifdef TM_LOCK_NEEDED
    if (lockEntryPtr != (ttLockEntryPtr)0)
    {
        tm_unlock(lockEntryPtr);
        if (socketCache == TM_8BIT_ZERO)
        {
/* Done with the lock, unless it is a socket cache */
            lockEntryPtr = (ttLockEntryPtr)0;
        }
        else
        {
/* socket cache unlocked. We will need to relock at the end of this function. */
            socketLockFlag = TM_SOCKET_UNLOCKED;
        }
    }
#endif /* TM_LOCK_NEEDED */
    packetPtr->pktFlags = pktFlags;
    if (sendArpRequest == TM_8BIT_YES)
    {
        linkLayerProtocolPtr = devPtr->devLinkLayerProtocolPtr;
        if (    (linkLayerProtocolPtr != TM_LINK_NULL_PTR)
             && (linkLayerProtocolPtr->lnkSendRequestFuncPtr !=
                                                (ttLnkSendRequestFuncPtr)0) )
        {
            tm_call_lock_wait(&(devPtr->devLockEntry));
/* ARP code will unlock device entry, when done */
            (void)(*(devPtr->devLinkLayerProtocolPtr->
                             lnkSendRequestFuncPtr))(
                                  (ttVoidPtr)devPtr,
                                  packetPtr->pktMhomeIndex,
                                  pktShrDataPtr->dataSpecDestIpAddress);
        }
    }
/* Check for fragmentation */
    if (packetPtr->pktChainDataLength <= devMtu)
    {
        if (is_lan)
        {
#ifdef TM_BYPASS_ETHER_LL
/* point to Ethernet header (tm_pkt_llp_hdr) */
            packetPtr->pktChainDataLength += TM_ETHER_HEADER_SIZE;
            packetPtr->pktLinkDataLength += TM_ETHER_HEADER_SIZE;
            packetPtr->pktLinkDataPtr -= TM_ETHER_HEADER_SIZE;
#endif /* TM_BYPASS_ETHER_LL */
            if (tm_16bit_bits_not_set(pktFlags, TM_ETHERNET_ADDRESS_FLAG))
            {
/* This packet cannot be recycled */
                pktShrDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;
#ifdef TM_BYPASS_ETHER_LL
/* ARP code will unget ARP entry, when done with the ARP entry*/
                errorCode = tfArpResolve(packetPtr);
#else /* !TM_BYPASS_ETHER_LL */
                linkLayerProtocolPtr = devPtr->devLinkLayerProtocolPtr;
                if (    (linkLayerProtocolPtr != TM_LINK_NULL_PTR)
                     && (linkLayerProtocolPtr->lnkResolveFuncPtr !=
                                                (ttLnkResolveFuncPtr)0) )
                {
/* ARP code will unget ARP entry, when done with the ARP entry */
                    errorCode = (*(linkLayerProtocolPtr->lnkResolveFuncPtr))
                                                (packetPtr);
                }
                else
                {
/*
 * Release ownership of ARP entry, since link resolve function could not
 * be called.
 */
                    tfRtUnGet(rtePtr);
                    errorCode = TM_ENODEV;
                    goto badIpSend; /* free the packet */
                }
#endif /* TM_BYPASS_ETHER_LL */
                goto outIpSend;
            }
        }
        errorCode = tfDeviceSend(packetPtr);
        goto outIpSend;
    }
    else
    {
#ifdef TM_IP_FRAGMENT
        if (    (tm_context(tvIpFragment) == 0)
             || ((iphPtr->iphFlagsFragOff & TM_IP_DONT_FRAG)) )
        {
#ifdef TM_SNMP_MIB
/*
 * Number of IP datagrams that have been discarded because they needed to
 * be fragmented at this entity but could not be.
 */
            tm_context(tvIpData).ipFragFails++;
#endif /* TM_SNMP_MIB */
            if (    is_lan
                 && tm_16bit_bits_not_set(pktFlags, TM_ETHERNET_ADDRESS_FLAG))
            {
                tfRtUnGet(rtePtr);
            }
            errorCode = TM_EMSGSIZE;
        }
        else
        {
/* This packet cannot be recycled */
            pktShrDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;
            errorCode = tfIpFragmentPacket(packetPtr, devMtu);
            goto outIpSend;
        }
#else /* !TM_IP_FRAGMENT */
        if (    is_lan
             && tm_16bit_bits_not_set(pktFlags, TM_ETHERNET_ADDRESS_FLAG))
        {
            tfRtUnGet(rtePtr);
        }
        errorCode = TM_EMSGSIZE;
#endif /* TM_IP_FRAGMENT */
    }
badIpSend:
#ifdef TM_LOCK_NEEDED
/*
 * If something bad happened the lock is still on. Only unlock
 * a sendCache/Ip forward cache. Do not unlock a socket cache.
 */
    if ( (socketCache == TM_8BIT_ZERO) && (lockEntryPtr != (ttLockEntryPtr)0) )
/* Ip send or forward cache not unlocked */
    {
        tm_unlock(lockEntryPtr);
    }
#endif /* TM_LOCK_NEEDED */
/* This packet cannot be recycled */
    pktShrDataPtr->dataFlags &= ~TM_BUF_TCP_HDR_BLOCK;
    tfFreePacket(packetPtr, socketLockFlag);
outIpSend:
#ifdef TM_LOCK_NEEDED
/*
 * If something bad happened, and the send is a socket send, the socket
 * lock is still on.
 * If nothing bad happened, socket has been unlocked prior to sending to
 * device, and socketLockFlag has been set to TM_SOCKET_UNLOCKED.
 * (Note that socketLockFlag  is set to TM_SOCKET_UNLOCKED
 *  only if lockEntryPtr is non null.)
 */
    if ( socketLockFlag == TM_SOCKET_UNLOCKED )
    {
/*
 * Since socket has been unlocked, re-lock it since the send thread needs
 * ownership.
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(lockEntryPtr)
#endif/* TM_LINT */
        tm_lock_wait(lockEntryPtr);
#ifdef TM_LINT
LINT_NULL_PTR_END(lockEntryPtr)
#endif/* TM_LINT */
    }
#endif /* TM_LOCK_NEEDED */
    return errorCode;
}
#ifdef TM_LINT
LINT_UNACCESS_SYM_END(ipId)
LINT_UNACCESS_SYM_END(ipTotalLength)
#endif/* TM_LINT */
/*
 * tfIpIncomingPacket() Function Description
 * 1) IP header validity check
 *   1) packetPtr->pktChainDataLength should be bigger than mininum size IP
 *      header (20).
 *   2) IP version (in the packet IP header) should be 4.
 *   3) IP header length field (in the packet IP header)  should be at
 *      least 5 words long (i.e. 20).
 *   4) The IP total length field (in the packet IP header) should be bigger
 *      than the IP header length (4*IP header length field).
 *   5) The IP total length field (in the packet IP header) should be less
 *      or equal to the amount of data in the packet.
 *   6) Check IP checksum.
 *  If any one of these tests fail we will silently discard the IP packet and
 *  log the error and return.
 * 2) (optional for speed): check for invalid source address.
 *  We reject any Packet whose source address is limited broadcast, loopback
 *  on a non loop back interface, multicast, or (? directed broadcast
 *  address) on the interface it came in.
 * 3) Check for packet truncation or padding: If the IP total
 *  length retrieved in 5 above is bigger than packetPtr->pktChainDataLength
 *  we will discard the IP packet and return. If it is smaller then we
 *  tail trim the packet.
 * 4) Process IP source route, record route options (for
 *  router configurations only).
 *  Updating the route value in the option will have to wait until we find
 *  the outgoing interface in tfIpForwardPacket(): Check for expired/non
 *  expired routing option. For non-expired routing option, we save a
 *  pointer to the ipAddress of the next router (for update in
 *  tfIpForwardPacket()). Also check for errors like duplicate Source Route
 *  options in which case an ICMP parameter problem will be sent
 *  and we will return.
 * 5) Check most common cases first. Check if the Packet is for
 *  this host and cannot be forwarded by checking the following on the IP
 *  destination address.
 *   1) The destination address matches one of the host's IP addresses on
 *      any valid interface and if there is a routing option, it is expired.
 *      This is our Specific Destination Ip Address. ipFlags is
 *      TM_IP_UNICAST_FLAG.
 *   2) It is a limited broadcast address, or (getting a BOOTP/DHCP reply
 *      (might not be limited broadcast, but we just want the reply even
 *       if we are not configured yet, or if it is for another client, that
 *       we proxy arp for)).
 *      Our Specific Destination Ip address is any valid IP
 *      address on the interface the data came in. We use the source IP
 *      address to find the best match first. If it is 0, we use the
 *      tvIpRouterId. ipFlags is TM_IP_BROADCAST_FLAG.
 *   3) It is a multicast address and the host is a member of this
 *      group on this interface or packet is for IGMP.
 *      (Note: Reject packet, if source address matches one of the
 *      interfaces Ip address. (Avoid getting back our own multicast).)
 *      Our Specific Destination Ip address (for non IGMP packets) is ip
 *      address of interface packet came in . ipFlags is
 *      TM_IP_MULTICAST_FLAG. If address is non local multicast and if
 *      tvIpMcastForward is set and forwarding of multicast is enabled on
 *      interface, set the flag to TM_IP_MCAST_FORWARD_FLAG.
 *      (Note that in the first implementation, tvIpMcastForward is always 0,
 *       but the hook is there for when we do support multicast routing.)
 * 6) If all of the tests performed in 5 above failed check if the
 *  IP destination address is a directed broadcast on any interface and
 *  get the matched interface/multihome index pair back (first hybrid
 *  local/forward case). If  we got a matched interface back  (Specific
 *  Destination address is the IP address of the interface/multihome index
 *  ), and the interface does not match the interface the packet came in
 *  or if we get the same interface the packetPtr->pktFlags flag is
 *  TM_LL_UNICAST_FLAG (network multihoming case), and if tvIpForward is set
 *  and forwarding of directed broadcast enabled on both interfaces,
 *  data is for the host and needs to be forwarded too, otherwise it is only
 *  for the host.
 * 7) Else (not a directed broadcast, not a muticast), (forward
 *  only case), if tvIPForward is set and IP forwarding is enabled on the
 *  interface and neither TM_LL_BROADCAST_FLAG nor TM_LL_MULTICAST_FLAG is
 *  set in packetPtr->pktFlags, and (IP address is not obsolete Berkeley
 *  limited or ? directed broadcast and IP address is not class E) then set
 *  IpFlags to TM_IP_UNICAST_FLAG|TM_IP_FORWARD_FLAG, otherwise free the
 *  packet, and return.
 * 8) If TM_IP_FORWARD_FLAG is set, packet is to be forwarded.
 *  Check that the source IP address is valid for forwarding
 *  (cannot forward packets whose source IP address is 0, or
 *  network part 0 for any network prefix on the incoming device).
 *  If source address is not valid, do not forward, otherwise call
 *  tfIpForwardPacket(), after having duplicated the packet if
 *  TM_IP_LOCAL_FLAG is also set.
 * 9) If TM_IP_LOCAL_FLAG is set process the packet locally.
 *  (We get here for all cases where we need to process the
 *   packet locally (3 cases of 5 + check in 6.) )
 *   Re-assemble the packet if necessary. If packet was
 *   fragmented then call tfIpReassemblePacket(ttPacket * packetPtr). If
 *   tfIpReassemblePacket() returns null then we return otherwise we get a
 *   pointer to the first ttPacket in the re-assembled chain.
 * 10) Pass the packet up to the ULP calling either UDP, TCP or
 *   ICMP with pktLinkDataPtr still pointing to the IP header. For example
 *   for UDP it would be tfUdpIncomingPacket(packetPtr),
 *   packetPtr->pktChainDataLength is the length of the IP packet,
 *   packetPtr->pktSpecDestIPAddress contains the specific IP Destination
 *   Address, packetPtr->pktSrcIpAddress contains the source IP address, and
 *   pktFlags indicates whether the destination IP address is Broadcast,
 *   Unicast or multicast.
 *
 * Parameter is a pointer to a packet (ttPacket) with
 * packetPtr->pktDeviceEntryPtr pointing to the device the packet came in
 * packetPtr->pktChainDataLength containing the total length of the packet
 * and packetPtr->pktLinkDataLength containing the length of the first
 * scattered data area.
 * packetPtr->pktFlags should be either TM_LL_UNICAST_FLAG,
 * TM_LL_BROADCAST_FLAG, TM_LL_MULTICAST_FLAG, or TM_LL_UNSPECIFIED_FLAG
 * packetPtr->pktEthernetAddress should contain the ethernet address for
 * Ethernet packets.
 */
void tfIpIncomingPacket( ttPacketPtr packetPtr)
{
        ttDeviceEntryPtr devPtr;        /* incoming device pointer */
        ttIpHeaderPtr    iphPtr;         /* pointer to IP header */
/* Pointer to packet shared data structure */
        ttSharedDataPtr  pktShrDataPtr;
#ifndef TM_SINGLE_INTERFACE_HOME
        ttDeviceEntryPtr destDevPtr;    /* outgoing device pointer */
        ttIpAddressPtr   sRouteIpAddrPtr;/* pointer to route option offset */
        ttIpAddressPtr   rRouteIpAddrPtr;/* pointer to route option offset */
        ttPacketPtr      fwdPacketPtr;   /* forward packet pointer */
        tt8BitPtr        optPtr;         /* Pointer to options */
#endif /* TM_SINGLE_INTERFACE_HOME */
        ttIpAddress      ipSrcAddr; /* IP packet source address */
        ttIpAddress      ipSpecDestAddr; /* specific destination ip address */
        tt16Bit          ipTotalLength;  /* IP datagram length */
        tt16Bit          ipHdrLength;    /* IP header length */
#define lOptSR   checksum  /* reuse */
#define lIpFlags checksum /* reuse tt16Bit */
        tt16Bit          checksum;       /* IP header checksum */
        tt8Bit           savChar;        /* IP version, saved optDataLen */
        tt8Bit           ulp;
        tt8Bit           needFreePacket;
#ifdef TM_USE_IPSEC
        tt8Bit           isIkePacket;
#endif /*TM_USE_IPSEC*/
#ifndef TM_SINGLE_INTERFACE_HOME
        tt8Bit           optDataLen;     /* length of all options */
        tt8Bit           optVal;         /* Option value */
        tt8Bit           optLen;         /* Option length */
        tt8Bit           optOffset;      /* Option offset for route options */
auto    tt8Bit           mhomeIndex;
        tt8Bit           icmpType;
        tt8Bit           icmpCode;
        tt8Bit           icmpParam;
        tt8Bit           optFlag;
#endif /* TM_SINGLE_INTERFACE_HOME */
        int              naterr;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        tt32Bit         nwDevType ;
    int errorCode = TM_ENOERROR;
#endif


#ifndef TM_SINGLE_INTERFACE_HOME
    optFlag = TM_8BIT_ZERO;
    sRouteIpAddrPtr = (ttIpAddressPtr)0;/* to avoid compiler warning */
    rRouteIpAddrPtr = (ttIpAddressPtr)0;/* to avoid compiler warning */
#endif /* TM_SINGLE_INTERFACE_HOME */
#ifdef TM_SNMP_MIB
/* All received IP packets */
    tm_context(tvIpData).ipInReceives++;
#endif /* TM_SNMP_MIB */
    needFreePacket  = TM_8BIT_YES; /* Assume we need to free the packet */
    devPtr = packetPtr->pktDeviceEntryPtr;
#ifdef TM_USE_DRV_SCAT_RECV
/* If IP header is not contiguous, make it contiguous */
    if (tm_pkt_hdr_is_not_cont(packetPtr, TM_MAX_BYTES_IP_HDR))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, TM_MAX_BYTES_IP_HDR);
        if (packetPtr == (ttPacketPtr)0)
        {
            goto ipIncomingExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
    ipHdrLength = tm_ip_hdr_len(iphPtr->iphVersLen);
    pktShrDataPtr = packetPtr->pktSharedDataPtr;
    tm_ntohs(iphPtr->iphTotalLength, ipTotalLength);
/* Initialize packet IP header length */
    packetPtr->pktIpHdrLen = (tt8Bit)tm_packed_byte_count(ipHdrLength);
    savChar = tm_ip_version(iphPtr->iphVersLen);
    ulp = iphPtr->iphUlp;
#ifdef TM_USE_IPSEC
    isIkePacket = (tt8Bit)(tm_is_ike_packet(iphPtr, ipHdrLength)? 1: 0);
#endif /* TM_USE_IPSEC*/


/*
 * IP header validity check
 *   1) packetPtr->pktChainDataLength should be bigger than mininum size IP
 *      header (20).
 *   2) IP version (in the packet IP header) should be 4.
 *   3) IP header length field (in the packet IP header)  should be at
 *      least 5 words long (i.e. 20).
 *   4) The IP total length field (in the packet IP header) should be bigger
 *      than the IP header length (4*IP header length field).
 *   5) The IP total length field (in the packet IP header) should be less
 *      or equal to the amount of data in the packet.
 *   6) Check IP checksum.
 */
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(ipTotalLength)
#endif/* TM_LINT */
    if (    (packetPtr->pktChainDataLength > tm_byte_count(TM_IP_MIN_HDR_LEN))
         && (savChar == TM_IP_4)
         && (tm_packed_byte_count(ipHdrLength) >= TM_IP_MIN_HDR_LEN)
         && (ipTotalLength > ipHdrLength)
         && ((ttPktLen)ipTotalLength <= packetPtr->pktChainDataLength) )
#ifdef TM_LINT
LINT_UNINIT_SYM_END(ipTotalLength)
#endif/* TM_LINT */
    {
        if (tm_packed_byte_count(ipHdrLength) == TM_IP_MIN_HDR_LEN)
        {

/* fast checksum */
            checksum = tfIpHdr5Checksum((tt16BitPtr)((void *)iphPtr));
        }
        else
        {
            checksum = tfPacketChecksum(packetPtr, (ttPktLen)ipHdrLength);
        }
    }
    else
    {
/* invalid checksum, because IP header is invalid */
        checksum = (tt16Bit)1;
    }
    if (checksum == (tt16Bit)0)
    {
        tm_ip_copy(iphPtr->iphSrcAddr, ipSrcAddr);
#ifdef TM_IP_SRC_ERROR_CHECKING
/*
 *  (optional for speed): check for invalid source address.
 *  We reject any Packet whose source address is limited broadcast, loopback
 *  on a non loop back interface, multicast, experimental or directed
 *  broadcast address on the interface it came in. Note that the check
 *  on class D,E, will also eliminate limited broadcast addresses.
 */
        if (   (! tm_ip_is_class_d_e(ipSrcAddr))
            && (! (   (tm_ip_is_loop_back(ipSrcAddr))
                   && (devPtr != tm_context(tvLoopbackDevPtr))) )
#ifdef TM_SINGLE_INTERFACE_HOME
            && (!(tm_ip_d_broad_match(devPtr, ipSrcAddr))) )
#else /* !TM_SINGLE_INTERFACE_HOME */
            && (!(tfMhomeDBroadMatch(devPtr, ipSrcAddr, &mhomeIndex) ==
                                                             TM_ENOERROR)) )
#endif /* TM_SINGLE_INTERFACE_HOME */
#endif /* TM_IP_SRC_ERROR_CHECKING */
        {
/*
 *  Check for packet truncation or padding: If the IP total length retrieved
 *  in 5 above is bigger than packetPtr->pktChainDataLength we will
 *  discard the IP packet and return. If it is smaller then update
 *  pktChainDataLength and pktLinkDataLength.
 */
            if ( (ttPktLen)ipTotalLength <= packetPtr->pktChainDataLength )
            {
                if ( (ttPktLen)ipTotalLength !=
                                     packetPtr->pktChainDataLength )
                {
/*
 * Tail trim.
 */
#if defined(TM_ERROR_CHECKING) || defined(TM_USE_DRV_SCAT_RECV)
                    if (packetPtr->pktChainDataLength !=
                                               packetPtr->pktLinkDataLength)
/* Scattered data, subroutine call */
                    {
#ifndef TM_USE_DRV_SCAT_RECV
                        tfKernelError("tfIpIncomingPacket",
                                      "Incoming scattered data");
#endif /* TM_USE_DRV_SCAT_RECV */
                        tfPacketTailTrim(packetPtr, (ttPktLen)ipTotalLength,
                                         TM_SOCKET_UNLOCKED);
                    }
                    else
#endif /* defined(TM_ERROR_CHECKING) || defined(TM_USE_DRV_SCAT_RECV) */
                    {
/* no scattered data */
                        packetPtr->pktChainDataLength =
                                                     (ttPktLen)ipTotalLength;
                        packetPtr->pktLinkDataLength =
                                                     (ttPktLen)ipTotalLength;
                    }
                }
                if (tm_nat_public(devPtr))
                {
                    naterr =
                        (*devPtr->devNatFuncPtr)(&packetPtr, TM_NAT_INCOMING);
                    if (naterr != TM_ENOERROR)
                    {
                        needFreePacket = TM_8BIT_YES;
                        goto ipIncomingExit;
                    }
/* In case we changed packetPtr */
                    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
                    pktShrDataPtr = packetPtr->pktSharedDataPtr;
                }
/* Destination Ip Address */
                tm_ip_copy(iphPtr->iphDestAddr, ipSpecDestAddr);
/*
 *  Process IP options. We only support trace route and record
 *  route options when packet needs to be forwarded (non expired routing
 *  option). We need to check for routing options here because if there
 *  is a non expired routing option, a packet whose destination address is
 *  ours will have to be forwarded to its next hop as found in the routing
 *  option. We only need to do so if we are a router
 *  (tvIpForward on), since we would not get a non expired routing option
 *  otherwise. If there is a non expired routing option, we will update
 *  ipSpecDestAddr to the next intermediate destination (next hop).
 */
#ifndef TM_SINGLE_INTERFACE_HOME
                if (tm_packed_byte_count(ipHdrLength) > TM_IP_MIN_HDR_LEN)
/* options are present */
                {
/* length of all options */
                    savChar = (tt8Bit)(ipHdrLength -
                        tm_byte_count(TM_IP_MIN_HDR_LEN));
/*
 * Check for non expired routing option if we are a router
 */
/* assume no unexpired routing option */
                    optFlag = TM_8BIT_ZERO;
                    if (tm_context(tvIpForward))
                    {
/* check if we need to forward routing options */
/* point to options */
                        optPtr = (tt8BitPtr)(
                                   (ttCharPtr)iphPtr + TM_IP_MIN_HDR_LEN ); 
                        optDataLen = savChar; /* length of all options */
                        icmpType = TM_ICMP_TYPE_PARM_PROB;
                        icmpCode = TM_ICMP_CODE_PARM;
                        icmpParam = TM_8BIT_ZERO;
                        lOptSR = 0;
                        for ( optDataLen = savChar;
                              optDataLen != (tt8Bit)0;
                              optPtr += optLen )
                        {
                            optVal = tm_get_ip_opt(optPtr, TM_IP_OPT_VAL);

/* Only keep the option number. Mask off class and copy flag. */
                            optVal = (tt8Bit)(optVal & 0x1F);
                            if (optVal == TM_IP_OPT_EOL)
                            {
                                break;
                            }
                            if (optVal == TM_IP_OPT_NOP)
                            {
                                optLen = 1;
                                optDataLen--;
                            }
                            else
                            {
/* Length of the option */
                                optLen = tm_get_ip_opt(optPtr, TM_IP_OPT_LEN);

                                if (optLen > optDataLen)
                                {
/* Invalid option length */
/* parameter error pointer: IP header + offset to this option length */
                                    icmpParam = (tt8Bit)(
                                        tm_byte_count(TM_IP_MIN_HDR_LEN) +
                                                    savChar - optDataLen +
                                                    TM_IP_OPT_LEN);
                                    break;
                                }
                                optDataLen = (tt8Bit)(optDataLen - optLen);
                                if (   (optVal == TM_IP_OPT_RR)
                                    || (optVal == TM_IP_OPT_SSR)
                                    || (optVal == TM_IP_OPT_LSR) )
                                {
/* pointer to next hop */
                                    optOffset = (tt8Bit)
                                        (tm_get_ip_opt(optPtr,
                                                       TM_IP_OPT_OFFSET) - 1);
                                    if (optOffset < TM_IP_OPT_MINOFF)
                                    {
/* Invalid pointer to next hop. Parameter error pointer: */
                                        icmpParam = (tt8Bit)(
                                          tm_byte_count(TM_IP_MIN_HDR_LEN) +
                                                      savChar - optDataLen +
                                                      TM_IP_OPT_OFFSET);
                                        break;
                                    }
/* Source route option (loose or strict) */
                                    if (   (optVal == TM_IP_OPT_SSR)
                                        || (optVal == TM_IP_OPT_LSR) )
                                    {
                                        if (lOptSR)
                                        {
/* Duplicate route option. Parameter error pointer: */
                                            icmpParam = (tt8Bit)(
                                          tm_byte_count(TM_IP_MIN_HDR_LEN) +
                                                        savChar - optDataLen);
                                            break;
                                        }
                                        lOptSR = 1;
/* destination not on this host */
                                        pktShrDataPtr->dataDestDevPtr =
                                        tm_iface_addr_match(ipSpecDestAddr,
                                                   &packetPtr->pktMhomeIndex);
                                        if (pktShrDataPtr->dataDestDevPtr ==
                                                              TM_DEV_NULL_PTR)
                                        {
                                            if (optVal == TM_IP_OPT_SSR)
                                            {
/* Strict source route does not allow that */
                                                icmpType =
                                                        TM_ICMP_TYPE_UNREACH;
                                                icmpCode =
                                                        TM_ICMP_CODE_SRC;
                                                break;
                                            }
                                            else
                                            {
/* Loose source route, just need to forward */
                                                continue;
                                            }
                                        }
                                    }
                                    if (optOffset <= optLen -
                                                  tm_byte_count(
                                                  (tt8Bit)sizeof(ttIpAddress)))

/* Non expired option (room to record outgoing interface IP address) */
                                    {
/* Save pointer to Ip address to record to update later in tfIpForwardPacket*/
                                        if (optVal == TM_IP_OPT_RR)
                                        {
                                            rRouteIpAddrPtr =
                                               (ttIpAddressPtr)(optPtr+
                                               tm_packed_byte_count(optOffset));
                                            optFlag |= TM_OPT_RR_FLAG;
                                        }
                                        else
                                        {
                                            sRouteIpAddrPtr =
                                               (ttIpAddressPtr)(optPtr+
                                               tm_packed_byte_count(optOffset));
                                            if (optVal == TM_IP_OPT_SSR)
                                            {
                                                optFlag |= TM_OPT_SSR_FLAG;
                                            }
                                            else
                                            {
                                                optFlag |= TM_OPT_LSR_FLAG;
                                            }
                                        }
/* Update offset in routing option */
#ifdef TM_TMS320_C3
                                        *optPtr |= ((optOffset + 1 +
                                                     tm_byte_count(
                                                     sizeof(ttIpAddress))) <<
                                                     8) & 0x0000ff00;
#else /* !TM_TMS320_C3 */

                                        optPtr[TM_IP_OPT_OFFSET] = (tt8Bit)
                                                       (optOffset + 1 +
                                                        sizeof(ttIpAddress));
#endif /* TM_TMS320_C3 */
/* Copy intermediate destination IP address (from routing option) */
                                        if ( tm_8bit_one_bit_set(optFlag,
                                            TM_OPT_SSR_FLAG|TM_OPT_LSR_FLAG) )
                                        {
                                            tm_ip_ptr_u_copy(sRouteIpAddrPtr,
                                                             ipSpecDestAddr);
                                        }
                                    }
                                }
                            }
                        }
                        if (   (icmpCode != TM_ICMP_CODE_PARM)
                            || (icmpParam != 0))
                        {
#ifdef TM_SNMP_MIB
/* Problem in IP header (including options) */
                            tm_context(tvIpData).ipInHdrErrors++;
#endif /* TM_SNMP_MIB */
                            tfIcmpErrPacket(packetPtr,
                                            icmpType,
                                            (tt8Bit)icmpCode,
                                            (tt8Bit)icmpParam,
                                            TM_DEV_NULL_PTR,
                                            TM_IP_ZERO);
                            needFreePacket = TM_8BIT_ZERO;
                            goto ipIncomingExit; /* return */
                        }
                    }
                }
#endif /* TM_SINGLE_INTERFACE_HOME */
                lIpFlags = packetPtr->pktFlags;
/*
 * Save a copy of the IP destination IP address for user peek
 * (tfRecvFromTo()).
 */
                tm_ip_copy(ipSpecDestAddr, packetPtr->pktDestIpAddress);
/*  Check most common cases first. Check if the Packet is for
 *  this host and cannot be forwarded by checking the following on the IP
 *  destination address.
 *   1) The destination address matches one of the host's IP addresses on
 *      any valid interface and if there is a routing option, it is expired.
 *      This is our Specific Destination Ip Address. lIpFlags is
 *      TM_IP_UNICAST_FLAG.
 */
#ifdef TM_SINGLE_INTERFACE_HOME
                if (    tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, 0),
                                             TM_DEV_IP_CONFIG)
                     && tm_ip_match( ipSpecDestAddr,
                                     tm_ip_dev_addr(devPtr, 0) ) )
#else /* TM_SINGLE_INTERFACE_HOME */
/* destDevPtr != 0 if destination IP address is for this host */
                pktShrDataPtr->dataDestDevPtr = tm_iface_addr_match(
                                                   ipSpecDestAddr,
                                                   &packetPtr->pktMhomeIndex);

                if ( pktShrDataPtr->dataDestDevPtr != TM_DEV_NULL_PTR )
#endif /* TM_SINGLE_INTERFACE_HOME */
                {
                    lIpFlags |= TM_IP_UNICAST_FLAG|TM_IP_LOCAL_FLAG;
                    goto processLocal; /* goto to avoid check on lIpFlags */
                }
/*
 * 2) We are not checking for IP address match on the incoming device,
 *    or
 *    It is a limited broadcast address, or (getting a BOOTP/DHCP reply
 *      (might not be limited broadcast, but we just want the reply even
 *       if we are not configured yet, or if it is for another client, that
 *       we proxy arp for)).
 *      Our Specific Destination Ip address is any valid IP address on the
 *      interface the data came in. We use the source IP address to find
 *      the best match. lIpFlags is TM_IP_BROADCAST_FLAG.
 */
                else
                {
/*
 * Device is trusting the link, and expects every packet to be for this host.
 */
                    if (tm_dev_no_check(devPtr))
                    {
                        pktShrDataPtr->dataDestDevPtr = devPtr;
                        lIpFlags |= TM_IP_UNICAST_FLAG|TM_IP_LOCAL_FLAG;
                        goto processLocal;
                    }
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT                                        
                    errorCode = tfGetNwTypeFromIFName(devPtr->devNameArray, &nwDevType); 
#endif
                    if (   tm_ip_match( ipSpecDestAddr,
                                        TM_IP_LIMITED_BROADCAST )
                        || (    
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                        ((errorCode == TM_ENOERROR ) && (    tm_context(tvBootSocketDescriptor[nwDevType]) != TM_SOCKET_ERROR ))
#else
                        (    tm_context(tvBootSocketDescriptor) != TM_SOCKET_ERROR )
#endif
                             && ( ulp == TM_IP_UDP )
                             && ( TM_BOOTPC_PORT == *( (ttIpPort TM_FAR *)
                                   (   packetPtr->pktLinkDataPtr
                                     + ipHdrLength + sizeof(ttIpPort) ) )
                                )
                             && (    tm_16bit_one_bit_set(   devPtr->devFlag,
                                                             TM_DEV_IP_BOOTP
                                                           | TM_DEV_IP_DHCP )
                                  || (devPtr->devBtUserMaxEntries != 0)
                                )
                           )
                       )
                    {
                        lIpFlags |= TM_IP_BROADCAST_FLAG | TM_IP_LOCAL_FLAG;
#ifdef TM_SINGLE_INTERFACE_HOME
                        tm_ip_copy( tm_ip_dev_addr(devPtr, 0),
                                    ipSpecDestAddr );
#else /* !TM_SINGLE_INTERFACE_HOME */
                        pktShrDataPtr->dataDestDevPtr = devPtr;
                        if (   ( tfMhomeNetMatch(devPtr,
                                                 ipSrcAddr,
                                                 &packetPtr->pktMhomeIndex)
                                                             == TM_ENOERROR)
/* If no network match on source address, use first configured address */
                            || (tfMhomeAnyConf(devPtr, ipSrcAddr,
                                               &packetPtr->pktMhomeIndex)
                                                           == TM_ENOERROR) )
                        {
                            tm_ip_copy(tm_ip_dev_addr(devPtr,
                                                  packetPtr->pktMhomeIndex),
                                       ipSpecDestAddr);
                        }
#endif /* TM_SINGLE_INTERFACE_HOME */
                       goto processLocal; /*goto to avoid check on lIpFlags */
                    }
/*
 *   3) It is a multicast address and the host is a member of this
 *      group on this interface or packet is for IGMP.
 *      (Note: Reject packet, if source address matches one of the
 *      interfaces Ip address. (We do not want to receive our own multicast).)
 *      Our Specific Destination Ip address (for non IGMP packets) is
 *      address of interface packet came in. lIpFlags is TM_IP_MULTICAST_FLAG.
 *      If address is non local multicast and if
 *      tvIpMcastForward is set and multicast address is non local
 *      add TM_IP_MCAST_FORWARD_FLAG.
 *      (Note that in the first implementation, tvIpMcastForward is always 0,
 *       but the hook is there for when we do support multicast routing.)
 */
                    else
                    {
                        if (tm_ip_is_multicast(ipSpecDestAddr))
                        {
#ifdef TM_SINGLE_INTERFACE_HOME
                            if ( tm_ip_match( ipSrcAddr,
                                              tm_ip_dev_addr(devPtr, 0) ) )
                            {
                                goto ipIncomingExit; /* free the packet */
                            }
#ifdef TM_IGMP
                            if (    tfIgmpMember(devPtr, ipSpecDestAddr)
                                 == TM_ENOERROR )
                            {
                                lIpFlags |= TM_IP_MULTICAST_FLAG |
                                            TM_IP_LOCAL_FLAG;
                                tm_ip_copy( tm_ip_dev_addr(devPtr, 0),
                                            ipSpecDestAddr );
                            }
/* don't need to be a member to receive IGMP multicasts */
                            else
                            {
                                if (ulp == TM_IP_IGMP)
                                {
                                    lIpFlags |= TM_IP_MULTICAST_FLAG |
                                                TM_IP_LOCAL_FLAG;
                                }
                            }
#endif /* TM_IGMP */
#else /* !TM_SINGLE_INTERFACE_HOME */
                            pktShrDataPtr->dataDestDevPtr = devPtr;
/* Reject multicast that we sent. We do not allow loop back. */
                            if (tm_iface_addr_match(ipSrcAddr, &mhomeIndex)
                                                        != TM_DEV_NULL_PTR)
                            {
                                goto ipIncomingExit; /* free the packet */
                            }
#ifdef TM_IGMP
                            if ( tfIgmpMember( devPtr, ipSpecDestAddr,
                                               &mhomeIndex ) == TM_ENOERROR )
                            {
                                lIpFlags |= TM_IP_MULTICAST_FLAG |
                                            TM_IP_LOCAL_FLAG;

                                if ( ulp != TM_IP_IGMP )
/*
 * For non IGMP ULP (Upper Layer Protocols), compute the specific destination
 * IP address (i.e address of interface packet came in).
 */
                                {
                                    if (    !tm_ip_is_local_mcast_address(
                                                        iphPtr->iphDestAddr)
/*
 * If multicast is local, try and get the multihome index by checking
 * network match on source IP address.
 */
                                         || (    tfMhomeNetMatch(
                                                   devPtr,
                                                   ipSrcAddr,
                                                   &packetPtr->pktMhomeIndex )
                                              != 0 ) )
                                    {
/*
 * Multicast address is non local, or we did not find a network match
 * on source IP address, use mhome index returned by tfIgmpMember
 */
                                        packetPtr->pktMhomeIndex = mhomeIndex;
                                    }
                                    tm_ip_copy( tm_ip_dev_addr(
                                                   devPtr,
                                                   packetPtr->pktMhomeIndex ),
                                                ipSpecDestAddr );
                                }
                            }
/*
 * For IGMP we need to keep the original multicast destination address.
 * don't need to be a member to receive IGMP multicasts
 */
                            else
                            {
                                if (ulp == TM_IP_IGMP)
                                {
                                    lIpFlags |= TM_IP_MULTICAST_FLAG |
                                                TM_IP_LOCAL_FLAG;
                                }
                            }
#endif /* TM_IGMP */
#ifdef TM_IP_MCAST_FORWARD
                            if (    tm_context(tvIpMcastForward)
                                 && tm_dev_mcast_forward(devPtr)
                                 && !tm_ip_is_local_mcast_address(iphPtr->
                                                                iphDestAddr) )
                            {
                                lIpFlags |= TM_IP_MCAST_FORWARD_FLAG;
                            }
#endif /* TM_IP_MCAST_FORWARD */
#endif /* TM_SINGLE_INTERFACE_HOME */
                        }
                        else
                        {
/*
 *  6) If all of the tests performed in 5 above failed check if the
 *  IP destination address is a directed broadcast on any interface and
 *  get the matched interface/multihome index pair back (first hybrid
 *  local/forward case). If  we got a matched interface back (Specific
 *  Destination address is the IP address of the interface/multihome index),
 *  packet is for this host. In addition, if interface does not match the
 *  interface the packet came in or, if we get the same interface the
 *  packetPtr->pktFlags flag is TM_LL_UNICAST_FLAG, set the forward flag
 *  if forwarding is enabled.
 */
#ifdef TM_SINGLE_INTERFACE_HOME
                            if (tm_ip_d_broad_match(devPtr, ipSpecDestAddr))
                            {
                                tm_ip_copy( tm_ip_dev_addr(devPtr, 0),
                                            ipSpecDestAddr );
                                lIpFlags |= TM_IP_BROADCAST_FLAG |
                                            TM_IP_LOCAL_FLAG;
                            }
#else /* TM_SINGLE_INTERFACE_HOME */
                            destDevPtr = tm_iface_dbroad_match(ipSpecDestAddr,
                                                   &packetPtr->pktMhomeIndex);
/* destDevPtr != 0 if destination IP address is for this host */
                            if (destDevPtr != TM_DEV_NULL_PTR)
                            {
                                pktShrDataPtr->dataDestDevPtr = destDevPtr;
                                tm_ip_copy(tm_ip_dev_addr(destDevPtr,
                                                  packetPtr->pktMhomeIndex),
                                           ipSpecDestAddr);
                                if (    tm_context(tvIpForward)
                                     && tm_context(tvIpDbcastForward)
                                     && tm_dev_dbroad_forward(devPtr)
                                     && tm_dev_dbroad_forward(destDevPtr)
                                     && (    (destDevPtr != devPtr)
                                          || tm_16bit_one_bit_set(lIpFlags,
                                                       TM_LL_UNICAST_FLAG) ) )
                                {
                                    lIpFlags |= TM_IP_BROADCAST_FLAG |
                                                TM_IP_LOCAL_FLAG     |
                                                TM_IP_FORWARD_FLAG;
                                }
                                else
                                {
                                    lIpFlags |= TM_IP_LOCAL_FLAG |
                                                TM_IP_BROADCAST_FLAG;
                                }
                            }
#endif /* TM_SINGLE_INTERFACE_HOME */
                            else
                            {
/* 7) Else (not a directed broadcast, not a muticast), (forward
 *  only case), if tvIPForward is set and IP forwarding is enabled on the
 *  interface and neither TM_LL_BROADCAST_FLAG nor TM_LL_MULTICAST_FLAG is
 *  set in packetPtr->pktFlags, and IP address is not obsolete Berkeley
 *  limited and IP address is not class E and IP address not loopback then
 *  set lIpFlags to TM_IP_UNICAST_FLAG|TM_IP_FORWARD_FLAG, otherwise free the
 *  packet, and return.
 */
#ifndef TM_SINGLE_INTERFACE_HOME
                                if (    tm_context(tvIpForward)
                                     && tm_dev_forward(devPtr)
                                     && tm_16bit_bits_not_set( lIpFlags,
                                                       TM_LL_BROADCAST_FLAG
                                                     | TM_LL_MULTICAST_FLAG )
                                     && tm_ip_not_zero(ipSpecDestAddr)
                                     && !tm_ip_is_class_e(ipSpecDestAddr)

#ifdef TM_USE_AUTO_IP
/* Do not forward packets whose destination is local IP v4 */
                                     && !tm_ip_is_local(ipSpecDestAddr)
#endif /* TM_USE_AUTO_IP */
                                     && !tm_ip_is_loop_back(ipSpecDestAddr) )
                                {
                                    lIpFlags |= TM_IP_FORWARD_FLAG|
                                                TM_IP_UNICAST_FLAG;
                                }
                                else
#endif /* TM_SINGLE_INTERFACE_HOME */
                                {
#ifdef TM_SNMP_MIB
/*
 * Problem with IP Header Destination IP address, or entity is not
 * an IP router and destination is not a local address
 */
                                    tm_context(tvIpData).ipInAddrErrors++;
#endif /* TM_SNMP_MIB */
/* cannot forward, free the packet */
                                    goto ipIncomingExit;
                                }
                            }
                        }
                    }
                }
/*
 * 8) If TM_IP_FORWARD_FLAG is set, forward the packet
 *   (tfIpForwardPacket ()), after having duplicated the packet if
 *   TM_IP_LOCAL_FLAG is also set.
 */
/* Update pktFlags with local flags variable value */
                packetPtr->pktFlags = lIpFlags;
#ifndef TM_SINGLE_INTERFACE_HOME
                fwdPacketPtr = packetPtr;
#ifdef TM_IP_MCAST_FORWARD
                if (tm_16bit_one_bit_set(lIpFlags,
                                         TM_IP_FORWARD_FLAG |
                                         TM_IP_MCAST_FORWARD_FLAG))
#else /* !TM_IP_MCAST_FORWARD */
                if (tm_16bit_one_bit_set(lIpFlags, TM_IP_FORWARD_FLAG))
#endif /* TM_IP_MCAST_FORWARD */
                {
/*
 * Packet is to be forwarded. Check that the source IP address is valid for
 * forwarding (cannot forward packets whose source IP address is 0, or
 * network part 0 for any network prefix on the incoming device).
 * If source address is not valid, do not forward.
 */
                    if (   tm_ip_zero(ipSrcAddr)

#ifdef TM_USE_AUTO_IP
/* Do not forward packets whose source address is local IP v4 */
                        || tm_ip_is_local(ipSrcAddr)
#endif /* TM_USE_AUTO_IP */
                        || (tfMhomeZeroNet(devPtr, ipSrcAddr, &mhomeIndex)
                                                          == TM_ENOERROR) )
                    {
#ifdef TM_SNMP_MIB
                        if ( tm_16bit_bits_not_set( lIpFlags,
                                                    TM_IP_LOCAL_FLAG) )
                        {
/* Problem in IP header */
                            tm_context(tvIpData).ipInHdrErrors++;
                        }
#endif /* TM_SNMP_MIB */
/* So that we know that the IP packet is not being forwarded */
                        lIpFlags &= ~(TM_IP_FORWARD_FLAG |
                                      TM_IP_MCAST_FORWARD_FLAG);
/* cannot forward */
                        goto checkLocal;
                    }
                    if (tm_16bit_one_bit_set(lIpFlags, TM_IP_LOCAL_FLAG))
                    {
/*
 * REVNOTE: If packet is UDP, we probably should copy the packet instead
 * of duplicating it, since local UDP will alter the IP header for Checksum
 * computation.
 */
                        fwdPacketPtr = tfDuplicatePacket(packetPtr);
                        if (fwdPacketPtr == TM_PACKET_NULL_PTR)
                        {
/* So that we know that the IP packet is not being forwarded */
                            lIpFlags &= ~(TM_IP_FORWARD_FLAG |
                                          TM_IP_MCAST_FORWARD_FLAG);
/* cannot forward, check if it is a packet for this host */
                            goto processLocal;
                        }
                    }
#ifdef TM_SNMP_MIB
/* Number of forward attempts */
                    tm_context(tvIpData).ipForwDatagrams++;
#endif /* TM_SNMP_MIB */
#ifdef TM_IP_MCAST_FORWARD
                    if (tm_16bit_one_bit_set(lIpFlags, TM_IP_FORWARD_FLAG))
                    {
                        tfIpForwardPacket(fwdPacketPtr, optFlag,
                                          sRouteIpAddrPtr, rRouteIpAddrPtr);
                    }
                    else
                    {
                        tfIpMcastForwardPacket(fwdPacketPtr, optFlag,
                                            sRouteIpAddrPtr, rRouteIpAddrPtr);
                    }
#else /* !TM_IP_MCAST_FORWARD */
                    tfIpForwardPacket(fwdPacketPtr, optFlag, sRouteIpAddrPtr,
                                      rRouteIpAddrPtr);
#endif /* TM_IP_MCAST_FORWARD */
                }
checkLocal:
#endif /* !TM_SINGLE_INTERFACE_HOME */
/* 9) If TM_IP_LOCAL_FLAG is set process the packet locally.
 *  (We get here for all cases where we need to process the
 *   packet locally (3 cases of 5 + check in 6.) )
 *   Re-assemble the packet if necessary. If packet was
 *   fragmented then call tfIpReassemblePacket(ttPacket * packetPtr). If
 *   tfIpReassemblePacket() returns null then we return otherwise we get a
 *   pointer to the first ttPacket in the re-assembled chain.
 *   pass the packet up to the ULP calling either UDP, TCP or
 *   ICMP with pktLinkDataPtr still pointing to the IP header. For example
 *   for UDP it would be tfUdpIncomingPacket(packetPtr),
 *   packetPtr->pktChainDataLength is the length of the IP packet,
 *   packetPtr->pktSpecDestIPAddress contains the specific IP Destination
 *   Address, packetPtr->pktSrcIpAddress contains the source IP address, and
 *   pktFlags indicates whether the destination IP address is Broadcast,
 *   Unicast or multicast.
 */
                if ( tm_16bit_one_bit_set(lIpFlags, TM_IP_LOCAL_FLAG) )
                {
processLocal:
/* Update pktFlags with local variable IpFlags value */
                    packetPtr->pktFlags = lIpFlags;
/* IP Fragmentation flags */
                    if ( tm_16bit_one_bit_set(iphPtr->iphFlagsFragOff,
                                         TM_IP_MORE_FRAG|TM_IP_FRAG_OFFSET) )
                    {
#ifdef TM_SNMP_MIB
/* The number of IP fragments received which needed to be reassembled */
                        tm_context(tvIpData).ipReasmReqds++;
#endif /* TM_SNMP_MIB */
#ifdef TM_IP_FRAGMENT
                        packetPtr = tfIpReassemblePacket(packetPtr);
                        if (packetPtr == TM_PACKET_NULL_PTR)
                        {
/* packet queued in reassembly queue. Just return. Do not free. */
                            needFreePacket = TM_8BIT_ZERO;
                            goto ipIncomingExit;
                        }
/* Reassembled packet. Update shared data pointer */
                        pktShrDataPtr = packetPtr->pktSharedDataPtr;
#ifdef TM_SNMP_MIB
/* Number of IP datagrams successfully re-assembled. */
                        tm_context(tvIpData).ipReasmOKs++;
#endif /* TM_SNMP_MIB */

#else /* !TM_IP_FRAGMENT */

/* IP fragmenation and reassembly not turned on. Discard the fragment */
                        needFreePacket = TM_8BIT_YES;
#ifdef TM_SNMP_MIB
/*
 * Number of failures detected by the IP re-assembly algorithm (for
 * whatever reason: timed out, errors, etc).
 */
                        tm_context(tvIpData).ipReasmFails++;
#endif /* TM_SNMP_MIB */
                        goto ipIncomingExit;

#endif /* TM_IP_FRAGMENT */
                    }
/* Did not initialize before, since those 2 fields are altered by
 * tfIpReassemblePacket()
 */
                    tm_ip_copy(ipSpecDestAddr,
                               pktShrDataPtr->dataSpecDestIpAddress);
                    tm_ip_copy(ipSrcAddr,
                               pktShrDataPtr->dataSrcIpAddress);

#ifdef TM_USE_IPSEC
                    if (
/* 
 * For ICMP, we don't do incoming policy check if 
 * TM_IPSEC_INCOMING_ICMP_BYPASS_CHECKING is defined 
 */
#ifndef TM_IPSEC_INCOMING_ICMP_BYPASS_CHECKING
                        ulp == TM_IP_ICMP ||
#endif /* !TM_IPSEC_INCOMING_ICMP_BYPASS_CHECKING */
                        ulp == TM_IP_TCP ||
                        ulp == TM_IP_UDP && isIkePacket !=(tt8Bit)1 )
                    {
/* already passed the IPsec processing, need to verify IPsec policy */
                        if(((ttIpsecEntryPtr)(tm_context(tvIpsecPtr)))->
                            ipsecIncomingPolicyCheckFuncPtr
                            (packetPtr) != TM_ENOERROR)
                        {
#ifdef TM_ERROR_CHECKING
                            tfKernelWarning("tfIpIncomingPolicyCheck", 
                                 "Incoming IPSEC policy check failed");
#endif
                            needFreePacket = TM_8BIT_YES;
                            goto ipIncomingExit;
                        }
                    }
#endif /*TM_USE_IPSEC*/

                    if (ulp == TM_IP_TCP)
                    {
                        tfTcpIncomingPacket(packetPtr);
                    }
                    else
                    {
                        if (ulp == TM_IP_UDP)
                        {
                            tfUdpIncomingPacket(packetPtr);
                        }
                        else
                        {
                            if (ulp == TM_IP_ICMP)
                            {
                                tfIcmpIncomingPacket(packetPtr);
                            }
                            else
                            {
#ifdef TM_IGMP
                                if (ulp == TM_IP_IGMP)
                                {
                                    tfIgmpIncomingPacket(packetPtr);
                                }
                                else
#endif /* TM_IGMP */
                                {
/* IP-in-IP encapsulation and Minimal IP encapsulation. */
                                    if ( ( (ulp == TM_IP_IP_ENCAP) ||
                                           (ulp == TM_IP_MIN_ENCAP))  &&
                                         (tm_context(tvIpDecapFuncPtr) !=
                                                      (ttIpHandlerFuncPtr) 0) )
                                    {
                                        (*(tm_context(tvIpDecapFuncPtr)))
                                            (packetPtr, ulp);
                                    }
                                    else
                                    {


#ifdef TM_USE_IPSEC
                                        if(ulp == TM_IP_AH || ulp == TM_IP_ESP)
                                        {
                                            int errorCode;
                                            errorCode =
                                                ((ttIpsecEntryPtr)
                                                 (tm_context(tvIpsecPtr)))
                                                ->ipsecIncomingFuncPtr
                                                (packetPtr, ulp);
                                            if(errorCode != TM_ENOERROR)
                                            {
/* already freed */
                                                needFreePacket = TM_8BIT_ZERO;
                                                goto ipIncomingExit;
                                            }

                                        }

                                        else
                                        {
#endif /* TM_USE_IPSEC */

#ifdef TM_USE_RAW_SOCKET
                                            tfRawIncomingPacket(packetPtr);
#else /* !TM_USER_RAW_SOCKET */
/* packet has not been sent up */
                                            lIpFlags &= ~TM_IP_LOCAL_FLAG;
#endif /* TM_USE_RAW_SOCKET */

#ifdef TM_USE_IPSEC
                                        }
#endif /* TM_USE_IPSEC */

                                    }
                                }
                            }
                        }
                    }
#ifdef TM_SNMP_MIB
                    if (tm_16bit_one_bit_set(lIpFlags, TM_IP_LOCAL_FLAG))
                    {
/* Input datagrams successfully delivered to upper layer protocols */
                        tm_context(tvIpData).ipInDelivers++;
                    }
                    else
                    {
/* Input datagrams discarded because of an unknown or unsupported protocol */
                        tm_context(tvIpData).ipInUnknownProtos++;
                    }
#endif /* TM_SNMP_MIB */
                }
/* packet has been forwarded or sent up */
#ifdef TM_SINGLE_INTERFACE_HOME
                if (tm_16bit_one_bit_set(lIpFlags, TM_IP_LOCAL_FLAG))
#else /* !TM_SINGLE_INTERFACE_HOME */
                if (tm_16bit_one_bit_set(lIpFlags,
                                           TM_IP_FORWARD_FLAG
                                         | TM_IP_MCAST_FORWARD_FLAG
                                         | TM_IP_LOCAL_FLAG))
#endif /* TM_SINGLE_INTERFACE_HOME */
                {
/* Do not free the packet */
                    needFreePacket = TM_8BIT_ZERO;
                }
/* otherwise free the packet */
            }
#if ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING)) )
#ifdef TM_ERROR_CHECKING
            else
            {
#ifdef TM_SNMP_MIB
/* Problem in IP header */
                tm_context(tvIpData).ipInHdrErrors++;
#endif /* TM_SNMP_MIB */
                tfKernelWarning("tfIpIncomingPacket", "Truncated packet");
            }
#endif /* TM_ERROR_CHECKING */
#endif  /* ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING))  */
        }
#if ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING)) )
        else
        {
#ifdef TM_SNMP_MIB
/* Problem in IP header */
            tm_context(tvIpData).ipInHdrErrors++;
#endif /* TM_SNMP_MIB */
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfIpIncomingPacket", "Invalid source address");
#endif /* TM_ERROR_CHECKING */
        }
#endif  /* ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING))  */
    }
#if ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING)) )
    else
    {
#ifdef TM_SNMP_MIB
/* Problem in IP header */
        tm_context(tvIpData).ipInHdrErrors++;
#endif /* TM_SNMP_MIB */
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfIpIncomingPacket", "Bad IP header");
#endif /* TM_ERROR_CHECKING */
    }
#endif  /* ( (defined(TM_SNMP_MIB) || defined(TM_ERROR_CHECKING))  */
ipIncomingExit:
    if (needFreePacket != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    return;
#undef lOptSR
#undef lIpFlags
}

/*
 * tfIpForwardPacket() Function Description
 * 1) If routing option, get the destination Ip address (destIpAddress)
 *  from the routing option, otherwise the destination Ip address
 *  (destIpAddress) is the destination Ip address from the Ip header.
 * 2) We first lookup a forward routing cache entry (that contains an IP
 *  destination address and a routing table pointer). If the cache is
 *  empty, or the routing pointer is no longer valid (route not up) or if
 *  the destination address (destIpAddress) does not match the one in the
 *  cache entry (in the later 2 cases we release ownership of the routing
 *  entry), we try and fill in the routing cache by looking up the IP
 *  destination address (destIpAddress) in the routing table. If we fail to
 *  find a match, we send an ICMP destination unreachable for host message
 *  back to the source. (Note that it makes sense to cache the last
 *  forward routing entry since it is very likely that successive
 *  packets will be for the same destination.)
 * 3) We then process the routing IP options if any: we send an ICMP bad
 *  source error if we have strict source route and the next gateway is not
 *  directly accessible; we update the source route/record route fields in
 *  the IP header.
 * 4) Chek that forwarding is enabled on outbound interface and
 *  that we are not forwarding on the same interface the device came from,
 *  unless the outbound device is LAN (to allow forwarding on multiple
 *  subnets LAN networks (multihoming)).
 * 5) Check that IP TTL is bigger than its minimum value, in wich case
 *  we decrement the TTL, otherwise we send an ICMP time expired
 *  message back to the sender.
 * 6) If we updated any options, compute the IP checksum
 *  otherwise update the IP checksum (because of the TTL change).
 * 7) Duplicate the fist ttpacket/ttSharedData (for ICMP error
 *  messages)
 * 8) We call tfIpSendPacket, passing the packetPtr and pointer to the
 *  forward cache. pktFlags contains the IP flags
 *  as initialized in ipIncomingPacket, pktRtePtr contains the pointer
 *  to the route, pktIpHdrLen contains the IP header length.
 * 9) We check for errors and send ICMP error message back to
 *  the source if there was an error, otherwise we just free the duplicated
 *  ttPacket.
 * Parameter       Description
 * packetPtr         A pointer to a packet (ttPacket*) (with
 *                   packetPtr->pktLinkDataPtr pointing to the IP header in
 *                   ttSharedData
 *                   packetPtr->pktChainDataLength containing the IP packet
 *                   length and packetPtr->pktDeviceEntryPtr pointing to
 *                   the incoming device entry)
 * optFlag           Indicates whether there are route/record route options
 * sRouteIpAddrPtr   Pointer to the Ip address of the gateway we need
 *                   to send the source route packet to if there is route
 *                   option
 * rRouteIpAddrPtr   Pointer to the entry in the option where we need to
 *                   store the Ip address of the exiting interface
 *
 * Returns
 * Value   Meaning
 * NONE
 */
#ifndef TM_SINGLE_INTERFACE_HOME
static void tfIpForwardPacket( ttPacketPtr     packetPtr,
                               tt8Bit          optFlag,
                               ttIpAddressPtr  sRouteIpAddrPtr,
                               ttIpAddressPtr  rRouteIpAddrPtr )
{
    ttIpAddress             ipAddr;
    ttIpHeaderPtr           iphPtr;
    ttRteEntryPtr           rtePtr;
    ttDeviceEntryPtr        outDevPtr;
    ttPacketPtr             icmpPacketPtr;
    ttUserIpForwCBFuncPtr   ipForwCBFuncPtr;
    int                     status;
    tt8Bit                  icmpType;
    tt8Bit                  icmpCode;
    tt8Bit                  mhomeIndex;
    tt8Bit                  needUnlock;

/* Point to IP header */
    iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
    outDevPtr = (ttDeviceEntryPtr)0;
    needUnlock = TM_8BIT_YES;
    icmpType = TM_ENOERROR; /* to avoid compiler warning */
    icmpCode = TM_ENOERROR; /* to avoid compiler warning */
/*
 * If routing option, get the destination Ip address (ipAddr)
 * from the routing option, otherwise the destination Ip address
 * (destIpAddress) is the destination Ip address from the Ip header.
 */
    if ( tm_8bit_one_bit_set(optFlag, TM_OPT_SSR_FLAG|TM_OPT_LSR_FLAG) )
    {
        tm_ip_ptr_u_copy(sRouteIpAddrPtr, ipAddr);
    }
    else
    {
        tm_ip_copy(iphPtr->iphDestAddr, ipAddr);
    }
/*
 * Lookup the forward routing cache entry (that contains an IP destination
 * and a routing table pointer). Check if the the cache is empty, or the
 * routing pointer is no longer valid, or if the destination address
 * (ipAddr) does not match the one in the cache entry.
 */
    tm_lock_wait(&tm_context(tvRtIpForwCacheLock));
    rtePtr = tm_context(tvRtIpForwCache).rtcRtePtr;
    if (    (rtePtr == TM_RTE_NULL_PTR)
         || tm_16bit_bits_not_set(rtePtr->rteFlags2, TM_RTE2_UP)
         || (!tm_ip_match(tm_context(tvRtIpForwCache).rtcDestIpAddr, ipAddr)) )
    {
/* Get and cache the routing entry corresponding to ipAddr in rtcPtr */
        status = tfIpCacheRte(&tm_context(tvRtIpForwCache), ipAddr);
        if (status == TM_ENOERROR)
        {
/* Valid routing entry */
            rtePtr = tm_context(tvRtIpForwCache).rtcRtePtr;
        }
        else
        {
/*
 * If we fail to find a match (status != TM_ENOEROR), and the user
 * did not register a user IP forward call back function, we send
 * an ICMP destination unreachable for host message back to the source.
 * If the user registered an IP forward call back function, we call
 * the user IP forward call back function to let the user
 * know that an attempt to reach a given destination address has failed.
 * If the user wants to fix the problem (by starting an on-demand
 * configuration on another interface), then he returns TM_ENOERROR, and
 * we silently drop the packet.
 * If the user wants us to proceed and let the source of the packet know
 * that the packet could not be forwarded, he returns an error, and
 * we send an ICMP destination unreachable for host message back to
 * the source.
 */
            if (tm_context(tvIpForwCBFuncPtr) != (ttUserIpForwCBFuncPtr)0)
            {
                ipForwCBFuncPtr = tm_context(tvIpForwCBFuncPtr);
/* Unlock the route IP forward cache before calling the user */
                tm_call_unlock(&tm_context(tvRtIpForwCacheLock));
                needUnlock = TM_8BIT_ZERO;
                status = (*ipForwCBFuncPtr)(iphPtr->iphSrcAddr, ipAddr);
                if (status == TM_ENOERROR)
                {
/* Drop the packet. No ICMP error message */
                    goto forwNoRoute;
                }
            }
            icmpType = TM_ICMP_TYPE_UNREACH;
            icmpCode = TM_ICMP_CODE_HOST;
            goto forwExit; /* ICMP error and return */
        }
    }

    status = TM_ICMP_ERROR;
    if (optFlag != TM_8BIT_ZERO)
    {
/* Process the routing IP options */
        if (    tm_8bit_one_bit_set(optFlag, TM_OPT_SSR_FLAG)
             && tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_INDIRECT) )
        {
/*
 * We send an ICMP bad source error if we have strict source route and the
 * next gateway is not directly accessible.
 */
            icmpType = TM_ICMP_TYPE_UNREACH;
            icmpType = TM_ICMP_CODE_SRC;
            goto forwExit; /* ICMP error and return */
        }
/* We update the record route/source route fields. */
        tm_ip_copy(tm_ip_rte_dev_addr(rtePtr), ipAddr);
        if ( tm_8bit_one_bit_set(optFlag, TM_OPT_SSR_FLAG|TM_OPT_LSR_FLAG) )
        {
            tm_ip_u_ptr_copy(ipAddr, sRouteIpAddrPtr);
        }
        if ( tm_8bit_one_bit_set(optFlag, TM_OPT_RR_FLAG) )
        {
            tm_ip_u_ptr_copy(ipAddr, rRouteIpAddrPtr);
        }
    }
/*
 * We then check that forwarding is permitted on the outgoing
 * interface.
 */
    outDevPtr = rtePtr->rteDevPtr;
    mhomeIndex = rtePtr->rteMhomeIndex;
#ifdef TM_ERROR_CHECKING
    if (outDevPtr == TM_DEV_NULL_PTR)
    {
        tfKernelError("tfIpForwardPacket",
                      "Null device pointer in routing entry");
        tm_thread_stop;
    }
#endif /* TM_ERROR_CHECKING */
/*
 * If forwarding is enabled on outbound interface and
 * if we are not forwarding on the same interface the device came from,
 * unless the outbound device is LAN (to allow forwarding on multiple subnets
 * LAN networks (multihoming)).
 */
    if (    tm_dev_forward(outDevPtr)
         && (    (outDevPtr != packetPtr->pktDeviceEntryPtr)
              || tm_ll_is_lan(outDevPtr) ) )
    {
/* Check that TTL > its minimum value */
        if (iphPtr->iphTtl > TM_IP_MIN_FORW_TTL)
        {
            iphPtr->iphTtl--; /* decrement the TTL */
/*
 * Checksum: If we updated any options, compute the IP checksum
 *  otherwise update the IP checksum (because of the TTL change).
 */
            if (optFlag)
            {
/* Zero before we recompute our checksum */
                iphPtr->iphChecksum = (tt16Bit)0;
                iphPtr->iphChecksum = tfPacketChecksum(packetPtr,
                                        (ttPktLen)
                                        (tm_byte_count(
                                        packetPtr->pktIpHdrLen)));

            }
            else
            {
                iphPtr->iphChecksum = tfIpUpdateChecksum(iphPtr->iphChecksum,
                                              (tt32Bit)tm_const_htons(0x100));
            }
/*
 *  Duplicate the fist ttpacket/ttSharedData (for ICMP error
 *  messages)
 */
            icmpPacketPtr = tfDuplicateSharedBuffer(packetPtr);
/*
 * REVNOTE:for next release: check if we need to send a redirect here
 * (Note that RFC1122 warns against sending redirect with multi-homing
 */
/*
 * We call tfIpSendPacket(packetPtr, &tvRtIpForwCacheLock). pktFlags
 * contains the IP flags as initialized in ipIncomingPacket, pktRtePtr
 * contains the pointer to the route, pktIpHdrLen contains the IP header
 * length.
 */
            packetPtr->pktDeviceEntryPtr = outDevPtr;
            packetPtr->pktMhomeIndex = mhomeIndex;
            packetPtr->pktSharedDataPtr->dataRtePtr = rtePtr;
            packetPtr->pktFlags |= TM_IP_RTE_FLAG|TM_OUTPUT_DEVICE_FLAG;
            status = tfIpSendPacket(packetPtr,
                                    &tm_context(tvRtIpForwCacheLock));
/* Cache unlocked in tfIpSendPacket */
            needUnlock = TM_8BIT_ZERO;
            if (icmpPacketPtr == TM_PACKET_NULL_PTR)
            {
                status = TM_ENOERROR;
                goto forwExit; /* just return */
            }
/*
 * We check for errors and send ICMP error message back to
 * the source if there was an error, otherwise we just free the duplicated
 * ttPacket.
 */
            packetPtr = icmpPacketPtr;
            switch (status)
            {
                case 0:
                    status = TM_ENOERROR;
                    tfFreeSharedBuffer(packetPtr, TM_SOCKET_UNLOCKED);
                    break;
                case TM_EMSGSIZE:
                    icmpType = TM_ICMP_TYPE_UNREACH;
                    icmpCode = TM_ICMP_CODE_FRAG;
                    break;
                case TM_ENOBUFS:
                case TM_ENOMEM:
                    icmpType = TM_ICMP_TYPE_SRC_QNCH;
                    icmpCode = 0;
                    break;
                default:
                    icmpType = TM_ICMP_TYPE_UNREACH;
                    icmpCode = TM_ICMP_CODE_HOST;
                    break;
            }
        }
        else
        {
/* If TTL > 1 we send an ICMP time expired message back to the sender. */
            icmpType = TM_ICMP_TYPE_TIME_XCEED;
            icmpCode = TM_ICMP_CODE_XCEED_TRANS;
        }
    }
    else
    {
/*
 * Route not allowed on outgoing interface, or packet is being forwarded
 * back on the same interface for a point to point connection. Do not
 * send an ICMP error message, and free the packet.
 */
forwNoRoute:
#ifdef TM_SNMP_MIB
        tm_context(tvIpData).ipOutNoRoutes++;
#endif /* TM_SNMP_MIB */
        status = TM_ENOERROR;
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
forwExit:
    if (needUnlock != TM_8BIT_ZERO)
    {
        tm_unlock(&tm_context(tvRtIpForwCacheLock));
    }
    if (status != TM_ENOERROR)
    {
        tfIcmpErrPacket(packetPtr,
                        icmpType,
                        icmpCode,
                        (tt8Bit)TM_8BIT_ZERO,
                        outDevPtr,
/*
 * REVNOTE: when we do send ICMP redirect, make this a variable
 * initialized to TM_IP_ZERO, that can be set for ICMP redirect
 */
                        TM_IP_ZERO);
    }
    return;
}
#endif /* TM_SINGLE_INTERFACE_HOME */


#ifdef TM_BORLAND_ASM_OCS
#include "trcsx86b.c"
#else /* TM_BORLAND_ASM_OCS */
#if (defined(TM_DDIPPC_ASM_OCS) || defined(TM_GHSPPC_ASM_OCS))
#include "trcsppcd.c"
#else /* TM_DDIPPC_ASM_OCS || TM_GHSPPC_ASM_OCS */
#ifdef TM_SDS68K_ASM_OCS
#include "trcsc32s.c"
#else /* TM_SDS68K_ASM_OCS */
#ifdef TM_GHSARM7_ASM_OCS
#include "trcsarmg.c"
#else /* TM_GHSARM7_ASM_OCS */
#ifdef TM_USER_OCS
#include "trcsuser.c"
#else /* TM_USER_OCS */
/*
 * tfPacketChecksum() Function Description
 * This function performs checksum on (IP, ICMP, IGMP, UDP and TCP)
 * packets. Note that we cannot assume that data is contiguous. We follow
 * the chain of ttPacket (using the pktNextPtr), and compute the checksum
 * on each contiguous data area. We try and unroll the loop as much as we can.
 * This version handles odd byte lengths in inner links, and odd linkDataPtr.
 *
 * Parameter       Description
 * packetPtr       Pointer to a ttPacket. packetPtr->pktLinkDataPtr
 *                 points to the data to be checksummed.
 * length          Length of data to be checksumed.
 * Returns
 * Value   Meaning
 * 16bit one's complement checksum
 */

tt16Bit tfPacketChecksum (ttPacketPtr packetPtr, ttPktLen totalDataLength)
{
    tt16BitPtr    link16BitDataPtr;
    tt32Bit       sum;
    ttPktLen      linkLength;
#ifdef TM_TMS320_C3_C5
    unsigned int  offset;
    unsigned int  swapNextSum;
    tt32Bit       linkSum;
#else /* !TM_TMS320_C3_C5 */
    union
    {
        tt16Bit  oddWord;
        tt8Bit   oddChar[2];
    } oddByte16Bit;
    tt8Bit        sumByteSwapped;
    sumByteSwapped = TM_8BIT_ZERO;
#endif /* TM_TMS320_C3_C5 */

    sum = TM_UL(0);
    linkLength = (ttPktLen)0;

#ifdef TM_TMS320_C3_C5
    offset      = 0;
    swapNextSum = 0;
#endif /* TM_TMS320_C3_C5 */

/* packetPtr is assumed to be non null */
    do
    {
/* Point to data in this link */
        link16BitDataPtr = (tt16BitPtr)packetPtr->pktLinkDataPtr;
#ifndef TM_TMS320_C3
#ifndef TM_TMS320_C5
/* Loop through scattered data */
        if (linkLength == (ttPktLen)0)
        {
            linkLength = packetPtr->pktLinkDataLength;
        }
        else
        {
/* previous link had odd byte length, store 2nd byte to make a word */
            oddByte16Bit.oddChar[1] = *((tt8BitPtr)link16BitDataPtr);
/* add to sum */
            sum = sum + oddByte16Bit.oddWord;
/* Update pointer, and length. Pointer now is on odd byte boundary */
            link16BitDataPtr = (tt16BitPtr)((tt8BitPtr)link16BitDataPtr + 1);
            linkLength = packetPtr->pktLinkDataLength - 1;
            totalDataLength--;
        }
        if (linkLength > totalDataLength)
        {
/* Do not span more than asked */
            linkLength = totalDataLength;
        }
/* left over data to be checksumed after this link */
        totalDataLength -= linkLength;
/* Move pointer to even byte boundary */
        if ( (tm_is_odd((tt32Bit)link16BitDataPtr)) && (linkLength != 0) )
        {
/* save odd byte for later addition */
            oddByte16Bit.oddChar[0] = *((tt8BitPtr)link16BitDataPtr);
/* Update pointer, and length. Pointer now is on even byte boundary */
            link16BitDataPtr =
                               (tt16BitPtr)((tt8BitPtr)link16BitDataPtr + 1);
            linkLength--;
/* Byte swap the sum, to collect odd bytes with odd bytes */
            tm_byte_swap_sum(sum);
            sumByteSwapped = TM_8BIT_YES;
        }
        while (linkLength >= 32)
        {
/*  Unroll 16 words in one loop pass */
            sum += link16BitDataPtr[0]; sum += link16BitDataPtr[1];
            sum += link16BitDataPtr[2]; sum += link16BitDataPtr[3];
            sum += link16BitDataPtr[4]; sum += link16BitDataPtr[5];
            sum += link16BitDataPtr[6]; sum += link16BitDataPtr[7];
            sum += link16BitDataPtr[8]; sum += link16BitDataPtr[9];
            sum += link16BitDataPtr[10]; sum += link16BitDataPtr[11];
            sum += link16BitDataPtr[12]; sum += link16BitDataPtr[13];
            sum += link16BitDataPtr[14]; sum += link16BitDataPtr[15];
            link16BitDataPtr += 16;
            linkLength -= 32;
            if (sum & TM_UL(0x80000000))
/* If high order bit set. Fold 32 bit sum into 16 bit */
            {
                tm_fold_sum(sum);
            }
        }
        while (linkLength >= 8)
        {
/*  Unroll 4 words in one loop pass */
            sum += link16BitDataPtr[0]; sum += link16BitDataPtr[1];
            sum += link16BitDataPtr[2]; sum += link16BitDataPtr[3];
            link16BitDataPtr += 4;
            linkLength -= 8;
        }
        while (linkLength > 1)
        {
/* 1 word at a time */
            sum += *link16BitDataPtr++;
            linkLength -= 2;
        }
        if (sumByteSwapped != TM_8BIT_ZERO)
        {
/*
 * We want to add the saved even byte, so byte swap the sum to start
 * collecting the even bytes.
 */
            tm_byte_swap_sum(sum);
/* toggle byte swapping */
            sumByteSwapped = TM_8BIT_ZERO;
            if (linkLength != 0)
/* extra byte at the end. We can pair it with our saved even byte */
            {
                oddByte16Bit.oddChar[1] = *((tt8BitPtr)link16BitDataPtr);
/* add to sum */
                sum = sum + oddByte16Bit.oddWord;
                linkLength = 0;
            }
            else
            {
/* remember that we have our even byte stored in oddChar[0] */
                linkLength = 1;
            }
        }
        else
        {
            if (linkLength != 0)
            {
/* Odd byte length. Save the character to add it later on */
                oddByte16Bit.oddChar[0] = *((tt8BitPtr)link16BitDataPtr);
            }
        }
#endif /* !TM_TMS320_C5 */
#endif /* !TM_TMS320_C3 */

#ifdef TM_TMS320_C3_C5
        if (linkLength == (ttPktLen)0)
        {
            linkLength = packetPtr->pktLinkDataLength;
        }
        if (linkLength > totalDataLength)
        {
/* Do not span more than asked */
            linkLength = totalDataLength;
        }
/* left over data to be checksumed after this link */
        totalDataLength -= linkLength;

        linkSum = 0;

        offset += linkLength;

#ifdef TM_TMS320_C5        
        while (linkLength >= 2)
        {
            linkSum += *link16BitDataPtr & 0xffff;
            link16BitDataPtr++;
            linkLength -= 2;
        }

        if (linkLength == 1)
        {
            linkSum += *link16BitDataPtr & 0xff00;
            linkLength -= 1;
        }

#endif /* TM_TMS320_C5 */


#ifdef TM_TMS320_C3
        while (linkLength >= 4)
        {
            linkSum += (*link16BitDataPtr >> 16) & 0xffff;
            linkSum += *link16BitDataPtr & 0xffff;
            link16BitDataPtr++;
            linkLength -= 4;
        }

        switch (linkLength)
        {
            case 1:
                linkSum += (*link16BitDataPtr >> 16) & 0xff00;
                linkLength -= 1;
                break;
                
            case 2:
                linkSum += (*link16BitDataPtr >> 16) & 0xffff;
                linkLength -= 2;
                break;

            case 3:
                linkSum += (*link16BitDataPtr >> 16) & 0xffff;
                linkSum += *link16BitDataPtr & 0xff00;
                linkLength -= 3;
                break;
        }
#endif /* TM_TMS320_C3 */

/* Common checksum code for C3x & C5x DSP: */
        
/*
 * If the last link that was summed was odd in length, swap the sum for
 * the current link before adding to total, so that the bytes properly
 * line up.
 */
        if (swapNextSum)
        {
            tm_add_carries_sum(linkSum);
            linkSum = ((linkSum << 8) & 0xff00) | ((linkSum >> 8) & 0x00ff);
        }

        sum += linkSum;

        if (offset & 1)
        {
            swapNextSum = 1;
        }
        else
        {
            swapNextSum = 0;
        }
#endif /* TM_TMS320_C3_C5 */

/* check this before computing next packetPtr */
        if (totalDataLength == (ttPktLen)0)
        {
/* break out of the loop. Do not check 0 length after the loop */
            goto outFold;
        }
        packetPtr = packetPtr->pktLinkNextPtr;
    } while (packetPtr != TM_PACKET_NULL_PTR);
#ifdef TM_ERROR_CHECKING
/* double check that all data has been checksumed */
#ifdef TM_LINT
LINT_BOOLEAN_BEGIN
#endif/* TM_LINT */
    if (totalDataLength != (ttPktLen)0)
#ifdef TM_LINT
LINT_BOOLEAN_END
#endif/* TM_LINT */
    {
        tfKernelError("tfPacketChecksum",
                "Data in Packet chain smaller than length to be checksumed");
    }
#endif
outFold:
#ifndef TM_TMS320_C3_C5
    if (linkLength != TM_UL(0))
    {
/*  Add left-over byte */
        oddByte16Bit.oddChar[1] = 0;
        sum = sum + oddByte16Bit.oddWord;
    }
#endif /* TM_TMS320_C3_C5 */
/*  Fold 32-bit sum to 16 bits, adding posssible carries from fold */
    tm_add_carries_sum(sum);
#ifdef TM_TMS320_C3
    return (tt16Bit)(~sum) & 0xffff;
#else /* !TM_TMS320_C3 */
    return (tt16Bit)~sum;
#endif /* TM_TMS320_C3 */
}
#endif /* TM_USER_OCS */
#endif /* TM_GHSARM7_ASM_OCS */
#endif /* TM_SDS68K_ASM_OCS */
#endif /* TM_DDIPPC_ASM_OCS */
#endif /* TM_BORLAND_ASM_OCS */


/*
 * 20 bytes IP header length (most common case)
 */
tt16Bit tfIpHdr5Checksum(tt16BitPtr iphPtr)
{
    tt32Bit sum;

/*  Unroll 10 words  */
#ifdef TM_TMS320_C3
    sum  = (iphPtr[0] >> 16) & 0xffff; sum += iphPtr[0] & 0xffff;
    sum += (iphPtr[1] >> 16) & 0xffff; sum += iphPtr[1] & 0xffff;
    sum += (iphPtr[2] >> 16) & 0xffff; sum += iphPtr[2] & 0xffff;
    sum += (iphPtr[3] >> 16) & 0xffff; sum += iphPtr[3] & 0xffff;
    sum += (iphPtr[4] >> 16) & 0xffff; sum += iphPtr[4] & 0xffff;
#else /* !TM_TMS320_C3 */
/* Should work OK for TMS320/C5000 */
    sum = iphPtr[0]; sum += iphPtr[1]; sum += iphPtr[2];
    sum += iphPtr[3]; sum += iphPtr[4]; sum += iphPtr[5];
    sum += iphPtr[6]; sum += iphPtr[7]; sum += iphPtr[8];
    sum += iphPtr[9];
#endif /* TM_TMS320_C3 */

/*  Fold 32-bit sum to 16 bits, adding posssible carries from fold */
    tm_add_carries_sum(sum);
#ifdef TM_TMS320_C3
    return (tt16Bit)(~sum) & 0xffff;
#else /* !TM_TMS320_C3 */
    return (tt16Bit)~sum;
#endif /* TM_TMS320_C3 */
}

/*
 * tfIpUpdateChecksum() Function Description:
 * tfIpUpdateChecksum updates the IP checksum using the old checksum and
 * the difference between the old field value and new field value (used for
 * example when ttl is decreased). Eqn. 2 from RFC 1624 is used, and
 * we check for a -0 result and change it back to 0 to satisfy the
 * boundary condition mentionned in RFC1624.
 * (For a ttl update, this is more efficient than using Eqn 4 or Eqn 3
 * from RFC1624, since the difference is a constant in a ttl update.)
 * Note that, despite what RFC1141 suggests, no byte swapping is required
 * for little Endian machine (See RFC 1071 Sec. 2 B for details).
 * Yields New checksum after computation.
 * Parameters:
 * ipHptr points to IP header
 * diff:  (tt32Bit)old+(tt32Bit)~new or (tt32Bit)old - (tt32Bit)new
 *
 * Note: diff is between values in network byte order
 *
 * To use Eqn.4 instead, we would need to pass the old and new values
 * instead of the diff and the algorithm would be as follows:
 * Eqn. 4 (RFC1624) HC' = HC - ~m - m':
 *   sum = (tt32Bit)iphPtr->iphChecksum - ((~oldValue)&0xFFFF) - newValue;
 *  Fold 32-bit sum to 16 bits:
 *   sum = (sum & 0xFFFFUL) + ((sum>>16)&0xFFFFUL);
 * End of Eqn. 4 algorithm
 * (There is no need to check for 0xFFFF when we use Eqn.4)
 */
tt16Bit tfIpUpdateChecksum (tt16Bit oldSum, tt32Bit diff)
{
    tt32Bit sum;

    sum = oldSum + diff;
/*  Fold 32-bit sum to 16 bits to add possible carry */
    tm_fold_sum(sum);
/* No possible carry from above addition */
/* Check for erroneous -0 (0xFFFF) result */
    if ((tt16Bit)sum == (tt16Bit)0xFFFF)
    {
        return (tt16Bit)0;
    }
    else
    {
        return (tt16Bit)sum;
    }
}

/*
 * Update chain with a new smaller length 'newLength':
 * Update chain data length with new length. Free all packets
 * at the end of the chain that no longer belong to the chain, but do
 * not free the first link.
 * Update link data length of the last link.
 */
void tfPacketTailTrim (ttPacketPtr packetPtr,
                       ttPktLen    newLength,
                       tt8Bit      socketLockFlag)
{
    ttPacketPtr lastPacketPtr;
#ifdef TM_USE_DRV_SCAT_RECV
    ttPacketPtr endPacketPtr;
#endif /* TM_USE_DRV_SCAT_RECV */

#ifdef TM_ERROR_CHECKING
    if (    (newLength == (ttPktLen)0)
         || (newLength >= packetPtr->pktChainDataLength)
         || (packetPtr == TM_PACKET_NULL_PTR) )
    {
        tfKernelError("tfPacketTailTrim",
                "attempting to trim all data, or trim no data, or no packet");
    }
#else /* !TM_ERROR_CHECKING */
#endif /* TM_ERROR_CHECKING */
/* Update chain data length (new smaller length) */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(packetPtr)
#endif/* TM_LINT */
    packetPtr->pktChainDataLength = newLength;
#ifdef TM_LINT
LINT_NULL_PTR_END(packetPtr)
#endif/* TM_LINT */
    lastPacketPtr = packetPtr;

/* Fetch last link of trimmed packet */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(lastPacketPtr)
#endif/* TM_LINT */
    while ( lastPacketPtr->pktLinkDataLength < newLength )
    {
        newLength -= lastPacketPtr->pktLinkDataLength;
        lastPacketPtr = lastPacketPtr->pktLinkNextPtr;
#ifdef TM_ERROR_CHECKING
        if (lastPacketPtr == TM_PACKET_NULL_PTR)
        {
            tfKernelError("tfPacketTailTrim", "trimming corrupted link");
        }
#endif /* TM_ERROR_CHECKING */
    }
/* Update last link data length */
    lastPacketPtr->pktLinkDataLength = newLength;
/* Free all packets that do not belong to the chain */
    if (lastPacketPtr->pktLinkNextPtr != TM_PACKET_NULL_PTR)
    {
#ifdef TM_USE_DRV_SCAT_RECV
/* Update the pktLinkExtraCount */
        endPacketPtr = lastPacketPtr;
        do
        {
            packetPtr->pktLinkExtraCount--;
            endPacketPtr = lastPacketPtr->pktLinkNextPtr;
        } 
        while (endPacketPtr != (ttPacketPtr)0);
#endif /* TM_USE_DRV_SCAT_RECV */
        tfFreePacket(lastPacketPtr->pktLinkNextPtr, socketLockFlag);
        lastPacketPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
    }
#ifdef TM_LINT
LINT_NULL_PTR_END(lastPacketPtr)
#endif/* TM_LINT */
}

/* Add the length to the last link. Update all lengths. */
void tfPacketTailAdd (ttPacketPtr packetPtr, int addLength)
{
    ttPacketPtr lastPacketPtr;

    packetPtr->pktChainDataLength += (ttPktLen)addLength;
    lastPacketPtr = packetPtr;
/* Fetch last entry */
    while (lastPacketPtr->pktLinkNextPtr != TM_PACKET_NULL_PTR)
    {
        lastPacketPtr = lastPacketPtr->pktLinkNextPtr;
    }
    lastPacketPtr->pktLinkDataLength += (ttPktLen)addLength;
}


/*
 * Trim head pointer by trimLen. Free shared buffers that are trimmed
 * all the way, but keep the first one around, since it contains packet
 * information, and could contain a network header. Update all lengths,
 * and pointer fields.
 */
void tfPacketHeadTrim (ttPacketPtr firstPacketPtr, ttPktLen trimLen)
{
    ttPacketPtr dumpPacketPtr;
    ttPacketPtr nextPacketPtr;

/* update total length */
    firstPacketPtr->pktChainDataLength -= trimLen;
    nextPacketPtr = firstPacketPtr;
    while (trimLen != TM_32BIT_ZERO)
    {
        if (nextPacketPtr->pktLinkDataLength > trimLen)
        {
/*
 * If trim amount is less than size of next. Update next and break out
 * of the loop
 */
            nextPacketPtr->pktLinkDataPtr += tm_packed_byte_count(trimLen);
            nextPacketPtr->pktLinkDataLength -= trimLen;
            break;
        }
        else
        {
/*
 * If trim amount is more than size of next, update trim amount, free
 * next unless it is the first packet, and move to next packet.
 */
            trimLen -= nextPacketPtr->pktLinkDataLength;
            dumpPacketPtr = nextPacketPtr; /* save copy to old */
            nextPacketPtr = nextPacketPtr->pktLinkNextPtr;
            if (dumpPacketPtr != firstPacketPtr)
            {
#ifdef TM_USE_DRV_SCAT_RECV
                firstPacketPtr->pktLinkExtraCount--;
#endif /* TM_USE_DRV_SCAT_RECV */
                tfFreeSharedBuffer(dumpPacketPtr, TM_SOCKET_UNLOCKED);
            }
            if (nextPacketPtr == TM_PACKET_NULL_PTR)
            {
/* If there is no next shared buffer, break */
                break;
            }
        }
    }
    if (nextPacketPtr != firstPacketPtr)
    {
/* Update pointer field */
        firstPacketPtr->pktLinkNextPtr = nextPacketPtr;
    }
}





/*
 * Cache the routing entry corresponding to ipDestAddr in rtcPtr, after
 * having first emptied it, by releasing ownership to any route entry the
 * cache was pointing to.
 */
int tfIpCacheRte (ttRtCacheEntryPtr rtcPtr, ttIpAddress ipDestAddr)
{
    int             status;

    if (rtcPtr->rtcRtePtr != TM_RTE_NULL_PTR)
    {
/*
 * Current route is no longer valid, or cache is to a different
 * destination, release ownership of the corresponding routing entry.
 * (empty cache).
 */
        tfRtUnGet(rtcPtr->rtcRtePtr);
        rtcPtr->rtcRtePtr = TM_RTE_NULL_PTR;
    }
/*
 * Empty cache (rtcRtePtr is null): we try and fill in the routing cache
 * by looking up the IP destination address (destIpAddress) in the routing
 * table.
 */
    tm_ip_copy(ipDestAddr, rtcPtr->rtcDestIpAddr);
    status = tfRtGet(rtcPtr);
#ifdef TM_SNMP_MIB
    if (status != TM_ENOERROR)
    {
/*
 * The number of IP datagrams discarded because no route could
 * be found to transmit them to their destination.  Note that
 * this counter includes any packets counted in ipForwDatagrams
 * which meet this `no-route' criterion.  Note that this
 * includes any datagrams which a host cannot route because all
 * of its default routers are down."
 */
        tm_context(tvIpData).ipOutNoRoutes++;
    }
#endif /* TM_SNMP_MIB */
    return status;
}


/*
 * If IP address is broadcast or multicast, map IP broadcast or IP multicast
 * address to Ethernet broadcast or multicast address.
 * Return value     meaning
 * TM_ETHER_UCAST   Unicast address
 * TM_ETHER_BCAST   Broadcast addrress
 * TM_ETHER_MULTI   Multicast address
 */
int tfIpBroadMcastToLan (ttIpAddress ipAddr, ttDeviceEntryPtr devPtr,
                         tt8Bit mhomeIndex, tt8BitPtr etherPtr)
{
#ifndef TM_TMS320_C3_C5
    tt8BitPtr       tempIpPtr;
#endif /* TM_TMS320_C3_C5 */
    int             retCode;

#ifdef TM_SINGLE_INTERFACE_HOME
    mhomeIndex = mhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
    retCode = TM_ETHER_UCAST;
/* When destination is directed broadcast, initialize broadcast enet address */
    if (    tm_ip_match(ipAddr, TM_IP_LIMITED_BROADCAST)
         || tm_ip_match(ipAddr, tm_ip_dev_dbroad_addr(devPtr, mhomeIndex) ) )
    {
sendBroad:
        retCode = TM_ETHER_BCAST;
        tm_ether_copy(tvEtherBroadcast.enuAddress, etherPtr);
    }
    else
    {
        if (tm_ip_is_multicast(ipAddr))
        {
            if (tm_dev_mcast_enb(devPtr))
            {
#ifdef TM_TMS320_C3_C5

                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[0] = 0x01;
                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[1] = 0x00;
                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[2] = 0x5e;
                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[3] =
                    (tt8Bit)((ipAddr >> 16)&((tt8Bit)0x7F));
                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[4] =
                    (tt8Bit)((ipAddr >>  8)&((tt8Bit)0xFF));
                ((ttEtherHeaderPtr)etherPtr)->ethDstAddr[5] =
                    (tt8Bit)((ipAddr >>  0)&((tt8Bit)0xFF));
                retCode = TM_ETHER_MULTI;

#else /* !TM_TMS320_C3_C5 */

                tempIpPtr = (tt8BitPtr)&ipAddr;
                etherPtr[0] = 0x01;
                etherPtr[1] = 0x00;
                etherPtr[2] = 0x5e;
                etherPtr[3] = (tt8Bit)((tempIpPtr[1])&((tt8Bit)0x7F));
                etherPtr[4] = tempIpPtr[2];
                etherPtr[5] = tempIpPtr[3];
                retCode = TM_ETHER_MULTI;

#endif /* TM_TMS320_C3_C5 */
            }
            else
            {
                goto sendBroad;
            }
        }
    }
    return retCode;
}

#ifdef TM_SINGLE_INTERFACE_HOME

ttDeviceEntryPtr tfIfaceConfig(tt16Bit flag)
{
    ttDeviceEntryPtr devPtr;

    tm_lock_wait(&tm_context(tvDeviceListLock));
    devPtr = tm_context(tvDeviceList);
    if (devPtr != TM_DEV_NULL_PTR)
    {
        if ( tm_8bit_bits_not_set( tm_ip_dev_conf_flag(devPtr, 0),
                                   TM_DEV_IP_CONFIG ) )
        {
/* Device not configured yet */
            if (    (flag != TM_IP_BROADCAST_FLAG)
                 || (tm_16bit_bits_not_set( devPtr->devFlag,
                                            TM_DEV_BOOT_FLAGS)) )
            {
/* Do not allow output, if not (broadcast and booting) */
                devPtr = TM_DEV_NULL_PTR;
            }
        }
    }
    tm_unlock(&tm_context(tvDeviceListLock));
    return devPtr;
}

ttIpAddress tfGetRouterId (void)
{
    ttDeviceEntryPtr    devPtr;
    ttIpAddress         routerId;

    devPtr = tfIfaceConfig(0);
    if (devPtr != TM_DEV_NULL_PTR)
    {
        tm_ip_copy(tm_ip_dev_addr(devPtr, 0), routerId);
    }
    else
    {
        tm_ip_copy(tm_context(tvRouterId), routerId);
    }
    return routerId;
}

#else /* !TM_SINGLE_INTERAFACE_HOME */

/*
 * Function Description
 * Given a source IP address and a device pointer, find in that device entry
 * the ip address match.
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ipAddress       IP address for match
 * ifaceMhomePtr   where to store the multihome index of the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeAddrMatch (ttDeviceEntryPtr   devPtr,
                     ttIpAddress        ipAddress,
                     tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     maxMhomeEntries;
    int     i;

    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    for ( i = 0; i < maxMhomeEntries; i++ )
    {
        if (    tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                     TM_DEV_IP_CONFIG)
             && tm_ip_match(ipAddress, tm_ip_dev_addr(devPtr, i)) )
        {
            *ifaceMhomePtr = (tt8Bit)i;
            errorCode = TM_ENOERROR;
            break; /* out of the loop */
        }
    }
    return errorCode;
}

/*
 * Function Description
 * Given a device pointer, find a valid IP address that does not match ipAddr
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ifaceMhomePtr   where to store the multihome index of the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeNoMatchAddr (ttDeviceEntryPtr   devPtr,
                        ttIpAddress        ipAddr,
                        tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     maxMhomeEntries;
    int     i;

    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    for ( i = 0; i < maxMhomeEntries; i++ )
    {
        if (    tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                     TM_DEV_IP_CONFIG)
             && !tm_ip_match(tm_ip_dev_addr(devPtr, i), ipAddr) )
        {
            *ifaceMhomePtr = (tt8Bit)i;
            errorCode = TM_ENOERROR;
            break; /* out of the loop */
        }
    }
    return errorCode;
}

/*
 * Function Description
 * Given a device pointer, find a configured multi home
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ifaceMhomePtr   where to store the multihome index of the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeAnyConf (ttDeviceEntryPtr   devPtr,
                    ttIpAddress        ipAddr,
                    tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     maxMhomeEntries;
    int     i;

    ipAddr=ipAddr; /* Unused parameter (so the compiler will not complain) */
    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    for ( i = 0; i < maxMhomeEntries; i++ )
    {
        if ( tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                  TM_DEV_IP_CONFIG) )
        {
            *ifaceMhomePtr = (tt8Bit)i;
            errorCode = TM_ENOERROR;
            goto mhomeAnyConfExit; /* return */
        }
    }
    if ( tm_16bit_one_bit_set(devPtr->devFlag, TM_DEV_BOOT_FLAGS) )
    {
        errorCode = TM_ENOERROR;
        *ifaceMhomePtr = (tt8Bit)0;
    }
mhomeAnyConfExit:
    return errorCode;
}

/*
 * Function Description
 * Given an IP address and a device pointer, find in that device entry
 * the network match.
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ipAddress       IP address for network match
 * ifaceMhomePtr   where to store the multihome index of the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeNetMatch (ttDeviceEntryPtr   devPtr,
                     ttIpAddress        ipAddress,
                     tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     is_lan;
    int     maxMhomeEntries;
    int     i;

    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    is_lan = tm_ll_is_lan(devPtr);
    for ( i = 0; i < maxMhomeEntries; i++ )
    {
        if ( tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                  TM_DEV_IP_CONFIG) )
        {
            if (   (   is_lan
                    && tm_ip_not_zero(tm_ip_dev_mask(devPtr, i))
                    && tm_ip_net_match(ipAddress,
                                       tm_ip_dev_addr(devPtr, i),
                                       tm_ip_dev_mask(devPtr, i)) )
                || (   !is_lan
                    && tm_ip_match(ipAddress,
                                    devPtr->devPt2PtPeerIpAddr) ) )
            {
                    *ifaceMhomePtr = (tt8Bit)i;
                    errorCode = TM_ENOERROR;
                    break; /* out of the loop */
            }
        }
    }
    return errorCode;
}

/*
 * Function Description
 * Given an IP address and a device pointer, find if network part
 * of ipAddress is zero.
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ipAddress       IP address for network match
 * ifaceMhomePtr   where to store the multihome index of the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeZeroNet (ttDeviceEntryPtr   devPtr,
                    ttIpAddress        ipAddress,
                    tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     maxMhomeEntries;
    int     i;

    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    for ( i = 0; i < maxMhomeEntries; i++ )
    {
        if (    tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                     TM_DEV_IP_CONFIG)
             && tm_ip_zero( tm_ip_net( ipAddress,
                                       tm_ip_dev_mask(devPtr, i) ) ) )
        {
            *ifaceMhomePtr = (tt8Bit)i;
            errorCode = TM_ENOERROR;
            break; /* out of the loop */
        }
    }
    return errorCode;
}

/*
 * Function Description
 * Given a device, an IP address and a device pointer, find in that device
 * entry a directed broadcast match.
 * Parameter       Description
 * devPtr          Pointer to the Device entry
 * ipAddress       IP address for match
 * ifaceMhomePtr   where to store the multihome index for the match
 * Returns
 * Value   Meaning
 * 0       success
 * non zero        error value
 */
int tfMhomeDBroadMatch (ttDeviceEntryPtr   devPtr,
                        ttIpAddress        ipAddress,
                        tt8BitPtr          ifaceMhomePtr)
{
    int     errorCode;
    int     is_lan;
    int     maxMhomeEntries;
    int     i;

    errorCode = TM_ENOENT;
    maxMhomeEntries = (int) devPtr->devMhomeUsedEntries;
    is_lan = tm_ll_is_lan(devPtr);
    for ( i = 0 ; i < maxMhomeEntries; i++ )
    {
        if (    tm_8bit_one_bit_set( tm_ip_dev_conf_flag(devPtr, i),
                                     TM_DEV_IP_CONFIG )
             && is_lan
             && tm_ip_match( ipAddress,
                             tm_ip_dev_dbroad_addr(devPtr, i) ) )
        {
            *ifaceMhomePtr = (tt8Bit)i;
            errorCode = TM_ENOERROR;
            break; /* out of the loop */
        }
    }
    return errorCode;
}

/*
 * Function Description
 * Given an IP address, matching function find if any device has a matching
 * multihome entry
 * Parameter       Description
 * ipAddress       IP address for function match
 * ifaceMhomePtr   Where to store the matching multi-home index
 * Returns
 * Value                Meaning
 * device pointer       success
 * Null pointer         no match
 */
ttDeviceEntryPtr tfIfaceMatch (ttIpAddress     ipAddress,
                               ttMhomeFunctPtr mhomeMatchFuncPtr,
                               tt8BitPtr       ifaceMhomePtr)
{
    ttDeviceEntryPtr    devPtr;

    tm_lock_wait(&tm_context(tvDeviceListLock));
    devPtr = tm_context(tvDeviceList);
    while (devPtr != TM_DEV_NULL_PTR)
    {
        if ((*mhomeMatchFuncPtr)(devPtr, ipAddress, ifaceMhomePtr)
                                                         == TM_ENOERROR)
        {
            break;
        }
        devPtr = devPtr->devNextDeviceEntry;
    }
    tm_unlock(&tm_context(tvDeviceListLock));
    return devPtr;
}


ttIpAddress tfGetRouterId (void)
{
        ttDeviceEntryPtr    devPtr;
auto    tt8Bit              mHomeIndex;
        ttIpAddress         routerId;

    devPtr = tm_iface_non_zero_addr(&mHomeIndex);
    if (devPtr != TM_DEV_NULL_PTR)
    {
        tm_ip_copy(tm_ip_dev_addr(devPtr, mHomeIndex), routerId);
    }
    else
    {
        tm_ip_copy(tm_context(tvRouterId), routerId);
    }
    return routerId;
}
#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * tfIpDestToPacket Function Description
 * Given a destination IP address, find the outgoing interface/route and
 * fill in the IP header Source and Destination IP addresses, and
 * ttl and tos.
 * 1. We verify that destination IP address is non zero.
 * 2. If destination address is multicast, get the interface corresponding
 *    to the source address if non zero, otherwise get the route
 *    from the socket routing cache/routing table and interface from the
 *    route.
 * 3. For limited broadcast, get the first configured interface.
 * 3. If not multicast or limited broadcast, get the route from the socket
 *    routing cache/routing table, and interface from the route.
 * 5. Use the source address parameter if non null, otherwise use the
 *    IP address from the interface and store in IP header.
 * 6. Initialize IP header TOS with passed parameter,
 *    packet interface/multihome index from values found above,
 *    IP header destination address from passed parameter.
 * Return 0 on success, error value on failure
 * Called by tfIcmpSendPacket(), tfUdpSendPacket(), tfTcpConnect(),
 *           with socket route cache.
 * Called by tfIpSendPacket() with IP route cache.
 * (Note that tfTcpConnect() will reject a broadcast/multicast
 *  address. Done in tfTcpConnect() to not impact UDP/ICMP send)
 */
int tfIpDestToPacket (ttPacketPtr       packetPtr,
                      ttIpAddress       srcIpAddress,
                      ttIpAddress       peerIpAddress,
                      tt8Bit            ipTos,
                      ttRtCacheEntryPtr rtcPtr,
                      ttIpHeaderPtr     iphPtr)
{
     ttSocketEntryPtr  socketEntryPtr;
     ttRteEntryPtr     rtePtr;
     ttDeviceEntryPtr  devPtr;
     int               errorCode;
     tt8Bit            deviceSet;
auto tt8Bit            mhomeIndex;

    mhomeIndex = (tt8Bit)0;
    errorCode = TM_ENOERROR;
    rtePtr = rtcPtr->rtcRtePtr;
    devPtr = packetPtr->pktDeviceEntryPtr;
#ifdef TM_ERROR_CHECKING
    if (   tm_16bit_one_bit_set(packetPtr->pktFlags, TM_OUTPUT_DEVICE_FLAG)
        && (devPtr == (ttDeviceEntryPtr)0) )
    {
        tfKernelError("tfIpDestToPacket", "corrupted output device flag");
    }
#endif /* TM_ERROR_CHECKING */
    if (   (rtePtr == TM_RTE_NULL_PTR)
        || tm_16bit_bits_not_set(rtePtr->rteFlags2, TM_RTE2_UP)
        || (tm_ip_not_match(rtcPtr->rtcDestIpAddr, peerIpAddress)) )
    {
        if (tm_ip_zero(peerIpAddress)) /* Do not allow a zero destination */
        {
            errorCode = TM_EDESTADDRREQ; /* Destination address required */
            goto outIpDestToPacket;
        }
        if ( tm_ip_is_multicast(peerIpAddress) )
        {
            packetPtr->pktFlags |= TM_IP_MULTICAST_FLAG;
            if (tm_16bit_bits_not_set( packetPtr->pktFlags,
                                       TM_OUTPUT_DEVICE_FLAG) )
            {
                socketEntryPtr =
                            packetPtr->pktSharedDataPtr->dataSocketEntryPtr;
                if ( socketEntryPtr != (ttSocketEntryPtr)0 )
/* UDP/ICMP/IGMP only, but we only care about UDP multicasting anyways */
                {
                    devPtr = socketEntryPtr->socMcastDevPtr;
                    mhomeIndex = socketEntryPtr->socMcastMhomeIndex;
                }
                if ( devPtr == (ttDeviceEntryPtr)0 )
/* User did not use the IPO_MULTICAST_IF option */
                {
#ifdef TM_SINGLE_INTERFACE_HOME
/* return single interface, if configured */
                    devPtr = tfIfaceConfig(TM_IP_MULTICAST_FLAG);
                    if (devPtr == TM_DEV_NULL_PTR)
                    {
/* If no device configured, this will return TM_EHOSTUNREACH */
                        goto ipDestRoute;
                    }
                    mhomeIndex = (tt8Bit)0;
#else /* TM_SINGLE_INTERFACE_HOME */
                    if (    (tm_ip_zero(srcIpAddress))
                         || (    (devPtr = tm_iface_addr_match(srcIpAddress,
                                                               &mhomeIndex))
                              == TM_DEV_NULL_PTR ) )
/*
 * If source IP address is zero or there is no device corresponding to
 * source address. Find outgoing interface through routing table.
 */
                    {
                        goto ipDestRoute;
                    }
#endif /* TM_SINGLE_INTERFACE_HOME */
                    if (tm_dev_mcast_route(devPtr))
/*
 * Always use the routing table before sending, if user set
 * TM_DEV_IP_MCAST_ROUTE
 */
                    {
                        goto ipDestRoute;
                    }
                }
                packetPtr->pktFlags |= TM_OUTPUT_DEVICE_FLAG;
                packetPtr->pktDeviceEntryPtr = devPtr;
                packetPtr->pktMhomeIndex = mhomeIndex;
            }
        }
        else
        {
            if tm_ip_match(peerIpAddress, TM_IP_LIMITED_BROADCAST)
            {
                if ( tm_16bit_bits_not_set( packetPtr->pktFlags,
                                            TM_OUTPUT_DEVICE_FLAG) )
                {
/* REVNOTE: add check for OUTPUT_DEVICE_FLAG when we modify bind */
#ifdef TM_SINGLE_INTERFACE_HOME
/* return single interface if it is configured, or booting */
                    devPtr = tm_iface_any_conf(&mhomeIndex);
                    mhomeIndex = (tt8Bit)0;
#else /* TM_SINGLE_INTERFACE_HOME */
                    if (   ( tm_ip_zero(srcIpAddress) )
/* Get device corresponding to source address */
                        || ( (devPtr = tm_iface_addr_match(srcIpAddress,
                                                          &mhomeIndex))
                             == TM_DEV_NULL_PTR ) )
/*
 * If source IP address is zero or there is no device corresponding to
 * source address
 */
/*  Use first configured interface. */
                    {
                        devPtr = tm_iface_any_conf(&mhomeIndex);
                    }
#endif /* TM_SINGLE_INTERFACE_HOME */
                    if (devPtr == TM_DEV_NULL_PTR)
                    {
                        errorCode = TM_ENOENT;
                        goto outIpDestToPacket;
                    }
                    packetPtr->pktDeviceEntryPtr = devPtr;
                    packetPtr->pktMhomeIndex = mhomeIndex;
                    packetPtr->pktFlags |= TM_OUTPUT_DEVICE_FLAG |
                                           TM_IP_BROADCAST_FLAG;
                }
                else
                {
                    packetPtr->pktFlags |= TM_IP_BROADCAST_FLAG;
                }
                if ( (devPtr != 0) && (!tm_ll_is_lan(devPtr)) )
                {
/*
 * convert point to point limited broadcast address to other side's address
 */
                    tm_ip_copy( devPtr->devPt2PtPeerIpAddr,
                                peerIpAddress);
/* If zero, convert to LIMITED BROADCAST */
                    if (tm_ip_zero(peerIpAddress))
                    {
                        tm_ip_copy(TM_IP_LIMITED_BROADCAST, peerIpAddress);
                    }
                }
            }
            else
            {
/*
 * Unspecified multicast source address, not limited broadcast case.
 * We can use the routing table. (For multicast, we will find the
 * system administrator choice of the outgoing interface).
 */
ipDestRoute:
                if (tm_16bit_bits_not_set( packetPtr->pktFlags,
                                           TM_ETHERNET_ADDRESS_FLAG) )
                {
                    errorCode = tfIpCacheRte(rtcPtr, peerIpAddress);
                    if (errorCode != TM_ENOERROR)
                    {
/*
 * Not a valid entry. Check if we have a single non lan interface, or a single
 * LAN interface if destination address is multicast.
 */
                        deviceSet = TM_8BIT_ZERO;
                        if (tm_context(tvActiveInterfaces) == 1)
                        {
                            tm_call_lock_wait(&tm_context(tvDeviceListLock));
                            devPtr = tm_context(tvDeviceList);
                            if (    (    (!tm_ll_is_lan(devPtr))
                                      || tm_16bit_one_bit_set(
                                                     packetPtr->pktFlags,
                                                     TM_IP_MULTICAST_FLAG ) )
                                 && (   tm_ip_dev_conf_flag(devPtr, 0)
                                      & TM_DEV_IP_CONFIG ) )
                            {
                                packetPtr->pktDeviceEntryPtr = devPtr;
                                packetPtr->pktMhomeIndex = 0;
                                packetPtr->pktFlags |= TM_OUTPUT_DEVICE_FLAG;
                                errorCode = TM_ENOERROR;
                                deviceSet = TM_8BIT_YES;
                            }
                            tm_call_unlock(&tm_context(tvDeviceListLock));
                        }
                        if (deviceSet == TM_8BIT_ZERO)
                        {
                            goto outIpDestToPacket;
                        }
                        else
                        {
                            goto ipDestToPacketFinish;
                        }
                    }
/* Valid routing entry */
                    rtePtr = rtcPtr->rtcRtePtr;
                    goto ipSetFromRoute;
                }
            }
        }
    }
    else
    {
ipSetFromRoute:
/*
 * BUG ID 202: When sending out packets, we should use what user selected by
 * parameter mhomeIndex(in tfSendToInterface) as source IP address.
 */
        if(tm_16bit_bits_not_set(packetPtr->pktFlags2, TM_PF2_MHOMEINDEX_SET))
        {
/* Fill in packet structure from route */
            packetPtr->pktFlags |= TM_IP_RTE_FLAG | TM_OUTPUT_DEVICE_FLAG;
            packetPtr->pktDeviceEntryPtr = rtePtr->rteDevPtr;
#ifdef TM_SINGLE_INTERFACE_HOME
            packetPtr->pktMhomeIndex = rtePtr->rteMhomeIndex;
#else /* ! TM_SINGLE_INTERFACE_HOME */
            if ( (tm_ip_zero(srcIpAddress))
                 || tm_ip_match(rtePtr->rteHSDevIpAdd, srcIpAddress) )
            {
                packetPtr->pktMhomeIndex = rtePtr->rteMhomeIndex;
            }
            else
            {
                mhomeIndex = (tt8Bit)0;
                (void)tm_iface_addr_match(srcIpAddress, &mhomeIndex);
                packetPtr->pktMhomeIndex = mhomeIndex;
            }
#endif /* ! TM_SINGLE_INTERFACE_HOME */
        }
        else
        {
            packetPtr->pktFlags |= TM_IP_RTE_FLAG;
        }
        packetPtr->pktSharedDataPtr->dataRtePtr = rtePtr;
    }
ipDestToPacketFinish:
/* Fill in Source IP address in IP header */
    if (packetPtr->pktFlags2 & TM_PF2_ZERO_SRC_IP_ADDRESS)
    {
        tm_ip_copy(TM_IP_ZERO, iphPtr->iphSrcAddr);
    }
    else
    {
        if (tm_ip_zero(srcIpAddress))
        {
            tm_ip_copy( tm_ip_dev_addr( packetPtr->pktDeviceEntryPtr,
                                        packetPtr->pktMhomeIndex ),
                        iphPtr->iphSrcAddr );
        }
        else
        {
            tm_ip_copy(srcIpAddress, iphPtr->iphSrcAddr);
        }
    }
/* Fill in tos in IP header */
    iphPtr->iphTos = ipTos;
    packetPtr->pktFlags |= TM_IP_DEST_ROUTE_SET;
/* Copy destination address from socket entry */
    tm_ip_copy(peerIpAddress, iphPtr->iphDestAddr);
outIpDestToPacket:
    return errorCode;
}

/*
 * tfIpResetCaches function description:
 * Called by the router code with a null rtePtr, and with TM_RTE_INDIRECT,
 * or TM_RTE_CLONED rteFlag, when the IP send and IP forward
 * routing cache entries need to be reset, because a new route has been added
 * (TM_RTE_INDIRECT), or because there is no more room in the ARP cache
 * (TM_RTE_CLONED).
 * If rteFlag is TM_RTE_CLONED, then we cannot wait on the lock, since
 * this function will be called from the send/forward path, with an outgoing
 * routing cache locked (socket or IP send, or IP forward), resulting in a
 * deadlock if we attempt to lock the same lock again. In this case we
 * will not reset the routing cache if the cache is already locked.
 */
void tfIpResetCaches (tt16Bit rteFlag)
{
    ttRtCacheEntryPtr rtcPtr;
    tt8Bit            cacheEntries;
#ifdef TM_LOCK_NEEDED
    tt8Bit            lockFlag;
    ttLockEntryPtr    lockEntryPtr;

    if (rteFlag & TM_RTE_INDIRECT)
    {
        lockFlag = TM_LOC_WAIT;
    }
    else
    {
        lockFlag = TM_LOC_NOWAIT;
    }
    lockEntryPtr = &tm_context(tvRtIpSendCacheLock);
#endif /* TM_LOCK_NEEDED */
/* First reset IP send cache */
    rtcPtr = &tm_context(tvRtIpSendCache);
    cacheEntries = TM_8BIT_ZERO;
    do
    {
#ifdef TM_LOCK_NEEDED
        if (   (tvLockEnabled == TM_8BIT_ZERO)
            || (tfLock(lockEntryPtr, lockFlag) == TM_LOC_OKAY) )
#endif /* TM_LOCK_NEEDED */
        {
            tfRtCacheReset(rtcPtr, rteFlag);
            tm_call_unlock(lockEntryPtr);
        }
/* Second reset IP forward cache */
        rtcPtr = &tm_context(tvRtIpForwCache);
#ifdef TM_LOCK_NEEDED
        lockEntryPtr = &tm_context(tvRtIpForwCacheLock);
#endif /* TM_LOCK_NEEDED */
        cacheEntries++;
    } while (cacheEntries == (tt8Bit)1);
    return;
}
