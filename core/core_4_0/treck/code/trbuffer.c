/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Heap and Buffer Allocation
 *
 * Filename: trbuffer.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.4  $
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

#ifdef TM_USE_IPSEC
#include "tripsec.h"
#endif /*TM_USE_IPSEC */

#define TM_RAW_BUFFER_NULL_PTR      (ttRawBufferPtr)0


#ifdef TM_USE_DYNAMIC_MEMORY

/*
 * local macros. Only used for dynamic memory management.
 */

#define TM_RAW_MEMORY_NULL_PTR      (ttRawMemoryPtr)0
#define TM_RAW_MEMORY_NULL_PTRPTR   (ttRawMemoryPtrPtr)0

#define TM_MEM_SHIFT      7
/* (4096) >> TM_MEM_SHITF (we recycle buffers up to 4096 bytes) */
#define TM_MEM_LOOKUP_MAX 32  

#ifdef TM_LOCK_NEEDED
#define tm_mem_lkup_entry(bufQListPtrPtr, bufQLockPtr, bufQSize) \
            {bufQListPtrPtr, bufQLockPtr, bufQSize}
#else /* !TM_LOCK_NEEDED */
#define tm_mem_lkup_entry(bufQListPtrPtr, bufQLockPtr, bufQSize) \
            {bufQListPtrPtr, bufQSize}
#endif /* TM_LOCK_NEEDED */

#ifdef TM_LOCK_NEEDED
#define tm_recycle_entry(listPtrPtr, lockPtr, size) \
            {listPtrPtr, lockPtr, size}
#else /* !TM_LOCK_NEEDED */
#define tm_recycle_entry(listPtrPtr, lockPtr, size) \
            {listPtrPtr, size}
#endif /* TM_LOCK_NEEDED */

/*
 * local types. Only used for dynamic memory management.
 */
typedef ttRawMemoryPtr  TM_FAR * ttRawMemoryPtrPtr;

typedef struct tsMemoryLookup
{
    ttRawMemoryPtrPtr memQueuePtrPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr    memLockEntryPtr;
#endif /* TM_LOCK_NEEDED */
    unsigned          memRoundedSize;
} ttMemoryLookup;
typedef const ttMemoryLookup TM_FAR * ttConstMemoryLookupPtr;

typedef struct tsRecycleArrayEntry
{
    ttRcylPtrPtr      recyListPtrPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr    recyLockEntryPtr;
#endif /* TM_LOCK_NEEDED */
    unsigned          recySize;
} ttRecycleArrayEntry;
typedef const ttRecycleArrayEntry TM_FAR * ttConstRecycleArrayEntryPtr;

const ttMemoryLookup tlMemoryLookup[] =
{
/* 0 */ tm_mem_lkup_entry(&tvBufQ1ListPtr, &tvBufQ1LockEntry, TM_BUF_Q1_SIZE),
/* 1 */ tm_mem_lkup_entry(&tvBufQ2ListPtr, &tvBufQ2LockEntry, TM_BUF_Q2_SIZE),
/* 2 */ tm_mem_lkup_entry(&tvBufQ3ListPtr, &tvBufQ3LockEntry, TM_BUF_Q3_SIZE),
/* 3 */ tm_mem_lkup_entry(&tvBufQ3ListPtr, &tvBufQ3LockEntry, TM_BUF_Q3_SIZE),
/* 4 */ tm_mem_lkup_entry(&tvBufQ4ListPtr, &tvBufQ4LockEntry, TM_BUF_Q4_SIZE),
/* 5 */ tm_mem_lkup_entry(&tvBufQ4ListPtr, &tvBufQ4LockEntry, TM_BUF_Q4_SIZE),
/* 6 */ tm_mem_lkup_entry(&tvBufQ4ListPtr, &tvBufQ4LockEntry, TM_BUF_Q4_SIZE),
/* 7 */ tm_mem_lkup_entry(&tvBufQ4ListPtr, &tvBufQ4LockEntry, TM_BUF_Q4_SIZE),
/* 8 */ tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 9 */ tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 10 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 11 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 12 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 13 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 14 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 15 */tm_mem_lkup_entry(&tvBufQ5ListPtr, &tvBufQ5LockEntry, TM_BUF_Q5_SIZE),
/* 16 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 17 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 18 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 19 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 20 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 21 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 22 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 23 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 24 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 25 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 26 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 27 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 28 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 29 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 30 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE),
/* 31 */tm_mem_lkup_entry(&tvBufQ6ListPtr, &tvBufQ6LockEntry, TM_BUF_Q6_SIZE)
};

const ttRecycleArrayEntry tlRecycleArray[] =
{
/* TM_RECY_PACKET  0 */
/* 0 */ tm_recycle_entry(&tvPakListPtr, &tvPakListLock, sizeof(ttPacket))
/* TM_RECY_IPFRAG  1 */
/* 1 */,tm_recycle_entry(&tvIpFListPtr, &tvIpFListLock, sizeof(ttIpFHEntry))
/* TM_RECY_ARPRES  2 */
/* 2 */,tm_recycle_entry(&tvResListPtr, &tvResListLock, sizeof(ttResEntry))
/* TM_RECY_PROXY   3 */
/* 3 */,tm_recycle_entry(&tvPrxListPtr, &tvPrxListLock, sizeof(ttProxyEntry))
/* TM_RECY_TIMER   4 */
/* 4 */,tm_recycle_entry(&tvTimListPtr, &tvTimListLock, sizeof(ttTimer))
/* TM_RECY_SOCKET  5 */
/* 5 */,tm_recycle_entry(&tvSocListPtr, &tvSocListLock, sizeof(ttSocketEntry))
/* TM_RECY_TCPVEC  6 */
/* 6 */,tm_recycle_entry(&tvTcpListPtr, &tvTcpListLock, sizeof(ttTcpVect))
/* TM_RECY_RTE     7 */
/* 7 */,tm_recycle_entry(&tvRteListPtr, &tvRteListLock, sizeof(ttRteEntry))
/* TM_RECY_IGMP    8 */
/* 8 */,tm_recycle_entry(&tvIgmpListPtr, &tvIgmpListLock, sizeof(ttIgmpEntry))
/* TM_RECY_TCPSACK 9 */
/* 9 */,tm_recycle_entry(&tvSackListPtr, &tvSackListLock, sizeof(ttSackEntry))
/* TM_RECY_SELPEND 10 */
/* 10 */,tm_recycle_entry(&tvSelListPtr, &tvSelListLock, sizeof(ttPendEntry))
};
#endif /* TM_USE_DYNAMIC_MEMORY */


/*
 * Allocate a shared data buffer with a packet to be used for sending
 * and receiving network data
 */
ttPacketPtr tfGetSharedBuffer(int hdrSize, ttPktLen dataSize, tt16Bit flag)
{
    ttPacketPtr     packetPtr;
    ttSharedDataPtr pktShrDataPtr;
    tt32BitPtr      blockSizePtr; /* Pointer to size of allocated block */
    ttPktLen        blockSize; /* Block size available to the user */
    ttPktLen        bufferSize;

/* Get a packet */
    packetPtr = (ttPacketPtr)tm_packet_alloc(sizeof(ttPacket));
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfGetSharedBuffer","No Kernel Memory");
#endif /* TM_ERROR_CHECKING */
        goto getSharedBufferFinish;
    }
/*
 * Need to call tfGetRawBuffer to get block size stored (for tfSendAppend(),
 * and TCP header append). If user replaces tfGetRawBuffer, then the
 * blockSize initialization below should be reviewed, and changed to 
 * bufferSize, if user has no way to kow the allocated block size.
 *
 * This also allocates enough room for the packet trailer (by default, no
 * trailer is used)
 */
/* Allow room for headers */
    bufferSize = (ttPktLen)(   (ttPktLen) (   sizeof(ttSharedData) 
                                            + tm_packed_byte_count(hdrSize) )
                             + tm_packed_byte_count(dataSize) );
    pktShrDataPtr = (ttSharedDataPtr)tfGetRawBuffer( (ttPktLen) 
                                        (bufferSize + 
                                         tm_context(tvPktSendTrailerSize)) );
                                        
    if (pktShrDataPtr == TM_SHARED_DATA_NULL_PTR)
    {
        tm_recycle_free(packetPtr, TM_RECY_PACKET);
        packetPtr = TM_PACKET_NULL_PTR;
    }
    else
    {
        pktShrDataPtr->dataOwnerCount = 1;
        pktShrDataPtr->dataFlags = flag;
        pktShrDataPtr->dataUserDataLength = dataSize;
        pktShrDataPtr->dataSocketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
        pktShrDataPtr->dataDeviceEntryPtr = TM_DEV_NULL_PTR;
        pktShrDataPtr->dataDeviceUserDataPtr = (ttCharPtr)0;
        pktShrDataPtr->dataPortNumber = 0;
        pktShrDataPtr->dataRtePtr = TM_RTE_NULL_PTR;
        pktShrDataPtr->dataDestDevPtr = TM_DEV_NULL_PTR;
        pktShrDataPtr->dataTcpUnscaledWnd = TM_UL(0);
        tm_ip_copy(TM_IP_ZERO, pktShrDataPtr->dataSrcIpAddress);
        tm_ip_copy(TM_IP_ZERO, pktShrDataPtr->dataSpecDestIpAddress);
        pktShrDataPtr->dataTcpHdrLen = TM_8BIT_ZERO;
        blockSizePtr = (ttVoidPtr)pktShrDataPtr;
/* 
 * Block size. If user does not use tfGetRawBuffer() then should replace this
 * initialization with blockSize = bufferSize. This would disable attempt
 * to append to this buffer.
 */
        blockSize = (ttPktLen)(*(blockSizePtr-1));
/* Reserved room for the trailer: */
        blockSize = (ttPktLen)(blockSize - tm_context(tvPktSendTrailerSize));
        pktShrDataPtr->dataBufLastPtr =  (tt8BitPtr)pktShrDataPtr + blockSize;
        pktShrDataPtr->dataBufFirstPtr =   ((tt8BitPtr)pktShrDataPtr) 
                                         + sizeof(ttSharedData);
/* Next packet (head of a new datagram in a queue) */
        packetPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
        packetPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
        packetPtr->pktSharedDataPtr = pktShrDataPtr;
        packetPtr->pktLinkDataPtr =   pktShrDataPtr->dataBufFirstPtr
                                    + (unsigned)tm_packed_byte_count(hdrSize); 
        packetPtr->pktLinkDataLength = dataSize;
        packetPtr->pktChainDataLength = dataSize;
        packetPtr->pktLinkExtraCount = 0;
        packetPtr->pktUserFlags = TM_16BIT_ZERO;
        packetPtr->pktFlags = TM_16BIT_ZERO;
        packetPtr->pktFlags2 = TM_16BIT_ZERO;
        packetPtr->pktDeviceEntryPtr = TM_DEV_NULL_PTR;
        packetPtr->pktMhomeIndex = TM_8BIT_ZERO; /* probably not necessary */
        packetPtr->pktIpHdrLen = 0; /* probably not necessary */
        packetPtr->pktTunnelCount = 0;
#ifdef TM_USE_IPSEC
        packetPtr->pktIpsec.pktSalistPtr = (ttVoidPtr)0;
        packetPtr->pktSadbRecordPtr = 0;
        packetPtr->pktIpsecLevel = 0;
#endif /* TM_USE_IPSEC */
    }
getSharedBufferFinish:
    return(packetPtr);
}
            
/*
 * Duplicate the packet/shared data Pair
 */
ttPacketPtr tfDuplicateSharedBuffer(ttPacketPtr packetPtr)
{
    ttPacketPtr     newPacketPtr;

#ifdef TM_ERROR_CHECKING
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        tfKernelError("tfDuplicateSharedBuffer", "Null packet pointer");
        newPacketPtr = TM_PACKET_NULL_PTR;
        goto duplicateSharedBufferFinish;
    }
#endif /* TM_ERROR_CHECKING */

/* Get a packet from the packet queue or the kernel */
    newPacketPtr = (ttPacketPtr)tm_packet_alloc(sizeof(ttPacket));
    if (newPacketPtr == TM_PACKET_NULL_PTR)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError("tfDuplicateSharedBuffer","No Kernel Memory");
#endif /* TM_ERROR_CHECKING */
        goto duplicateSharedBufferFinish;
    }
/* 
 * Increment the Owner Count for this shared data block
 * And do it in a critical section
 */
    tm_incr_owner_count(packetPtr->pktSharedDataPtr->dataOwnerCount);
/* Copy the packet pointing to the shared buffer */
    newPacketPtr->pktChainNextPtr = TM_PACKET_NULL_PTR;
    newPacketPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
    newPacketPtr->pktSharedDataPtr = packetPtr->pktSharedDataPtr;
    newPacketPtr->pktLinkDataPtr = packetPtr->pktLinkDataPtr;
    newPacketPtr->pktLinkDataLength = packetPtr->pktLinkDataLength;
    newPacketPtr->pktChainDataLength = packetPtr->pktChainDataLength;
    newPacketPtr->pktLinkExtraCount = 0;
    newPacketPtr->pktUserFlags = packetPtr->pktUserFlags;
    newPacketPtr->pktFlags = packetPtr->pktFlags;
    newPacketPtr->pktFlags2 = packetPtr->pktFlags2;
    newPacketPtr->pktDeviceEntryPtr = packetPtr->pktDeviceEntryPtr;
    newPacketPtr->pktMhomeIndex = packetPtr->pktMhomeIndex;
    newPacketPtr->pktIpHdrLen = packetPtr->pktIpHdrLen;
#ifdef TM_USE_IPSEC
    newPacketPtr->pktIpsec.pktSalistPtr = (ttVoidPtr)0;
    newPacketPtr->pktSadbRecordPtr = 0;
    newPacketPtr->pktIpsecLevel = 0;
#endif /* TM_USE_IPSEC */

duplicateSharedBufferFinish:
    return(newPacketPtr);
}

/*
 * Duplicate the whole chain of packets
 * and increment the owner count of the shared data
 * that they point to
 */
ttPacketPtr tfDuplicatePacket(ttPacketPtr packetPtr)
{
    ttPacketPtr prevNewPacketPtr;
    ttPacketPtr retPacketPtr;
    ttPacketPtr newPacketPtr;
    
/* Initialize prev and ret packet pointers to NULL */
    prevNewPacketPtr = TM_PACKET_NULL_PTR;
    retPacketPtr = TM_PACKET_NULL_PTR;
    while (packetPtr != TM_PACKET_NULL_PTR)
    {    
/* Duplicate a packet */
        newPacketPtr = tfDuplicateSharedBuffer(packetPtr);
        if (newPacketPtr == TM_PACKET_NULL_PTR)
        {
/* No memory to complete the duplicate, so free the chains we allocated */
/* Loop and put back all the packets created thus far */
            while (retPacketPtr != TM_PACKET_NULL_PTR)
            {
                newPacketPtr = retPacketPtr->pktLinkNextPtr;
                tfFreeSharedBuffer(retPacketPtr, TM_SOCKET_UNLOCKED);
                retPacketPtr = newPacketPtr;
            }
            goto duplicatePacketFinish;
        }
        if (retPacketPtr == TM_PACKET_NULL_PTR)
        {
            retPacketPtr = newPacketPtr;
        }
        else
        {
            retPacketPtr->pktLinkExtraCount++;
        }
        if (prevNewPacketPtr != TM_PACKET_NULL_PTR)
        {
            prevNewPacketPtr->pktLinkNextPtr = newPacketPtr;
        }
        prevNewPacketPtr = newPacketPtr;
        packetPtr = packetPtr->pktLinkNextPtr;
    }
/* Exit point for abnormal terminations */
duplicatePacketFinish:
    return (retPacketPtr);
}

/*
 * Free a packet/shared buffer combination
 * Only free the shared data when the owner count is 0
 */
void tfFreeSharedBuffer(ttPacketPtr packetPtr, tt8Bit lockFlag)
{
    tt8Bit           ownerCount;
    tt16Bit          dataFlags;
    ttSharedDataPtr  pktShrDataPtr;
    ttSocketEntryPtr socketEntryPtr;
    ttDeviceEntryPtr devEntryPtr;
    tt8Bit           recycled;

#ifdef TM_ERROR_CHECKING
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        tfKernelError("tfFreeSharedBuffer", "Null packet pointer");
    }
    else
#endif /* TM_ERROR_CHECKING */
    {
        recycled = TM_8BIT_ZERO;
        pktShrDataPtr = packetPtr->pktSharedDataPtr;
        dataFlags = pktShrDataPtr->dataFlags;
#ifdef TM_ERROR_CHECKING
        if (pktShrDataPtr->dataOwnerCount == 0)
        {
            tfKernelError("tfFreeSharedBuffer",
                          "Attempt to free more that alloc a buffer");
        }
#endif /* TM_ERROR_CHECKING */
        tm_decr_owner_count(ownerCount,pktShrDataPtr->dataOwnerCount);
        if (ownerCount == 0)
/* Free shared data area */
        {
/*
 * Check to see if the user data block came from the user device.
 */
            if (dataFlags & TM_BUF_USER_DEVICE_DATA)
            {
/* It did so call the user to free it */
                devEntryPtr = pktShrDataPtr->dataDeviceEntryPtr;
/* The device should not be NULL but check anyway */
                if (devEntryPtr != TM_DEV_NULL_PTR)
                {
/*
 * If the user has passed us a buffer but not a free routine then it is an
 * error
 */
                    if (devEntryPtr->devFreeRecvFuncPtr !=
                                                    (ttDevFreeRecvFuncPtr)0)
                    {
/*
 * Make the user device driver free function re-entrant by setting the
 * device driver lock.
 */
                        tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
/* User buffer data pointer saved in dataDeviceUserDataPtr */
                        (void)(*(devEntryPtr->devFreeRecvFuncPtr))(
                                    (ttUserInterface)devEntryPtr,
                                    pktShrDataPtr->dataDeviceUserDataPtr);
                        tm_unlock(&(devEntryPtr->devDriverLockEntry));
                    }
#ifdef TM_ERROR_CHECKING
                    else
                    {
                        tfKernelError("tfFreeSharedBuffer",
                                      "No Free Recv Routine");
                    }
#endif /* TM_ERROR_CHECKING */
                }
#ifdef TM_ERROR_CHECKING
                else
                {
                    tfKernelError("tfFreeSharedBuffer",
                      "User device data, but device Entry Not Initialized");
                }
#endif /* TM_ERROR_CHECKING */
            }
            socketEntryPtr = pktShrDataPtr->dataSocketEntryPtr;
/*
 * If this is a TCP recycle header, or a non TCP send buffer.
 */
            if ( dataFlags & (  TM_BUF_TCP_HDR_BLOCK
                              | TM_BUF_SOCKETENTRYPTR
                              | TM_BUF_USER_SEND) ) /* non TCP send buffer */
            {
#ifdef TM_ERROR_CHECKING
                if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
                {
                    tfKernelError("tfFreeSharedBuffer",
                           "Null socketEntryPtr when it should be non null");
                }
                else
#endif /* TM_ERROR_CHECKING */
                {
/*
 * If this is a TCP recycle header, or a non TCP send buffer,
 * socketEntryPtr actually points to a socket entry. We need to lock the
 * socket if the user called us with the socket unlocked.
 */
                    if (lockFlag == TM_SOCKET_UNLOCKED)
                    {
/* Lock to update socket queue and then for posting and checkin */
                        tm_lock_wait(&(socketEntryPtr->socLockEntry));
                    }
                    if (    (dataFlags & TM_BUF_TCP_HDR_BLOCK)
/* If it is a tcp recycle header */
                         && ( (tm_16bit_one_bit_set(
                                    ((ttTcpVectPtr)socketEntryPtr)->tcpsFlags,
                                    TM_BUF_TCP_HDR_BLOCK)) ) )
/*
 * and if recycling is still allowed (i.e state vector is not closed or in
 * TIME WAIT)
 */
                    {
/* 
 * Returns a TCP Header back to the recycle queue for the tcp state vector.
 * Set the recycle flag.
 */
                        pktShrDataPtr->dataFlags |= TM_BUF_HDR_RECYCLED;
/* Put it at the head of the queue */
                        packetPtr->pktLinkNextPtr =
                            ((ttTcpVectPtr)socketEntryPtr)->tcpsRecycleHdrPtr;
                        ((ttTcpVectPtr)socketEntryPtr)->tcpsRecycleHdrPtr =
                                                                packetPtr;
                        pktShrDataPtr->dataOwnerCount = 1;
                        recycled = TM_8BIT_YES;
                    }
                    else
                    {
/*
 * Non TCP send buffer (TM_BUF_USER_SEND), or TCP header that cannot
 * be recycled (because of ARP or VJ compression), or because the state
 * vector is closed or in time wait.
 */
                        if (dataFlags & TM_BUF_USER_SEND)
                        {
/* non TCP send buffer */
                            socketEntryPtr->socSendQueueBytes -=
                                            pktShrDataPtr->dataUserDataLength;
                            if (    (    socketEntryPtr->socMaxSendQueueBytes
                                      -  socketEntryPtr->socSendQueueBytes )
                                 >= socketEntryPtr->socLowSendQueueBytes )
                            {
                                tfSocketNotify( socketEntryPtr,
                                                TM_SELECT_WRITE,
                                                TM_CB_WRITE_READY,
                                                0 );
                            }
                        }
                        socketEntryPtr->socOwnerCount--;
                    }
/*
 * If the user had called us with the socket unlocked, we need to unlock it
 * now
 */
                    if (lockFlag == TM_SOCKET_UNLOCKED)
                    {
                        if (socketEntryPtr->socOwnerCount == 0)
                        {
                            tfSocketFree(socketEntryPtr);
                        }
                        else
                        {
                            tm_unlock(&socketEntryPtr->socLockEntry);
                        }
                    }
                }
            }
#ifdef TM_ERROR_CHECKING
            else
            {
                if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
                {
                    tfKernelError("tfFreeSharedBuffer",
                        "non null dataSocketEntryPtr when it should be null");
                }
            }
#endif /* TM_ERROR_CHECKING */
/* If the shared data pointer is not being recycled, free it now */
            if (recycled == TM_8BIT_ZERO)
            {
                if (dataFlags & TM_BUF_USER_DATA)
                {
#ifdef TM_ERROR_CHECKING
                    if (    pktShrDataPtr->dataUserFreeFuncPtr
                         == (ttUserFreeFuncPtr)0 )
                    {
                        tfKernelError("tfFreeSharedBuffer",
                   "Cannot free user data because the free Func Ptr is null");
                    }
                    else
#endif /* TM_ERROR_CHECKING */
                    {
                        (void)(*(pktShrDataPtr->dataUserFreeFuncPtr))(
                                       pktShrDataPtr->dataDeviceUserDataPtr );
                    }
                }
/*
 * Free buffer:
 * Need to call tfFreeRawBuffer to point to beginning of allocated memory
 * block.
 */
                tfFreeRawBuffer((ttRawBufferPtr)(pktShrDataPtr));

            }
        }
/* no matter recycle or not, we need to free the SA list */
#ifdef TM_USE_IPSEC
        {
            ttSAListPtr   saListPtr;
            ttSAListPtr   saListNextPtr;
            saListPtr = (ttSAListPtr)packetPtr->pktIpsec.pktSalistPtr;
            while(saListPtr != (ttSAListPtr)0)
            {
                saListNextPtr = saListPtr->saListNextPtr;
                tm_free(saListPtr);
                saListPtr = saListNextPtr;
            }
        }
#endif /*TM_USE_IPSEC*/

/* If the packet structure is not being recycled, free it now */
        if (recycled == TM_8BIT_ZERO)
        {
            tm_recycle_free(packetPtr, TM_RECY_PACKET);
        }
    }
    return;
}

/*
 * Walk the whole packet link
 * and free all the packet/shared buffers
 */
void tfFreePacket(ttPacketPtr packetPtr, tt8Bit lockFlag)
{
    ttPacketPtr nextPacketPtr;
    while (packetPtr != TM_PACKET_NULL_PTR)
    {
          nextPacketPtr = packetPtr->pktLinkNextPtr;
          tfFreeSharedBuffer(packetPtr, lockFlag);
          packetPtr = nextPacketPtr;
    }
}

/*
 * Walk the packet chain (queue of packets), and free all the packets
 */
void tfFreeChainPacket(ttPacketPtr packetPtr, tt8Bit lockFlag)
{
    ttPacketPtr nxtPacketPtr;

    while (packetPtr != TM_PACKET_NULL_PTR)
    {
         nxtPacketPtr = packetPtr->pktChainNextPtr;
         tfFreePacket(packetPtr, lockFlag);
         packetPtr = nxtPacketPtr;
    }
}

/*
 * Copy the whole packet link.
 */
void tfCopyPacket (ttPacketPtr srcPacketPtr, ttPacketPtr destPacketPtr)
{
    ttPktLen copyOffset;

    copyOffset = (ttPktLen)0;
/* Copy Source IP address (IP address of the sender) (for recvfrom()) */
    tm_ip_copy(srcPacketPtr->pktSharedDataPtr->dataSrcIpAddress,
               destPacketPtr->pktSharedDataPtr->dataSrcIpAddress);
/* Copy Source port (IP port of the sender) (for recvfrom()) */
    destPacketPtr->pktSharedDataPtr->dataPortNumber =
                               srcPacketPtr->pktSharedDataPtr->dataPortNumber;
/* Copy Destination IP address (IP destination address ) (for tfRecvFromTo) */
    tm_ip_copy(srcPacketPtr->pktSharedDataPtr->dataDestIpAddress,
               destPacketPtr->pktSharedDataPtr->dataDestIpAddress);
/* Copy Destination IP address (our IP address, for multihoming) (for RIP) */
    tm_ip_copy(srcPacketPtr->pktSharedDataPtr->dataSpecDestIpAddress,
               destPacketPtr->pktSharedDataPtr->dataSpecDestIpAddress);
/* Copy interface packet came from (for BOOTP/DHCP/RIP) */
    destPacketPtr->pktDeviceEntryPtr = srcPacketPtr->pktDeviceEntryPtr;
    do
    {
/* Copy this data area to the user buffer */
        tm_bcopy(srcPacketPtr->pktLinkDataPtr,
                 destPacketPtr->pktLinkDataPtr + copyOffset,
                 tm_packed_byte_count(srcPacketPtr->pktLinkDataLength));
        copyOffset += tm_packed_byte_count(srcPacketPtr->pktLinkDataLength);
        srcPacketPtr = srcPacketPtr->pktLinkNextPtr;
    } while (srcPacketPtr != TM_PACKET_NULL_PTR);
}

/*
 * Local dynamic memory management variables initialization.
 * Only needed for dynamic memory management.
 */
void tfBufferInit()
{
#ifdef TM_USE_DYNAMIC_MEMORY
/*
 * Raw Memory Queues
 */
    int                 indx;

/* 
 * intermidiate local variables, to make a complex statement simpler, 
 * so that ZiLog compiler can compile
 */
    ttConstMemoryLookupPtr      memLookupEntryPtr;
    ttConstRecycleArrayEntryPtr recyEntryPtr;
    
    {
/* Initialize the memory lookup queues, and their locks */
        for (  indx = 0;
               indx < (int)(sizeof(tlMemoryLookup)/sizeof(ttMemoryLookup));
               indx++ )
        {
            memLookupEntryPtr = &tlMemoryLookup[indx];
           *(memLookupEntryPtr->memQueuePtrPtr)= TM_RAW_MEMORY_NULL_PTR;

#ifdef TM_LOCK_NEEDED
            tm_bzero( (ttVoidPtr)tlMemoryLookup[indx].memLockEntryPtr,
                      sizeof(ttLockEntry) );
#endif /* TM_LOCK_NEEDED */
        }
/* Initialize the recycle lists, and their locks */
        for (  indx = 0;
               indx < (int)(sizeof(tlRecycleArray)/sizeof(ttRecycleArrayEntry));
               indx++ )
        {

            recyEntryPtr = &tlRecycleArray[indx];
            *(recyEntryPtr->recyListPtrPtr) = (ttRcylPtr)0;

#ifdef TM_LOCK_NEEDED
            tm_bzero( (ttVoidPtr)tlRecycleArray[indx].recyLockEntryPtr,
                      sizeof(ttLockEntry) );
#endif /* TM_LOCK_NEEDED */
        }
    }
#endif /* TM_USE_DYNAMIC_MEMORY */
#ifdef TM_ERROR_CHECKING
    tvGetRawCount = TM_L(0);
    tvFreeRawCount = TM_L(0);
#endif /* TM_ERROR_CHECKING */

    return;
}

/*
 * Allocate a raw buffer from the queues or the Kernel
 * Only needed for dynamic memory management.
 */
ttRawBufferPtr tfGetRawBuffer(ttPktLen size)
{

    ttRawBufferPtr          memoryBlockPtr;
    ttConstMemoryLookupPtr  memLookupEntryPtr;

#ifdef TM_USE_DYNAMIC_MEMORY
    ttRawMemoryPtrPtr memoryQueuePtrPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr    lockEntryPtr;
#endif /* TM_LOCK_NEEDED */
    ttPktLen          lookupIndex;
#endif /* TM_USE_DYNAMIC_MEMORY */

    
/* Zero out our return pointer */
    memoryBlockPtr = TM_RAW_BUFFER_NULL_PTR;
    
/*
 * Round up to the nearest Round Size byte boundary
 */
#ifndef TM_TMS320_C3_C5
    size = (ttPktLen)( (size + TM_ROUND_SIZE) & TM_ROUND_MASK_SIZE );
#endif /* TM_TMS320_C3_C5 */

#ifdef TM_USE_DYNAMIC_MEMORY
/* Determine which memory queue to get the block from */
    lookupIndex = (ttPktLen)( (size - 1) >> TM_MEM_SHIFT );
    if (lookupIndex < TM_MEM_LOOKUP_MAX)
    {
        memLookupEntryPtr    = &tlMemoryLookup[lookupIndex];
        memoryQueuePtrPtr = memLookupEntryPtr->memQueuePtrPtr;
        size = (ttPktLen)memLookupEntryPtr->memRoundedSize;

        tm_lock_entry_init( lockEntryPtr,
                            tlMemoryLookup[lookupIndex].memLockEntryPtr );
/* LOCK the queue */
        tm_lock_wait(lockEntryPtr);
/* Check to see if we have anything on this queue */
        if (*memoryQueuePtrPtr != TM_RAW_MEMORY_NULL_PTR)
        {
            memoryBlockPtr = (ttRawBufferPtr)(*memoryQueuePtrPtr);
            *memoryQueuePtrPtr = (*(memoryQueuePtrPtr))->rawNextPtr;
            ((ttRawMemoryPtr)memoryBlockPtr)->rawNextPtr =
                                        TM_RAW_MEMORY_NULL_PTR;
        }
/* UNLOCK the queue */
        tm_unlock(lockEntryPtr);
    }
    else
    {
/* Bigger than we keep track of so get it from the kernel/OS */
        memoryQueuePtrPtr = TM_RAW_MEMORY_NULL_PTRPTR;
        tm_lock_entry_init(lockEntryPtr, TM_LOCK_ENTRY_NULL_PTR);
    }
/* Did we get memory from the queue? */
    if (memoryBlockPtr == TM_RAW_BUFFER_NULL_PTR)
#endif /* TM_USE_DYNAMIC_MEMORY */
    {
/* Get it from the kernel */
        memoryBlockPtr = (ttRawBufferPtr)tm_kernel_malloc( (unsigned int)
                                               ( size + sizeof(tt32Bit) ) );
        if (memoryBlockPtr == TM_RAW_BUFFER_NULL_PTR)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelError("tfGetRawBuffer","No Kernel Memory");
#endif /* TM_ERROR_CHECKING */
            goto getRawBufferFinish;
        }
        else
        {

#ifndef TM_TMS320_C3_C5
#ifdef TM_ERROR_CHECKING
/* If pointer is not on a 4 bytes boundary */
            if (((tt32Bit)memoryBlockPtr) & (TM_ROUND_PTR))
            {
                tfKernelWarning("tfGetRawBuffer",
            "tm_kernel_malloc did not return a pointer on a 4-byte boundary");
            }
#endif /* TM_ERROR_CHECKING */
#endif /* TM_TMS320_C3_C5 */

/* 
 * Put the size in the first 32 bits of the memory block
 * and move the pointer
 */
            *((tt32BitPtr)memoryBlockPtr) = (tt32Bit)size;
            memoryBlockPtr = (tt8BitPtr)memoryBlockPtr + sizeof(tt32Bit);
        }
    }
getRawBufferFinish:
#ifdef TM_ERROR_CHECKING
    if (memoryBlockPtr != TM_RAW_BUFFER_NULL_PTR)
    {
        tm_kernel_set_critical;
        tvGetRawCount++;
        tm_kernel_release_critical;
    }
#endif /* TM_ERROR_CHECKING */
    return memoryBlockPtr;
}

/*
 * Free a buffer back to the queues or the kernel
 * Only needed for dynamic memory management.
 */
void tfFreeRawBuffer (ttRawBufferPtr memoryBlockPtr)
{
    tt32BitPtr           sizePtr;

#ifdef TM_USE_DYNAMIC_MEMORY
    ttRawMemoryPtrPtr    memoryQueuePtrPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr       lockEntryPtr;
#endif /* TM_LOCK_NEEDED */
#endif /* TM_USE_DYNAMIC_MEMORY */

    sizePtr = (tt32BitPtr)memoryBlockPtr;
    sizePtr--;

#ifdef TM_USE_DYNAMIC_MEMORY

    switch (*sizePtr)
    {
        case TM_BUF_Q1_SIZE:
            memoryQueuePtrPtr = &tvBufQ1ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ1LockEntry);
            break;
        case TM_BUF_Q2_SIZE:
            memoryQueuePtrPtr = &tvBufQ2ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ2LockEntry);
            break;
        case TM_BUF_Q3_SIZE:
            memoryQueuePtrPtr = &tvBufQ3ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ3LockEntry);
            break;
        case TM_BUF_Q4_SIZE:
            memoryQueuePtrPtr = &tvBufQ4ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ4LockEntry);
            break;
        case TM_BUF_Q5_SIZE:
            memoryQueuePtrPtr = &tvBufQ5ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ5LockEntry);
            break;
        case TM_BUF_Q6_SIZE:
            memoryQueuePtrPtr = &tvBufQ6ListPtr;
            tm_lock_entry_init(lockEntryPtr, &tvBufQ6LockEntry);
            break;
        default:
/* Bigger than we keep track of so give it back to the kernel/OS */
            memoryQueuePtrPtr = TM_RAW_MEMORY_NULL_PTRPTR;
            tm_lock_entry_init(lockEntryPtr, (ttLockEntryPtr)0);
            tm_kernel_free(sizePtr);
            break;
    }
    
/* If we have a queue it was NOT freed by the Kernel */
    if (memoryQueuePtrPtr != TM_RAW_MEMORY_NULL_PTRPTR)
    {
/* Put it to the head of the queue */
/* LOCK the queue */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(lockEntryPtr)
#endif/*TM_LINT*/
        tm_lock_wait(lockEntryPtr);
        ((ttRawMemoryPtr)memoryBlockPtr)->rawNextPtr = *memoryQueuePtrPtr;
        *memoryQueuePtrPtr = (ttRawMemoryPtr)memoryBlockPtr;
/* UNLOCK the queue */
        tm_unlock(lockEntryPtr);
#ifdef TM_LINT
LINT_NULL_PTR_END(lockEntryPtr)
#endif/*TM_LINT*/
    }

#else /* !TM_USE_DYNAMIC_MEMORY */

    tm_kernel_free(sizePtr);

#endif /* TM_USE_DYNAMIC_MEMORY */

#ifdef TM_ERROR_CHECKING
    tm_kernel_set_critical;
    tvFreeRawCount++;
    tm_kernel_release_critical;
#endif /* TM_ERROR_CHECKING */
    return;
}


#ifdef TM_USE_DYNAMIC_MEMORY
/*
 * Insert into appropriate recycle queue for later re-use.
 * Only needed for dynamic memory management.
 */
void tfRecycleFree ( ttVoidPtr rcylVoidPtr, int recycleIndex )
{
	ttRcylPtr        rcylPtr;
    ttRcylPtrPtr     rcylListPtrPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr   rcylLockPtr;
#endif /* TM_LOCK_NEEDED */
	ttConstRecycleArrayEntryPtr recyEntryPtr;

    recyEntryPtr = &tlRecycleArray[recycleIndex];

    rcylPtr = (ttRcylPtr)rcylVoidPtr;
    tm_lock_entry_init( rcylLockPtr, recyEntryPtr->recyLockEntryPtr );
/* LOCK the recycle list */
    tm_lock_wait(rcylLockPtr);
    rcylListPtrPtr = recyEntryPtr->recyListPtrPtr;

/* Insert at head of recycle queue. */
    rcylPtr->rcylNextPtr = *rcylListPtrPtr;
    *rcylListPtrPtr = rcylPtr;
/* UNLOCK Recycle list */
    tm_unlock(rcylLockPtr);
}
#endif /* TM_USE_DYNAMIC_MEMORY */

#ifdef TM_USE_DYNAMIC_MEMORY
/*
 * Allocate a block of memory, by checking the appropriate recycle
 * queue for a free recycled element.
 * Only needed for dynamic memory management.
 */
ttVoidPtr tfRecycleAlloc ( int recycleIndex )
{
    ttRcylPtr        rcylPtr;
    ttRcylPtrPtr     rcylListPtrPtr;
    unsigned         size;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr   rcylLockPtr;
#endif /* TM_LOCK_NEEDED */
    ttConstRecycleArrayEntryPtr recyEntryPtr;
    recyEntryPtr = &tlRecycleArray[recycleIndex];

    tm_lock_entry_init( rcylLockPtr, recyEntryPtr->recyLockEntryPtr );

/* LOCK the recycle queue */
    tm_lock_wait(rcylLockPtr);
/* Get recycle list corresponding to recycleIndex */
    rcylListPtrPtr = recyEntryPtr->recyListPtrPtr;
/* Get size of allocated buffers on the recycle list */
    size = recyEntryPtr->recySize;

    rcylPtr = *rcylListPtrPtr;
/* Check if there are entries on the recycle queue */
    if (rcylPtr != TM_RCYL_NULL_PTR)
    {
/* Remove the first entry from the recycle queue */
        *rcylListPtrPtr = rcylPtr->rcylNextPtr;
/* UNLOCK the recycle queue */
        tm_unlock(rcylLockPtr);
    }
    else
    {
/* UNLOCK the recycle queue */
        tm_unlock(rcylLockPtr);
/* Go to the Kernel and get an entry block */
        rcylPtr = (ttRcylPtr)tm_kernel_malloc(size);
        if (rcylPtr == TM_RCYL_NULL_PTR)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelError("tfRecyleAlloc",
                          "Could not allocate memory from system");
#endif /* TM_ERROR_CHECKING */
             goto outRcylAlloc;
        }
    }
    if (recycleIndex != TM_RECY_PACKET)
/*
 * ttPacket buffers do not need to be zeroed out, since all the fields
 * are being re-initialized after the allocation.
 */
    {
        tm_bzero((ttVoidPtr)rcylPtr, size);
    }
outRcylAlloc:
    return (ttVoidPtr)rcylPtr;

}
#else /* !TM_USE_DYNAMIC_MEMORY */

/*
 * Allocate a block of memory, and initialize it to zero.
 * Only needed if dynamic memory management is NOT used.
 */
ttVoidPtr tfBufferCalloc (unsigned int size)
{
    ttVoidPtr memPtr;

    memPtr = tm_kernel_malloc(size);
    if (memPtr != (ttVoidPtr)0)
    {
        tm_bzero(memPtr, size);
    }
    return memPtr;
}
#endif /* TM_USE_DYNAMIC_MEMORY */

/*
 * Free all memory allocated dynamically by the Treck internal memory
 * management system. Called by the user, when the user does not
 * want to use the treck stack anymore, and wants all currently unused
 * memory to be returned to the user's system.
 * Only needed for dynamic memory management.
 */
int tfFreeDynamicMemory (void)
{
#ifdef TM_FREE_DYNAMIC_MEMORY
    ttRawMemoryPtr  memoryPtr;
    tt8BitPtr       dumpMemoryPtr;
    ttRcylPtr       recyclePtr;
    ttRcylPtr       dumpRecyclePtr;
    int             index;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr  lockEntryPtr;
#endif /* TM_LOCK_NEEDED */
    ttConstMemoryLookupPtr       memLookupEntryPtr;
    ttConstRecycleArrayEntryPtr  recyEntryPtr;

/* Initialize the memory lookup queues, and their locks */
    index = 0;
    while ( index < (int)(sizeof(tlMemoryLookup)/sizeof(ttMemoryLookup)) )
    {
/* Lock current memory list */
        memLookupEntryPtr = &tlMemoryLookup[index];
        tm_lock_entry_init( lockEntryPtr,memLookupEntryPtr->memLockEntryPtr );
        tm_call_lock_wait(lockEntryPtr);
        memoryPtr = *(memLookupEntryPtr->memQueuePtrPtr);
        while (memoryPtr != (ttRawMemoryPtr)0)
        {
/* Point to beginning of kernel memory block */
            dumpMemoryPtr = (tt8BitPtr)memoryPtr - sizeof(tt32Bit);
/* Point to next, before freeing memory */
            memoryPtr = memoryPtr->rawNextPtr;
            tm_kernel_free(dumpMemoryPtr);
        }
/* Empty list */
        *(memLookupEntryPtr->memQueuePtrPtr) = TM_RAW_MEMORY_NULL_PTR;
/* UnLock current memory list */
        tm_call_unlock(lockEntryPtr);
        if (index != 0)
        {
/*
 * Skip over duplicate queues. This will yield: 2, 4, 8, 16, 32
 * (i.e. tvBufQ2ListPtr, tvBufQ3ListPtr, tvBufQ4ListPtr, tvBufQ5ListPtr,
 *       tvBufQ6ListPtr.)
 */
            index = index * 2;
        }
        else
        {
            index = 1; /* tvBufQ1ListPtr */
        }
    }
/* Initialize the recycle lists, and their locks */
    for (  index = 0;
           index < (int)(sizeof(tlRecycleArray)/sizeof(ttRecycleArrayEntry));
           index++ )
    {
        recyEntryPtr = &tlRecycleArray[index];
        tm_lock_entry_init( lockEntryPtr,
                            recyEntryPtr->recyLockEntryPtr );
/* Lock current recycle list */
        tm_call_lock_wait(lockEntryPtr);
        recyclePtr = *(recyEntryPtr->recyListPtrPtr);
        while (recyclePtr != (ttRcylPtr)0)
        {
            dumpRecyclePtr = recyclePtr;
/* Point to next, before freeing memory */
            recyclePtr = recyclePtr->rcylNextPtr;
            tm_kernel_free(dumpRecyclePtr);
        }
/* Empty list */
        *(recyEntryPtr->recyListPtrPtr) = (ttRcylPtr)0;
/* UnLock current recycle list */
        tm_call_unlock(lockEntryPtr);
    }
    return TM_ENOERROR;

#else /* !TM_FREE_DYNAMIC_MEMORY */

    return TM_ENOENT;

#endif /* TM_FREE_DYNAMIC_MEMORY */
}
