/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Ethernet Link Layer
 *
 * Filename: trether.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:58  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


int tfEtherClose(void TM_FAR * interfaceId);
int tfEtherSend(ttPacketPtr packetPtr);
int tfEtherRecv(void TM_FAR *interfaceId, void TM_FAR *bufferHandle);
int tfEtherIoctl(int operation);
int tfEtherError(int type);

#ifdef TM_IGMP

#define TM_LNK_MCAST_ALLOCATION   (tt8Bit)1
#define TM_LNK_MCAST_REALLOCATION (tt8Bit)2

int tfEtherMcast( ttVoidPtr        interfaceHandle,
                  ttIpAddress      groupAddress,
                  int              command );
#define tm_ether_mcast_func tfEtherMcast
#else /* ! TM_IGMP */
#define tm_ether_mcast_func TM_LL_MCAST_FUNC_NULL_PTR
#endif /* TM_IGMP */



/* 
 * Used to initialize the link layer in the link layer list
 */
 
ttUserLinkLayer tfUseEthernet(void)
{
    ttLinkLayerEntryPtr linkLayerEntryPtr;

/* Search for Ethernet Protocol in Link Layer List */

/* Lock the Link Layer list */
    tm_call_lock_wait(&tm_context(tvLinkLayerListLock));
    linkLayerEntryPtr = tm_context(tvLinkLayerListPtr);
/* Check for duplicate */
    while (linkLayerEntryPtr != TM_LINK_NULL_PTR)
    {
        if (tm_strcmp( (char TM_FAR *)(linkLayerEntryPtr->lnkNameArray),
                       "ETHDIX") == TM_STRCMP_EQUAL)
        {
            goto useEthernetUnlock; /* entry already in */
        }
        linkLayerEntryPtr = linkLayerEntryPtr->lnkNextPtr;
    }
/* if none exists then malloc an entry */
    linkLayerEntryPtr = (ttLinkLayerEntryPtr)tm_kernel_malloc(
                                          (unsigned)sizeof(ttLinkLayerEntry));
    if (linkLayerEntryPtr==TM_LINK_NULL_PTR)
    {
/* if the malloc fails then return a null pointer */
        goto useEthernetUnlock;
    }

    linkLayerEntryPtr->lnkMtu = 1500;
    linkLayerEntryPtr->lnkOpenFuncPtr = tfLinkOpen;
    linkLayerEntryPtr->lnkCloseFuncPtr = tfEtherClose;
    linkLayerEntryPtr->lnkSendFuncPtr = tfEtherSend;
    linkLayerEntryPtr->lnkRecvFuncPtr = tfEtherRecv;
    linkLayerEntryPtr->lnkIoctlFuncPtr = tfEtherIoctl;
    linkLayerEntryPtr->lnkErrorFuncPtr = tfEtherError;
    linkLayerEntryPtr->lnkResolveFuncPtr = tfArpResolve;
    linkLayerEntryPtr->lnkMcastFuncPtr = tm_ether_mcast_func;
    linkLayerEntryPtr->lnkSendRequestFuncPtr = tfArpSendRequest;
    linkLayerEntryPtr->lnkNotifyFuncPtr = TM_LL_NOTIFY_FUNC_NULL_PTR;
    linkLayerEntryPtr->lnkPostFuncPtr = tfDeviceSendOnePacket;
    linkLayerEntryPtr->lnkHeaderLength = TM_ETHER_HEADER_SIZE;
    linkLayerEntryPtr->lnkLinkLayerProtocol = TM_LINK_LAYER_ETHERNET;
    linkLayerEntryPtr->lnkPhysAddrLen = TM_ETHER_ADDRESS_LENGTH;
    tm_ether_copy( tvEtherBroadcast.enuAddress,
                   linkLayerEntryPtr->lnkPhysBroadAddr );
    tm_strcpy((char TM_FAR *)(linkLayerEntryPtr->lnkNameArray),"ETHDIX");

/* Stuff it into the table */
    linkLayerEntryPtr->lnkNextPtr = tm_context(tvLinkLayerListPtr);
    tm_context(tvLinkLayerListPtr) = linkLayerEntryPtr;
useEthernetUnlock:
    tm_call_unlock(&tm_context(tvLinkLayerListLock));
    return((ttUserLinkLayer)linkLayerEntryPtr);    
/* return the link layer pointer */
}

char TM_FAR *tfGetEthernetBuffer(ttUserBufferPtr userBufferPtr)
{
    ttPacketPtr  packetPtr;
    char TM_FAR *dataPtr;

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed receive buffer to be aligned on a certain boundary.
 *
 * TM_ETHER_IP_ALIGN is added to the Ethernet
 * buffer so that the TCP/IP header is aligned on a 4-byte boundary.
 * This makes the Ethernet buffer not aligned on a TM_ETHER_HW_ALIGN
 * (4-byte, 16-byte, etc.) boundary anymore.
 *
 * Device drivers that require that the Ethernet buffer be aligned on
 * TM_ETHER_HW_ALIGN boundary, then have to subract TM_ETHER_IP_ALIGN to the
 * pointer returned by this routine.
 */
    packetPtr = tfGetSharedBuffer(
#ifdef TM_TMS320_C3_C5
                                    0,
                                    (ttPktLen)(TM_ETHER_MAX_PACKET_CRC),
#else /* !TM_TMS320_C3_C5 */
                                    TM_ETHER_HW_ALIGN,
                                    (ttPktLen)( TM_ETHER_MAX_PACKET_CRC +
                                                TM_ETHER_IP_ALIGN ),
#endif /* TM_TMS320_C3_C5 */
                                    TM_16BIT_ZERO );
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
/* Owned by the user device driver */
        packetPtr->pktUserFlags = TM_PKTF_USER_DEV_OWNS;
#ifndef TM_TMS320_C3_C5 
        if (   ((tt32Bit)packetPtr->pktLinkDataPtr)
             & (TM_ETHER_HW_ALIGN - 1) )
        {
/* Align the data area (according to TM_ETHER_HW_ALIGN) */
            packetPtr->pktLinkDataPtr = (tt8Bit TM_FAR *)
                             (    (tt32Bit)packetPtr->pktLinkDataPtr
                               & ~(TM_ETHER_HW_ALIGN - 1) );
        }
/*
 * Offset of ethernet frame to allow IP area to be long word aligned.
 */
        packetPtr->pktLinkDataPtr += TM_ETHER_IP_ALIGN;
#endif /* TM_TMS320_C3_C5 */
        dataPtr = (char TM_FAR *)packetPtr->pktLinkDataPtr;
        *userBufferPtr = (ttUserBuffer)packetPtr;
    }
    else
    {
        *userBufferPtr = (ttUserBuffer)0;
        dataPtr = (char TM_FAR *)0;
    }
    return(dataPtr);
}

/*
 * Close an Ethernet Link Layer device
 */
int tfEtherClose(void TM_FAR *interfaceId)
{
    interfaceId = interfaceId;
    return TM_LL_OKAY;
}

/*
 * Create the header for an packet destined for ethernet
 */
int tfEtherSend(ttPacketPtr packetPtr)
{
    ttEtherHeaderPtr etherHeaderPtr;
    int              retCode;
    
    
    retCode = TM_LL_OKAY;
    
/* Put the ethernet header in front of the packet */
    packetPtr->pktLinkDataLength += TM_ETHER_HEADER_SIZE;
    packetPtr->pktChainDataLength += TM_ETHER_HEADER_SIZE;
#ifdef TM_TMS320_C3_C5
    packetPtr->pktLinkDataPtr -= sizeof(ttEtherHeader);
#else /* !TM_TMS320_C3_C5 */
    packetPtr->pktLinkDataPtr -= TM_ETHER_HEADER_SIZE;
#endif /* TM_TMS320_C3_C5 */

/* Min size met? */
    if (packetPtr->pktChainDataLength < TM_ETHER_MIN_PACKET)
    {
/* Check for contiguous packet */
        if (packetPtr->pktChainDataLength == packetPtr->pktLinkDataLength)
        {
            packetPtr->pktLinkDataLength = TM_ETHER_MIN_PACKET;
            packetPtr->pktChainDataLength = TM_ETHER_MIN_PACKET;
        }
        else
        {
            tfPacketTailAdd(packetPtr, TM_ETHER_MIN_PACKET
                                       - (int)packetPtr->pktChainDataLength);
        }
    }
    if (!(packetPtr->pktSharedDataPtr->dataFlags & TM_BUF_HDR_RECYCLED))
    {
        etherHeaderPtr = (ttEtherHeaderPtr)(packetPtr->pktLinkDataPtr);
        
/* Copy the device address into the packet */
        tm_ether_copy( (packetPtr->pktDeviceEntryPtr->devPhysAddrArr),
                       (etherHeaderPtr->ethSrcAddr));
/* Copy the destination address into the packet */
        tm_ether_copy( (packetPtr->pktEthernetAddress),
                       (etherHeaderPtr->ethDstAddr));
/* Set the packet type */
        if (packetPtr->pktFlags & TM_NETWORK_LAYER_IP)
        {
            etherHeaderPtr->ethType = TM_ETHER_IP_TYPE;
        }
        else
        {
            if (packetPtr->pktFlags & TM_NETWORK_LAYER_ARP)
            {
                etherHeaderPtr->ethType = TM_ETHER_ARP_TYPE;
            }
            else
            {
/* Should never happen */
                retCode = TM_EPROTONOSUPPORT;
            }
        }
    }
    return (retCode);
}

/* 
 * Process an incoming Ethernet
 * We convert from the exposed USER API functions to the
 * Internal form since this is called from the device code
 */
int tfEtherRecv(void TM_FAR *interfaceId, void TM_FAR *bufferHandle)
{
    ttEtherHeaderPtr etherHeaderPtr;
    ttPacketPtr      packetPtr;
    ttDeviceEntryPtr devEntryPtr;
    tt8BitPtr        pktEtherAddressPtr;
    tt8BitPtr        etherHeaderAddressPtr;
    int              flags;
    int              retCode;

    retCode = TM_ENOERROR;
    packetPtr = (ttPacketPtr)bufferHandle;
    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
/* Store the device the packet came from */
    packetPtr->pktDeviceEntryPtr = devEntryPtr;
#ifdef TM_USE_DRV_SCAT_RECV
/* If Ethernet header is not contiguous, make it contiguous */
    if (tm_pkt_hdr_is_not_cont(packetPtr, TM_ETHER_HEADER_SIZE))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, TM_ETHER_HEADER_SIZE);
        if (packetPtr == (ttPacketPtr)0)
        {
            retCode = TM_ENOBUFS;
            goto etherRecvExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
/* Check the type field */
    etherHeaderPtr = (ttEtherHeaderPtr)(packetPtr->pktLinkDataPtr);
#ifdef TM_TMS320_C3_C5
    packetPtr->pktLinkDataPtr += sizeof(ttEtherHeader);
#else /* !TM_TMS320_C3_C5 */
    packetPtr->pktLinkDataPtr += TM_ETHER_HEADER_SIZE;
#endif /* TM_TMS320_C3_C5 */
    packetPtr->pktLinkDataLength -= TM_ETHER_HEADER_SIZE;
    packetPtr->pktChainDataLength -= TM_ETHER_HEADER_SIZE;
/* Copy the source ethernet address into the packet */
    pktEtherAddressPtr = packetPtr->pktEthernetAddress;
    etherHeaderAddressPtr = etherHeaderPtr->ethSrcAddr;
    tm_ether_copy(etherHeaderAddressPtr, pktEtherAddressPtr);
/*
 * Look at the ethernet destination address to check for destination
 * Ethernet broadcast/multicast.
 */
    etherHeaderAddressPtr = etherHeaderPtr->ethDstAddr;
    if (tm_ether_broadcast(etherHeaderAddressPtr))
    {
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
        devEntryPtr->devInBroadcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
        flags = TM_LL_BROADCAST_FLAG;

    }
    else
    {
        if (tm_ether_mcast(etherHeaderAddressPtr))
        {
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
            devEntryPtr->devInMulticastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
            flags = TM_LL_MULTICAST_FLAG;
        }
        else
        {
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
            devEntryPtr->devInUcastPkts++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
            flags = TM_LL_UNICAST_FLAG;
        }
    }
    switch (etherHeaderPtr->ethType)
    {
        case TM_ETHER_ARP_TYPE:
            packetPtr->pktFlags = TM_NETWORK_LAYER_ARP;
            retCode = tfArpIncomingPacket(packetPtr);
            break;
        case TM_ETHER_IP_TYPE:
            packetPtr->pktFlags = (tt16Bit)
                                               (flags | TM_NETWORK_LAYER_IP);
            tfIpIncomingPacket(packetPtr);
            break;
        default:
/* Packet Not For TRECK */
#ifdef TM_SNMP_MIB
            devEntryPtr->devInUnknownProtos++;
#endif /* TM_SNMP_MIB */
            tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
            retCode = TM_EPROTONOSUPPORT;
            break;
    }
#ifdef TM_USE_DRV_SCAT_RECV
etherRecvExit:
#endif /* TM_USE_DRV_SCAT_RECV */
    return(retCode);
}

int tfEtherIoctl(int operation)
{
    operation = operation;
    return TM_LL_OKAY;
}

int tfEtherError(int type)
{
    type = type;
    return TM_LL_OKAY;
}

#ifdef TM_IGMP

/*
 * tfEtherMcast Function description
 * tfEtherMcast adds (command == TM_LNK_ADD_MCAST) or deletes
 * (command == TM_LNK_DEL_MCAST) a group address to a list of device enabled
 * multicast addresses. This function is called with the device locked.
 *
 * 0. Initialize ioctl command flag ioctlFlag to 0.
 * 1. If IP group address is zero:
 * If command is TM_LNK_ADD_MCAST:
 * . increase devLnkMcastAllAddresses entry.
 * . if devLnkMcastAllAddresses is one, set ioctl command to
 *   TM_DEV_SET_ALL_MCAST flag.
 * else If command is TM_LNK_DEL_MCAST:
 * . decrease devLnkMcastAllEntries.
 * . if devLnkMcastAllEntries is zero, set ioctl command to
 *  TM_DEV_SET_MCAST_LIST flag.
 * 2. Else
 * 2.1 Map IP group address to an ethernet multicast address.
 * 2.2 Check that the devLnkMcastPtr is non null. If non null devLnkMcastPtr
 *     points to an array of ethernet multicast addresses, followed by an
 *     array of owner counts for those addresses; check if the ethernet
 *     multicast address has already been added to the list.
 * 2.3 If command is TM_LNK_ADD_MCAST:
 * 2.3.1 If the ethernet multicast address has already been added to the list,
 *       increase an owner count for that ethernet entry, and exit.
 * 2.3.2 If not found in the list, check if there is room in the array
 * 2.3.3 If no room in the array or null devLnkMcastPtr, allocate
 *       with tm_get_raw_buffer(Length). Length should be
 *       tvEnetMcastBlockEntries * 8 (initialized to TM_BUF_Q1_SIZE) for a
 *       first allocation, double this for a second allocation etc..
 *       but limit number of successive allocations to a globally known
 *       value tvEnetMcastMaxAllocations initialized by default to 1.
 *       If succesfull, If current devLnkMcastPtr is non nil,
 *       bcopy its content to the new buffer, and free current devLnkMcastPtr.
 *       Increase devLnkMcastAllocations field. Set devLnkAllocMcastEntries
 *       to Length/8. Make devLnkMcastPtr point to the new buffer. Owner Count
 *       array is at offset devLnkAllocMcastEntries * sizeof(ttEnetAddress).
 *       If failed to allocate, exit with TM_ENOBUFS errorcode
 * 2.3.4 Add entry and increase devMcastEntries. Set ownerCount for the entry
 *       to 1. If devLnkMcastAll is zero, set the ioctl command to
 *       TM_DEV_SET_MCAST_LIST.
 * 2.4 Else If command is TM_LNK_DEL_MCAST:
 * 2.4.1 If the ethernet multicast address has already been added to the list,
 *       decrease an owner count for that ethernet entry. If owner count is
 *       zero, decrease devMcastEntries, remove entry from the list,
 *       and move following entries in both arrays down. If owner count is
 *       zero, and If devLnkMcastAll is zero, set the ioctl command to
 *       TM_DEV_SET_MCAST_LIST.
 * END of ELSE part from 2.4
 * END of ELSE part from 2.
 * 3. If ioctl command is set call driver specific ioctl function using
 *    ioctlFlag, devLnkMcastPtr, devLnkMcastEntries.
 * Note:
 * The zero IP host group address is used only for a multicast router to
 * tell the driver to enable reception of all multicast packets (only
 * needed for a multicast router. Not implemented here.) )
 * Parameters
 * Parameter        Description
 * group Address    Multicast host group address
 * interfaceHandle  Pointer to interface to which we want to add the host
 *                  group address membership.
 * command          One of TM_LNK_ADD_MCAST, or TM_LNK_DEL_MCAST
 * 
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_ENOBUFS       Not enough memory to execute the command
 * TM_ENOENT        Entry to delete is not in the list
 * TM_EADDRNOTAVAIL Multicast bit not enabled, or address is not multicast IP
 */

int tfEtherMcast ( ttVoidPtr    interfaceHandle,
                   ttIpAddress  groupAddress,
                   int          command )
{
    ttEnetAddress       enetAddress; /* ethernet address */
    ttEnetAddressPtr    enetMcastListPtr;
    ttDeviceEntryPtr    devEntryPtr;
    tt16BitPtr          ownerCountPtr;
    unsigned            indx;
    unsigned            enetEntries;
    int                 ioctlCommand;
    int                 errorCode;
    int                 multiCast;
    int                 numberAllocations;
    int                 numberEntriesToMove;
    tt8Bit              needAllocate;
    tt8Bit              addEntry;

    errorCode = TM_ENOERROR;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    ownerCountPtr = (tt16BitPtr)0;
    ioctlCommand = 0;
    if (tm_ip_zero(groupAddress))
    {
/* No specific group address */
        if (command == TM_LNK_ADD_MCAST)
/* Enable reception of all multicast addresses */
        {
            devEntryPtr->devLnkMcastAllAddresses++;
            if (devEntryPtr->devLnkMcastAllAddresses == 1)
/* First time all multicast addressses are enabled */
            {
                ioctlCommand = TM_DEV_SET_ALL_MCAST;
            }
        }
        else
        {
            if (    (command == TM_LNK_DEL_MCAST)
                 && (devEntryPtr->devLnkMcastAllAddresses != 0) )
            {
                devEntryPtr->devLnkMcastAllAddresses--;
                if (devEntryPtr->devLnkMcastAllAddresses == 0)
                {
/*
 * No more enabling all ethernet addresses. Only enable reception of
 * specific multicast address in the list.
 */
                    ioctlCommand = TM_DEV_SET_MCAST_LIST;
                }
            }
        }
    }
    else
/* Specific group address */
    {
/* Map IP group address to an ethernet multicast address. */
        multiCast = tfIpBroadMcastToLan( groupAddress, devEntryPtr,
                                         TM_8BIT_ZERO, enetAddress );
        if (multiCast == TM_ETHER_MULTI)
/* Valid multicast address, and device is multicast enabled */
        {
            addEntry = TM_8BIT_ZERO;
            needAllocate = TM_8BIT_ZERO;
/* Pointer to list of Ethernet multicast entries */
            enetMcastListPtr = (ttEnetAddressPtr)
                                                (devEntryPtr->devLnkMcastPtr);
/* Number of Ethernet multicast entries */
            enetEntries = (unsigned)devEntryPtr->devLnkMcastEntries;
            indx = 0;
            if (enetMcastListPtr != (ttEnetAddressPtr)0)
/* List of Ethernet multicast entries previously allocated */
            {
                ownerCountPtr = devEntryPtr->devLnkMcastOwnerCountPtr;
                if (ownerCountPtr == (tt16BitPtr)0)
                {
#ifdef TM_ERROR_CHECKING
                    tfKernelError( "tfEtherMcast",
                                   "Corrupted device Link Mcast Pointer");
#endif /* TM_ERROR_CHECKING */
                }
                else
                {
/*
* devLnkMcastPtr points to an array of ethernet multicast addresses,
* followed by an array of owner counts for those addresses; check if the
* ethernet multicast address has already been added to the list.
*/
                    while ( indx < enetEntries )
                    {
                        if ( tm_ether_match( enetMcastListPtr[indx],
                                             enetAddress ) )
                        {
                            break;
                        }
                        indx++;
                    }
                    if (indx < enetEntries)
/* Found one entry. Increase/decrease the owner count */
                    {
                        if (command == TM_LNK_DEL_MCAST)
                        {
                            ownerCountPtr[indx] = (tt16Bit)
                                                  (ownerCountPtr[indx] - 1);
                            if (ownerCountPtr[indx] == TM_16BIT_ZERO)
                            {
/* Delete entry and move all mcast entries and owner count entries down */
                                numberEntriesToMove = 
                                             (int)(enetEntries - indx - 1);
                                if (numberEntriesToMove != 0)
                                {
                                    tm_bcopy( (enetMcastListPtr+indx+1),
                                              (enetMcastListPtr+indx),
                                                sizeof(ttEnetAddress)
                                              * (unsigned)numberEntriesToMove );
                                    tm_bcopy( &ownerCountPtr[indx+1],
                                              &ownerCountPtr[indx],
                                                sizeof(tt16Bit)
                                              * (unsigned)numberEntriesToMove );
                                }
                                if (devEntryPtr->devLnkMcastAllAddresses == 0)
                                {
/*
 * All ethernet addresses not enabled. Only enable reception of
 * specific multicast address in the list.
 */
                                    ioctlCommand = TM_DEV_SET_MCAST_LIST;
                                }
                                devEntryPtr->devLnkMcastEntries = (tt16Bit)
                                                          (enetEntries - 1);
                            }
                        }
                        else
                        {
                            ownerCountPtr[indx] = (tt16Bit)
                                                   (ownerCountPtr[indx] + 1);
                        }
                    }
                    else
/* Did not find an entry in the list of Ethernet multicast addresses */
                    {
                        if (command == TM_LNK_DEL_MCAST)
/* Entry to delete was not found */
                        {
                            errorCode = TM_ENOENT;
                        }
                        else
/* command == TM_LNK_ADD_MCAST. Need to add a brand new entry */
                        {
                            if (   enetEntries
                                 < (unsigned)
                                      devEntryPtr->devLnkMcastAllocEntries )
/* Room for it */
                            {
                                addEntry = TM_8BIT_YES;
                            }
                            else
                            {
/* Reallocation */
                                needAllocate = TM_LNK_MCAST_REALLOCATION;
                            }
                        }
                    }
                }
            }
            else
            {
/* Empty list of Ethernet Mcast addresses */
                if (command == TM_LNK_DEL_MCAST)
                {
/* ENOENT error */
                    errorCode = TM_ENOENT;
                }
                else
                {
/* Allocate */
                    needAllocate = TM_LNK_MCAST_ALLOCATION;
                }
            }
            if (needAllocate != TM_8BIT_ZERO)
/* No room for it. Allocate entries */
            {
                errorCode = TM_ENOBUFS;
                numberAllocations = (int)devEntryPtr->devLnkMcastAllocations;
                if (   numberAllocations
                     < tm_context(tvEnetMcastMaxAllocations) )
                {
                    numberAllocations++;
                    enetMcastListPtr =
                        (ttEnetAddressPtr) tm_get_raw_buffer(
                                (unsigned)tm_context(tvEnetMcastBlockEntries)
                                *  8 * (unsigned)numberAllocations );
                    if (enetMcastListPtr != (ttEnetAddressPtr)0)
                    {
                        errorCode = TM_ENOERROR;
                        devEntryPtr->devLnkMcastAllocEntries = (tt16Bit)
                           (   devEntryPtr->devLnkMcastAllocEntries
                             + (tt16Bit)tm_context(tvEnetMcastBlockEntries) );
                        devEntryPtr->devLnkMcastAllocations =
                                                    (tt8Bit)numberAllocations;
                        ownerCountPtr = (tt16BitPtr)(ttVoidPtr)
                                        (enetMcastListPtr+
                                        devEntryPtr->devLnkMcastAllocEntries);
                        if (needAllocate == TM_LNK_MCAST_REALLOCATION)
/* Need to copy current entries */
                        {
                            tm_bcopy( devEntryPtr->devLnkMcastPtr,
                                      enetMcastListPtr,
                                      enetEntries * sizeof(ttEnetAddress) );
                            tm_bcopy( devEntryPtr->devLnkMcastOwnerCountPtr,
                                      ownerCountPtr,
                                      enetEntries * sizeof(tt16Bit) );

/* Free previously allocated block */
                            tm_free_raw_buffer( (ttRawBufferPtr)
                                                devEntryPtr->devLnkMcastPtr );
                        }
                        devEntryPtr->devLnkMcastPtr = enetMcastListPtr;
                        devEntryPtr->devLnkMcastOwnerCountPtr = ownerCountPtr;
                        addEntry = TM_8BIT_YES;
                    }
                }
            }
            if (addEntry != TM_8BIT_ZERO)
            {
/* 
 * PC-LINT: If addEntry is non null, then enetMcastListPtr, 
 * and onwerCountPtr are non null 
 */
/* Room to copy the entry */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(enetMcastListPtr)
#endif/* TM_LINT */
                tm_ether_copy( enetAddress,
                               (ttVoidPtr)(enetMcastListPtr+enetEntries) );
#ifdef TM_LINT
LINT_NULL_PTR_END(enetMcastListPtr)
#endif/* TM_LINT */
                devEntryPtr->devLnkMcastEntries++;
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(ownerCountPtr)
#endif/* TM_LINT */
                ownerCountPtr[enetEntries] = 1;
#ifdef TM_LINT
LINT_NULL_PTR_END(ownerCountPtr)
#endif/* TM_LINT */
                if (devEntryPtr->devLnkMcastAllAddresses == 0)
                {
/*
 * All ethernet addresses not enabled. Only enable reception of
 * specific multicast address in the list.
 */
                    ioctlCommand = TM_DEV_SET_MCAST_LIST;
                }
            }
        }
        else
        {
            errorCode = TM_EADDRNOTAVAIL;
        }
    }
    if (ioctlCommand != 0)
    {
        if ( devEntryPtr->devIoctlFuncPtr != (ttDevIoctlFuncPtr)0 )
        {
            errorCode = (*devEntryPtr->devIoctlFuncPtr)(
                                     (ttUserInterface)devEntryPtr,
                                     ioctlCommand,
                                     (ttVoidPtr)(devEntryPtr->devLnkMcastPtr),
                                     (int)devEntryPtr->devLnkMcastEntries );
        }
    }
    return errorCode;
}

#endif /* TM_IGMP */
