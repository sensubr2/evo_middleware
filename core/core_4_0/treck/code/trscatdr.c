/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     Device Driver scattered recv function APIs
 * Filename:        trscatdr.c
 * Author:          Odile
 * Date Created:    06/10/2002
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:22  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 

#include "trsocket.h" 
#include "trmacro.h"

#ifdef TM_USE_DRV_SCAT_RECV
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
#define TESTING
#define TESTING_TRIM
*/

static void tfFreeDrvScatRecvBuffer ( ttDeviceEntryPtr devEntryPtr,
                                      ttUserBufferPtr  bufPtr, 
                                      int              bufFlag );

/*
 * tfUseInterfaceScatRecv Function Description
 * Specify a driver driver scattered recv function. This enables the device
 * driver to use scattered recv buffers.
 * User need to call tfUseInterfaceScatRecv between the 
 * tfAddInterface, and tfOpenInterface/tfConfigInterface calls.
 * 1. Check that the interface is a valid added interface
 * 2. Check that the Recv Function is non null
 * 3. Add the recv function on the interface.
 * Parameters
 * interfaceHandle
 * devScatRecvFuncPtr
 * Returns
 * TM_ENOERROR  Success
 * TM_EINVAL    error in Parameter.
 */
int tfUseInterfaceScatRecv (
                ttUserInterface      interfaceHandle,
                ttDevScatRecvFuncPtr drvScatRecvFuncPtr )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    errorCode = TM_ENOERROR;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check parameter */
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
        if ( tm_16bit_one_bit_set(devEntryPtr->devFlag, TM_DEV_OPENED) )
        {
/* 
 * Cannot set after device has been opened.
 */
            errorCode = TM_EPERM;
        }
        else
        {
            if (drvScatRecvFuncPtr == (ttDevScatRecvFuncPtr)0)
            {
                errorCode = TM_EINVAL;
            }
            else
            {
                devEntryPtr->devScatRecvFuncPtr = drvScatRecvFuncPtr;
            }
        }
    }
    return (errorCode);
}

/*
 * If the user has called tfUseInterfaceScatRecv:
 * When the user has been notified that an incoming packet has arrived (via
 * either tfCheckReceiveInterface(), or tfWaitReceiveInterface()), it
 * then calls tfRecvScatInterface() so that the stack can call the
 * driver scattered receive function, and retrieve the data
 * (If the user has not called tfUseInterfaceScatRecv, then tfRecvInterface()
 *  should be used instead. See below.)
 */
int tfRecvScatInterface (ttUserInterface interfaceHandle)
{
    ttDruBlockPtr    blockPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      newPacketPtr;
    ttPacketPtr      prevPacketPtr;
    ttDeviceEntryPtr devEntryPtr;
    tt8BitPtr        copyDataPtr;
    ttPktLen         dataLength;
    ttPktLen         packedCopyBlockLength;
    int              blockLength;
    int              copyBlockLength;
    int              maxCopyLength;
    int              copyBlockCount;
    int              i;
    int              errorCode;
    int              retCode;
    int              blockCount;
    int              blockBufFlag;
    int              forwardSize;
#ifdef TESTING
    int              testSplitHeader;
#endif TESTING
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = TM_ENOERROR;
    retCode = TM_ENOERROR;
    blockCount = 0; /* In case the user does not set it */
    blockBufFlag = 0; /* In case the user does not set it */
    blockPtr = (ttDruBlockPtr)0; /* In case the user does not set it */
    packetPtr = (ttPacketPtr)0;
    prevPacketPtr = (ttPacketPtr)0;
    dataLength = (ttPktLen)0;
    i = 0;
/* Call the drivers receive routine */
/* Lock the send/receive to provide single threaded access to the recv */
    tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
    if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_OPENED) )
    {
        retCode = (*(devEntryPtr->devScatRecvFuncPtr))
                        ( interfaceHandle, 
                          &blockPtr, (int TM_FAR *)&blockCount, 
                          &blockBufFlag );
    }
    else
    {
        retCode = TM_ENXIO;
    }
/* Unlock the send/receive */
    tm_unlock(&(devEntryPtr->devDriverLockEntry));
    if (retCode != TM_ENOERROR)
    {
        goto recvScatIntfFinish;
    }
#ifdef TM_ERROR_CHECKING
/* Check on user device values */
    if (    ( blockPtr == (ttDruBlockPtr)0 )
         || ( blockCount == 0 ) 
         || ( blockBufFlag & (TM_DEV_SCAT_RECV_FLAGS) == 0) )
    {
        errorCode = TM_EINVAL;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
        devEntryPtr->devInErrors++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
        goto recvScatIntfFinish;
    }
#endif /* TM_ERROR_CHECKING */
 

#ifdef TM_USE_INDRT
    tm_kernel_set_critical;
    if (devEntryPtr->devRecvIsrCount != 0)
    {
        devEntryPtr->devRecvIsrCount--;
        if (devEntryPtr->devIndrtPosRecvIsr != 0)
/* There is an INDRT packet queued to the recv task */
        {
            devEntryPtr->devIndrtPosRecvIsr--;
            if (devEntryPtr->devIndrtPosRecvIsr == 0)
/*
 * TBD
 * We are receiving the INDRT packet. Just set and error, so that
 * packet can be freed, and exit
 */
            {
                errorCode = TM_EPERM;
                tm_kernel_release_critical;
                goto recvScatIntfFinish;
            }
        }
    }
    tm_kernel_release_critical;
#endif /* TM_USE_INDRT */
    maxCopyLength = (int)devEntryPtr->devRecvContiguousHdrLength;
    if ( (blockCount > 1) && (blockPtr[0].druDataLength < maxCopyLength) )
/* scattered data with first block data size less than our contiguous length */
    {
        if (tm_ll_is_enet(devEntryPtr))
        {
/* 
 * We will make the Ethernet header start at a 2 bytes offset, and 
 * therefore guarantee that the IP header/ARP header are on a 4-byte boundary
 * profided that tfKernelMalloc() returns pointers on a 4-byte boundary.
 */ 
            forwardSize = TM_LL_MAX_SIZE - TM_ETHER_HEADER_SIZE;
        }
        else
        {
            forwardSize = TM_LL_MAX_SIZE;
        }
        packetPtr = tfGetSharedBuffer( forwardSize,
                                       (ttPktLen)maxCopyLength,
                                       TM_16BIT_ZERO );
        if ( packetPtr == TM_PACKET_NULL_PTR)
        {
            errorCode = TM_ENOBUFS;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
            devEntryPtr->devInDiscards++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
            goto recvScatIntfFinish;
        }
        packetPtr->pktSharedDataPtr->dataDeviceEntryPtr = devEntryPtr;
        copyDataPtr = packetPtr->pktLinkDataPtr;
        prevPacketPtr = packetPtr;
        while (    ((int)dataLength < maxCopyLength )
                && (i < blockCount)
              )
        {
            blockLength = blockPtr[i].druDataLength;
#ifdef TM_ERROR_CHECKING
/* Check on user device values */
            if (   ( blockLength <= 0 )
                || ( blockPtr[i].druStackBufferPtr == (ttUserBufferPtr)0 )
                || ( blockPtr[i].druDataPtr == (ttCharPtr)0 ) )
            {
                errorCode = TM_EINVAL;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                devEntryPtr->devInErrors++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                goto recvScatIntfFinish;
            }
#endif /* TM_ERROR_CHECKING */
            copyBlockLength = maxCopyLength - (int)dataLength;
            if (blockPtr[i].druDataLength < copyBlockLength)
            {
                copyBlockLength = blockLength;
            }
            packedCopyBlockLength = 
                             tm_packed_byte_count((unsigned)copyBlockLength);
            tm_bcopy( blockPtr[i].druDataPtr, 
                      copyDataPtr,
                      packedCopyBlockLength);
            dataLength = (ttPktLen)(dataLength + (ttPktLen)copyBlockLength);
            if (copyBlockLength == blockLength)
            {
                tfFreeDrvScatRecvBuffer( devEntryPtr,
                                         blockPtr[i].druStackBufferPtr, 
                                         blockBufFlag );
                copyDataPtr += packedCopyBlockLength;
                i++;
            }
            else
            {
                blockPtr[i].druDataLength -= copyBlockLength;
                blockPtr[i].druDataPtr += packedCopyBlockLength;
                break;
            }
        }
        packetPtr->pktLinkDataLength = dataLength;
        copyBlockCount = i;
    }
    else
    {
        copyBlockCount = 1;
    }
    while ( i < blockCount )
    {
        blockLength = blockPtr[i].druDataLength;
#ifdef TM_ERROR_CHECKING
/* Check on user device values */
        if (    ( blockLength <= 0 )
             || ( blockPtr[i].druStackBufferPtr == (ttUserBufferPtr)0)
             || ( blockPtr[i].druDataPtr == (ttCharPtr)0 ) )
        {
            errorCode = TM_EINVAL;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
            devEntryPtr->devInErrors++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
            goto recvScatIntfFinish;
        }
#endif /* TM_ERROR_CHECKING */
        if ( blockBufFlag & TM_DEV_SCAT_RECV_USER_BUFFER )
        {
/* User owned buffer; create a packet/shared data area Zero Size*/
            newPacketPtr = tfGetSharedBuffer( 0,
                                              (ttPktLen)0,
                                              TM_BUF_USER_DEVICE_DATA );
            if ( newPacketPtr == TM_PACKET_NULL_PTR)
            {
                errorCode = TM_ENOBUFS;
#if (defined(TM_SNMP_MIB) || defined(TM_PPP_LQM))
                devEntryPtr->devInDiscards++;
#endif /* TM_SNMP_MIB or TM_PPP_LQM */
                goto recvScatIntfFinish;
            }
/* Used by tfFreeSharedBuffer() + incoming thread on first packet */
            newPacketPtr->pktSharedDataPtr->dataDeviceEntryPtr = devEntryPtr;
/* Used by tfFreeSharedBuffer() */
            newPacketPtr->pktSharedDataPtr->dataDeviceUserDataPtr =
                                                    blockPtr[i].druBufferPtr;
            newPacketPtr->pktSharedDataPtr->dataBufFirstPtr = (tt8BitPtr)
                                                    blockPtr[i].druDataPtr;
            newPacketPtr->pktSharedDataPtr->dataBufLastPtr = 
                                 (tt8BitPtr)(blockPtr[i].druDataPtr)
                               + tm_packed_byte_count((unsigned)blockLength);
        }
        else
        {
            newPacketPtr = (ttPacketPtr)(blockPtr[i].druStackBufferPtr);
            newPacketPtr->pktUserFlags = 0; /* User no longer owns the packet */
            if (i == 0)
            {
/* Used by incoming thread on first packet */
                newPacketPtr->pktSharedDataPtr->dataDeviceEntryPtr = 
                                                                devEntryPtr;
            }
        }
        if (i == 0)
        {
/* first packet */
            packetPtr = newPacketPtr;
        }
        newPacketPtr->pktLinkDataLength = (ttPktLen)blockLength;
        newPacketPtr->pktLinkDataPtr = (tt8BitPtr)(blockPtr[i].druDataPtr);
        if (prevPacketPtr != (ttPacketPtr)0)
        {
            prevPacketPtr->pktLinkNextPtr = newPacketPtr;
        }
        prevPacketPtr = newPacketPtr;
        dataLength = (ttPktLen)(dataLength + ((ttPktLen)blockLength));
        i++;
    }
#ifdef TM_SNMP_MIB
    devEntryPtr->devInOctets += (tt32Bit)dataLength;
#endif /* TM_SNMP_MIB */
    packetPtr->pktChainDataLength = dataLength;
    packetPtr->pktLinkExtraCount = blockCount - copyBlockCount;
#ifdef TM_ERROR_CHECKING
    newPacketPtr = packetPtr;
    i = 0;
    while (newPacketPtr && newPacketPtr->pktLinkNextPtr != (ttPacketPtr)0)
    {
        newPacketPtr = newPacketPtr->pktLinkNextPtr;
        i++;
    }
    tm_assert(tfRecvScatInterface, i == packetPtr->pktLinkExtraCount);
#ifdef TESTING
/* DEBUG */
#ifdef TESTING_TRIM 
/* Testing trimming incoming scattered data */
    if (i > 0)
    {
        packetPtr->pktChainDataLength += 4;
        newPacketPtr->pktLinkDataLength += 4;
    }
#endif /* TESTING_TRIM */
/* Testing split header. Try different slit sizes */
/* Split header after 14 bytes, i.e. Ethernet header */
    testSplitHeader = packetPtr->pktLinkDataLength - 14;
/* Split header after 1 byte */
    testSplitHeader = packetPtr->pktLinkDataLength - 1;
    if (testSplitHeader > 0)
    {
        newPacketPtr = tfGetSharedBuffer( 0,
                                          (ttPktLen)testSplitHeader,
                                          TM_16BIT_ZERO );
        if (newPacketPtr != (ttPacketPtr)0)
        {
            newPacketPtr->pktLinkNextPtr = packetPtr->pktLinkNextPtr;
            packetPtr->pktLinkNextPtr = newPacketPtr;
            packetPtr->pktLinkDataLength -= testSplitHeader;
            tm_bcopy(    packetPtr->pktLinkDataPtr 
                       + tm_packed_byte_count(packetPtr->pktLinkDataLength),
                       newPacketPtr->pktLinkDataPtr,
                       tm_packed_byte_count((unsigned)testSplitHeader) );
            packetPtr->pktLinkExtraCount++;
        }
    }
#endif /* TESTING */
#endif /* TM_ERROR_CHECKING */
/* Call the drivers link layer recv routine */
    retCode = (*(devEntryPtr->devLinkLayerProtocolPtr->lnkRecvFuncPtr))(
                                               (void TM_FAR *)interfaceHandle,
                                               (void TM_FAR *)packetPtr );

recvScatIntfFinish:
    if (errorCode != TM_ENOERROR)
/*
 * User set invalid parameters, we could not allocate a shared buffer 
 * to point to the user data
 */
    {
/* Free data that was already queued if any */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
        if ((i < blockCount) && (blockPtr != (ttDruBlockPtr)0))
        {
            while (i < blockCount)
            {
                tfFreeDrvScatRecvBuffer( devEntryPtr, 
                                         blockPtr[i].druStackBufferPtr, 
                                         blockBufFlag );
                i++;
            }
        }
        retCode = errorCode;
    }
    return retCode;
}

static void tfFreeDrvScatRecvBuffer ( ttDeviceEntryPtr devEntryPtr,
                                      ttUserBufferPtr  bufPtr, 
                                      int              blockBufFlag )
{
    if (bufPtr != (ttUserBufferPtr)0)
    {
        if ( blockBufFlag & TM_DEV_SCAT_RECV_USER_BUFFER )
        {
            if (devEntryPtr->devFreeRecvFuncPtr != (ttDevFreeRecvFuncPtr)0)
            {
/*
 * User owns the buffer. Free user buffer. Make the user device driver
 * free function re-entrant by setting the device driver lock
 */
                tm_lock_wait(&(devEntryPtr->devDriverLockEntry));
                (void)(*(devEntryPtr->devFreeRecvFuncPtr))( devEntryPtr, 
                                                    (ttCharPtr)bufPtr );
                tm_unlock(&(devEntryPtr->devDriverLockEntry));
            }
        }
        else
/* Treck owns the buffer (if any) */
        {
/* tfFreeDriverBuffer checks on zero pointer, and user ownership */
            (void)tfFreeDriverBuffer((ttPacketPtr)bufPtr);
        }
    }
}

/*
 * tfContiguousSharedBuffer function description.
 *
 * Function called if macro tm_pkt_hdr_is_not_cont() is true, i.e. if
 * packetPtr->pktLinkExtraCount > 0 && packetPtr->pktLinkDataLength < length.
 *
 * Used to make data contiguous starting at packetPtr->pktLinkDataPtr for the
 * next length bytes on a scattered buffer. 
 *
 * packetPtr always points to the beginning of a scattered buffer.
 * length bytes data straddles between the end of the first packetPtr, and
 * the next ones in the link.
 *
 * Returns pointer to same packetPtr, if there was room to copy the data at 
 * the end of the first link.
 * Returns pointer to the same packetPtr, that points to a newly allocated
 * shared data buffer, if there was not enough room and a new
 * link had to be allocated to replace the first link. In that case we
 * swap the ttPacket structures, to keep the original ttPacket.
 *
 * Parameters:
 *  Value          Meaning
 *   packetPtr      pointer to the beginning of a scattered buffer.
 *   length         number of bytes that need to be contiguous starting
 *                  at packetPtr->pktLinkDataPtr.
 *
 * Returns:
 *  Value                  Meaning
 *   non null packetPtr     successful.
 *   null packetPtr         Failed to allocate a new packetPtr.
 *
 */
ttPacketPtr tfContiguousSharedBuffer( ttPacketPtr packetPtr, 
                                      int         length )
{
    ttPacketPtr         swapPacketPtr;
    ttSharedDataPtr     oldSharedDataPtr;
    ttSharedDataPtr     newSharedDataPtr;
    ttPacketPtr         freePacketPtr;
    ttPacketPtr         nextPacketPtr;
    ttPacketPtr         savNextPacketPtr;
    tt8BitPtr           copyDataPtr;
    ttPktLen            allocExtraBytes;
    ttPktLen            bufferSize;
    ttPktLen            appendBytes;
    ttPktLen            copyBytes;
    ttPktLen            packedCopyBytes;

    tm_assert( tfContiguousSharedBuffer, 
               (    (packetPtr != (ttPacketPtr)0 
                 && (length != 0) ) ) );

    tm_assert( tfContiguousSharedBuffer,
                   ( packetPtr->pktLinkExtraCount > 0)
               &&  ( packetPtr->pktLinkDataLength < (ttPktLen)length) );

    if ((ttPktLen)length > packetPtr->pktChainDataLength)
/*  Make sure length is within the scattered buffer */
    {
        length = packetPtr->pktChainDataLength;
    }
    appendBytes = length - packetPtr->pktLinkDataLength;
    tm_assert( tfContiguousSharedBuffer, 
               (   packetPtr->pktSharedDataPtr->dataBufLastPtr 
                 > packetPtr->pktLinkDataPtr ) );
    bufferSize = (ttPktLen)
        (tm_byte_count( packetPtr->pktSharedDataPtr->dataBufLastPtr
                        - packetPtr->pktLinkDataPtr ));
/* Temporary assert */
    tm_assert(tfContiguousSharedBuffer, 
              ( bufferSize >= packetPtr->pktLinkDataLength ) );
    freePacketPtr = (ttPacketPtr)0;
#ifndef TESTING
    if (bufferSize < (ttPktLen)length)
#endif /* TESTING */
    {
/*
 * We do not have enough room to make that data contiguous. We have no choice
 * but to allocate a new packet, and copy the data from the first link, and
 * then free it.
 */
        packedCopyBytes =    packetPtr->pktLinkDataPtr 
                           - packetPtr->pktSharedDataPtr->dataBufFirstPtr;
        copyBytes = tm_byte_count(packedCopyBytes);
        allocExtraBytes = length;
        if (allocExtraBytes < TM_RECV_SCAT_MIN_INCR_BUF)
        {
            allocExtraBytes = TM_RECV_SCAT_MIN_INCR_BUF;
        }
        swapPacketPtr = tfGetSharedBuffer( copyBytes,
                                           allocExtraBytes,
                                           TM_16BIT_ZERO );
        if (swapPacketPtr == (ttPacketPtr)0)
        {
            appendBytes = 0;
/* 
 * Free the packet link if we failed to allocate.
 */
            freePacketPtr = packetPtr;
/* Return 0 */
            packetPtr = (ttPacketPtr)0;
        }
        else
        {
            copyDataPtr = swapPacketPtr->pktSharedDataPtr->dataBufFirstPtr;
/* Copy the data from the too short shared buffer to the newly allocated one */
            tm_bcopy( packetPtr->pktSharedDataPtr->dataBufFirstPtr, 
                      copyDataPtr,  
                        packedCopyBytes 
                      + tm_packed_byte_count(packetPtr->pktLinkDataLength) );
/* Copy ttSharedData fields from the old shared buffer to the new one */
            newSharedDataPtr = swapPacketPtr->pktSharedDataPtr;
            oldSharedDataPtr = packetPtr->pktSharedDataPtr;
            tm_ether_copy(oldSharedDataPtr->dataEthernetAddress, 
                          newSharedDataPtr->dataEthernetAddress);
            newSharedDataPtr->dataPortNumber =
                                           oldSharedDataPtr->dataPortNumber;
            tm_ip_copy(oldSharedDataPtr->dataSrcIpAddress, 
                       newSharedDataPtr ->dataSrcIpAddress);
            tm_ip_copy( oldSharedDataPtr->dataSpecDestIpAddress,
                        newSharedDataPtr->dataSpecDestIpAddress );
/* update linkDataPtr in the new ttSharedData */
            packetPtr->pktLinkDataPtr =  copyDataPtr 
                                       + packedCopyBytes;
/* swap pktSharedDataPtr */
            swapPacketPtr->pktSharedDataPtr = oldSharedDataPtr;
            packetPtr->pktSharedDataPtr = newSharedDataPtr;
/* 
 * Free the swapped first link since we were able to allocate a new link.
 */
            freePacketPtr = swapPacketPtr;
        }
    }
/*
 * We have enough room at the end of the first ttSharedData, copy
 * from second link to first link the necessary number of bytes
 */
    nextPacketPtr = packetPtr->pktLinkNextPtr;
    while (appendBytes != 0)
    {
        tm_assert( tfContiguousSharedBuffer, 
                   nextPacketPtr != (ttPacketPtr)0 );
        copyBytes = appendBytes;
        if (copyBytes > nextPacketPtr->pktLinkDataLength)
        {
            copyBytes = nextPacketPtr->pktLinkDataLength;
        }
        packedCopyBytes = tm_packed_byte_count(copyBytes);
        tm_bcopy( nextPacketPtr->pktLinkDataPtr,
                   packetPtr->pktLinkDataPtr 
                 + packetPtr->pktLinkDataLength,
                 (unsigned)packedCopyBytes );
        packetPtr->pktLinkDataLength += copyBytes;
        appendBytes -= copyBytes;
        savNextPacketPtr = nextPacketPtr;
/* Point to next before freeing */
        nextPacketPtr = nextPacketPtr->pktLinkNextPtr;
        if (copyBytes < savNextPacketPtr->pktLinkDataLength)
/* Update pointer, and length in next link if we did a partial copy */
        {
            savNextPacketPtr->pktLinkDataPtr += packedCopyBytes;
            savNextPacketPtr->pktLinkDataLength -= copyBytes;
        }
        else
        {
/* Free the next link, if we copied the whole next link */
            packetPtr->pktLinkNextPtr = nextPacketPtr;
            packetPtr->pktLinkExtraCount--;
            tfFreeSharedBuffer(savNextPacketPtr, TM_SOCKET_UNLOCKED);
        }
    }
    if (freePacketPtr != (ttPacketPtr)0)
    {
        tfFreePacket(freePacketPtr, TM_SOCKET_UNLOCKED);
    }
#ifdef TM_ERROR_CHECKING
    if (packetPtr != (ttPacketPtr)0)
    {
        tm_assert(tfContiguousSharedBuffer, 
                  packetPtr->pktLinkExtraCount >= 0);
    }
#endif /* TM_ERROR_CHECKING */
    return packetPtr;
}

#else /* !TM_USE_DRV_SCAT_RECV */


#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif /* TM_LINT */

/* To allow link for builds when TM_USE_DRV_SCAT_RECV is not defined */
int tvScatDrDummy = 0;

#endif /* TM_USE_DRV_SCAT_RECV */
