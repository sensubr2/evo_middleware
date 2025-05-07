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
 * Description: BSD Sockets Interface (tfZeroCopySend)
 *
 * Filename: trzsend.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:18  $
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

/* 
 * Send some data on the network (with Zero Copy)
 * For datagram protocol make sure there is enough room
 * for the whole datagram, for stream protocol send a piece
 */
int tfZeroCopySend (int             socketDescriptor,
                    ttUserMessage   bufferHandle,
                    int             bufferLength,
                    int             flags)
{
    ttSocketEntryPtr socketEntryPtr;
    ttPacketPtr      newPacketPtr;
    tt32Bit          amountToCopy;
    tt32Bit          maxQueueSize;
    ttPktLen         copyBytes;
    ttPktLen         totalBytes;
    int              errorCode;
    int              retCode;
    tt8Bit           protocol;
    tt8Bit           needFreePacket;
#define tcpVectPtr  ((ttTcpVectPtr)socketEntryPtr)
#ifdef TM_TMS320_C3_C5
    ttPacketPtr      copyPacketPtr;
#endif /* TM_TMS320_C3_C5 */
    
    errorCode = TM_ENOERROR;
    protocol = TM_8BIT_ZERO;
    needFreePacket = TM_8BIT_YES;
    copyBytes = (ttPktLen)0;
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto zeroCopySendFinish;
    }
    if (    (bufferHandle == (ttUserMessage)0)
         || ( !(   ((ttPacketPtr)bufferHandle)->pktUserFlags
                 & TM_PKTF_USER_OWNS ) ) )
    {
        errorCode = TM_EFAULT;
/* Not a zero copy buffer handle */
        needFreePacket = TM_8BIT_ZERO;
        goto zeroCopySendFinish;
    }
    protocol = socketEntryPtr->socProtocolNumber;
    if (    (bufferLength == -1)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (bufferLength == 0)
         || ((flags & ~TM_ZEROCOPYSEND_FLAGS) != 0)
         || ( ((flags & MSG_SCATTERED) != 0) && (protocol == IPPROTO_TCP) ) )
    {
        errorCode = TM_EINVAL;
        goto zeroCopySendFinish;
    }
    errorCode = socketEntryPtr->socSendError;
    if (errorCode != TM_ENOERROR)
    {
        socketEntryPtr->socSendError = 0;
        goto zeroCopySendFinish;
    }
/* If user did not set any wait/dontwait flag */
    if ((flags & TM_SOCF_MSG_WAIT_FLAGS) ==  0)
    {
/* use the socket default */
        flags |= (socketEntryPtr->socFlags & TM_SOCF_NONBLOCKING);
    }
    maxQueueSize = socketEntryPtr->socMaxSendQueueBytes;
/*
 * Disallow access for a not connected UDP or ICMP socket
 * or for a TCP socket when the user has already issued a write shutdown,
 * or for a TCP socket that has a vector attached to it with state
 * bigger than listen.
 * (i.e allow send with a non blocking connect on a TCP socket, before
 * connect finishes).
 */
    if (protocol == (tt8Bit)IP_PROTOTCP)
    {
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_PACKET))
        {
            if (bufferLength > tcpVectPtr->tcpsEffSndMss)
            {
/* bug ID 105: if TM_TCP_PACKET is set, check if the specified buffer size is
   larger than the effective MSS, in which case we return the error
   TM_EMSGSIZE. */
                errorCode = TM_EMSGSIZE;
                goto zeroCopySendFinish;
            }
/* So that the packet boundaries are respected */
            protocol = (tt8Bit)IP_PROTOTPACKET;
        }

        if ( tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                   TM_SOCF_NO_MORE_SEND_DATA ) )
        {
/*
 * User has issued a write shutdown, or a network reset occured.
 */
            errorCode = socketEntryPtr->socSendError;
            if (errorCode == TM_ENOERROR)
            {
/* errorCode should be already be set. Just in case. */
                errorCode = TM_ESHUTDOWN;
            }
            goto zeroCopySendFinish;
        }
        else
        {
/* ANVL 5.24 + 5.25: Queue data in SYN-SENT, and SYN-RCVD states */
            if (tcpVectPtr->tcpsState < TM_TCPS_SYN_SENT)
            {
/* If no connection establishment has started */
                errorCode = TM_ENOTCONN;
                goto zeroCopySendFinish;
            }
        }
    }
    else
    {
/* Non TCP sockets */
        if (!(socketEntryPtr->socFlags & TM_SOCF_CONNECTED))
        {
            errorCode = TM_ENOTCONN;
            goto zeroCopySendFinish;
        }
    }
    if (   (    (socketEntryPtr->socSendQueueBytes + (tt32Bit)bufferLength)
             <= (maxQueueSize) )
        || (    (flags & MSG_OOB)
             && (protocol == (tt8Bit)IP_PROTOTCP)
             && (socketEntryPtr->socSendQueueBytes + (tt32Bit)bufferLength <=
                                   maxQueueSize + TM_SOC_SEND_OOB_Q_BYTES) ) )
    {
/* Load the sizes of the packet */
        if ((flags & MSG_SCATTERED) == 0)
        {
            ((ttPacketPtr)bufferHandle)->pktChainDataLength =
                                                      (ttPktLen)bufferLength;
            ((ttPacketPtr)bufferHandle)->pktLinkDataLength =
                                                      (ttPktLen)bufferLength;
        }
        if (    (protocol != (tt8Bit)IP_PROTOTCP)
             && (protocol != (tt8Bit)IP_PROTOTPACKET) )
        {
            ((ttPacketPtr)bufferHandle)->pktSharedDataPtr->
                                  dataUserDataLength = (ttPktLen)bufferLength;
        }
/* Send the data. The tfSocketSend thread owns the buffer */
#ifdef TM_TMS320_C3_C5
        if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
        {            
            newPacketPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                             (ttPktLen)bufferLength,
                                             TM_16BIT_ZERO);

            tm_bcopy_to_packed(((ttPacketPtr)bufferHandle)->pktLinkDataPtr,
                               newPacketPtr->pktLinkDataPtr,
                               bufferLength);
    
            tfFreeZeroCopyBuffer(bufferHandle);
            bufferHandle = (ttUserMessage) newPacketPtr;
        }
#endif /* TM_TMS320_C3_C5 */

        needFreePacket = TM_8BIT_ZERO; /* tfSocketSend owns the buffer */
        errorCode = tfSocketSend(socketEntryPtr,
                                 (ttPacketPtr)bufferHandle,
                                 (ttPktLen)bufferLength,
                                 flags);
        if (errorCode == TM_ENOERROR)
        {
            copyBytes = (ttPktLen)bufferLength;
        }
        goto zeroCopySendFinish;
    }
    else
    {   
        if (flags & TM_SOCF_NONBLOCKING)
        {
            if ((tt32Bit)bufferLength > socketEntryPtr->socMaxSendQueueBytes)
            {
                errorCode = TM_EMSGSIZE;
                goto zeroCopySendFinish;
            }
            else
            {
/* User still owns the buffer */
                needFreePacket = TM_8BIT_ZERO;
                errorCode = TM_EWOULDBLOCK;
                goto zeroCopySendFinish;
            }
        }
        else
        {
            if (protocol == IP_PROTOTCP)
            {
/* 
 * For TCP we can send just a part of the message if we don't have room
 * for the whole thing
 */
                do
                {
/* Calculate the Space left in the queue */
                    amountToCopy =   maxQueueSize
                                   - socketEntryPtr->socSendQueueBytes;
/*
 * Do not copy more than bufferlength. The first time through this is
 * not necessary, but this could become necessary if we send more than the
 * window size, and we loop more than once, and we do not pend in a
 * subsequent loop pass, after the peer acknowleges some data.
 * (OL/11-19-99 BUGFIX 444)
 */
                    if (   (amountToCopy + (tt32Bit)copyBytes)
                         > (tt32Bit)bufferLength)
                    {
                        amountToCopy =   (tt32Bit)bufferLength
                                       - (tt32Bit)copyBytes;
                    }
/* "Silly Queueing Avoidance" of TCP packets */
                    while (    (   amountToCopy
                                 < socketEntryPtr->socLowSendQueueBytes )
                            && (   (amountToCopy + (tt32Bit)copyBytes)
                                 < (tt32Bit)bufferLength ) )

                    {
/*
 * Delay until we have at least 1/4 of send queue free or we have room
 * for all of our remaining data
 */
#ifdef TM_PEND_POST_NEEDED
                        errorCode = tm_pend(
                                    &socketEntryPtr->socSendPendEntry,
                                    &socketEntryPtr->socLockEntry);
                        if (errorCode != TM_ENOERROR)
                        {
/* TCP hard error occured. Let the user know about it */
                            socketEntryPtr->socSendError = 0;
                            goto zeroCopySendFinish;
                        }
/* recompute amount of data left in the send queue after the pend */
                        amountToCopy =   maxQueueSize
                                       - socketEntryPtr->socSendQueueBytes;
/* Do not copy more than bufferlength */
                        if (   (amountToCopy + (tt32Bit)copyBytes)
                             > (tt32Bit)bufferLength)
                        {
                            amountToCopy =   (tt32Bit)bufferLength
                                           - (tt32Bit)copyBytes;
                        }
#else /* TM_PEND_POST_NEEDED */
                        socketEntryPtr->socRecvError = 0;
                        goto zeroCopySendFinish;
#endif /* TM_PEND_POST_NEEDED */
                    }
                    totalBytes = copyBytes + (ttPktLen)amountToCopy;
                    if (totalBytes < (ttPktLen)bufferLength)
                    {
/*
 * Duplicate the packet, since we have not reached the end of the
 * buffer yet.
 */
                        newPacketPtr = tfDuplicateSharedBuffer(
                                                   (ttPacketPtr)bufferHandle);
                        if (newPacketPtr == TM_PACKET_NULL_PTR)
                        {
                            errorCode = TM_ENOBUFS;
                            goto zeroCopySendFinish;
                        }
                    }
                    else
                    {
                        newPacketPtr = (ttPacketPtr)bufferHandle;
/* We did not duplicate the packet. The tfSocketSend thread owns the buffer */
                        needFreePacket = TM_8BIT_ZERO;
                    }
/* Load the sizes of the packet */
                    newPacketPtr->pktChainDataLength = (ttPktLen)amountToCopy;
                    newPacketPtr->pktLinkDataLength = (ttPktLen)amountToCopy;
/*
 * Send the data. The tfSocketSend() thread does not own the original
 * buffer, since we have duplicated the buffer.
 */
#ifdef TM_TMS320_C3_C5
                    if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                    {
                        copyPacketPtr = 
                                    tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                                      (ttPktLen)bufferLength,
                                                      TM_16BIT_ZERO);

                        tm_bcopy_to_packed(
                                   ((ttPacketPtr)bufferHandle)->pktLinkDataPtr,
                                   copyPacketPtr->pktLinkDataPtr,
                                   bufferLength);
    
                        tfFreeZeroCopyBuffer(bufferHandle);
                        bufferHandle = (ttUserMessage) copyPacketPtr;
                    }
#endif /* TM_TMS320_C3_C5 */

                    errorCode = tfSocketSend(socketEntryPtr,
                                             newPacketPtr,
                                             (ttPktLen)amountToCopy,
                                             flags);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto zeroCopySendFinish;
                    }
                    if (needFreePacket != TM_8BIT_ZERO)
/*
 * If not sending last packet (i.e sending a duplicate buffer), update
 * data pointer in original buffer.
 */
                    {
                        ((ttPacketPtr)bufferHandle)->pktLinkDataPtr +=
                                                      (ttPktLen)amountToCopy;
                    }
                    copyBytes = totalBytes;
                } while (    (copyBytes < (ttPktLen)bufferLength)
                          && (tm_16bit_bits_not_set(
                                        socketEntryPtr->socFlags,
                                        TM_SOCF_NO_MORE_SEND_DATA)) );
            }
            else
            {
                if (   (tt32Bit)bufferLength
                     > socketEntryPtr->socMaxSendQueueBytes )
                {
                    errorCode = TM_EMSGSIZE;
                    goto zeroCopySendFinish;
                }
#ifdef TM_PEND_POST_NEEDED
/* loop until we have enough room for the entire datagram */
                do
                {
                    errorCode = tm_pend(&socketEntryPtr->socSendPendEntry,
                                        &socketEntryPtr->socLockEntry);
                    if (errorCode != TM_ENOERROR)
                    {
                        socketEntryPtr->socSendError = 0;
                        goto zeroCopySendFinish;
                    }
                }
                while (   (   socketEntryPtr->socSendQueueBytes
                            + (tt32Bit)bufferLength )
                        > socketEntryPtr->socMaxSendQueueBytes );
/* Load the sizes of the packet */
               if ((flags & MSG_SCATTERED) == 0)
               {
                    ((ttPacketPtr)bufferHandle)->pktChainDataLength =
                                                       (ttPktLen)bufferLength;
                    ((ttPacketPtr)bufferHandle)->pktLinkDataLength =
                                                       (ttPktLen)bufferLength;
                }
               if (    (protocol != (tt8Bit)IP_PROTOTCP)
                    && (protocol != (tt8Bit)IP_PROTOTPACKET) )
                {
                    ((ttPacketPtr)bufferHandle)->pktSharedDataPtr->
                                  dataUserDataLength = (ttPktLen)bufferLength;
                }
/* Send the data. The tfSocketSend thread owns the buffer */
               needFreePacket = TM_8BIT_ZERO;

#ifdef TM_TMS320_C3_C5 
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    newPacketPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                                     (ttPktLen)bufferLength,
                                                     TM_16BIT_ZERO);

                    tm_bcopy_to_packed(
                                   ((ttPacketPtr)bufferHandle)->pktLinkDataPtr,
                                   newPacketPtr->pktLinkDataPtr,
                                   bufferLength);
    
                    tfFreeZeroCopyBuffer(bufferHandle);
                    bufferHandle = (ttUserMessage) newPacketPtr;
                }
#endif /* TM_TMS320_C3_C5 */

                errorCode = tfSocketSend(socketEntryPtr,
                                         (ttPacketPtr)bufferHandle,
                                         (ttPktLen)bufferLength,
                                         flags);
                copyBytes = (ttPktLen)bufferLength;
#else /* TM_PEND_POST_NEEDED */
                socketEntryPtr->socRecvError = 0;
                goto zeroCopySendFinish;
#endif /* TM_PEND_POST_NEEDED */
            }
        }
    }

zeroCopySendFinish:
    if (    (flags & MSG_EOF)
         && (errorCode == TM_ENOERROR)
         && (    (protocol == IP_PROTOTCP)
              || (protocol == IP_PROTOTPACKET) )
         && ((int)copyBytes == bufferLength) )
    {
/* TCP close */
        errorCode = tfTcpClose((ttTcpVectPtr)socketEntryPtr);
    }
/*
 * Return sent bytes to the user:
 * If errorCode not set, will return copyBytes, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    retCode = tfSocketReturn(socketEntryPtr, socketDescriptor,
                             errorCode, (int)copyBytes);
    if (needFreePacket != TM_8BIT_ZERO)
    {
        (void)tfFreeZeroCopyBuffer(bufferHandle);
    }
    return retCode;
#undef tcpVectPtr
}
