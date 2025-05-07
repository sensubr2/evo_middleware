/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: ARP Send and Incoming Routines
 *
 * Filename: trarp.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:16  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * Local macros
 */

#ifdef TM_TMS320_C3_C5
/* Copy from Ethernet address array to ARP header send Ethernet address */
#define tm_ether_to_arp_send(enetAddr, arpHeaderPtr)                         \
{                                                                            \
    arpHeaderPtr->arpSendPhyAddress0 = enetAddr[0];                          \
    arpHeaderPtr->arpSendPhyAddress1 = enetAddr[1];                          \
    arpHeaderPtr->arpSendPhyAddress2 = enetAddr[2];                          \
    arpHeaderPtr->arpSendPhyAddress3 = enetAddr[3];                          \
    arpHeaderPtr->arpSendPhyAddress4 = enetAddr[4];                          \
    arpHeaderPtr->arpSendPhyAddress5 = enetAddr[5];                          \
}
/* Copy from Ethernet address array to ARP header Target Ethernet address */
#define tm_ether_to_arp_target(enetAddr, arpHeaderPtr)                       \
{                                                                            \
    arpHeaderPtr->arpTargetPhyAddress0 = enetAddr[0];                        \
    arpHeaderPtr->arpTargetPhyAddress1 = enetAddr[1];                        \
    arpHeaderPtr->arpTargetPhyAddress2 = enetAddr[2];                        \
    arpHeaderPtr->arpTargetPhyAddress3 = enetAddr[3];                        \
    arpHeaderPtr->arpTargetPhyAddress4 = enetAddr[4];                        \
    arpHeaderPtr->arpTargetPhyAddress5 = enetAddr[5];                        \
}
/* Copy from ARP header send Ethernet address to Ethernet address array */
#define tm_arp_send_to_ether(arpHeaderPtr, enetAddr)                         \
{                                                                            \
    enetAddr[0] = arpHeaderPtr->arpSendPhyAddress0;                          \
    enetAddr[1] = arpHeaderPtr->arpSendPhyAddress1;                          \
    enetAddr[2] = arpHeaderPtr->arpSendPhyAddress2;                          \
    enetAddr[3] = arpHeaderPtr->arpSendPhyAddress3;                          \
    enetAddr[4] = arpHeaderPtr->arpSendPhyAddress4;                          \
    enetAddr[5] = arpHeaderPtr->arpSendPhyAddress5;                          \
}
/* Copy from send Ethernet address to target Ethernet address in ARP header */
#define tm_ether_arp_send_to_target(arpHeaderPtr)                            \
{                                                                            \
    arpHeaderPtr->arpTargetPhyAddress0 = arpHeaderPtr->arpSendPhyAddress0;   \
    arpHeaderPtr->arpTargetPhyAddress1 = arpHeaderPtr->arpSendPhyAddress1;   \
    arpHeaderPtr->arpTargetPhyAddress2 = arpHeaderPtr->arpSendPhyAddress2;   \
    arpHeaderPtr->arpTargetPhyAddress3 = arpHeaderPtr->arpSendPhyAddress3;   \
    arpHeaderPtr->arpTargetPhyAddress4 = arpHeaderPtr->arpSendPhyAddress4;   \
    arpHeaderPtr->arpTargetPhyAddress5 = arpHeaderPtr->arpSendPhyAddress5;   \
}
/* Copy from IP address local variable to ARP header send Net field */
#define tm_ipaddr_to_arp_send(ipAddr, arpHeaderPtr)                          \
{                                                                            \
    arpHeaderPtr->arpSendNetAddress0 = ( (ipAddr) >> 24 ) & 0xff;            \
    arpHeaderPtr->arpSendNetAddress1 = ( (ipAddr) >> 16 ) & 0xff;            \
    arpHeaderPtr->arpSendNetAddress2 = ( (ipAddr) >> 8 )  & 0xff;            \
    arpHeaderPtr->arpSendNetAddress3 = ( ipAddr )         & 0xff;            \
}
/* Copy from IP address local variable to ARP header target Net field */
#define tm_ipaddr_to_arp_target(ipAddr, arpHeaderPtr)                        \
{                                                                            \
    arpHeaderPtr->arpTargetNetAddress0 = ( (ipAddr) >> 24 ) & 0xff;          \
    arpHeaderPtr->arpTargetNetAddress1 = ( (ipAddr) >> 16 ) & 0xff;          \
    arpHeaderPtr->arpTargetNetAddress2 = ( (ipAddr) >> 8 )  & 0xff;          \
    arpHeaderPtr->arpTargetNetAddress3 = ( ipAddr )         & 0xff;          \
}
/* Copy from ARP header send Net field to IP address local variable */
#define tm_arp_send_to_ipaddr(arpHeaderPtr, ipAddr)                          \
{                                                                            \
    ipAddr = TM_UL(0);                                                       \
    ipAddr |= (((tt32Bit) arpHeaderPtr->arpSendNetAddress0 & 0xff)) << 24;   \
    ipAddr |= (((tt32Bit) arpHeaderPtr->arpSendNetAddress1 & 0xff)) << 16;   \
    ipAddr |= ( arpHeaderPtr->arpSendNetAddress2 & 0xff ) << 8;              \
    ipAddr |= arpHeaderPtr->arpSendNetAddress3 & 0xff;                       \
}
/* Copy from ARP header Target Net field to IP address local variable */
#define tm_arp_target_to_ipaddr(arpHeaderPtr, ipAddr)                        \
{                                                                            \
    ipAddr = TM_UL(0);                                                       \
    ipAddr |= (((tt32Bit) arpHeaderPtr->arpTargetNetAddress0 & 0xff)) << 24; \
    ipAddr |= (((tt32Bit) arpHeaderPtr->arpTargetNetAddress1 & 0xff)) << 16; \
    ipAddr |= ( arpHeaderPtr->arpTargetNetAddress2 & 0xff ) << 8;            \
    ipAddr |= arpHeaderPtr->arpTargetNetAddress3 & 0xff;                     \
}
/* Copy from Arp header Send IP address to ARP header Target IP address */
#define tm_ip_arp_send_to_target(arpHeaderPtr)                               \
{                                                                            \
    arpHeaderPtr->arpTargetNetAddress0 = arpHeaderPtr->arpSendNetAddress0;   \
    arpHeaderPtr->arpTargetNetAddress1 = arpHeaderPtr->arpSendNetAddress1;   \
    arpHeaderPtr->arpTargetNetAddress2 = arpHeaderPtr->arpSendNetAddress2;   \
    arpHeaderPtr->arpTargetNetAddress3 = arpHeaderPtr->arpSendNetAddress3;   \
}
#else /* !TM_TMS320_C3_C5 */
/* Copy IP addresses when they are short (but not long) aligned */
#define tm_ipaddr_copy(from, to)                                             \
{                                                                            \
    ((tt16BitPtr)(to))[0] = ((tt16BitPtr)(from))[0];                         \
    ((tt16BitPtr)(to))[1] = ((tt16BitPtr)(from))[1];                         \
}
/* Copy from Ethernet address array to ARP header send Ethernet address */
#define tm_ether_to_arp_send(enetAddr, arpHeaderPtr)                         \
        tm_ether_copy(enetAddr, arpHeaderPtr->arpSendPhyAddress)
/* Copy from Ethernet address array to ARP header Target Ethernet address */
#define tm_ether_to_arp_target(enetAddr, arpHeaderPtr)                       \
        tm_ether_copy(enetAddr, arpHeaderPtr->arpTargetPhyAddress)
/* Copy from ARP header send Ethernet address to Ethernet address array */
#define tm_arp_send_to_ether(arpHeaderPtr, enetAddr)                         \
        tm_ether_copy(arpHeaderPtr->arpSendPhyAddress, enetAddr)
/* Copy from send Ethernet address to target Ethernet address in ARP header */
#define tm_ether_arp_send_to_target(arpHeaderPtr)                            \
        tm_ether_copy( arpHeaderPtr->arpSendPhyAddress,                      \
                       arpHeaderPtr->arpTargetPhyAddress)
/* Copy from IP address local variable to ARP header send Net field */
#define tm_ipaddr_to_arp_send(ipAddr, arpHeaderPtr)                          \
        tm_ipaddr_copy((ttVoidPtr)&(ipAddr), \
                            (ttVoidPtr)(arpHeaderPtr->arpSendNetAddress))
/* Copy from IP address local variable to ARP header target Net field */
#define tm_ipaddr_to_arp_target(ipAddr, arpHeaderPtr)                        \
        tm_ip_copy(ipAddr,                                                   \
                   *((tt32BitPtr)(&arpHeaderPtr->arpTargetNetAddress[0])))
/* Copy from ARP header send Net field to IP address local variable */
#define tm_arp_send_to_ipaddr(arpHeaderPtr, ipAddr)                          \
        tm_ipaddr_copy((ttVoidPtr)(arpHeaderPtr->arpSendNetAddress), \
                                                    (ttVoidPtr)&(ipAddr))
/* Copy from ARP header Target Net field to IP address local variable */
#define tm_arp_target_to_ipaddr(arpHeaderPtr, ipAddr)                        \
        tm_ip_copy(*((tt32BitPtr)(&arpHeaderPtr->arpTargetNetAddress[0])),   \
                   ipAddr)
/* Copy from Arp header Send IP address to ARP header Target IP address */
#define tm_ip_arp_send_to_target(arpHeaderPtr)                               \
        tm_ipaddr_copy(&arpHeaderPtr->arpSendNetAddress[0],                  \
                       &arpHeaderPtr->arpTargetNetAddress[0])
#endif /* !TM_TMS320_C3 */

/*
 * Local functions
 */

int tfArpSendReply(ttDeviceEntryPtr devEntryPtr, ttPacketPtr packetPtr);
void tfArpTimeOut(ttVoidPtr resEntryPtr);
void tfArpResume(ttVoidPtr resEntryPtr);
void tfArpResEntryRemove(ttDeviceEntryPtr devEntryPtr,
                         ttResEntryPtr    resEntryPtr, 
                         ttPacketPtr      packetPtr);
ttResEntryPtr tfArpResolveSearch(ttDeviceEntryPtr devEntryPtr,
                                 ttIpAddress      ipAddress);

/*
 * Resolve an IP address to an ethernet address
 */
int tfArpResolve (ttPacketPtr packetPtr)
{

    ttResEntryPtr    resEntryPtr;
    ttDeviceEntryPtr devEntryPtr;
    ttSharedDataPtr  pktShrDataPtr;
    ttPacketPtr      oldPacketPtr;
    int              errorCode;
    tt8Bit           arpRequestSendCalled;
    tt8Bit           mhomeIndex;
    
    errorCode = TM_ENOERROR;
/* Assume we are not calling the ARP request send function */
    arpRequestSendCalled = TM_8BIT_ZERO;
    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    pktShrDataPtr = packetPtr->pktSharedDataPtr;
/*
 * Lock the device. It will be unlocked by tfArpSendRequest, or at
 * the bottom of this routine, if we do not call the send ARP request
 * function
 */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    if (pktShrDataPtr->dataRtePtr->rteFlags & TM_RTE_REJECT)
    {
/* Arp entry is invalid (we timed out on previous ARP requests) */
        errorCode = TM_EHOSTDOWN;
        goto arpResolveFinish;
    }
/* Look for a matching destination IP address in the arp resolve list */
    resEntryPtr = tfArpResolveSearch( devEntryPtr,
                                      pktShrDataPtr->dataSpecDestIpAddress );
    if (resEntryPtr != TM_RES_ENTRY_NULL_PTR)
    {    
/*
 * Already waiting for a resolution on this device, so save the old packet
 * to free it at the bottom of this routine, and queue the new packet.
 */
        oldPacketPtr = resEntryPtr->resPacketPtr;
        resEntryPtr->resPacketPtr = packetPtr;
        packetPtr = oldPacketPtr;
        pktShrDataPtr = packetPtr->pktSharedDataPtr;
    }
    else
    {
/* No matching entry so add this one */
        resEntryPtr = (ttResEntryPtr)tm_recycle_alloc(
                                                (unsigned)sizeof(ttResEntry),
                                                TM_RECY_ARPRES);
        if (resEntryPtr == TM_RES_ENTRY_NULL_PTR)
        {
/*
 * Not enough memroy to resolve the ARP entry. Make sure the ARP entry
 * will be removed by the aging ARP timer.
 */
            pktShrDataPtr->dataRtePtr->rteTtl = TM_UL(0);
            errorCode = TM_ENOBUFS;
            goto arpResolveFinish;
        }
        resEntryPtr->resPacketPtr = packetPtr;
        resEntryPtr->resNextPtr = devEntryPtr->devResEntryPtr;
        if (devEntryPtr->devResEntryPtr != TM_RES_ENTRY_NULL_PTR)
        {
            devEntryPtr->devResEntryPtr->resPrevPtr = resEntryPtr;
        }
        devEntryPtr->devResEntryPtr = resEntryPtr;
        resEntryPtr->resPrevPtr = TM_RES_ENTRY_NULL_PTR;
        resEntryPtr->resRequestTries = tm_context(tvArpRequestTries);
        resEntryPtr->resDeviceEntryPtr = devEntryPtr;
        resEntryPtr->resValidEntry = TM_8BIT_YES;
        resEntryPtr->resTimerPtr = tfTimerAdd( tfArpTimeOut,
                                               (ttVoidPtr)resEntryPtr,
                                               tm_context(tvArpRetryTime),
                                               TM_TIM_AUTO );

/*
 * Get the correct sender address to use in the ARP request by finding a
 * multihome index on this device with an address that is on the same subnet 
 * as the target address.  This may be the same as pktMhomeIndex, but is not 
 * guaranteed.  If no address is found or only using a single 
 * interface/multihome, default to the value specified in pktMhomeIndex.
 */
#ifndef TM_SINGLE_INTERFACE_HOME
        if (  tfMhomeNetMatch(devEntryPtr,
                              pktShrDataPtr->dataSpecDestIpAddress,
                              &mhomeIndex)
             != TM_ENOERROR )
#endif /* TM_SINGLE_INTERFACE_HOME */
        {
            mhomeIndex = packetPtr->pktMhomeIndex;
        }

/* Device unlocked in tfArpSendRequest */
        errorCode = tfArpSendRequest( (ttVoidPtr)devEntryPtr,
                                      mhomeIndex,
                                      pktShrDataPtr->dataSpecDestIpAddress );
        arpRequestSendCalled = TM_8BIT_YES;
    }
arpResolveFinish:
    if (arpRequestSendCalled == TM_8BIT_ZERO)
    {
/* Did not call tfArpSendRequest */
/* Unlock the device */
        tm_call_unlock(&devEntryPtr->devLockEntry);
/* Release ownership of ARP entry */
        tfRtUnGet(pktShrDataPtr->dataRtePtr);
/* Free original IP packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    return errorCode;
}

/*
 * Search for a matching destination IP address that is waiting for 
 * resolution on this device (DEVICE MUST BE LOCKED BEFORE CALLED)
 */
ttResEntryPtr tfArpResolveSearch (ttDeviceEntryPtr devEntryPtr,
                                  ttIpAddress ipAddress)
{
    ttResEntryPtr resEntryPtr;

    resEntryPtr = devEntryPtr->devResEntryPtr;
    while (resEntryPtr != TM_RES_ENTRY_NULL_PTR)
    {
        if ( tm_ip_match( ipAddress,
                          resEntryPtr->resPacketPtr->pktSharedDataPtr->
                                                     dataSpecDestIpAddress ) )
        {
            break;
        }
        resEntryPtr = resEntryPtr->resNextPtr;
    }
    return (resEntryPtr);
}

/*
 * An ARP request has timed out
 */
void tfArpTimeOut (ttVoidPtr resEntryPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    ttPacketPtr      packetPtr;
    ttSharedDataPtr  pktShrDataPtr;
    tt8Bit           mhomeIndex;

    devEntryPtr = ((ttResEntryPtr)resEntryPtr)->resDeviceEntryPtr;
/* Lock the device */    
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    if (((ttResEntryPtr)resEntryPtr)->resValidEntry == TM_8BIT_YES)
    {
        packetPtr = ((ttResEntryPtr)resEntryPtr)->resPacketPtr;
        pktShrDataPtr = packetPtr->pktSharedDataPtr;
        if (--((ttResEntryPtr)resEntryPtr)->resRequestTries == 0)
        {
/* We really timed out so mark the route entry as down and free the packet */
            pktShrDataPtr->dataRtePtr->rteFlags |= TM_RTE_REJECT;
            tm_timer_remove(((ttResEntryPtr)resEntryPtr)->resTimerPtr);
/* Create our oneshot quiet time timer */
            ((ttResEntryPtr)resEntryPtr)->resTimerPtr =
                                  tfTimerAdd( tfArpResume, resEntryPtr,
                                              tm_context(tvArpQuietTime), 0);
        }

/*
 * Get the correct sender address to use in the ARP request by finding a
 * multihome index on this device with an address that is on the same subnet 
 * as the target address.  This may be the same as pktMhomeIndex, but is not 
 * guaranteed.  If no address is found or only using a single 
 * interface/multihome, default to the value specified in pktMhomeIndex.
 */
#ifndef TM_SINGLE_INTERFACE_HOME
        if (  tfMhomeNetMatch(devEntryPtr,
                              pktShrDataPtr->dataSpecDestIpAddress,
                              &mhomeIndex)
             != TM_ENOERROR )
#endif /* TM_SINGLE_INTERFACE_HOME */
        {
            mhomeIndex = packetPtr->pktMhomeIndex;
        }

/* Device unlocked in tfArpSendRequest */
        (void)tfArpSendRequest((ttVoidPtr)devEntryPtr,
                               mhomeIndex,
                               pktShrDataPtr->dataSpecDestIpAddress);
    }
    else
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
}

/*
 * Resume this route (the ARP quiet time expired)
 * Called from a oneshot timer
 */
void tfArpResume (ttVoidPtr resEntryPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    ttPacketPtr      packetPtr;

    devEntryPtr = ((ttResEntryPtr)resEntryPtr)->resPacketPtr->
                                                            pktDeviceEntryPtr;
/* Lock the device */    
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    if (((ttResEntryPtr)resEntryPtr)->resValidEntry == TM_8BIT_YES)
    {
/* Save the packetPtr */
        packetPtr = ((ttResEntryPtr)resEntryPtr)->resPacketPtr;
/* Make sure the ARP entry will be removed by the aging ARP timer */
        packetPtr->pktSharedDataPtr->dataRtePtr->rteTtl = TM_UL(0);
/* Timer was non auto, so it is deleted */
        ((ttResEntryPtr)resEntryPtr)->resTimerPtr = TM_TMR_NULL_PTR;

/* Now remove it from the list (device UNLOCKED in tfArpResEntryRemove)*/
        tfArpResEntryRemove(devEntryPtr,
                            (ttResEntryPtr)resEntryPtr,
                            packetPtr);
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
    else
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
}

/*
 * Remove an Resolve entry from the list 
 */
void tfArpResEntryRemove (ttDeviceEntryPtr devEntryPtr,
                          ttResEntryPtr    resEntryPtr,
                          ttPacketPtr      packetPtr)
{
    ttTimerPtr  timerPtr;
/* 
 * Since this entry has resolved or the quiet time has expired, 
 * (un)reject the route entry 
 */
    packetPtr->pktSharedDataPtr->dataRtePtr->rteFlags &= ~TM_RTE_REJECT;
/* Are we the first entry in the list */
    if (resEntryPtr->resPrevPtr == TM_RES_ENTRY_NULL_PTR)
    {
/* If so then remove us and make our next ptr the root (Could be null) */
        devEntryPtr->devResEntryPtr = resEntryPtr->resNextPtr;
/* We are the first, so check to see if there is another entry */
        if (resEntryPtr->resNextPtr != TM_RES_ENTRY_NULL_PTR)
        {
/* There is so null out it's previous ptr */
            resEntryPtr->resNextPtr->resPrevPtr = TM_RES_ENTRY_NULL_PTR;
        }
    }
    else
    {
/* Make our prev point to our next */
        resEntryPtr->resPrevPtr->resNextPtr = resEntryPtr->resNextPtr;
/* Check to see if we have a next */
        if (resEntryPtr->resNextPtr != TM_RES_ENTRY_NULL_PTR)
        {
/* we do so make him point to our previous */
            resEntryPtr->resNextPtr->resPrevPtr = resEntryPtr->resPrevPtr;
        }
    }
    timerPtr = resEntryPtr->resTimerPtr;
/* Don't allow the tfArpTimeout/tfArpResume timer to do anything */
    resEntryPtr->resValidEntry = TM_8BIT_ZERO;
    tm_call_unlock(&(devEntryPtr->devLockEntry));
/* Stop and remove the timer if it exists */
    if (resEntryPtr->resTimerPtr != TM_TMR_NULL_PTR)
    {
        tfTimerLockedRemove(timerPtr);
    }
/* Put it back into the recycle list */
    tm_recycle_free(/*(ttRcylPtr)*/resEntryPtr, TM_RECY_ARPRES);
/* release ownership of ARP entry */
    tfRtUnGet(packetPtr->pktSharedDataPtr->dataRtePtr);
}

/* 
 * Generate and Send an ARP Request 
 */
int tfArpSendRequest ( ttVoidPtr   interfaceHandle,
                       tt8Bit      mhomeIndex,
                       ttIpAddress ipAddress)
{
    ttArpHeaderPtr          arpHeaderPtr;
    ttPacketPtr             packetPtr;
    ttSharedDataPtr         pktShrDataPtr;
    ttLinkLayerEntryPtr     linkLayerPtr;
    ttDeviceEntryPtr        devEntryPtr;
    int                     retCode;
#ifdef TM_USE_AUTO_IP
    ttIpAddress             zeroIpAddr;
#endif /* TM_USE_AUTO_IP */
    
#ifdef TM_SINGLE_INTERFACE_HOME
    mhomeIndex = mhomeIndex; /* unused parameter */
#endif /* TM_SINGLE_INTERFACE_HOME */
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;

#ifdef TM_MOBILE_IP4
/*
 * While a mobile IPv4 node is on a foreign network it may not send broadcast
 * ARP requests.
 */
    if ( tm_mobile_ip4_enb(devEntryPtr) )
    {
/*
 * If the node is bound or in the process of binding to a FA,
 * unlock the device and return, since we can't send ARP requests
 * on a foreign network.
 */
        if ( (devEntryPtr->devMobileIp4VectPtr->mipState > 2) &&
             !(devEntryPtr->devMobileIp4VectPtr->mipStatusFlags & 
                                                      TM_MIP_ST_COLOCATE_ADDR))
        {
            retCode = TM_ENOERROR;
            tm_call_unlock(&(devEntryPtr->devLockEntry));
            goto arpRequestEnd;
        }
    }
#endif /* TM_MOBILE_IP4 */


/* Get a shared buffer */
    packetPtr = tfGetSharedBuffer( TM_LL_MAX_SIZE,
                                   (ttPktLen)TM_ARP_HEADER_SIZE,
                                   TM_16BIT_ZERO);
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        tm_call_unlock(&(devEntryPtr->devLockEntry));
        retCode = TM_ENOBUFS;
        goto arpRequestEnd;
    }
    pktShrDataPtr = packetPtr->pktSharedDataPtr;
    arpHeaderPtr = (ttArpHeaderPtr)(packetPtr->pktLinkDataPtr);
/* Fill in the fields */
    arpHeaderPtr->arpHardware = TM_ARP_HARDWARE_ETHERNET;
    arpHeaderPtr->arpProtocol = TM_ETHER_IP_TYPE;
    arpHeaderPtr->arpHardwareLength = TM_ETHER_ADDRESS_LENGTH;
    arpHeaderPtr->arpProtocolLength = TM_IP_ADDRESS_LENGTH;
    arpHeaderPtr->arpOperation = TM_ARP_REQUEST;

    tm_ether_to_arp_target(devEntryPtr->devPhysAddrArr, arpHeaderPtr);
    tm_ether_to_arp_send(devEntryPtr->devPhysAddrArr, arpHeaderPtr);

/* Our destination is a broadcast for requests */
    linkLayerPtr = devEntryPtr->devLinkLayerProtocolPtr;
    tm_ether_copy((linkLayerPtr->lnkPhysBroadAddr),
                   (pktShrDataPtr->dataEthernetAddress));

#ifdef TM_USE_AUTO_IP
    if (mhomeIndex == TM_MAX_IPS_PER_IF)
/* Probe. Make sure the sender net address is zero */
    {
        tm_ip_copy(TM_IP_ZERO, zeroIpAddr);
/* We copy this to prevent misaligned long word accesses */
        tm_ipaddr_to_arp_send( zeroIpAddr,
                               arpHeaderPtr );
    }
    else
#endif /* TM_USE_AUTO_IP */
/* Traditional ARP request */
    {
/* We copy this to prevent misaligned long word accesses */
        tm_ipaddr_to_arp_send( tm_ip_dev_addr(devEntryPtr, mhomeIndex),
                               arpHeaderPtr );
    }

/* This is already long word aligned, so use 32bit copy */
    tm_ipaddr_to_arp_target(ipAddress, arpHeaderPtr);

    packetPtr->pktDeviceEntryPtr = devEntryPtr;
/* TM_LL_BROADCAST_FLAG for SNMP MIB counter */
    packetPtr->pktFlags |= TM_NETWORK_LAYER_ARP | TM_LL_BROADCAST_FLAG;
    tm_call_unlock(&(devEntryPtr->devLockEntry));
#ifdef TM_BYPASS_ETHER_LL
    retCode = (*(linkLayerPtr->lnkSendFuncPtr))(packetPtr);
    if (retCode != TM_ENOERROR)
    {
        goto arpRequestEnd;
    }
#endif /* TM_BYPASS_ETHER_LL */
#ifndef TM_SINGLE_INTERFACE_HOME
    packetPtr->pktMhomeIndex = mhomeIndex;
#endif /* ! TM_SINGLE_INTERFACE_HOME */
    retCode = tfDeviceSend(packetPtr);
arpRequestEnd:
    return(retCode);
}

/*
 * Send an ARP REPLY Packet, reuse the ARP REQUEST
 */
int tfArpSendReply (ttDeviceEntryPtr devEntryPtr, ttPacketPtr packetPtr)
{
    ttArpHeaderPtr      arpHeaderPtr;
    int                 retCode;
    ttIpAddressUnion    tempIpAddress;
    
    arpHeaderPtr = (ttArpHeaderPtr)(packetPtr->pktLinkDataPtr);
    arpHeaderPtr->arpOperation = TM_ARP_REPLY;
/* Store correct packet length */
    packetPtr->pktLinkDataLength = (ttPktLen)TM_ARP_HEADER_SIZE;
    packetPtr->pktChainDataLength = (ttPktLen)TM_ARP_HEADER_SIZE;
/*
 * Make receiver the sender and plug in our physical address as sender:
 */
/* 1. Copy arpSendPhyAddress to arpTargetPhyAddress in ARP header */
    tm_ether_arp_send_to_target(arpHeaderPtr);
/* 2. Now plug in our physical address in arpSendPhyAddress */
    tm_ether_to_arp_send(devEntryPtr->devPhysAddrArr, arpHeaderPtr);
/* 3. Swap target and send IP addresses in ARP header */
/* 3.1 Copy from ARP header Target IP address to local IP address */
    tm_arp_target_to_ipaddr(arpHeaderPtr, tempIpAddress.addrLong);
/* 3.2 Copy from Arp header Send IP address to ARP header Target IP address */
    tm_ip_arp_send_to_target(arpHeaderPtr);
/* 3.3 Copy from local Ip address to ARP header send IP address */
    tm_ipaddr_to_arp_send(tempIpAddress.addrLong, arpHeaderPtr);
#ifdef TM_USE_AUTO_IP
/*
 * After succesfully configuring an AUTO IP address, all subsequent
 * ARP replies should be broadcast.
 */
    if (tm_ip_is_local(tempIpAddress.addrLong))
    {
#ifdef TM_SNMP_MIB
        packetPtr->pktFlags |= TM_LL_BROADCAST_FLAG;
#endif /* TM_SNMP_MIB */
/* Send an ARP reply as a broadcast if source address is IPV4 local */
        tm_ether_copy( devEntryPtr->devLinkLayerProtocolPtr->lnkPhysBroadAddr,
                       packetPtr->pktEthernetAddress );
    }
#endif /* TM_USE_AUTO_IP */
#ifdef TM_BYPASS_ETHER_LL
    retCode = (*(devEntryPtr->devLinkLayerProtocolPtr->lnkSendFuncPtr))(
                                                                   packetPtr);
    if (retCode != TM_ENOERROR)
    {
        goto arpReplyEnd;
    }
#endif /* TM_BYPASS_ETHER_LL */
#ifdef TM_SNMP_MIB
    packetPtr->pktFlags &= ~(TM_LL_BROADCAST_FLAG | TM_LL_MULTICAST_FLAG);
#endif /* TM_SNMP_MIB */

    retCode = tfDeviceSend(packetPtr);
#ifdef TM_BYPASS_ETHER_LL
arpReplyEnd:
#endif /* TM_BYPASS_ETHER_LL */
    return(retCode);
}

/* 
 * Process an incoming ARP request
 */
int tfArpIncomingPacket (ttPacketPtr packetPtr)
{
    ttArpHeaderPtr   arpHeaderPtr;
    ttDeviceEntryPtr devEntryPtr;
    ttResEntryPtr    resEntryPtr;
    ttProxyEntryPtr  proxyEntryPtr;
    tt8BitPtr        etherPtr;
    ttPacketPtr      resolvePacketPtr;
    ttIpAddress      senderNetAddress;
    ttIpAddress      targetNetAddress;
    int              retCode;
    tt16Bit          arpOperation;
    ttEnetAddress    enetAddress;
    tt8Bit           sendArpReply;
#ifndef TM_SINGLE_INTERFACE_HOME
    tt8Bit           anyMhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
    
    retCode = TM_ENOERROR;
#ifdef TM_USE_DRV_SCAT_RECV
/* If ARP header is not contiguous, make it contiguous */
    if (tm_pkt_hdr_is_not_cont(packetPtr, TM_ARP_HEADER_SIZE))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, TM_ARP_HEADER_SIZE);
        if (packetPtr == (ttPacketPtr)0)
        {
            goto arpIncomingExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
    arpHeaderPtr = (ttArpHeaderPtr)(packetPtr->pktLinkDataPtr);
    devEntryPtr = packetPtr->pktDeviceEntryPtr;
    sendArpReply = TM_8BIT_ZERO;
    arpOperation = arpHeaderPtr->arpOperation;
/*
 * BUG ID 206: We should check the hardware type when receiving ARP packet.
 * If the hardware type is not correct, drope the ARP packet.
 * Currently, only ethernet(0x0001) type is supported.
 */
    if (   (arpHeaderPtr->arpHardware == TM_ARP_HARDWARE_ETHERNET)
        && (   (arpOperation == TM_ARP_REQUEST)
            || (arpOperation == TM_ARP_REPLY) )  )
    {
/*
 * Save ARP header send net address field, arpSendNetAddress
 * to local variable, before calling tfArpSendReply(), as arpSendNetAddress
 * will be swapped with arpTargetNetAddress in that routine.
 */
        tm_arp_send_to_ipaddr(arpHeaderPtr, senderNetAddress);
/*
 * Save arpSendPhyAddress before we could call tfArpSendReply, as it will be
 * changed to our own Ethernet address in tfArpSendReply.
 */
        tm_arp_send_to_ether(arpHeaderPtr, enetAddress);
#ifdef TM_USE_AUTO_IP
        if (tm_context(tvArpChkActiveEntries) != 0)
/* Collision Detection is active */
        {
/* The net address is aligned on a long word boundary */
            tm_arp_target_to_ipaddr(arpHeaderPtr, targetNetAddress);
            (*tm_context(tvArpChkInCBFunc))( arpOperation,
                                             senderNetAddress,
                                             targetNetAddress,
                                             enetAddress );
        }
#endif /* TM_USE_AUTO_IP */

        if (arpHeaderPtr->arpOperation == TM_ARP_REQUEST)
        {
/* The net address is aligned on a long word boundary */
            tm_arp_target_to_ipaddr(arpHeaderPtr, targetNetAddress);
                
/* Compare the incoming address to our device IP addresses */
#ifdef TM_SINGLE_INTERFACE_HOME
            if ( tm_ip_match( targetNetAddress,
                              tm_ip_dev_addr(devEntryPtr,0)) )
            {
/* They match so send the reply */
                sendArpReply = TM_8BIT_YES;
            }
#else /* TM_SINGLE_INTERFACE_HOME */
            if (  tfIfaceMatch( targetNetAddress,
                                tfMhomeAddrMatch,
                                &anyMhomeIndex )
                 != (ttDeviceEntryPtr)0 )
            {
/* One match so send the reply */
                sendArpReply = TM_8BIT_YES;
            }
            packetPtr->pktMhomeIndex = anyMhomeIndex;
                           
#endif /* TM_SINGLE_INTERFACE_HOME */
            if (    ( sendArpReply == TM_8BIT_ZERO )
                 && ( tm_context(tvProxyHeadPtr) != (ttProxyEntryPtr)0 ) )
            {
/* If match on devices failed try the proxy arp table */
                tm_call_lock_wait(&tm_context(tvProxyLockEntry));
                proxyEntryPtr = tfArpFindProxyEntry(targetNetAddress);
                if (proxyEntryPtr != (ttProxyEntryPtr)0)
                {
                    sendArpReply = TM_8BIT_YES;
                }
                tm_call_unlock(&tm_context(tvProxyLockEntry));
            }
            if (sendArpReply != TM_8BIT_ZERO)
            {
/* They match so send the reply */
                (void)tfArpSendReply(devEntryPtr, packetPtr);
            }
        }
/* 
 * Check to see if we are waiting for an arp reply (for both cases of
 * receiving an ARP request, or an ARP reply).
 */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        resEntryPtr = tfArpResolveSearch(devEntryPtr, senderNetAddress);
        if (resEntryPtr != TM_RES_ENTRY_NULL_PTR)
        {
/* Save off the packet ptr from the resolve queue */
            resolvePacketPtr = resEntryPtr->resPacketPtr;
            (void)tfRtArpAddByRte( resolvePacketPtr->pktRtePtr,
                                   enetAddress );
#ifdef TM_BYPASS_ETHER_LL
            etherPtr = (tt8BitPtr)
                       &((ttEtherHeaderPtr)resolvePacketPtr->pktLinkDataPtr)
                                                              ->ethDstAddr[0];
#else /* TM_BYPASS_ETHER_LL */
            etherPtr = (tt8BitPtr)&resolvePacketPtr->pktEthernetAddress[0];
#endif
/* Copy ethernet address from enetAddress to area pointed to by etherPtr */
            tm_ether_copy(enetAddress, etherPtr);

/* Now remove it from the list (device UNLOCKED in tfArpResEntryRemove)*/
            tfArpResEntryRemove(devEntryPtr,
                                resEntryPtr,
                                resolvePacketPtr);
/* Send out waiting packet */
            (void)tfDeviceSend(resolvePacketPtr);
        }
        else
        {
            tm_call_unlock(&(devEntryPtr->devLockEntry));
/*
 * We were not waiting for a reply. Store the remote ARP mapping if
 * the ARP smart cache option is turned on, or (if ARP smart cache option
 * is not turned on, to save memory) only if it were an ARP request sent
 * to us.
 */
            if (    (tm_context(tvArpSmart) != TM_8BIT_ZERO)
                 || (sendArpReply != TM_8BIT_ZERO)
                 || (arpOperation == TM_ARP_REPLY) )
            {
                (void)tfRtArpAddEntry( senderNetAddress,
                                       enetAddress,
                                       tm_context(tvArpTimeout) );
            }
        }
    }
    else
    {
        retCode = TM_EPROTONOSUPPORT;
    }
/* Check to see if we have used this packet to generate a reply */
    if (sendArpReply == TM_8BIT_ZERO)
    {
/* We didn't so free it */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
    }
#ifdef TM_USE_DRV_SCAT_RECV
arpIncomingExit:
#endif /* TM_USE_DRV_SCAT_RECV */
    return(retCode);
}

ttProxyEntryPtr tfArpFindProxyEntry (ttIpAddress ipAddress)
{
    ttProxyEntryPtr proxyEntryPtr;

    proxyEntryPtr = tm_context(tvProxyHeadPtr);
    while (proxyEntryPtr != (ttProxyEntryPtr)0)
    {
        if (tm_ip_match(ipAddress, proxyEntryPtr->proxIpAddress))
        {
            break;
        }
        proxyEntryPtr = proxyEntryPtr->proxNextPtr;
    }
    return proxyEntryPtr;
}
