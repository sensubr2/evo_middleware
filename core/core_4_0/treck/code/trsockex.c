/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck Extentions to the BSD interface
 *
 * Filename: trsockex.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date:        $Date:   Oct 17 2002 09:26:42  $
 * Author:
 * Version:     $Revision:   1.6  $
 * Release:     $ProjectRevision: 3.0.1.22 $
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


/*
 * Local macros
 */
/* Supress unreferenced macro error for PC-LINT */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_BASE_USER_PORT)
#endif/* TM_LINT */

/*
 * Tap points for the different vectors
 * are chosen to give the highest level of entropy
 * in generating a sequence of random numbers
 */
#define TM_RAND_V1T1 4
#define TM_RAND_V1T2 15
#define TM_RAND_V2T1 2
#define TM_RAND_V2T2 11

#define TM_BASE_USER_PORT IPPORT_RESERVED

/*
 * Local functions
 */

/* Make sure that seed is not 0, or 0xFFFF */
static unsigned short tfRandCheck(unsigned short seed);
/* Generate new values for tvVector1, tvVector2 */
static void tfRandNew (void);

/*
 * Initialize 
 */
void tfSocketInit(tt32Bit maxSockets)
{
    unsigned int allocSize;

    tm_context(tvSocketSearchIndex) = TM_UL(0);
    if (maxSockets >= (tt32Bit)TM_SOC_NO_INDEX)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfSocketInit",
                      "FATAL: cannot have more than 32766 sockets");
#endif
        tm_thread_stop;
    }
    allocSize = (unsigned int)( maxSockets * sizeof(ttSocketEntryPtr) );
    tm_context(tvSocketArray) =
                    (ttSocketEntryPtrPtr)tm_kernel_malloc(allocSize);
    if (tm_context(tvSocketArray) == TM_SOCKET_ENTRY_NULL_PTRPTR)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfSocketInit","FATAL: Unable to malloc socket table");
#endif
        tm_thread_stop;
    }
    else
    {
/* Make sure that the socket entry pointers are null in socket array */
        tm_bzero((ttVoidPtr)tm_context(tvSocketArray), allocSize);
    }
    allocSize = (unsigned int)(maxSockets*sizeof(tt16Bit));
    tm_context(tvSocketErrorArray) = (tt16BitPtr)
                                         tm_kernel_malloc(allocSize);
    if (tm_context(tvSocketErrorArray) == (tt16BitPtr)0)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfSocketInit",
                      "FATAL: Unable to malloc socket error table");
#endif
        tm_thread_stop;
    }
    else
    {
/* Make sure that the socket entry pointers are null in socket array */
        tm_bzero((ttVoidPtr)tm_context(tvSocketErrorArray), allocSize);
    }
    tm_context(tvErrorCode) = TM_ENOERROR;
#ifdef TM_LOCK_NEEDED
/* Socket array lock */
    tm_bzero((ttVoidPtr)&tm_context(tvSocketArrayLock),sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
}

void tfSocketErrorRecord (int socketDescriptor, int errorCode)
{
    if ((tt32Bit)socketDescriptor >= tm_context(tvMaxNumberSockets))
    {
        tm_context(tvErrorCode) = errorCode;
    }
    else
    {
        tm_context(tvSocketErrorArray)[socketDescriptor] = (tt16Bit)errorCode;
    }
    IpSetLastError(errorCode); /* Backward compatibility with RTIP stack */
}


/*
 * Primitive socket send routine used by sendto and send
 * for any supported protocol
 */
int tfSocketSend(ttSocketEntryPtr socketEntryPtr,
                 ttPacketPtr      packetPtr, 
                 ttPktLen         bufferLength,
                 int              flags)
{
    ttSharedDataPtr pktShrDataPtr;
    int             protocolNumber;
    int             errorCode;
#define tcpVectPtr  ((ttTcpVectPtr)socketEntryPtr)
    
/* User no longer owns the zero copy buffer */
    packetPtr->pktUserFlags &= ~TM_PKTF_USER_OWNS;
    protocolNumber = socketEntryPtr->socProtocolNumber;
/*
 * Decrease the amount of space left in the send queue by the bytes
 * copied in.
 */
    socketEntryPtr->socSendQueueBytes += (tt32Bit)bufferLength;
    if (protocolNumber == IP_PROTOTCP)
    {
/*
 * For TCP, a socket entry pointer should not be kept in the shared
 * data area to update the send queue when the packet is freed up,
 * since this work will be done instead by the TCP code when an ACK arrives.
 */
/* Queue the data */
        if (socketEntryPtr->socSendQueueNextPtr == TM_PACKET_NULL_PTR)
        {
/* This is the only packet on the send queue */
            socketEntryPtr->socSendQueueNextPtr = packetPtr;
        }
        else
        {
/* Put it at the end of the list */
/* The assumption is that the user only sends one link at a time */
            socketEntryPtr->socSendQueueLastPtr->pktLinkNextPtr = packetPtr;
        }
        socketEntryPtr->socSendQueueLastPtr = packetPtr;
        if (flags & MSG_OOB)
        {
/* Only store OOB flag in pktFlags */
            packetPtr->pktFlags |= MSG_OOB;
/* Update SND.UP to point to last byte of urgent data (RFC1122). */
            tcpVectPtr->tcpsSndUp = tcpVectPtr->tcpsSndUna +
                                    socketEntryPtr->socSendQueueBytes - 1;
            tcpVectPtr->tcpsFlags2 |= TM_TCPF2_PROBE_OOB;
        }
        if (tcpVectPtr->tcpsState >= TM_TCPS_ESTABLISHED)
        {
            errorCode = tfTcpSendPacket(tcpVectPtr);
        }
        else
        {
/* Just queue the packet for later transmission */
            errorCode = TM_ENOERROR; 
        }
    }
    else /* UDP, ICMP, IGMP */
    {
/*
 * We don't queue for UDP or ICMP, rather we update the send queue bytes count
 * and initialize a pointer to the socket from the shared data.
 * When the shared data is freed up, the freeing code will update
 * the send queue bytes count.
 */
        pktShrDataPtr = packetPtr->pktSharedDataPtr;
/* checkout the socket entry because the packet->data has a copy of it */
        tm_socket_checkout(socketEntryPtr);
        pktShrDataPtr->dataFlags |= TM_BUF_USER_SEND;
        pktShrDataPtr->dataSocketEntryPtr = socketEntryPtr;
        if (protocolNumber == IP_PROTOUDP)
        {
            errorCode = tfUdpSendPacket(socketEntryPtr, packetPtr);
        }
        else
        {
            errorCode = tfRawSendPacket(socketEntryPtr, packetPtr);
        }
    }
    return (errorCode);
#undef tcpVectPtr
}

void tfSocketNotify(ttSocketEntryPtr socketEntryPtr,
                    int              selectFlags,
                    int              socCBFlags,
                    int              errorCode)
{
    ttUserSocketCBFuncPtr       socketCBFuncPtr;
    ttUserSocketCBParamFuncPtr  socketCBParamFuncPtr;
    ttVoidPtr                   socketApiEntryPtr;
    int                         socketCBParamOn;
    int                         socketDescriptor;

    if ( socketEntryPtr->socIndex != TM_SOC_NO_INDEX )
    {
        if (errorCode != TM_ENOERROR)
        {
            if (selectFlags & TM_SELECT_READ)
            {
/* Read error */
                socketEntryPtr->socRecvError = (tt16Bit)errorCode;
            }
            if (selectFlags & TM_SELECT_WRITE)
            {
/* Write error */
                socketEntryPtr->socSendError = (tt16Bit)errorCode;
            }
        }
        socCBFlags = socCBFlags & (int)socketEntryPtr->socCBFlags;
        if (socCBFlags != 0)
        {
            socketDescriptor = (int)socketEntryPtr->socIndex;
            socketCBParamOn =
                        ((int)socketEntryPtr->socFlags) & TM_SOCF_CB_PARAM_ON;
            if (socketCBParamOn == 0)
            {
                socketCBFuncPtr = socketEntryPtr->socUserCBFuncPtr;
#ifdef TM_ERROR_CHECKING
                if (socketCBFuncPtr == (ttUserSocketCBFuncPtr)0)
                {
                    tfKernelError("tfSocketNotify",
                                  "Null CB function with non zero CB flags");
                }
#endif /* TM_ERROR_CHECKING */
/* for compiler */
                socketCBParamFuncPtr = (ttUserSocketCBParamFuncPtr)0;
                socketApiEntryPtr = (ttVoidPtr)0;
            }
            else
            {
                socketCBParamFuncPtr = socketEntryPtr->socUserCBParamFuncPtr;
                socketApiEntryPtr = socketEntryPtr->socApiEntryPtr;
#ifdef TM_ERROR_CHECKING
                if (socketCBParamFuncPtr == (ttUserSocketCBParamFuncPtr)0)
                {
                    tfKernelError("tfSocketNotify",
                             "Null CB param function with non zero CB flags");
                }
#endif /* TM_ERROR_CHECKING */
                socketCBFuncPtr = (ttUserSocketCBFuncPtr)0; /* for compiler */
            }
            tm_unlock(&socketEntryPtr->socLockEntry);
            if (socketCBParamOn)
            {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(socketCBParamFuncPtr)
#endif/* TM_LINT */
                (*socketCBParamFuncPtr)( socketDescriptor,
                                         socketApiEntryPtr,
                                         socCBFlags );
#ifdef TM_LINT
LINT_NULL_PTR_END(socketCBParamFuncPtr)
#endif/* TM_LINT */
            }
            else
            {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(socketCBFuncPtr)
#endif/* TM_LINT */
                (*socketCBFuncPtr)(socketDescriptor, socCBFlags);
#ifdef TM_LINT
LINT_NULL_PTR_END(socketCBFuncPtr)
#endif/* TM_LINT */
            }
            tm_lock_wait(&socketEntryPtr->socLockEntry);
        }
    }
#ifdef TM_PEND_POST_NEEDED
/*
 * check for select notification 
 */
    if (    ( socketEntryPtr->socIndex != TM_SOC_NO_INDEX )
         && ( socketEntryPtr->socSelectFlags & selectFlags )
         && (    socketEntryPtr->socSelectPendEntryPtr
              != TM_PEND_ENTRY_NULL_PTR ) )
    {
/*
 * Post with no error, since a read error or write error registers as
 * a select read or write event
 */
        tm_post(socketEntryPtr->socSelectPendEntryPtr,
                &socketEntryPtr->socLockEntry,
                0);
    }
/*
 * Check for read notification. We recheck the index since socket was
 * possibly unlocked/locked
 */
    if (   (socketEntryPtr->socIndex != TM_SOC_NO_INDEX)
        && (selectFlags & TM_SELECT_READ) )
    {
/* Post on any non select pending read thread */
         tm_post(&socketEntryPtr->socRecvPendEntry,
                 &socketEntryPtr->socLockEntry,
                 errorCode);
    }
/*
 * Check for write notification. We recheck the index since socket was
 * possibly unlocked/locked
 */
    if (   (socketEntryPtr->socIndex != TM_SOC_NO_INDEX)
        && (selectFlags & TM_SELECT_WRITE) )
    {
/* Post on any non select pending write thread */
        tm_post(&socketEntryPtr->socSendPendEntry,
                &socketEntryPtr->socLockEntry,
                errorCode);
    }
#else /* !TM_PEND_POST_NEEDED */
    selectFlags = selectFlags;
#endif /* TM_PEND_POST_NEEDED */
}

/*
 * Process an incoming packet
 * Returns bytes queued or success or
 * TM_ERROR when socket is not found
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(curLastPacketPtr)
#endif/* TM_LINT */
int tfSocketIncomingPacket(ttSocketEntryPtr socketEntryPtr,
                            ttPacketPtr      packetPtr)
{
#define tcpVectPtr  ((ttTcpVectPtr)socketEntryPtr)
    ttSharedDataPtr         pktShrDataPtr;
    ttPacketPtr             lastPacketPtr;
    ttPacketPtr             curLastPacketPtr;
    ttPacketPtr             newPacketPtr;
#ifdef TM_ARP_UPDATE_ON_RECV
    ttRteEntryPtr           rtePtr;
#endif /* TM_ARP_UPDATE_ON_RECV */
    ttPktLen                blockSize;
    ttPktLen                leftOverBytes;
    ttPktLen                bufferLength;
    tt8Bit                  protocol;
    tt32Bit                 bytesAvailableInQueue;
    tt8Bit                  needFree;
    int                     errorCode;

    protocol = socketEntryPtr->socProtocolNumber;
    needFree = TM_8BIT_ZERO;
    errorCode = TM_ENOERROR;
    bytesAvailableInQueue = tm_soc_recv_left(socketEntryPtr);
/* Is the socket ready for data */
    if (socketEntryPtr->socProtocolNumber != IP_PROTOTCP)
/* Datagram protocol */
    {
/* Check to make sure that we have room for the packet */
        if (bytesAvailableInQueue < packetPtr->pktChainDataLength)
        { 
/* Datagram Protocol. */
            needFree = TM_8BIT_YES;
            errorCode = TM_ENOBUFS;
            goto socketIncomingExit;
        }

#ifdef TM_ARP_UPDATE_ON_RECV
/*
 * If this socket has an associated ARP entry, refresh the ARP cache entry.
 * This prevents the stack from sending ARP requests every 10 minutes
 * on an active ARP entry, i.e. an ARP entry for a destination IP address 
 * that the stack is actively sending to, which is unnecessary if
 * there is incoming traffic from the peer, and if this check is enabled. 
 * Non-TCP traffic (UDP, ICMP, etc) is covered here.  ARP cache entries
 * are renewed due to TCP traffic in tfTcpIncomingPacket.
 */
        rtePtr = socketEntryPtr->socRteCacheStruct.rtcRtePtr;
        if (    (rtePtr != TM_RTE_NULL_PTR) 
             && tm_16bit_one_bit_set( rtePtr->rteFlags2, TM_RTE2_UP ))
        {
            if ( tm_16bit_one_bit_set (rtePtr->rteFlags, TM_RTE_INDIRECT) )
            {
                rtePtr = rtePtr->rteClonedPtr;
            }

            if (    tm_16bit_all_bits_set( rtePtr->rteFlags,
                                           (   TM_RTE_ARP | TM_RTE_CLONED 
                                             | TM_RTE_LINK_LAYER) )
/* Don't modify static ARP entries */
                 && (rtePtr->rteTtl != TM_RTE_INF) 
/* 
 * Verify that the source Ethernet address of the incoming packet matches that
 * of the ARP cache entry.
 */
                 && (tm_ether_match(rtePtr->rteHSEnetAdd,
                                    packetPtr->pktEthernetAddress)) )
            {
/* Use a critical section to prevent the timer from removing the entry */
                tm_kernel_set_critical;
                rtePtr->rteTtl = tm_context(tvArpTimeout);
                tm_kernel_release_critical;      
            }
        }    
#endif /* TM_ARP_UPDATE_ON_RECV */
    }
    else /* TCP protocol */
    {
#ifdef TM_ERROR_CHECKING
        if (bytesAvailableInQueue < packetPtr->pktChainDataLength)
        {
/* This should not happen, since we trim the data in TCP */
            tfKernelError("tfSocketIncomingSocket",
                          "Data improperly trimmed in TCP");
        }
#endif /* TM_ERROR_CHECKING */
/* Clean up empty first link (due to retransmission, or reassembly, or FIN) */
        if (packetPtr->pktLinkDataLength == 0)
        {
            lastPacketPtr = packetPtr->pktLinkNextPtr;
            if (lastPacketPtr != TM_PACKET_NULL_PTR)
            {
                lastPacketPtr->pktChainDataLength =
                                                packetPtr->pktChainDataLength;
                tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
                packetPtr = lastPacketPtr;
            }
            else
            {
                needFree = TM_8BIT_YES;
/* Empty packet. Probably FIN */
                goto socketIncomingExit;
            }
        }
    }
/* Update the queue Count */
    socketEntryPtr->socRecvQueueBytes +=
                                       (tt32Bit)packetPtr->pktChainDataLength;
/* Update the recv call back count */
    if (   (packetPtr->pktChainDataLength == packetPtr->pktLinkDataLength)
        || (protocol != IP_PROTOTCP) )
    {
/* Update the fields for this one link */
        lastPacketPtr = packetPtr;
    }
    else
    {
/* Walk the chain to find last packet */
        lastPacketPtr = packetPtr;
        while (lastPacketPtr->pktLinkNextPtr != TM_PACKET_NULL_PTR)
        {
            lastPacketPtr = lastPacketPtr->pktLinkNextPtr;
        }
    }
/* Queue the data in the receive queue */
    if (socketEntryPtr->socReceiveQueueNextPtr == TM_PACKET_NULL_PTR)
    {
/* First Packet in the receive queue */
        socketEntryPtr->socReceiveQueueNextPtr = packetPtr;
    }
    else
    {
        curLastPacketPtr = socketEntryPtr->socReceiveQueueLastPtr;
#ifdef TM_ERROR_CHECKING
        if (curLastPacketPtr == TM_PACKET_NULL_PTR)
        {
            tfKernelError("tfSocketIncoming", "recv queue corrupted");
        }
#endif /* TM_ERROR_CHECKING */
/* current packet block size */
        if ( tm_16bit_bits_not_set(
                                curLastPacketPtr->pktSharedDataPtr->dataFlags,
                                TM_BUF_USER_DEVICE_DATA) )
        {
            pktShrDataPtr = packetPtr->pktSharedDataPtr;
            blockSize = (ttPktLen)
                (tm_byte_count( pktShrDataPtr->dataBufLastPtr 
                               - pktShrDataPtr->dataBufFirstPtr ));
        }
        else
        {
/* We don't know user device buffer block size */
            blockSize = 0;
        }
        if (protocol == IP_PROTOTCP)
        {
            bufferLength = packetPtr->pktLinkDataLength;
/*
 * If packet utilization is below threshold, current packet is not
 * fragmented and TM_TCP_PACKET is not set. (Note that if packet utilization
 * is small, the packet is probably not fragmented, but we just double check).
 */
            if (((bufferLength * (socketEntryPtr->socRecvCopyFraction))
                 <= blockSize )
                && ( lastPacketPtr == packetPtr )
                && tm_16bit_bits_not_set(
                    tcpVectPtr->tcpsFlags, TM_TCPF_PACKET))
            {
/* compute block size of previous packet */
                leftOverBytes = (ttPktLen)
                    (tm_byte_count(
                        curLastPacketPtr->pktSharedDataPtr->dataBufLastPtr
                        - curLastPacketPtr->pktLinkDataPtr ) );
                leftOverBytes = (ttPktLen)
                                    (   leftOverBytes
                                      - curLastPacketPtr->pktLinkDataLength );
                if (bufferLength > leftOverBytes)
                {
/* partial copy */
                    bufferLength = leftOverBytes;
                }
                else
                {
/* Our packet fits in */
                    needFree = TM_8BIT_YES;
                }
                if (bufferLength != 0)
                {
                    tm_bcopy( packetPtr->pktLinkDataPtr,
                                curLastPacketPtr->pktLinkDataPtr 
                              + tm_packed_byte_count(
                                        curLastPacketPtr->pktLinkDataLength),
                             (unsigned)tm_packed_byte_count(bufferLength) );
                    curLastPacketPtr->pktLinkDataLength += bufferLength;
                    packetPtr->pktLinkDataLength -= bufferLength;
                    packetPtr->pktLinkDataPtr += 
                                          tm_packed_byte_count(bufferLength);
                }
            }
            if (needFree == TM_8BIT_ZERO)
            {
/*
 * We are queueing the incoming buffer to the receive queue.
 * (For TCP we just use the link data pointer)
 */
                curLastPacketPtr->pktLinkNextPtr = packetPtr;
            }
            else
            {
                lastPacketPtr = curLastPacketPtr;
            }
        }
        else
/*
 * For all others we need to preserve the datagram boundary so we use the
 * chain
 */
        {
            bufferLength = packetPtr->pktChainDataLength;
/* If length is below fraction usage. */
            if (    (bufferLength * (socketEntryPtr->socRecvCopyFraction))
                 <= blockSize )
            {
                newPacketPtr = tfGetSharedBuffer(0,
                                                 bufferLength,
                                                 TM_16BIT_ZERO);
                if (newPacketPtr != TM_PACKET_NULL_PTR)
                {
                    needFree = TM_8BIT_YES;
                    tfCopyPacket(packetPtr, newPacketPtr);
                    lastPacketPtr = newPacketPtr;
                }
            }
            curLastPacketPtr->pktChainNextPtr = lastPacketPtr;
        }
    }
/* Update last packet in the receive queue */
    socketEntryPtr->socReceiveQueueLastPtr = lastPacketPtr;
socketIncomingExit:
    if (needFree != TM_8BIT_ZERO)
    {
        tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
    }
    return errorCode;
#undef tcpVectPtr
}
#ifdef TM_LINT
LINT_NULL_PTR_END(curLastPacketPtr)
#endif/* TM_LINT */

/*
 * Check to see if a socket is valid, if so then lock it
 */
ttSocketEntryPtr tfSocketCheckValidLock(int socketDescriptor)
{
    ttSocketEntryPtr socketEntryPtr;

/* PARAMETER CHECK */
    if ((tt32Bit)socketDescriptor >= tm_context(tvMaxNumberSockets))
    {
        socketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
        goto checkSocketFinish;
    }

/* LOCK the array to get the entry */
    tm_lock_wait(&tm_context(tvSocketArrayLock));
    socketEntryPtr = tm_context(tvSocketArray)[socketDescriptor];

/* Check the socket descriptor to see if it is valid */
    if ( (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR) )
    {
        goto checkSocketUnlockFinish;
    }

/* LOCK the socket entry */
    tm_lock_wait(&(socketEntryPtr->socLockEntry));
    if (tm_16bit_bits_not_set(socketEntryPtr->socFlags, TM_SOCF_OPEN))
    {
/* Socket in the process of being closed */
        tm_call_unlock(&socketEntryPtr->socLockEntry);
        socketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
    }
    else
    {
        tm_socket_checkout(socketEntryPtr);
    }
checkSocketUnlockFinish:
/* UNLOCK the array */
    tm_unlock(&tm_context(tvSocketArrayLock));
checkSocketFinish:
    return (socketEntryPtr);
}

/*
 * Common exit code for socket function calls.
 * 1. Checkin and unlock socket if socket entry pointer non null
 * 2. If errorCode non zero, register it in socket user error number,
 *    and return TM_SOCKET_ERROR, so that the user can check it,
 *    otherwise return retCode parameter to the user.
 */
int tfSocketReturn(ttSocketEntryPtr socketEntryPtr,
                   int              socketDescriptor,
                   int              errorCode,
                   int              retCode)
{
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        tm_socket_checkin_unlock(socketEntryPtr);
    }
    if (errorCode != TM_ENOERROR)
    {
/* Record the socket error for socketDescriptor */
        tfSocketErrorRecord(socketDescriptor, errorCode);
        retCode = TM_SOCKET_ERROR;
    }
    return (retCode);
}

/* Insert a locked socket entry into the socket array */
int tfSocketArrayInsert(ttSocketEntryPtr socketEntryPtr)
{
    int     indx;
    int     numberSearches;
    int     firstIndex;
    tt32Bit lastIndex;

/* LOCK the socket array */
    tm_call_lock_wait(&tm_context(tvSocketArrayLock));

/* Find the first empty slot. Search from last used slot. */
    firstIndex = (int)tm_context(tvSocketSearchIndex);
    lastIndex = tm_context(tvMaxNumberSockets);
    numberSearches = 0;
    do
    {
        for ( indx = firstIndex ;
              (    ( (tt32Bit)indx < lastIndex )
                && (    tm_context(tvSocketArray)[indx]
                     != TM_SOCKET_ENTRY_NULL_PTR ) ) ;
              indx++ )
        {
            ;
        }
        if ((tt32Bit)indx != lastIndex)
        {
/* Found an empty slot. */
            break;
        }
/* Wrap around situation. Search from beginning of the array. */
        firstIndex = 0;
        lastIndex = tm_context(tvSocketSearchIndex);
        numberSearches++;
    }
    while (numberSearches < 2);

    if ((tt32Bit)indx != lastIndex)
    {
/* Start next search at indx + 1 */
        tm_context(tvSocketSearchIndex) = (tt32Bit)((tt32Bit)indx + 1);
        if (tm_context(tvSocketSearchIndex) == tm_context(tvMaxNumberSockets))
/* Wrap around */
        {
            tm_context(tvSocketSearchIndex) = 0UL;
        }
        tm_context(tvSocketArray)[indx] = socketEntryPtr;
        socketEntryPtr->socIndex = (tt16Bit)indx;
/* Socket is opened */
        socketEntryPtr->socFlags |= TM_SOCF_OPEN;
/* Increase ownership for array insertion */
        socketEntryPtr->socOwnerCount++;
    }
    else
    {
        indx = TM_SOC_NO_INDEX;
    }
/* UNLOCK the socket array */
    tm_call_unlock(&tm_context(tvSocketArrayLock));
    return indx;
}
  
/* Remove socket entry from the array */
void tfSocketArrayDelete (ttSocketEntryPtr socketEntryPtr)
{
/*
 * Mark it as deleted to prevent critical windows, since we are
 * unlocking the entry below to prevent deadlock with array lock
 */
    if (tm_16bit_one_bit_set(socketEntryPtr->socFlags, TM_SOCF_OPEN))
    {
        socketEntryPtr->socFlags &= ~(TM_SOCF_OPEN|TM_SOCF_CLOSING);
/* Unlock socket entry to prevent deadlock with the array */
        tm_call_unlock(&socketEntryPtr->socLockEntry);
/* Lock the array */
        tm_call_lock_wait(&tm_context(tvSocketArrayLock));
/* Reset the socket array slot (socket is closed to the user) */
        tm_context(tvSocketArray)[socketEntryPtr->socIndex] = 
                                                       TM_SOCKET_ENTRY_NULL_PTR;
/* UNLOCK the array */
        tm_call_unlock(&tm_context(tvSocketArrayLock));
        tfSocketDecreaseOpenSockets();
/* Re-lock the socketentry */
        tm_call_lock_wait(&socketEntryPtr->socLockEntry);
/* Reset routing entry cache */
        tfRtCacheReset(&socketEntryPtr->socRteCacheStruct, (tt16Bit)0xFFFF);
/* Reset the index (socket is closed to the user) */
        socketEntryPtr->socIndex = TM_SOC_NO_INDEX;
/* for array ownership */
        socketEntryPtr->socOwnerCount--;
    }
}

/* 
 * Seed the Random Port Number Generator
 */
void tfRandSeed (unsigned short seed1, unsigned short seed2)
{
    seed1 = tfRandCheck(seed1);
    seed2 = tfRandCheck(seed2);
    tm_context(tvVector1) = seed1;
    tm_context(tvVector2) = seed2;
}


/*
 * Generate a random 32Bit Number
 */
tt32Bit tfGetRandom (void)
{
    tt32Bit result;

    tfRandNew(); /* Generate new values for tvVector1, and tvVector2 */
    result = TM_UL(0);
    result |= (tt32Bit)tm_context(tvVector1) & 0xFFFF;
    result |= ((tt32Bit)tm_context(tvVector2) & 0xFFFF) << 16;
    return (result);
}

/*
 * Generate a random unique port number and insert into tree
 */
ttIpPort tfRandPortInsert (ttSocketEntryPtr socketEntryPtr, tt16Bit flag)
{
             ttIpPort result;
             ttIpPort portNumber;
             ttIpPort savedPortNumber;
             tt16Bit  randomNumber;
    unsigned int      i;
             int      retCode;

    tfRandNew(); /* Generate new values for tvVector1, and tvVector2 */
    i = 0;
    randomNumber = tm_context(tvVector1);
    savedPortNumber = socketEntryPtr->socOurLayer4Port;
/* Assume failure */
    retCode = TM_SOC_RB_ALREADY;
    do
    {
/* Random ports must ALWAYS be in the range 0x8000 - 0xfffe (32768 - 65534) */
#ifdef TM_TMS320_C3
        /*everything is 32bit, so mask off leftmost 2 bytes*/
        result = (ttIpPort)( (randomNumber | 0x8000) & 0xFFFF );
#else /* TM_TMS320_C3 */
        result = (ttIpPort)( randomNumber | 0x8000 );
#endif /* TM_TMS320_C3 */
        tm_htons(result, portNumber);

        if (result != TM_WILD_PORT)
/* TM_WILD_PORT (65535) is reserved (used to listen on all ports) */
        {
            socketEntryPtr->socOurLayer4Port = portNumber;
            retCode = tfSocketTreeInsert( socketEntryPtr,
                                          flag );
        }
        randomNumber++;
    }
    while (     (retCode != TM_SOC_RB_OKAY)
            &&  (i++ <= (unsigned)((unsigned)0xFFFF - (unsigned)0x8000)) );
    if (retCode != TM_SOC_RB_OKAY)
    {
/* Did not find a random port number */
        portNumber = (ttIpPort)0;
        socketEntryPtr->socOurLayer4Port = savedPortNumber;
    }
    return (portNumber);
}

/*
 * tfSocketResetCaches function description:
 * Called by the router code with TM_RTE_INDIRECT, or TM_RTE_ARP rteFlag,
 * and a null rteEntryPtr parameter when the all the socket single routing
 * caches need to be reset, because a new route has been added
 * (TM_RTE_INDIRECT), or because there is no more room in the ARP cache
 * (TM_RTE_ARP).
 * Note on tvSocketArray lock:
 *  We cannot wait on the tvSocketArray lock, because 
 *   1. This function could be called with the routing tree locked.
 *   2. another application task could have locked the tvSocketArrayLock, and
 *      could be waiting on a socket lock.
 *   3. Another task (recv task, or application sending task) could have 
 *      locked the same socket lock, and then would be waiting on the routing
 *      tree lock.
 *  This would result in a deadlock if we were to wait on the socket array lock.
 * Note on socket entry Lock
 *  If rteFlag is TM_RTE_ARP, we cannot wait on a socket entry lock, since 
 *  this function can be called from the send/forward path, with an outgoing 
 *  routing cache locked (socket or IP send, or IP forward), resulting in a 
 *  deadlock if we attempt to lock the same lock again. 
 *  If rteFlag is TM_RTE_INDIRECT, we cannot wait on a socket entry lock either,
 *  since this function could be called from the recv task with the routing
 *  tree locked, and an application send task could also lock a socket entry,
 *  and then lock the routing tree.
 *
 * We will not attempt to reset any socket entry routing cache if the 
 * tvSocketArray is already locked.
 * We will not attempt to reset a socket entry routing cache, if that socket 
 * entry is already locked.
 */
void tfSocketResetCaches (tt16Bit rteFlag)
{
    ttSocketEntryPtr    socketEntryPtr;
    int                 indx;

#ifdef TM_LOCK_NEEDED
    if (    ( tvLockEnabled == TM_8BIT_ZERO )
         || (    tfLock(&tm_context(tvSocketArrayLock), TM_LOC_NOWAIT)
              == TM_LOC_OKAY) )
#endif /* TM_LOCK_NEEDED */
    {
        for ( indx = 0;
              (tt32Bit)indx < tm_context(tvMaxNumberSockets);
              indx++ )
        {
            socketEntryPtr = tm_context(tvSocketArray)[indx];
            if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
            {
#ifdef TM_LOCK_NEEDED
                if (   ( tvLockEnabled == TM_8BIT_ZERO )
                    || (    tfLock(&socketEntryPtr->socLockEntry, TM_LOC_NOWAIT)
                         == TM_LOC_OKAY) )
#endif /* TM_LOCK_NEEDED */
                {
                    tfRtCacheReset(&socketEntryPtr->socRteCacheStruct, rteFlag);
                    tm_call_unlock(&(socketEntryPtr->socLockEntry));
                }
            }
        }
        tm_call_unlock(&tm_context(tvSocketArrayLock));
    }
}

/*
 * Generate new values for tvVector1, tvVector2 .
 */
static void tfRandNew (void)
{
    tm_context(tvVector2) <<= 1;
    tm_context(tvVector2) |= (
                     ( (tm_context(tvVector1) >> TM_RAND_V1T1) & 1 )
                   ^ ( (tm_context(tvVector1) >> TM_RAND_V1T2) & 1 ) );
    tm_context(tvVector1) <<= 1;
    tm_context(tvVector1) |= (
                     ( (tm_context(tvVector2) >> TM_RAND_V2T1) & 1 )
                   ^ ( (tm_context(tvVector2) >> TM_RAND_V2T2) & 1 ) );
}

/*
 * Make sure that the seed number is not 0 or 0xFFFF
 */
static unsigned short tfRandCheck (unsigned short seed)
{
    if (seed == (unsigned short)0)
    {
        seed = (unsigned short)1;
    }
    else
    {
        if (seed == (unsigned short)0xFFFF)
        {
            seed = (unsigned short)0xFFFE;
        }
    }
    return seed;
}
